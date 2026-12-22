#include "city.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr)                                                                                \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            printf("Failed at line %d: %s\n", __LINE__, #expr);                                    \
            return 1;                                                                              \
        }                                                                                          \
    } while (0)

static City city, copy;
int main(void) {
    static const int roads[] = {7, 11, 13, 17};
    for (int preset = LIGHT_TRAFFIC; preset <= BUSY_TRAFFIC; preset++) {
        int n = 4 * (preset - LIGHT_TRAFFIC + 1);
        init(&city, 42, preset);
        CHECK(city.fleet.n == n && city.light[12].passed == 0 && !city.autoEvents);
        for (int i = 0; i < 4; i++) {
            int e = edge(&city.g, roads[i], 12);
            CHECK(e >= 0 && city.g.e[e].lane.n == n / 4);
        }
        CHECK(!command(&city, REPORT, CRASH, 12, 5));
        CHECK(!command(&city, SPAWN, RESCUE, 12, 12));
        CHECK(!command(&city, AUTO_EVENTS, 0, 1, 0));
        int phase_mask = 0, stopped_once = 0, previous = 0;
        for (int t = 1; t <= 3600; t++) {
            if (t == 1801)
                CHECK(command(&city, MODE, 0, 0, 0));
            step(&city);
            CHECK(city.fleet.n == n && !city.pending.n && !city.seq && !city.admissions);
            EACH(p, &city) CHECK(city.car[p].kind <= HATCH);
            CHECK(stopped(&city) <= n);
            if (t % HZ == 0)
                CHECK(stopped(&city) == city.stats.queued);
            stopped_once |= stopped(&city) > 0;
            Signal s = city.light[12];
            phase_mask |= 1 << s.phase;
            CHECK(s.passed >= previous && s.passed <= previous + 1);
            if (s.passed > previous)
                CHECK(s.phase == GO);
            previous = s.passed;
            if (t == 1800) {
                CHECK(s.passed > n);
                CHECK(command(&city, PERIOD, 0, 8, 0));
            }
        }
        CHECK(phase_mask == 7 && stopped_once && previous > 2 * n);
        CHECK(snapshot(&city, "classroom.ast") && restore_classroom(&copy, "classroom.ast"));
        CHECK(!memcmp(&city, &copy, sizeof city));
        printf("PASS %d cars, %d crossings at J12 in six minutes\n", n, previous);
    }
    init(&city, 42, 4);
    CHECK(snapshot(&city, "classroom.ast"));
    CHECK(!restore_classroom(&copy, "classroom.ast") && copy.preset == BUSY_TRAFFIC);
    CHECK(restore(&copy, "classroom.ast") && copy.preset == 4);
    remove("classroom.ast");
    return 0;
}
