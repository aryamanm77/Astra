#include "city.h"
#include <math.h>
#include <stdio.h>
int spawn(City *c, int kind, int node, int dest) {
    if (kind < 0 || kind > RESCUE || node < 0 || node >= N || dest < 0 || dest >= N)
        return 0;
    int id = c->nextId + 1, p = add(&c->fleet, id, c->fleet.n);
    if (!p)
        return 0;
    c->nextId = id;
    c->car[p] =
        (Vehicle){.kind = kind, .node = node, .dest = dest, .e = -1, .from = node, .born = c->tick};
    note(c, "add", id, c->fleet.n - 1, c->fleet.n, "%s registered at J%d", kinds[kind], node);
    return p;
}
bool retire(City *c, int p) {
    if (!p || p > CAP || !c->fleet.at[p].id || c->car[p].incident)
        return false;
    Vehicle *v = &c->car[p];
    if (v->e >= 0)
        remove_item(&c->g.e[v->e].lane, p);
    int id = c->fleet.at[p].id;
    drop(&c->fleet, id);
    note(c, "drop", id, c->fleet.n + 1, c->fleet.n, "Removed from registry");
    return true;
}
static int axis(const Road *r) {
    return r->a / 5 == r->b / 5 ? 0 : 1;
}
static void signals(City *c) {
    int pressure[N][2] = {{0}};
    Heap urgent = {0};
    for (int i = 0; i < E; i++) {
        Road *r = &c->g.e[i];
        int head = item(&r->lane, 0);
        if (head < 0)
            continue;
        pressure[r->b][axis(r)] += r->lane.n * 4 + c->car[head].wait / 20;
        for (int j = 0; j < r->lane.n; j++) {
            Vehicle *v = c->car + item(&r->lane, j);
            if (v->incident && v->pos > 42)
                offer(&urgent, i, 5 - c->cases[v->incident - 1].severity);
        }
    }
    int first[N] = {0};
    while (urgent.n) {
        int i = extract(&urgent);
        Road *r = c->g.e + i;
        if (!first[r->b])
            first[r->b] = 1 + axis(r);
    }
    for (int i = 0; i < N; i++) {
        Signal *s = c->light + i;
        int a = s->axis, b = 1 - a;
        s->priority = first[i];
        s->age++;
        if (s->busy)
            s->busy--;
        if (s->request)
            s->request++;
        for (int j = 0; j < 2; j++) {
            s->demand[j] = pressure[i][j];
            if (s->phase == GO && a == j)
                s->red[j] = 0;
            else
                s->red[j]++;
        }
        if (s->phase == GO) {
            int other = pressure[i][b], here = pressure[i][a], limit = c->period * 10;
            const char *why = NULL;
            if (s->age < 40)
                continue;
            if (s->red[b] >= 300 && other)
                why = "Wait cap";
            else if (s->request > 140)
                why = "Crossing request";
            else if (s->priority == b + 1)
                why = "Emergency request";
            else if (!c->mode || c->sensors[i].failed) {
                if (s->age >= limit)
                    why = c->sensors[i].failed ? "Sensor fallback" : "Timer";
            } else if (c->mode >= 2) {
                if (b == c->mode - 2)
                    why = "Manual selection";
            } else if (s->age >= 2 * limit)
                why = "Green limit";
            else if (!s->priority && other > here + 2)
                why = "Queue pressure";
            else if (s->age >= limit && other >= here)
                why = "Balanced demand";
            if (why) {
                s->phase = AMBER;
                s->age = 0;
                snprintf(s->why, sizeof s->why, "%s  /  EW %d   NS %d", why, pressure[i][0],
                         pressure[i][1]);
            }
        } else if (s->phase == AMBER && s->age >= 20) {
            s->phase = CLEAR;
            s->age = 0;
        } else if (s->phase == CLEAR && s->age >= 10 && !s->busy) {
            if (s->request) {
                s->phase = WALK;
                s->request = 0;
            } else {
                s->phase = GO;
                s->axis = b;
            }
            s->age = 0;
        } else if (s->phase == WALK && s->age >= 90) {
            s->phase = GO;
            s->axis = b;
            s->age = 0;
        }
    }
}
static bool room(const City *c, int e) {
    const Road *r = &c->g.e[e];
    int last = item(&r->lane, r->lane.n - 1);
    return !r->closed && (last < 0 || c->car[last].pos > 16);
}
static void enter(City *c, int p, int e) {
    Road *r = &c->g.e[e];
    Vehicle *v = c->car + p;
    enqueue(&r->lane, p);
    v->from = v->e < 0 ? v->node : c->g.e[v->e].a;
    v->node = r->a;
    v->pos = 0;
    v->e = e;
    note(c, "enqueue", c->fleet.at[p].id, r->lane.n - 1, r->lane.n, "Enter R%d   J%d to J%d", e,
         r->a, r->b);
}
static int next_road(const City *c, int node, int dest) {
    Array path;
    route(&c->g, node, dest, false, &path, NULL);
    return path.n > 1 ? edge(&c->g, node, path.v[1]) : -1;
}
static void board(City *c, Vehicle *v) {
    for (int i = 0; i < 3; i++)
        if (v->node == busStop[i]) {
            while (c->stops[i].n && v->load < 30) {
                dequeue(&c->stops[i]);
                v->load++;
                c->passengers++;
            }
            v->hold = 25;
            break;
        }
}
void traffic(City *c) {
    signals(c);
    // Each pooled vehicle advances once. Existing traffic may drain closed lanes.
    for (int p = c->fleet.head, next; p; p = next) {
        next = c->fleet.at[p].next;
        Vehicle *v = &c->car[p];
        int id = c->fleet.at[p].id;
        if (v->hold) {
            v->hold--;
            continue;
        }
        if (v->e < 0) {
            if (v->node == v->dest) {
                if (v->kind >= AMBULANCE)
                    continue;
                // Keep the same small fleet circulating across the central junction.
                if (classroom(c->preset) &&
                    (v->node == 7 || v->node == 11 || v->node == 13 || v->node == 17)) {
                    c->stats.done++;
                    c->journey += c->tick - v->born;
                    v->born = c->tick;
                    v->dest = 24 - v->node;
                    v->wait = 0;
                } else if (v->kind == BUS && v->node == 12)
                    v->dest = 19;
                else {
                    c->stats.done++;
                    c->journey += c->tick - v->born;
                    retire(c, p);
                    continue;
                }
            }
            int e = next_road(c, v->node, v->dest);
            if (e >= 0 && room(c, e)) {
                if (v->kind == BUS && v->node == 5)
                    board(c, v);
                enter(c, p, e);
            } else
                v->wait++;
            continue;
        }
        Road *r = &c->g.e[v->e];
        Signal *s = &c->light[r->b];
        int k = 0;
        while (k < r->lane.n && item(&r->lane, k) != p)
            k++;
        float stop = 85;
        if (k > 0) {
            Vehicle *lead = &c->car[item(&r->lane, k - 1)];
            stop = fminf(stop, lead->pos - ((lead->kind == BUS || v->kind == BUS ||
                                             lead->kind == TRUCK || v->kind == TRUCK)
                                                ? 11
                                                : 7));
        }
        float gap = fmaxf(0, stop - v->pos);
        float max = r->speed * (1.f - .08f * c->weather) * (v->kind == BUS ? .78f : 1.f);
        v->speed = fminf(v->speed + .35f, fminf(max, sqrtf(9 * gap)));
        float delta = fminf(gap, .1f * v->speed);
        v->travel += delta;
        v->pos += delta;
        if (v->speed < .1f)
            v->wait++;
        if (k || v->pos < 84.99f || s->busy || s->phase != GO || axis(r) != s->axis)
            continue;
        int e = v->dest == r->b ? -1 : next_road(c, r->b, v->dest);
        if (v->dest != r->b && (e < 0 || !room(c, e)))
            continue;
        s->busy = 30;
        s->passed++;
        r->flow++;
        c->flow++;
        dequeue(&r->lane);
        note(c, "dequeue", id, r->lane.n + 1, r->lane.n, "Clear R%d at J%d", v->e, r->b);
        if (e >= 0)
            enter(c, p, e);
        else {
            v->node = r->b;
            v->e = -1;
            v->speed = 0;
            if (v->kind == BUS)
                board(c, v);
        }
    }
}
