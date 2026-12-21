#include "city.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static void print_array(Array a) {
    for (int i = 0; i < a.n; i++)
        printf("%d ", a.v[i]);
    puts("");
}
static void run(City *c, int op, int v, int w) {
    Array a = {0};
    Registry *r = &c->fleet;
    Queue *q = &c->hosp[0].waiting;
    switch (op) {
    case 1:
        if (spawn(c, CAR, v, w))
            printf("Inserted #%d J%d to J%d\n", c->nextId, v, w);
        else
            puts("Invalid trip");
        break;
    case 2:
        puts(retire(c, lookup(r, v)) ? "Deleted" : "Missing or assigned");
        break;
    case 3:
        printf("ID %d pool slot %d. BST path ", v, bst(r, v, &a));
        print_array(a);
        break;
    case 4:
        puts(v >= 0 && enqueue(q, v) ? "Patient queued" : "Queue full or invalid ID");
        break;
    case 5:
        printf("FIFO removed %d (-1 if empty)\n", dequeue(q));
        break;
    case 6:
        if (report(c, CRASH, v, w) >= 0)
            printf("Heap size %d, next incident #%d\n", c->pending.n,
                   c->cases[c->pending.v[0].id].id);
        else
            puts("Invalid request");
        break;
    case 7:
        EACH(p, c) printf("%d -> ", r->at[p].id);
        puts("end");
        break;
    case 8:
        if (v < 0)
            printf("Undo %d\n", command(c, UNDO, 0, 0, 0));
        else if (!command(c, DENSITY, 0, v, 0))
            puts("Invalid");
        printf("Stack top %d, density %d\n", peek(&c->history), c->density);
        break;
    case 9:
        walk(r, r->root, v, &a);
        print_array(a);
        break;
    case 10:
        print_array(explore(&c->g, v, w != 0));
        break;
    case 11:
        printf("Cost %d ticks, route ", route(&c->g, v, w, false, &a, NULL));
        print_array(a);
        break;
    case 12:
        for (int i = 0; i < E; i++)
            push(&a, c->g.e[i].lane.n);
        sort(a.v, a.n, v, NULL);
        print_array(a);
        break;
    case 13:
        if (v >= 0 && v < N) {
            Signal *s = c->light + v;
            printf("J%d %s %s, %s\n", v, s->axis ? "NS" : "EW", phases[s->phase], s->why);
        }
        break;
    case 14:
        if (v < 0 || v > 36000) {
            puts("Choose 0..36000 ticks");
            break;
        }
        for (int i = 0; i < v; i++)
            step(c);
        printf("Tick %d, fleet %d, completed %d, resolved %d\n", c->tick, c->fleet.n, c->stats.done,
               c->resolved);
        for (int i = 0; i < CASES; i++) {
            Incident x = c->cases[i];
            if (x.state)
                printf("Incident #%d J%d %s, unit #%d\n", x.id, x.node, states[x.state],
                       r->at[x.unit].id);
        }
        break;
    case 15:
        if (!command(c, BEDS, v, w, 0))
            puts("Capacity rejected");
        for (int i = 0; i < 2; i++)
            printf("Hospital J%d used %d/%d, reserved %d\n", c->hosp[i].node, c->hosp[i].used,
                   c->hosp[i].beds, c->hosp[i].reserved);
        break;
    case 16:
        puts(command(c, CLOSE, v, w, 0) ? "Road updated" : "Invalid change");
        break;
    case 17:
        if (v >= 0 && v < 10)
            init(c, 42, v);
        puts(presets[c->preset]);
        break;
    case 18:
        puts(export_results(c) ? "Reports written" : "Write failed");
        break;
    default:
        puts("Unknown operation");
    }
}
int main(int argc, char **argv) {
    City *c = calloc(1, sizeof *c);
    if (!c)
        return 1;
    init(c, 42, 0);
    if (argc > 1 && !strcmp(argv[1], "--presets")) {
        for (int i = 0; i < 10; i++) {
            char name[64];
            init(c, 42, i);
            snprintf(name, sizeof name, "scenarios/%02d.ast", i);
            if (!snapshot(c, name)) {
                free(c);
                return 1;
            }
        }
    } else if (argc > 1 && !strcmp(argv[1], "--demo")) {
        int demo[][3] = {
            {1, 1, 9},   {3, c->nextId + 1}, {2, c->nextId + 1}, {4, 800},  {5},     {8, 80},
            {8, -1},     {10, 6, 0},         {11, 6, 2},         {6, 2, 5}, {14, 1}, {13, 7},
            {15, 0, 14}, {14, 1200}};
        for (size_t i = 0; i < sizeof demo / sizeof *demo; i++) {
            printf("> %d %d %d\n", demo[i][0], demo[i][1], demo[i][2]);
            run(c, demo[i][0], demo[i][1], demo[i][2]);
        }
    } else {
        if (argc > 1 && !restore(c, argv[1])) {
            puts("Invalid ASTRA1 scenario");
            free(c);
            return 1;
        }
        puts("ASTRA | Simulated city | enter option and arguments on one line\n1 insert FROM TO    "
             " 2 delete ID       3 search ID\n4 enqueue PATIENT    5 dequeue         6 crash NODE "
             "SEVERITY (1..5)\n7 list               8 density VALUE (-1 undo)\n9 BST ORDER (0 in, "
             "1 pre, 2 post)      10 traverse NODE DFS(0/1)\n11 route FROM TO     12 sort METHOD "
             "(0..4)    13 signal NODE\n14 advance TICKS     15 beds HOSPITAL(0/1) CAPACITY\n16 "
             "road ID BLOCK(0/1)   17 reset PRESET(0..9)   18 export   0 quit");
        char line[100];
        while (printf("> "), fgets(line, sizeof line, stdin)) {
            int op = 0, v = 0, w = 0;
            char extra;
            int n = sscanf(line, "%6d%8d%8d %c", &op, &v, &w, &extra);
            if (!strchr(line, '\n') || n <= 0 || n > 3) {
                puts("Invalid line");
                continue;
            }
            if (!op)
                break;
            int need = (op == 1 || op == 6 || op == 10 || op == 11 || op == 15 || op == 16) ? 3
                       : (op == 5 || op == 7 || op == 18)                                   ? 1
                                                                                            : 2;
            if (n != need) {
                puts("Check arguments");
                continue;
            }
            run(c, op, v, w);
        }
    }
    free(c);
    return 0;
}
