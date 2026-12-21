#include "city.h"
#include <stdlib.h>
static int required(int type) {
    return type <= MEDICAL ? AMBULANCE : type == FIRE ? ENGINE : type == FLOOD ? RESCUE : POLICE;
}
int report(City *c, int type, int node, int severity) {
    if (type < 0 || type > FLOOD || node < 0 || node >= N || severity < 1 || severity > 5)
        return -1;
    int k = 0;
    while (k < CASES && c->cases[k].state && c->cases[k].state != DONE)
        k++;
    if (k == CASES)
        return -1;
    Incident *x = &c->cases[k];
    *x = (Incident){.id = ++c->seq,
                    .type = type,
                    .node = node,
                    .severity = severity,
                    .state = PENDING,
                    .start = c->tick,
                    .blocked = -1,
                    .hospital = -1};
    if (type >= OBSTRUCTION) {
        int e = c->g.head[node];
        if (!c->g.e[e].closed) {
            x->blocked = e;
            c->g.e[e].closed = true;
        }
    }
    if (type == FLOOD || type == FIRE) {
        c->zone = node;
        for (int i = 0; i < PEOPLE; i++) {
            Person *p = c->people + i;
            if (!p->safe && abs(p->node / 5 - node / 5) + abs(p->node % 5 - node % 5) <= 2)
                p->evac = 1;
        }
    }
    offer(&c->pending, k, 5 - severity);
    note(c, "offer", x->id, c->pending.n - 1, c->pending.n, "%s J%d  /  severity %d", events[type],
         node, severity);
    return k;
}
static void allocate_units(City *c) {
    Array retry = {0};
    while (c->pending.n) {
        int k = extract(&c->pending);
        Incident *x = &c->cases[k];
        int chosen = 0, best = INF;
        EACH(p, c) {
            Vehicle *v = c->car + p;
            if (v->incident || v->kind != required(x->type) || v->e >= 0)
                continue;
            int cost = route(&c->g, v->node, x->node, false, NULL, NULL);
            if (cost < best) {
                best = cost;
                chosen = p;
            }
        }
        if (!chosen) {
            push(&retry, k);
            continue;
        }
        Vehicle *v = c->car + chosen;
        v->incident = k + 1;
        v->dest = x->node;
        x->state = RESPONDING;
        x->unit = chosen;
        note(c, "extract", x->id, c->pending.n + 1, c->pending.n, "Assigned %s #%d   cost %d ticks",
             kinds[v->kind], c->fleet.at[chosen].id, best);
    }
    for (int i = 0; i < retry.n; i++) {
        int k = retry.v[i];
        offer(&c->pending, k, 5 - c->cases[k].severity);
    }
}
static void resolve(City *c, Incident *x, Vehicle *v) {
    x->state = DONE;
    c->resolved++;
    v->incident = 0;
    if (x->blocked >= 0)
        c->g.e[x->blocked].closed = false;
    note(c, "resolve", x->id, c->resolved - 1, c->resolved, "%s resolved at J%d", events[x->type],
         x->node);
}
void dispatch(City *c) {
    if (c->pending.n)
        allocate_units(c);
    for (int i = 0; i < CASES; i++) {
        Incident *x = c->cases + i;
        if (!x->state || x->state == DONE)
            continue;
        if (x->type == FIRE && c->tick % 10 == 0) {
            if (x->state == SCENE) {
                x->heat = x->heat < 8 ? 0 : x->heat - 8;
            } else if (x->heat < 96)
                x->heat += 4;
        }
        if (x->state == PENDING)
            continue;
        Vehicle *v = c->car + x->unit;
        if (v->e >= 0 || v->node != v->dest)
            continue;
        if (x->state == RESPONDING) {
            x->arrive = c->tick;
            c->arrived++;
            c->response += c->tick - x->start;
            x->state = SCENE;
            note(c, "dispatch", x->id, RESPONDING, SCENE, "On scene at J%d", x->node);
        }
        if (x->state == TRANSPORT) {
            Hospital *h = &c->hosp[x->hospital];
            h->used++;
            h->reserved--;
            h->admit++;
            c->admissions++;
            note(c, "dispatch", x->id, h->used - 1, h->used, "Admission at J%d", h->node);
            resolve(c, x, v);
        } else if (x->state == SCENE && c->tick - x->arrive >= 40) {
            if (v->kind != AMBULANCE) {
                if (!x->heat)
                    resolve(c, x, v);
                continue;
            }
            int best = INF, k = -1;
            for (int j = 0; j < 2; j++) {
                Hospital *h = c->hosp + j;
                if (h->used + h->reserved >= h->beds)
                    continue;
                int cost = route(&c->g, x->node, h->node, false, NULL, NULL);
                if (cost < best) {
                    best = cost;
                    k = j;
                }
            }
            if (k >= 0) {
                Hospital *h = c->hosp + k;
                h->reserved++;
                x->hospital = k;
                x->state = TRANSPORT;
                v->dest = h->node;
                note(c, "route", x->id, x->node, h->node, "Bed reserved  /  cost %d ticks", best);
            }
        }
    }
}
// One exclusive WALK phase serves the crossing. Re-evaluate shelter choice at each corner.
void people(City *c) {
    for (int i = 0; i < PEOPLE; i++) {
        Person *p = c->people + i;
        if (p->safe)
            continue;
        Signal *s = c->light + p->node;
        if (p->next < 0) {
            if (p->evac) {
                int best = INF, d = -1;
                for (int j = 0; j < 2; j++)
                    if (c->shelters[j] < 32) {
                        int cost = route(&c->g, p->node, shelter[j], true, NULL, NULL);
                        if (cost < best) {
                            best = cost;
                            d = j;
                        }
                    }
                if (d < 0)
                    continue;
                p->dest = shelter[d];
                if (p->node == p->dest) {
                    c->shelters[d]++;
                    p->safe = 1;
                    continue;
                }
            } else if (p->dest == p->node)
                p->dest = (p->node + 7 + i % 13) % N;
            Array path;
            route(&c->g, p->node, p->dest, true, &path, NULL);
            if (path.n < 2)
                continue;
            if (s->phase != WALK || s->age > 3) {
                if (!s->request)
                    s->request = 1;
                continue;
            }
            p->next = path.v[1];
            p->pos = 0;
        }
        p->pos += .24f;
        p->crossing = p->pos < 18;
        if (p->pos >= 100) {
            p->node = p->next;
            p->next = -1;
            p->pos = 0;
        }
    }
}
