#include "city.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
bool snapshot(const City *c, const char *file) {
    if (c->tick > 360000)
        return false;
    FILE *f = fopen(file, "w");
    if (!f)
        return false;
    fprintf(f, "ASTRA1 %u %d %d %d\n", c->seed, c->preset, c->tick, c->count);
    for (int i = 0; i < c->count; i++) {
        Command u = c->edits[i];
        fprintf(f, "%d %d %d %d %d\n", u.tick, u.op, u.a, u.b, u.d);
    }
    bool ok = !ferror(f);
    return fclose(f) == 0 && ok;
}
static bool row(FILE *f, int *v, unsigned *seed) {
    char line[160];
    int n = 0, ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {
        if (n >= 158 || ch < 32 || ch >= 127)
            return false;
        line[n++] = (char)ch;
    }
    line[n] = 0;
    char *s = line, *end = NULL;
    if (seed) {
        if (strncmp(s, "ASTRA1 ", 7))
            return false;
        s += 7;
    }
    for (int i = seed ? 1 : 0; i < 5; i++) {
        if (*s < '0' || *s > '9')
            return false;
        errno = 0;
        unsigned long k = strtoul(s, &end, 10);
        if (errno || (!seed || i != 1 ? k > INT_MAX : k > UINT_MAX) || *end != (i == 4 ? 0 : ' '))
            return false;
        if (seed && i == 1)
            *seed = (unsigned)k;
        else
            v[i] = (int)k;
        s = end + 1;
    }
    return true;
}
static bool load_run(City *c, const char *file, bool traffic_only) {
    FILE *f = fopen(file, "r");
    if (!f)
        return false;
    int h[5], v[5];
    unsigned seed;
    City *tmp = calloc(1, sizeof *tmp);
    bool ok = false;
    if (!tmp || !row(f, h, &seed) || h[2] >= PRESET_COUNT || (traffic_only && !classroom(h[2])) ||
        h[3] > 360000 || h[4] > COMMANDS)
        goto finish;
    init(tmp, seed, h[2]);
    for (int i = 0; i < h[4]; i++) {
        if (!row(f, v, NULL) || v[0] < tmp->tick || v[0] > h[3])
            goto finish;
        while (tmp->tick < v[0])
            step(tmp);
        if (!command(tmp, v[1], v[2], v[3], v[4]))
            goto finish;
    }
    if (fgetc(f) != EOF || ferror(f))
        goto finish;
    while (tmp->tick < h[3])
        step(tmp);
    *c = *tmp;
    ok = true;
finish:
    free(tmp);
    fclose(f);
    return ok;
}
bool restore(City *c, const char *file) {
    return load_run(c, file, false);
}
bool restore_classroom(City *c, const char *file) {
    return load_run(c, file, true);
}
bool export_results(const City *c) {
    FILE *f = fopen("traffic.csv", "w");
    if (!f)
        return false;
    fprintf(f, "tick,road,from,to,closed,vehicles,cost_ticks,through\n");
    for (int i = 0; i < E; i++) {
        const Road *r = c->g.e + i;
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", c->tick, i, r->a, r->b, r->closed, r->lane.n,
                r->cost, r->flow);
    }
    if (fclose(f))
        return false;
    f = fopen("events.csv", "w");
    if (!f)
        return false;
    fprintf(f, "tick,id,function,before,after,description\n");
    for (int i = c->logged > LOG ? c->logged - LOG : 0; i < c->logged; i++) {
        const Operation *o = c->log + i % LOG;
        fprintf(f, "%d,%d,%s,%d,%d,%s\n", o->time, o->id, o->fn, o->before, o->after, o->msg);
    }
    if (fclose(f))
        return false;
    f = fopen("summary.json", "w");
    if (!f)
        return false;
    if (classroom(c->preset))
        fprintf(f, "{\"simulated\":true,\"cars\":%d,\"stopped\":%d,\"crossings_j12\":%d}\n",
                c->fleet.n, stopped(c), c->light[12].passed);
    else
        fprintf(f,
                "{\"version\":1,\"simulated\":true,\"seed\":%u,\"tick\":%d,\"vehicles\":%d,"
                "\"completed\":%d,\"resolved\":%d,\"admissions\":%d}\n",
                c->seed, c->tick, c->fleet.n, c->stats.done, c->resolved, c->admissions);
    if (fclose(f))
        return false;
    f = fopen("summary.txt", "w");
    if (!f)
        return false;
    if (classroom(c->preset))
        fprintf(f, "ASTRA traffic demo at %.1f s\n%d cars, %d stopped, %d crossings at J12\n",
                c->tick * .1, c->fleet.n, stopped(c), c->light[12].passed);
    else
        fprintf(f,
                "ASTRA simulated data at %.1f s\n%d vehicles, %d stopped, %d trips completed\n%d "
                "active incidents, %d resolved, %d admissions\n",
                c->tick * .1, c->fleet.n, c->stats.queued, c->stats.done, c->stats.active,
                c->resolved, c->admissions);
    return fclose(f) == 0;
}
