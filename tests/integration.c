#include "city.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            printf("FAIL %d %s tick %d\n", __LINE__, #x, c->tick);                                 \
            free(c);                                                                               \
            free(b);                                                                               \
            return 1;                                                                              \
        }                                                                                          \
    } while (0)
static bool valid(const City *c) {
    bool seen[CAP + 1] = {0};
    int total = 0;
    if (!ordered(&c->pending))
        return false;
    for (int i = 0; i < E; i++) {
        const Road *r = &c->g.e[i];
        float last = 110;
        for (int j = 0; j < r->lane.n; j++) {
            int p = item(&r->lane, j);
            if (p <= 0 || p > CAP || seen[p] || !c->fleet.at[p].id || c->car[p].e != i ||
                last - c->car[p].pos < 6.9f)
                return false;
            seen[p] = true;
            last = c->car[p].pos;
        }
    }
    EACH(p, c) {
        total++;
        if ((c->car[p].e >= 0) != seen[p] || lookup(&c->fleet, c->fleet.at[p].id) != p)
            return false;
    }
    for (int i = 0; i < 2; i++)
        if (c->hosp[i].used + c->hosp[i].reserved > c->hosp[i].beds)
            return false;
    for (int i = 0; i < CASES; i++) {
        const Incident *x = c->cases + i;
        if (x->state >= RESPONDING && x->state < DONE && c->car[x->unit].incident != i + 1)
            return false;
    }
    for (int i = 0; i < PEOPLE; i++)
        if (c->people[i].crossing && c->light[c->people[i].node].phase != WALK)
            return false;
    return total == c->fleet.n;
}
int main(void) {
    City *c = calloc(1, sizeof *c), *b = calloc(1, sizeof *b);
    if (!c || !b)
        return 2;
    init(c, 42, 0);
    command(c, AUTO_EVENTS, 0, 0, 0);
    command(c, DENSITY, 0, 0, 0);
    CHECK(command(c, REPORT, CRASH, 2, 5));
    step(c);
    Incident *x = c->cases;
    CHECK(x->unit && x->state == RESPONDING);
    Vehicle *v = c->car + x->unit;
    CHECK(v->kind == AMBULANCE && v->e >= 0 &&
          !command(c, DELETE_CAR, c->fleet.at[x->unit].id, 0, 0));
    int u = c->g.e[v->e].b;
    Array path;
    CHECK(route(&c->g, u, 2, false, &path, NULL) < INF && path.n >= 2);
    int e = edge(&c->g, u, path.v[1]);
    CHECK(command(c, CLOSE, e, 1, 0) && c->reroutes == 1);
    CHECK(route(&c->g, u, 2, false, &path, NULL) < INF && edge(&c->g, u, path.v[1]) != e);
    int priority = 0, phasesSeen = 0;
    for (int t = 0; t < 3000 && !c->resolved; t++) {
        step(c);
        CHECK(valid(c));
        for (int j = 0; j < N; j++) {
            priority |= c->light[j].priority;
            phasesSeen |= 1 << c->light[j].phase;
        }
    }
    CHECK(priority && phasesSeen == 15 && x->state == DONE && c->arrived == 1 &&
          c->hosp[x->hospital].admit == 1 && !v->incident);
    printf("PASS ambulance J2 detour around R%d, four phases, priority, admission J%d, resolved at "
           "tick %d\n",
           e, c->hosp[x->hospital].node, c->tick);
    CHECK(command(c, FAIL, 4, 1, 0));
    int n = c->sensors[4].samples;
    for (int i = 0; i < 20; i++)
        step(c);
    CHECK(c->sensors[4].samples == n && command(c, UNDO, 0, 0, 0) && !c->sensors[4].failed);
    CHECK(snapshot(c, "test.ast") && restore(b, "test.ast") && memcmp(c, b, sizeof *c) == 0);
    FILE *file = fopen("test.ast", "w");
    CHECK(file);
    fputs("ASTRA1 4 0 12 1\n1 3 9999 1 0\n", file);
    fclose(file);
    CHECK(!restore(b, "test.ast") && !memcmp(c, b, sizeof *c));
    remove("test.ast");
    puts("PASS sensor failure, undo, snapshot replay, malformed scenario rejection");
    init(c, 42, 5);
    for (int i = 0; i < 2500; i++) {
        step(c);
        CHECK(valid(c));
    }
    CHECK(c->resolved >= 4);
    init(c, 42, 7);
    CHECK(!command(c, BEDS, 0, 1, 0));
    for (int i = 0; i < 700; i++)
        step(c);
    CHECK(c->hosp[0].admit + c->hosp[1].admit == 0);
    CHECK(command(c, BEDS, 1, 14, 0));
    for (int i = 0; i < 1000; i++)
        step(c);
    CHECK(c->resolved);
    puts("PASS reset, simultaneous emergencies, unique assignments, full hospitals and recovery");
    for (int mode = 0; mode <= 1; mode++) {
        init(c, 42, 1);
        command(c, MODE, 0, mode, 0);
        clock_t start = clock();
        for (int i = 0; i < 6000; i++) {
            step(c);
            if (i % 10 == 0)
                CHECK(valid(c));
        }
        printf("%s seed 42, 600 s, trips %d, crossings %d, mean active wait %.2f s, resolved %d, "
               "%.2f ms total, %zu bytes/state\n",
               mode ? "Adaptive" : "Fixed", c->stats.done, c->flow, c->stats.wait / c->fleet.n,
               c->resolved, 1000. * (clock() - start) / CLOCKS_PER_SEC, sizeof *c);
    }
    free(c);
    free(b);
    return 0;
}
