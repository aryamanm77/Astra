#include "city.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
const char *const presets[] = {"Normal city",
                               "Morning rush",
                               "Evening congestion",
                               "Medical emergency",
                               "Building fire",
                               "Multiple emergencies",
                               "Road closure",
                               "Bed shortage",
                               "Localized flood",
                               "Integrated response",
                               "4 cars",
                               "8 cars",
                               "12 cars"};
const char *const kinds[] = {"Sedan", "SUV",       "Hatchback",   "Truck",  "Motorcycle",
                             "Bus",   "Ambulance", "Fire engine", "Police", "Rescue"};
const char *const events[] = {"Accident", "Medical", "Building fire", "Obstruction", "Flood"};
const char *const states[] = {"Empty",    "Queued",      "Responding",
                              "On scene", "To hospital", "Resolved"};
const char *const phases[] = {"Green", "Amber", "All red", "Walk"};
const char *const weather[] = {"Clear", "Cloud", "Fog", "Rain"};
const int busStop[] = {5, 12, 19}, shelter[] = {4, 20};
static int random_n(City *c, int range) {
    c->rng = c->rng * 1664525u + 1013904223u;
    return (int)((c->rng >> 8) % (unsigned)range);
}
void note(City *c, const char *fn, int id, int before, int after, const char *fmt, ...) {
    Operation *o = &c->log[c->logged++ % LOG];
    o->time = c->tick;
    o->before = before;
    o->after = after;
    o->id = id;
    snprintf(o->fn, sizeof o->fn, "%s", fn);
    va_list args;
    va_start(args, fmt);
    vsnprintf(o->msg, sizeof o->msg, fmt, args);
    va_end(args);
}
void costs(City *c) {
    for (int i = 0; i < E; i++) {
        Road *r = &c->g.e[i];
        r->cost = 1000 / r->speed + 12 * r->lane.n + r->extra + 9 * c->weather;
    }
}
void init(City *c, unsigned seed, int preset) {
    memset(c, 0, sizeof *c);
    c->rng = c->seed = seed;
    c->preset = preset;
    c->nextId = 100;
    c->zone = -1;
    c->mode = 1;
    c->autoEvents = 1;
    c->period = 10;
    c->density = 32;
    c->hour = 10;
    c->mix = 18;
    for (int i = 0; i < N; i++) {
        vertex(&c->g);
        c->light[i].axis = i % 2;
        strcpy(c->light[i].why, "Seeded phase offset");
    }
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if ((i / 5 == j / 5 && (i - j == 1 || j - i == 1)) || i - j == 5 || j - i == 5) {
                int e = connect_road(&c->g, i, j, 100, 80);
                c->g.e[e].speed =
                    (i / 5 == 2 && j / 5 == 2) || (i % 5 == 2 && j % 5 == 2) ? 16 : 12;
            }
    c->hosp[0] = (Hospital){.node = 6, .beds = 12, .used = 5};
    c->hosp[1] = (Hospital){.node = 18, .beds = 16, .used = 9};
    for (int i = 0; i < PEOPLE; i++) {
        Person *p = c->people + i;
        p->node = random_n(c, N);
        p->dest = (p->node + 7 + i % 13) % N;
        p->next = -1;
        p->side = i % 2;
    }
    if (preset == 1 || preset == 2) {
        c->density = 95;
        c->hour = preset == 1 ? 8 : 18;
    }
    if (preset == 7) {
        c->hosp[0].beds = 5;
        c->hosp[1].beds = 9;
    }
    if (preset == 8)
        c->weather = 3;
    costs(c);
    if (classroom(preset)) {
        // Start on the four roads into J12. Opposite junctions add up to 24.
        const int approaches[] = {11, 13, 7, 17};
        c->autoEvents = c->density = 0;
        c->period = 6;
        for (int j = 0; j < 4; j++) {
            int from = approaches[j], e = edge(&c->g, from, 12);
            for (int k = 0; k <= preset - LIGHT_TRAFFIC; k++) {
                int p = spawn(c, (j + k) % 3, from, 24 - from);
                c->car[p].e = e;
                c->car[p].pos = 81 - 12 * k;
                c->car[p].speed = 5;
                enqueue(&c->g.e[e].lane, p);
            }
        }
        costs(c);
        measure(c);
        return;
    }
    int bases[] = {6, 18, 8, 16, 7, 22};
    for (int i = 0; i < 6; i++)
        spawn(c, AMBULANCE + i / 2 + (i == 5), bases[i], bases[i]);
    // Sample distinct lanes and seed them in front-to-back order.
    for (int i = 0; i < (preset == 1 || preset == 2 ? 136 : 72); i++) {
        int e = (i * 37 + 11) % E;
        Road *r = &c->g.e[e];
        int p = spawn(c, random_n(c, 5), r->a, (r->b + 6) % N);
        if (!p)
            continue;
        Vehicle *v = c->car + p;
        v->e = e;
        v->pos = (i < E ? 50 : 14) + random_n(c, 28);
        if (r->b == 12 && i < E) {
            v->pos = 81;
            v->kind = r->a == 11 ? SUV : r->a % 3;
        }
        v->speed = 7;
        enqueue(&r->lane, p);
    }
    // Start the demonstration junction with a visible queue on each approach.
    for (int i = 0; i < E; i++) {
        Road *r = &c->g.e[i];
        if (r->b != 12)
            continue;
        for (int j = r->lane.n; j < 3; j++) {
            int p = spawn(c, (i + j) % 3, r->a, 24);
            Vehicle *v = c->car + p;
            v->e = i;
            v->pos = 79 - j * 13;
            enqueue(&r->lane, p);
        }
        for (int j = 0; j < 3; j++)
            c->car[item(&r->lane, j)].pos = 81 - j * 13;
    }
    costs(c);
    if (preset == 3 || preset == 7 || preset == 9)
        report(c, MEDICAL, 13, 5);
    if (preset == 4 || preset == 5 || preset == 9)
        report(c, FIRE, 11, 4);
    if (preset == 5) {
        report(c, CRASH, 2, 5);
        report(c, MEDICAL, 15, 3);
        report(c, OBSTRUCTION, 14, 2);
    }
    if (preset == 6)
        report(c, OBSTRUCTION, 12, 3);
    if (preset == 8)
        report(c, FLOOD, 12, 5);
    measure(c);
}
static bool setting(City *c, int op, int a, int b, bool remember) {
    int *field = NULL, lo = 0, hi = 0, old;
    if (op == CLOSE || op == WEIGHT) {
        if (a < 0 || a >= E)
            return false;
        hi = op == CLOSE ? 1 : 600;
        field = &c->g.e[a].extra;
    } else if (op == FAIL) {
        if (a < 0 || a >= N)
            return false;
        hi = 1;
    } else if (op == BEDS) {
        if (a < 0 || a > 1)
            return false;
        Hospital *h = &c->hosp[a];
        lo = h->used + h->reserved;
        hi = 99;
        field = &h->beds;
    } else
        switch (op) {
        case MODE:
            field = &c->mode;
            hi = 3;
            break;
        case PERIOD:
            field = &c->period;
            lo = 5;
            hi = 30;
            break;
        case DENSITY:
            field = &c->density;
            hi = 100;
            break;
        case WEATHER:
            field = &c->weather;
            hi = 3;
            break;
        case HOUR:
            field = &c->hour;
            hi = 23;
            break;
        case LIMIT:
            field = &c->limit;
            hi = 3600;
            break;
        case MIX:
            field = &c->mix;
            hi = 100;
            break;
        case AUTO_EVENTS:
            field = &c->autoEvents;
            hi = 1;
            break;
        default:
            return false;
        }
    if (b < lo || b > hi)
        return false;
    old = op == CLOSE ? c->g.e[a].closed : op == FAIL ? c->sensors[a].failed : *field;
    if (op == CLOSE)
        c->g.e[a].closed = b != 0;
    else if (op == FAIL)
        c->sensors[a].failed = b != 0;
    else
        *field = b;
    if (remember) {
        if (c->history.n == CAP)
            pop(&c->history);
        int i = c->history.n;
        c->undo[i] = (Command){0, op, a, old, 0};
        push(&c->history, i);
    }
    if (op == CLOSE && old != b) {
        EACH(p, c) {
            Vehicle *v = c->car + p;
            if (!v->incident)
                continue;
            int start = v->e < 0 ? v->node : c->g.e[v->e].b;
            int cost = route(&c->g, start, v->dest, false, NULL, NULL);
            c->reroutes++;
            note(c, "route", c->fleet.at[p].id, a, cost, "Replan from J%d after R%d edit", start,
                 a);
        }
    }
    costs(c);
    note(c, remember ? "push" : "pop", a, old, b, "Setting %d updated", op);
    return true;
}
bool command(City *c, int op, int a, int b, int d) {
    if (classroom(c->preset) &&
        (op == REPORT || op == PRIORITY || op == DISCHARGE || op == BEDS || op == AUTO_EVENTS ||
         op == MIX || op == DENSITY || (op == SPAWN && a >= BUS)))
        return false;
    if (c->count >= COMMANDS)
        return false;
    bool ok = false;
    switch (op) {
    case SPAWN:
        ok = spawn(c, a, b, d) > 0;
        break;
    case DELETE_CAR:
        ok = retire(c, lookup(&c->fleet, a));
        break;
    case REPORT:
        ok = report(c, a, b, d) >= 0;
        break;
    case DISCHARGE:
        if (a >= 0 && a < 2 && c->hosp[a].used > 0) {
            c->hosp[a].used--;
            ok = true;
        }
        break;
    case PRIORITY:
        if (a >= 0 && a < CASES && b > 0 && b <= 5 && rekey(&c->pending, a, 5 - b)) {
            Incident *x = c->cases + a;
            note(c, "rekey", x->id, x->severity, b, "Pending severity");
            x->severity = b;
            ok = true;
        }
        break;
    case UNDO:
        if (c->history.n) {
            Command u = c->undo[peek(&c->history)];
            ok = setting(c, u.op, u.a, u.b, false);
            if (ok)
                pop(&c->history);
        }
        break;
    default:
        ok = setting(c, op, a, b, true);
    }
    if (ok) {
        c->edits[c->count++] = (Command){c->tick, op, a, b, d};
        measure(c);
    }
    return ok;
}
void step(City *c) {
    c->tick++;
    int t = c->tick;
    if (!classroom(c->preset) && t % 10 == 0) {
        int roll = random_n(c, 100), type = random_n(c, 100), a = random_n(c, N),
            b = (a + 1 + random_n(c, N - 1)) % N;
        if (roll < c->density && c->fleet.n < 210)
            spawn(c, type < c->mix ? TRUCK : type % 3, a, b);
        if (t % 300 == 10)
            spawn(c, BUS, 5, 12);
        if (t % 60 == 0) {
            int i = random_n(c, 3);
            enqueue(&c->stops[i], t);
        }
        if (t % 370 == 0) {
            int i = random_n(c, 2);
            enqueue(&c->hosp[i].waiting, t);
        }
        if (t % 970 == 0)
            for (int i = 0; i < 2; i++)
                if (c->hosp[i].used)
                    c->hosp[i].used--;
        if (t % 1800 == 0)
            c->weather = random_n(c, 4);
        if (c->autoEvents && t % 650 == 220) {
            int k = random_n(c, 5), node = random_n(c, N);
            report(c, k, node, 1 + random_n(c, 5));
        }
    }
    if (t % HZ == 0)
        costs(c);
    if (!classroom(c->preset)) {
        for (int i = 0; i < 2; i++) {
            Hospital *h = &c->hosp[i];
            if (h->waiting.n && h->used + h->reserved < h->beds) {
                int id = dequeue(&h->waiting);
                h->used++;
                c->admissions++;
                note(c, "dequeue", id, h->used - 1, h->used, "Walk-in admitted at J%d", h->node);
            }
        }
        dispatch(c);
    }
    traffic(c);
    if (!classroom(c->preset))
        people(c);
    if (t % 10 == 0) {
        measure(c);
        for (int i = 0; i < N; i++) {
            Sensor *s = c->sensors + i;
            if (s->failed)
                continue;
            int n = 0;
            for (int e = c->g.head[i]; e >= 0; e = c->g.e[e].next)
                n += c->g.e[e].lane.n;
            s->values[s->samples++ % 60] = n;
        }
    }
}
int stopped(const City *c) {
    int n = 0;
    EACH(p, c) if (c->car[p].e >= 0 && c->car[p].speed < .1f) n++;
    return n;
}
void measure(City *c) {
    Metrics *m = &c->stats;
    int done = m->done, through = m->through;
    int hist[120];
    memcpy(hist, m->samples, sizeof hist);
    *m = (Metrics){.vehicles = c->fleet.n, .done = done, .through = through};
    memcpy(m->samples, hist, sizeof hist);
    EACH(p, c) {
        Vehicle v = c->car[p];
        if (v.kind >= AMBULANCE && !v.incident)
            m->available[v.kind - AMBULANCE]++;
        if (v.kind == BUS) {
            m->busDelay += v.wait;
            m->buses++;
        }
        if (v.speed < .1f && v.e >= 0)
            m->queued++;
        m->wait += v.wait * .1;
        if (v.wait > m->maxwait)
            m->maxwait = v.wait;
        m->hist[v.wait >= 500 ? 5 : v.wait / 100]++;
    }
    for (int i = 0; i < CASES; i++)
        if (c->cases[i].state > EMPTY && c->cases[i].state < DONE)
            m->active++;
    for (int i = 0; i < E; i++) {
        int n = c->g.e[i].lane.n;
        m->rank[i] = n * 100 + i;
        m->occupied += n;
    }
    sort(m->rank, E, 3, NULL);
    for (int i = 0; i < N; i++)
        m->sensors += !c->sensors[i].failed;
    m->samples[c->tick / 10 % 120] = m->queued;
    if (c->tick % 600 == 0 && c->flow != c->lastFlow) {
        m->through = c->flow - c->lastFlow;
        c->lastFlow = c->flow;
    }
}
