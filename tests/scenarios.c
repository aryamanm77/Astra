#include "city.h"
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            printf("FAIL %d: %s\n", __LINE__, #x);                                                 \
            return 1;                                                                              \
        }                                                                                          \
    } while (0)
int main(void) {
    City *a = calloc(1, sizeof *a), *b = calloc(1, sizeof *b);
    if (!a || !b)
        return 2;
    for (int j = 0; j < 10; j++) {
        char name[64];
        snprintf(name, sizeof name, "scenarios/%02d.ast", j);
        CHECK(restore(a, name));
        init(b, 42, j);
        CHECK(!memcmp(a, b, sizeof *a));
        for (int k = 0; k < 1800; k++) {
            step(a);
            step(b);
        }
        CHECK(!memcmp(a, b, sizeof *a) && ordered(&a->pending) && a->fleet.n <= CAP);
        if (j == 8)
            CHECK(a->shelters[0] + a->shelters[1] > 0);
    }
    puts("PASS ten preset files, repeatable 180 s runs, flood evacuation");
    init(a, 8, 0);
    *b = *a;
    CHECK(!command(a, SPAWN, -1, 0, 0) && !command(a, CLOSE, E, 1, 0) &&
          !command(a, REPORT, 0, 25, 1) && !command(a, FAIL, -1, 1, 0) &&
          !command(a, MODE, 0, 8, 0) && !memcmp(a, b, sizeof *a));
    for (int i = 0; i < CASES; i++)
        CHECK(command(a, REPORT, CRASH, 2, 1));
    CHECK(!command(a, REPORT, MEDICAL, 2, 1));
    CHECK(command(a, PRIORITY, 12, 5, 0) && a->pending.v[0].id == 12);
    step(a);
    CHECK(a->pending.n == CASES - 2 && a->cases[12].unit != a->cases[0].unit);
    for (int j = 0; j < 10000; j++) {
        int h = add(&b->fleet, 2000 + j, 0);
        CHECK(h && lookup(&b->fleet, 2000 + j) == h && drop(&b->fleet, 2000 + j));
    }
    puts("PASS invalid commands, incident saturation, rekey, unique units, hash tombstone reuse");
    free(a);
    free(b);
    return 0;
}
