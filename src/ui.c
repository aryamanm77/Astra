#include "view.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define NAV RGB(0x0c1520)
#define PANEL RGB(0x152230)
#define SOFT RGB(0x203447)
#define LINE RGB(0x2a3d50)
#define TEXT RGB(0xf0f6fc)
#define MUTED RGB(0xa1b6c9)
#define BLUE2 RGB(0x6abbfa)
#define MINT RGB(0x4ce2b0)
#define CORAL RGB(0xff7776)
#define GOLD2 RGB(0xffc067)
#define W GetScreenWidth()
#define H GetScreenHeight()
static const char *const names[] = {[0] = "Home",
                                    [1] = "Cars",
                                    [2] = "Traffic lights",
                                    [7] = "Route",
                                    [10] = "Traffic trends",
                                    [11] = "Data structures",
                                    [12] = "Save and load",
                                    [13] = "Activity log",
                                    [14] = "Presentation",
                                    [15] = "Settings",
                                    [16] = "Extra tools"};
// The first six buttons stay in place when the extra tools are shown.
static const int pages[] = {0, 2, 10, 14, 15, 16, 1, 7, 11, 12, 13};
static int rail_count(const App *a) {
    return a->more ? (int)(sizeof pages / sizeof pages[0]) : 6;
}
int rail_index(const App *a, int page) {
    for (int i = 0; i < rail_count(a); ++i)
        if (pages[i] == page)
            return i;
    return 5;
}
int rail_gap(const App *a) {
    int gap = (H - 76) / rail_count(a);
    return gap > 86 ? 86 : gap;
}
static const char *const modes[] = {"Fixed", "Adaptive", "Manual EW", "Manual NS"};
static const char *const qualities[] = {"Low",  "Performance", "Balanced",
                                        "High", "Ultra",       "Cinematic"};
static bool hit(int x, int y, int w, int h) {
    return CheckCollisionPointRec(GetMousePosition(), (Rectangle){x, y, w, h});
}
static bool click(int x, int y, int w, int h) {
    return hit(x, y, w, h) && left_press();
}
static void rect(int x, int y, int w, int h, Color col) {
    DrawRectangle(x, y, w, h, col);
}
static void tile(int x, int y, int w, int h, Color col) {
    DrawRectangleRounded((Rectangle){x, y, w, h}, .12f, 6, col);
}
static void label(App *a, int x, int y, int size, const char *s, Color color) {
    DrawTextEx(size >= 19 ? a->bold : a->font, s, PT(x, y - 1), size * 1.11f, 0, color);
}
static int width(App *a, int size, const char *s) {
    return (int)MeasureTextEx(size >= 19 ? a->bold : a->font, s, size * 1.11f, 0).x;
}
static bool button(App *a, int x, int y, int w, const char *s, bool active) {
    bool hot = hit(x, y, w, 30);
    tile(x, y, w, 30, hot ? RGB(0x305274) : active ? RGB(0x1e5078) : SOFT);
    int fs = 16;
    while (fs > 11 && width(a, fs, s) > w - 6)
        fs--;
    label(a, x + (w - width(a, fs, s)) / 2, y + (29 - fs) / 2, fs, s,
          active ? WHITE
          : hot  ? BLUE2
                 : TEXT);
    return hot && left_press();
}
static void logo(int x, int y, float k) {
    DrawTriangle(PT(x, y + 26 * k), PT(x + 9 * k, y + 26 * k), PT(x + 18 * k, y + 7 * k), BLUE2);
    DrawLineEx(PT(x + 16 * k, y + 4 * k), PT(x + 29 * k, y + 27 * k), 6 * k, TEXT);
    DrawCircleV(PT(x + 14 * k, y + 23 * k), 3 * k, MINT);
}
static void act(App *a, int op, int u, int v, int w) {
    info(a, command(a->c, op, u, v, w) ? "Applied to simulation"
                                       : "Unavailable - check capacity, ID or current assignment");
}
static void graph(App *a, City *c, int x, int y, int w, int h, bool large) {
    Vector2 pts[N];
    for (int i = 0; i < N; i++)
        pts[i] = PT(x + i % 5 * w / 4, y + i / 5 * h / 4);
    if (!large)
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++) {
                int ox = x + i * w / 4 + 5, oy = y + j * h / 4 + 4;
                int cw = w / 4 - 9, ch = h / 4 - 7;
                rect(ox, oy, cw / 2 - 1, ch, RGB(0x243646));
                rect(ox + cw / 2 + 1, oy, cw / 2 - 1, ch, RGB(0x203041));
            }
    for (int i = 0; i < E; i++) {
        Road *r = c->g.e + i;
        Color line = r->closed        ? CORAL
                     : r->lane.n >= 4 ? GOLD2
                     : large          ? RGB(0x47647d)
                                      : RGB(0x355875);
        Vector2 u = pts[r->a], v = pts[r->b];
        if (r->a < r->b) {
            u.y -= 2;
            v.y -= 2;
            u.x -= 2;
            v.x -= 2;
        }
        DrawLineEx(u, v, r->closed ? 4 : 2, line);
        if (large && r->a < r->b)
            label(a, (u.x + v.x) / 2 + (u.x == v.x ? 9 : 2),
                  (u.y + v.y) / 2 - (u.x == v.x ? 5 : 15), 13, r->closed ? "X" : F("%d", r->cost),
                  MUTED);
    }
    if (large || a->page == 7) {
        Array path;
        route(&c->g, a->origin, a->dest, a->distance, &path, NULL);
        for (int i = 1; i < path.n; i++)
            DrawLineEx(pts[path.v[i - 1]], pts[path.v[i]], 4, BLUE2);
    }
    for (int i = 0; i < N; i++) {
        Vector2 p = pts[i];
        bool chosen = a->node == i;
        DrawCircleV(p,
                    large    ? 14
                    : chosen ? 6
                             : 3,
                    c->sensors[i].failed ? CORAL
                    : chosen             ? BLUE2
                    : large              ? SOFT
                                         : MINT);
        if (large)
            label(a, p.x - 7, p.y - 8, 15, F("%02d", i), TEXT);
        if (click(p.x - 9, p.y - 9, 18, 18)) {
            focus(a, i);
            if (a->page == 7 || large)
                a->dest = i;
        }
    }
}
static void chart(App *a, int x, int y, int w, int h) {
    City *c = a->c;
    int n = c->tick / 10, max = 10;
    for (int i = 0; i < 120; i++)
        if (c->stats.samples[i] > max)
            max = c->stats.samples[i];
    for (int j = 0; j < 4; j++)
        rect(x, y + j * h / 3, w, 1, LINE);
    if (n < 2) {
        label(a, x + 6, y + 23, 14, "Collecting samples", MUTED);
        return;
    }
    Vector2 prev = PT(x, y + h);
    for (int i = 0; i < 120; i++) {
        int index = n - 119 + i;
        if (index < 0)
            continue;
        int val = c->stats.samples[index % 120];
        Vector2 p = PT(x + i * w / 119, y + h - val * h / max);
        if (i && index > 0) {
            DrawLineEx(prev, p, 2, BLUE2);
            DrawRectangle(prev.x, prev.y, p.x - prev.x, y + h - prev.y, (Color){58, 144, 255, 38});
        }
        if (hit(p.x - w / 240 - 1, y, w / 120 + 2, h)) {
            DrawCircleV(p, 4, WHITE);
            label(a, x + w - 108, y - 25, 14, F("%ds    %d stopped", index, val), BLUE2);
        }
        prev = p;
    }
    DrawCircleV(prev, 3, BLUE2);
}
static void dashboard(App *a) {
    const City *c = a->c;
    const int y = H - 112, w = (W - 96) / 3;
    const int values[] = {c->fleet.n, stopped(c), c->light[a->node].passed};
    const char *titles[] = {"Cars in the demo", "Stopped now",
                            F("Crossings at junction %d", a->node)};
    const char *captions[] = {"The same cars keep coming back.",
                              "Counts stopped cars on all roads.",
                              "Each pass counts, even by the same car."};
    const Color colors[] = {BLUE2, GOLD2, MINT};
    rect(74, y, W - 74, 112, NAV);
    for (int i = 0; i < 3; i++) {
        int x = 88 + i * w;
        tile(x, y + 8, w - 8, 96, PANEL);
        label(a, x + 17, y + 17, 17, titles[i], TEXT);
        label(a, x + 16, y + 37, 31, F("%d", values[i]), colors[i]);
        label(a, x + 17, y + 78, 14, captions[i], MUTED);
    }
}
static const char *signal_tip(const Signal *s) {
    if (s->phase == AMBER)
        return "Amber ends this turn.";
    if (s->phase == CLEAR)
        return "Both sides wait for a moment.";
    if (s->phase == WALK)
        return "People can cross.";
    return s->axis ? "North and south can go." : "East and west can go.";
}
static void overview(App *a) {
    Signal *s = &a->c->light[a->node];
    int x = W - 281;
    tile(x, 80, 262, 150, (Color){13, 23, 33, 242});
    label(a, x + 16, 93, 19, "Traffic lights", TEXT);
    label(a, x + 161, 96, 15, modes[a->c->mode], BLUE2);
    rect(x + 16, 124, 230, 1, LINE);
    for (int i = 0; i < 2; i++) {
        int y = 134 + i * 27, phase = s->axis == i ? s->phase : CLEAR;
        Color col = phase == GO ? MINT : phase == AMBER ? GOLD2 : CORAL;
        DrawCircle(x + 22, y + 9, 5, col);
        label(a, x + 37, y, 16, i ? "North - South" : "East - West", TEXT);
        label(a, x + 177, y, 16, phase == CLEAR || phase == WALK ? "Red" : phases[phase], col);
    }
    label(a, x + 16, 197, 15, signal_tip(s), TEXT);
    if (click(x, 80, 262, 150))
        a->page = 2;
}
static void overlays(App *a) {
    City *c = a->c;
    int boxes[12][2], n = 0;
    EACH(p, c) {
        Vehicle *v = c->car + p;
        if (v->e < 0 && v->kind < BUS)
            continue;
        Vector3 world = vehicle_pos(c, p, a->alpha, NULL);
        if (Vector3Distance(world, a->camera.target) > 48)
            continue;
        Vector2 pt = GetWorldToScreen(world, a->camera);
        int x = pt.x, y = pt.y, id = c->fleet.at[p].id;
        if ((x < 368 && y < 194) || x < 125 || y < 135 || x > W - 60 || y > H - 203 ||
            (x > W - 335 && y < 290))
            continue;
        if (click(x - 24, y - 26, 48, 46) && a->page == 0) {
            a->vehicle = id;
            a->more = true;
            a->page = 1;
        }
        if (!a->overlay || n >= 8 || a->orbit.mode == 3)
            continue;
        bool valid = true;
        for (int i = 0; i < n; i++)
            if (abs(boxes[i][0] - x) < 100 && abs(boxes[i][1] - y) < 44)
                valid = false;
        if (!valid)
            continue;
        boxes[n][0] = x;
        boxes[n++][1] = y;
        DrawLine(x, y - 11, x, y - 28, WHITE);
        tile(x - 44, y - 48, 88, 21, (Color){12, 24, 37, 218});
        label(a, x - 39, y - 46, 14, F("#%d  %.0f km/h", id, v->speed * 3.6), TEXT);
    }
}

static int change(App *a, int x, int y, const char *name, int value, int lo, int hi, int step) {
    label(a, x, y + 6, 16, name, MUTED);
    label(a, x + 148, y + 5, 17, F("%d", value), TEXT);
    if (button(a, x + 216, y, 35, "-", false))
        return value - step < lo ? hi : value - step;
    if (button(a, x + 257, y, 35, "+", false))
        return value + step > hi ? lo : value + step;
    return value;
}
static void edit(App *a, int x, int y, const char *name, int op, int id, int value, int lo, int hi,
                 int delta) {
    int newValue = change(a, x, y, name, value, lo, hi, delta);
    if (value != newValue)
        act(a, op, id, newValue, 0);
}
static void inspector(App *a) {
    City *c = a->c;
    int x = W - 318, y = 137, i = a->node;
    Signal *s = c->light + i;
    tile(x - 18, 77, 328, H - 102, (Color){11, 23, 35, 249});
    label(a, x, 91, 22, names[a->page], TEXT);
    if (button(a, x + 253, 90, 39, "X", false))
        a->page = 0;
#define ROW(str)                                                                                   \
    do {                                                                                           \
        label(a, x, y + 5, 16, (str), TEXT);                                                       \
        y += 30;                                                                                   \
    } while (0)
#define BTN(str) button(a, x, y, 292, (str), false)
#define NEXT y += 38
    if (a->page == 1 || (a->more && a->page == 2)) {
        int j = change(a, x, y, "Junction", i, 0, N - 1, 1);
        if (i != j)
            focus(a, j);
        NEXT;
    }
    switch (a->page) {
    case 1: {
        int p = lookup(&c->fleet, a->vehicle);
        if (!p)
            p = c->fleet.head;
        if (BTN("Find vehicle by ID    /    F"))
            a->search = true;
        NEXT;
        if (p) {
            Vehicle v = c->car[p];
            int id = c->fleet.at[p].id;
            ROW(F("#%d   %s    /    %.1f km/h", id, kinds[v.kind], 3.6 * v.speed));
            ROW(v.e < 0 ? F("At J%d    /    Goal J%d", v.node, v.dest)
                        : F("Road %d   /   Lane 1   /   Goal J%d", v.e, v.dest));
            ROW(F("Wait %.1f s   /   %s", v.wait * .1, v.e < 0 ? "Staged" : "In traffic"));
            if (button(a, x, y, 140, "Follow", false)) {
                a->vehicle = id;
                a->orbit.mode = 4;
            }
            if (button(a, x + 152, y, 140, "Delete", false))
                act(a, DELETE_CAR, id, 0, 0);
            NEXT;
        }
        if (BTN(F("Add car to J%d", a->dest)))
            act(a, SPAWN, CAR, i, a->dest);
        NEXT;
        if (BTN("Camera   /   cycle view"))
            a->orbit.mode = (a->orbit.mode + 1) % 6;
        NEXT;
        ROW("B   Save view       V   Recall");
        ROW("WASD   Pan      Right drag   Orbit");
        ROW("Home   Reset      H   Hide interface");
        break;
    }
    case 2: {
        if (!a->more)
            ROW(F("Junction %d", i));
        ROW(signal_tip(s));
        ROW(F("Cars stopped across the city     %d", stopped(c)));
        NEXT;
        if (button(a, x, y, 142, "Adaptive lights", c->mode == 1) && !c->mode)
            act(a, MODE, 0, 1, 0);
        if (button(a, x + 150, y, 142, "Fixed timer", !c->mode) && c->mode)
            act(a, MODE, 0, 0, 0);
        NEXT;
        ROW(c->mode ? "Longer lines and longer waits" : "The timer sets the green time.");
        ROW(c->mode ? "can change when green ends." : "Both directions take turns.");
        if (!c->mode) {
            edit(a, x, y, "Green seconds", PERIOD, 0, c->period, 5, 30, 1);
            NEXT;
        }
        NEXT;
        ROW("Restart with this many cars");
        for (int j = 0; j < 3; j++) {
            int preset = LIGHT_TRAFFIC + j;
            if (button(a, x + j * 99, y, 94, presets[preset], c->preset == preset))
                reset(a, preset);
        }
        NEXT;
        ROW("Each run starts in adaptive mode.");
        break;
    }
    case 7: {
        a->origin = change(a, x, y, "Origin", a->origin, 0, 24, 1);
        NEXT;
        a->dest = change(a, x, y, "Destination", a->dest, 0, 24, 1);
        NEXT;
        Array path;
        int t = route(&c->g, a->origin, a->dest, false, &path, NULL),
            m = route(&c->g, a->origin, a->dest, true, NULL, NULL);
        ROW(t >= INF ? "No reachable route"
                     : F("Least cost %.1f s   /   Shortest %d m", .1 * t, m));
        if (BTN(a->distance ? "Show fastest route" : "Show shortest distance"))
            a->distance = !a->distance;
        NEXT;
        if (BTN("Frame district")) {
            a->orbit = (Orbit){.mode = 1, .dist = 635};
        }
        NEXT;
        a->road = change(a, x, y, "Road ID", a->road, 0, E - 1, 1);
        NEXT;
        Road *r = &c->g.e[a->road];
        ROW(F("J%d to J%d    /    %d vehicles", r->a, r->b, r->lane.n));
        if (BTN(r->closed ? "Reopen road" : "Close road"))
            act(a, CLOSE, a->road, !r->closed, 0);
        NEXT;
        edit(a, x, y, "Penalty (ticks)", WEIGHT, a->road, r->extra, 0, 600, 20);
        NEXT;
        if (BTN("Inspect graph")) {
            a->page = 11;
            a->lab = 6;
        }
        break;
    }
    case 10: {
        ROW(F("Cars in the demo     %d", c->fleet.n));
        ROW(F("Stopped now          %d", stopped(c)));
        ROW(F("Crossings at junction %d     %d", i, s->passed));
        NEXT;
        ROW("Cars stopped over time");
        y += 16;
        chart(a, x, y, 284, 96);
        label(a, x, y + 103, 14, "2 minutes ago", MUTED);
        label(a, x + 248, y + 103, 14, "Now", MUTED);
        y += 137;
        ROW("A higher line means more cars");
        ROW("were stopped at that moment.");
        NEXT;
        if (BTN("Export results"))
            info(a, export_results(c) ? "Reports exported" : "Export failed");
        break;
    }
    case 12: {
        ROW(F("Starting size    %s", presets[c->preset]));
        ROW("Change the car count in Traffic.");
        NEXT;
        if (BTN("Undo last configuration edit"))
            act(a, UNDO, 0, 0, 0);
        NEXT;
        if (button(a, x, y, 140, "Save session", false))
            info(a, snapshot(c, "session.ast") ? "Session saved" : "Write failed");
        if (button(a, x + 150, y, 142, "Load session", false)) {
            bool ok = restore_classroom(c, "session.ast");
            if (ok) {
                a->seed = c->seed;
                a->paused = true;
                a->alpha = 0;
            }
            info(a, ok ? "Restored and paused" : "Choose a saved traffic demo");
        }
        NEXT;
        ROW("Saves to session.ast.");
        break;
    }
    case 13: {
        a->scroll = Clamp(a->scroll - GetMouseWheelMove() * 3, 0, fminf(c->logged - 1, LOG - 1));
        for (int j = a->scroll; j < c->logged && j < LOG && y < H - 80; j++) {
            Operation *o = c->log + (c->logged - 1 - j) % LOG;
            label(a, x, y, 15, F("%.1f s    %s    #%d", o->time * .1, o->fn, o->id), BLUE2);
            label(a, x, y + 21, 14, o->msg, TEXT);
            y += 48;
        }
        break;
    }
    case 15: {
        if (BTN(F("Graphics    /    %s", qualities[a->quality])))
            a->quality = (a->quality + 1) % 6;
        NEXT;
        Resolution *r = &a->resolution;
        if (BTN(F("3D scale    /    %s    %s",
                  r->mode == 0   ? "Auto"
                  : r->mode == 1 ? "Full"
                                 : "Eco",
                  r->failed   ? "Unavailable"
                  : r->scaled ? "70%"
                              : "100%"))) {
            r->mode = (r->mode + 1) % 3;
            r->seconds = 0;
            r->frames = 0;
        }
        NEXT;
        if (BTN(F("Sun shadows    /    %s", (!a->world.mapped || !a->quality) ? "Off"
                                            : a->world.softness == 0          ? "Crisp"
                                            : a->world.softness == 1          ? "Filtered"
                                                                              : "Soft"))) {
            if (a->world.mapped && a->quality) {
                a->world.softness = (a->world.softness + 1) % 3;
                info(a, "Shadow filter changed");
            } else
                info(a, "Choose Balanced on a framebuffer-capable GPU");
        }
        NEXT;
        if (BTN(F("Weather    /    %s", weather[c->weather])))
            act(a, WEATHER, 0, (c->weather + 1) % 4, 0);
        NEXT;
        edit(a, x, y, "Start hour", HOUR, 0, c->hour, 0, 23, 1);
        NEXT;
        if (BTN(a->reduced ? "Reduced motion on" : "Reduced motion off"))
            a->reduced = !a->reduced;
        NEXT;
        if (BTN(a->overlay ? "Overlay on" : "Overlay off"))
            a->overlay = !a->overlay;
        NEXT;
        if (BTN(F("Sensitivity    %.1f", a->sensitivity)))
            a->sensitivity = a->sensitivity >= 2 ? .5f : a->sensitivity + .5f;
        NEXT;
        if (a->more) {
            ROW(F("%.1f frames per second", a->meanFrame > 0 ? 1.f / a->meanFrame : 0));
            ROW(F("Simulation step    %.2f ms", a->ms));
        }
        break;
    }
    }
#undef ROW
#undef NEXT
#undef BTN
}

static void sequence(App *a, Array arr, int x, int y, int max) {
    for (int i = 0; i < arr.n && i < max; i++) {
        int u = x + i % 8 * 65, v = y + i / 8 * 48;
        tile(u, v, 61, 44, SOFT);
        label(a, u + 6, v + 2, 13, F("[%d]", i), MUTED);
        label(a, u + 6, v + 19, 17, F("%d", arr.v[i]), TEXT);
    }
}

static void laboratory(App *a) {
    City *c = a->sandbox ? a->practice : a->c;
    Registry *r = &c->fleet;
    int x = 112, y = 195, b = W - 405, k = a->lab;
    const char *labs[] = {"Array", "FIFO", "Heap", "List", "Stack", "BST", "Graph"};
    const char *why[] = {"Direct indexing",  "Arrival order",   "Cheapest route first",
                         "Stable handles",   "Last edit first", "Ordered ID lookup",
                         "Nonnegative costs"};
    const char *cost[] = {
        "Index O(1), sort varies",      "Ends O(1)",       "Insert / extract O(log n)",
        "Splice O(1), search O(n)",     "Push / pop O(1)", "O(height), worst O(n)",
        "O((V+E) log E) with lazy heap"};
    rect(74, 62, W - 74, H - 62, NAV);
    label(a, x, 80, 23, "Data structure laboratory", TEXT);
    if (button(a, b, 79, 147, a->sandbox ? "Practice copy" : "Live engine", a->sandbox)) {
        a->sandbox = !a->sandbox;
        a->op = 0;
    }
    if (button(a, b + 155, 79, 104, "Step tick", false)) {
        if (!a->sandbox)
            a->paused = true;
        step(c);
    }
    if (button(a, b + 266, 79, 100, "Close", false))
        a->page = 0;
    for (int j = 0; j < 7; j++)
        if (button(a, x + j * 91, 132, 86, labs[j], j == k)) {
            a->lab = j;
            a->values.n = 0;
            a->entry = 0;
            a->op = 0;
        }
    label(a, b, y, 20, why[k], TEXT);
    label(a, b, y + 32, 16, cost[k], BLUE2);
    label(a, b, y + 56, 15, k == 6 ? "Space O(V+E)" : "Storage O(n) in fixed pools", MUTED);
    Array list = {0};
    int id = a->vehicle ? a->vehicle : c->nextId;
    if (k == 0) {
        if (a->sandbox) {
            a->check = change(a, x, y + 372, "Value", a->check, 0, 99, 1);
            if (button(a, x, y + 410, 121, "Insert", false))
                insert(&a->values, 0, a->check);
            if (button(a, x + 132, y + 410, 121, "Delete first", false))
                erase(&a->values, 0);
            if (button(a, x + 264, y + 410, 130, "Linear search", false))
                info(a, F("First index %d", find(&a->values, a->check, false)));
        }
        for (int j = 0; j < E; j++)
            push(&list, c->g.e[j].lane.n);
        const char *methods[] = {"Bubble", "Selection", "Insertion", "Merge", "Quick"};
        label(a, x, y, 16, "Road occupancy   /   first 32 directed lanes", TEXT);
        if (button(a, x, y + 34, 132, methods[a->sorter], false))
            a->sorter = (a->sorter + 1) % 5;
        if (button(a, x + 145, y + 34, 153, "Sort snapshot", false)) {
            if (!a->values.n)
                a->values = list;
            a->sorting.n = 0;
            sort(a->values.v, a->values.n, a->sorter, &a->sorting);
            a->entry = 0;
        }
        sequence(a, a->values.n ? a->values : list, x, y + 80, 32);
        if (a->sorting.n) {
            a->entry = change(a, x, y + 285, "Comparison", a->entry, 0, a->sorting.n - 1, 1);
            Compare q = a->sorting.event[a->entry];
            label(a, x, y + 326, 17,
                  F("[%d] %d    [%d] %d    %s", q.i, q.x, q.j, q.y, q.swap ? "Swap" : "Compare"),
                  GOLD2);
        }
        if (button(a, x + 312, y + 34, 105, "Live", false))
            a->values.n = a->sorting.n = 0;
    } else if (k == 1) {
        a->road = change(a, x, y, "Road", a->road, 0, E - 1, 1);
        Road *road = c->g.e + a->road;
        Queue *q = &road->lane;
        label(a, x, y + 52, 17,
              F("J%d to J%d     %d cars     First in, first out", road->a, road->b, q->n), MINT);
        for (int j = 0; j < q->n; j++)
            push(&list, r->at[item(q, j)].id);
        sequence(a, list, x, y + 96, 32);
        label(a, x, y + 305, 16, "Read left to right. The first car leaves first.", MUTED);
    } else if (k == 2) {
        Trace trace;
        route(&c->g, a->origin, a->dest, false, &list, &trace);
        a->entry =
            change(a, x, y, "Route step", Clamp(a->entry, 0, trace.n - 1), 0, trace.n - 1, 1);
        const Relax *z = &trace.step[a->entry];
        label(a, x, y + 47, 17,
              F("After J%d    /    %d entries in the route heap", z->node, z->count), MINT);
        label(a, x, y + 79, 16, "Each number is a junction. The smallest cost is at the top.",
              MUTED);
        for (int j = 0; j < z->count && j < 15; j++) {
            int depth = (int)log2f(j + 1.f), n = 1 << depth,
                u = x + (j - n + 1) * 536 / n + 268 / n, v = y + 128 + depth * 68;
            if (j)
                DrawLine(u, v - 15, u + (j % 2 ? 268 / n : -268 / n), v - 53, BLUE2);
            tile(u - 26, v - 15, 52, 30, SOFT);
            label(a, u - 16, v - 9, 16, F("J%d", z->open[j]), GOLD2);
        }
    } else if (k == 3 || k == 5) {
        if (k == 3) {
            label(a, x, y, 16, "Active list     previous    <    ID    >    next", TEXT);
            int j = 0;
            EACH(p, c) {
                if (j >= 10)
                    break;
                Link l = r->at[p];
                label(a, x, y + 36 + 26 * j++, 17,
                      F("Slot %03d        %03d    <    %03d    >    %03d", p, r->at[l.prev].id,
                        l.id, r->at[l.next].id),
                      TEXT);
            }
        } else {
            if (button(a, x, y, 165, "Traversal / next", false))
                a->entry = (a->entry + 1) % 4;
            if (a->entry < 3)
                walk(r, r->root, a->entry, &list);
            else
                bst(r, id, &list);
            const char *order[] = {"Inorder", "Preorder", "Postorder", "Search path"};
            label(a, x, y + 43, 16,
                  F("%s    Root %d     L %d    R %d    Target %d", order[a->entry],
                    r->at[r->root].id, r->at[r->at[r->root].left].id,
                    r->at[r->at[r->root].right].id, id),
                  TEXT);
            sequence(a, list, x, y + 75, 32);
        }
        if (a->sandbox) {
            if (button(a, x, y + 310, 128, "Insert car", false))
                spawn(c, CAR, 12, 18);
            if (button(a, x + 138, y + 310, 128, "Delete tail", false))
                retire(c, r->tail);
        }
    } else if (k == 4) {
        label(a, x, y, 17, F("Configuration history      top %d", peek(&c->history)), TEXT);
        sequence(a, c->history, x, y + 49, 32);
        if (button(a, x, y + 285, 148, "Change timer", false))
            command(c, PERIOD, 0, c->period == 30 ? 5 : c->period + 1, 0);
        if (button(a, x + 156, y + 285, 148, "Pop and undo", false))
            command(c, UNDO, 0, 0, 0);
    } else {
        Trace trace;
        int length = route(&c->g, a->origin, a->dest, false, &list, &trace);
        graph(a, c, x + 17, y + 20, 465, 183, true);
        a->entry = Clamp(a->entry, 0, trace.n - 1);
        a->entry = change(a, x, y + 230, "Dijkstra step", a->entry, 0, trace.n - 1, 1);
        Relax z = trace.step[a->entry];
        label(a, x, y + 271, 16,
              F("Visit J%d    d = %d    prev = %d    heap %d    final %d", z.node, z.d[z.node],
                z.prev[z.node], z.count, length),
              TEXT);
        char row[128] = {0};
        for (int j = 0; j < z.count && j < 9; j++)
            snprintf(row + strlen(row), sizeof row - strlen(row), " %d", z.open[j]);
        label(a, x, y + 300, 16, F("Heap%s    /    outgoing", row), BLUE2);
        int j = 0;
        for (int e = c->g.head[z.node]; e >= 0; e = c->g.e[e].next) {
            int v = c->g.e[e].b;
            label(a, x + j++ * 136, y + 324, 14, F("J%d d%d p%d", v, z.d[v], z.prev[v]), MUTED);
        }
        if (button(a, x, y + 358, 120, "BFS", false))
            a->values = explore(&c->g, a->origin, false);
        if (button(a, x + 130, y + 358, 120, "DFS", false))
            a->values = explore(&c->g, a->origin, true);
        sequence(a, a->values.n == N ? a->values : list, x, y + 393, H < 700 ? 8 : 16);
    }
    int total = c->logged < LOG ? c->logged : LOG;
    label(a, b, 299, 19, "Operation inspector", TEXT);
    if (button(a, b, 338, 105, "Previous", false))
        a->op++;
    if (button(a, b + 114, 338, 105, "Next", false))
        a->op--;
    if (button(a, b + 229, 338, 104, a->playing ? "Stop" : "Replay", false)) {
        a->playing = !a->playing;
        if (!a->op)
            a->op = total - 1;
    }
    if (a->playing && a->frame % 32 == 0) {
        if (a->op)
            a->op--;
        else
            a->playing = false;
    }
    a->op = Clamp(a->op, 0, total - 1);
    if (button(a, b, 380, 164, a->filter ? "All entities" : "Filter selected ID", false))
        a->filter = !a->filter;
    if (button(a, b + 173, 380, 160, a->paused ? "Resume city" : "Pause city", false))
        a->paused = !a->paused;
    int j = a->op;
    for (; j < total; j++) {
        Operation *o = c->log + (c->logged - 1 - j) % LOG;
        if (a->filter && o->id != id)
            continue;
        label(a, b, 441, 20, F("%s()   /   #%d", o->fn, o->id), BLUE2);
        label(a, b, 480, 16, F("Tick %d      %d  >  %d", o->time, o->before, o->after), TEXT);
        label(a, b, 510, 15, o->msg, MINT);
        const char *detail = "State update    O(1) auxiliary space";
        const char *reason = "Record a lifecycle change";
        if (!strcmp(o->fn, "route")) {
            detail = "Dijkstra    O((V+E) log E)    O(V+E)";
            reason = "Minimize current travel cost";
        }
        if (!strcmp(o->fn, "enqueue") || !strcmp(o->fn, "dequeue")) {
            detail = "FIFO ends    O(1) time and extra space";
            reason = "Preserve arrival order";
        }
        if (!strcmp(o->fn, "push") || !strcmp(o->fn, "pop")) {
            detail = "LIFO    O(1) time and extra space";
            reason = "Undo the latest edit";
        }
        if (!strcmp(o->fn, "add") || !strcmp(o->fn, "drop")) {
            detail = "List, hash and BST    O(n) worst    O(1)";
            reason = "Keep vehicle IDs and slots consistent";
        }
        label(a, b, 546, 15, detail, BLUE2);
        label(a, b, 571, 15, reason, MUTED);
        break;
    }
    if (j == total)
        label(a, b, 445, 16, "No matching operation", MUTED);
    label(a, b, H - 58, 15,
          a->sandbox ? "Practice changes stay in the copy." : "Live state   /   Space to pause",
          MUTED);
}

static void talk(App *a) {
    const char *titles[SLIDE_COUNT] = {
        "One junction, eight cars",      "A line of cars", "Taking turns", "A busier junction",
        "Two ways to change the lights", "Read the result"};
    const char *cue[SLIDE_COUNT] = {
        "Two cars approach from each side. Watch the first car cross.",
        "Cars stay in order. The car at the front gets the first chance to go.",
        "Green lets cars go. Amber ends a turn. Both lights go red before the next turn.",
        "Try twelve cars. Pause and count how many are stopped.",
        "A timer uses a set time. Adaptive lights also consider the lines and how long cars wait.",
        "Stopped is a count right now. Crossings add up each time a car passes."};
    const char *prompt[SLIDE_COUNT] = {
        "Ask how many cars approach from four sides with two cars each.",
        "Point to two cars in one lane. Ask which one can leave first.",
        "Pause on amber and ask which direction will turn green next.",
        "Compare the lines with the eight-car example at the same elapsed time.",
        "Use the timer example here, then switch to adaptive in Traffic.",
        "Ask why eight cars can make more than eight crossings."};
    const int scene[SLIDE_COUNT] = {CLASSROOM,    CLASSROOM, CLASSROOM,
                                    BUSY_TRAFFIC, CLASSROOM, CLASSROOM};
    const char *file[SLIDE_COUNT] = {"city", "ds", "traffic", "city", "traffic", "traffic"};
    int n = a->slide;
    rect(76, H - 188, W - 76, 188, NAV);
    label(a, 106, H - 167, 15,
          F("ASTRA    /    %02d of %d       %02d:%02d", n + 1, SLIDE_COUNT, (int)a->slideTime / 60,
            (int)a->slideTime % 60),
          BLUE2);
    label(a, 106, H - 136, 26, titles[n], TEXT);
    label(a, 106, H - 96, 18, cue[n], TEXT);
    if (button(a, 106, H - 51, 105, "Previous", false))
        a->slide = (n + SLIDE_COUNT - 1) % SLIDE_COUNT;
    if (button(a, 219, H - 51, 99, "Next", true))
        a->slide = (n + 1) % SLIDE_COUNT;
    if (button(a, 326, H - 51, 189, "Run demonstration", false)) {
        a->source = false;
        reset(a, scene[n]);
        if (n == 4)
            command(a->c, MODE, 0, 0, 0);
    }
    if (button(a, 524, H - 51, 132, "C source", a->source))
        a->source = !a->source;
    if (button(a, 663, H - 51, 123, "Notes", a->notes))
        a->notes = !a->notes;
    if (button(a, 794, H - 51, 98, "End", false)) {
        a->present = false;
        a->source = false;
    }
    if (a->notes) {
        tile(100, 90, 735, 120, PANEL);
        label(a, 116, 100, 16, prompt[n], TEXT);
        label(a, 116, 125, 15, F("Show: %s. Discuss src/%s.c.", presets[scene[n]], file[n]), BLUE2);
        label(a, 116, 150, 15, "All cars and signals in this example are simulated.", MUTED);
        label(a, 116, 175, 15,
              "Run demonstration resets the current city. Explain the visible state.", MUTED);
    }
    if (a->source) {
        rect(88, 74, W - 102, H - 277, NAV);
        char path[56];
        snprintf(path, sizeof path, "src/%s.c", file[n]);
        char *source = LoadFileText(path);
        label(a, 113, 88, 17, path, BLUE2);
        a->codeLine = Clamp(a->codeLine - GetMouseWheelMove() * 4, 0, 2000);
        if (source) {
            char line[300];
            int row = 0, k = 0;
            const char *cursor = source;
            while (*cursor && row < (H - 340) / 19) {
                size_t len = strcspn(cursor, "\r\n");
                size_t count = len < sizeof line - 1 ? len : sizeof line - 1;
                memcpy(line, cursor, count);
                line[count] = 0;
                cursor += len;
                while (*cursor == '\r' || *cursor == '\n')
                    cursor++;
                if (k++ < a->codeLine)
                    continue;
                label(a, 114, 119 + 19 * row++, 15, line,
                      strchr(line, '(') && line[0] != ' ' ? MINT : TEXT);
            }
            UnloadFileText(source);
        }
    }
}
static void startup(App *a) {
    float t = a->elapsed;
    rect(0, 0, W, H, NAV);
    for (int i = 0; i < W; i += 48)
        rect(i, 0, 1, H, SOFT);
    for (int j = 0; j < H; j += 48)
        rect(0, j, W, 1, SOFT);
    int x = W / 2, y = H / 2;
    rect(0, y + 74, Clamp(t, 0, 1) * W, 2, BLUE2);
    logo(x - 137, y - 59, 2.6f);
    label(a, x - 34, y - 59, 55, "ASTRA", TEXT);
    label(a, x - 109, y + 26, 18, "A traffic light simulation", MINT);
    label(a, x - 70, y + 104, 14, "Click to skip", MUTED);
}
void ui(App *a) {
    suppress_ui_input(a->learnMode &&
                      CheckCollisionPointRec(GetMousePosition(), learning_bounds(a)));
    if (a->elapsed < 1.35f && !a->reduced) {
        if (left_press() || GetKeyPressed())
            a->elapsed = 2;
        startup(a);
        suppress_ui_input(false);
        return;
    }
    if (a->hidden) {
        if (IsCursorOnScreen() && hit(W - 165, 0, 165, 52) &&
            button(a, W - 155, 15, 140, "Restore UI    H", false))
            a->hidden = false;
        suppress_ui_input(false);
        return;
    }
    City *c = a->c;
    bool openedLearn = false;
    int w = W;
    if (!a->present && a->page == 0) {
        if (a->more || a->overlay)
            overlays(a);
        dashboard(a);
        overview(a);
    }
    rect(0, 0, W, 62, NAV);
    rect(0, 61, W, 1, LINE);
    rect(0, 62, 74, H - 62, NAV);
    rect(73, 62, 1, H - 62, LINE);
    logo(19, 15, 1.05f);
    label(a, 65, 14, 28, "ASTRA", TEXT);
    rect(178, 17, 1, 28, LINE);
    label(a, 199, 19, 18, "Traffic demo", TEXT);
    DrawCircle(361, 30, 4, a->paused ? GOLD2 : MINT);
    label(a, 375, 20, 17, a->paused ? "Paused" : "Running", TEXT);
    label(a, 478, 20, 17, F("%02d:%02d", c->tick / 600, c->tick / 10 % 60), MUTED);
    if (a->more && button(a, w - 360, 16, 75, "Find", false))
        a->search = true;
    if (button(a, w - 275, 16, 85, a->paused ? "Run" : "Pause", true))
        a->paused = !a->paused;
    if (button(a, w - 183, 16, 58, "Step", false)) {
        step(c);
        a->paused = true;
    }
    if (button(a, w - 118, 16, 49, F("%dx", a->speed), false))
        a->speed = a->speed == 8 ? 1 : a->speed * 2;
    if (button(a, w - 61, 16, 49, "F11", false))
        ToggleBorderlessWindowed();
    const char *shorts[] = {"Home", "Traffic", "Trends", "Talk", "Setup", a->more ? "Less" : "More",
                            "Cars", "Route",   "DSA",    "Save", "Log"};
    int gap = rail_gap(a), count = rail_count(a);
    for (int i = 0; i < count; i++) {
        int y = 70 + i * gap, page = pages[i];
        bool on = a->present ? page == 14 : a->page == page;
        bool hot = hit(4, y, 64, gap);
        if (on || hot) {
            tile(6, y, 61, gap - 4, on ? RGB(0x183850) : SOFT);
            if (on)
                rect(0, y + 4, 3, gap - 11, BLUE2);
        }
        Color col = on ? BLUE2 : hot ? WHITE : MUTED;
        int u = 36, v = y + gap / 2 - 10;
        if (i == 0)
            for (int j = 0; j < 4; j++)
                rect(u - 9 + j % 2 * 11, v - 9 + j / 2 * 11, 8, 8, col);
        if (page == 1 || page == 10)
            for (int j = 0; j < 3; j++)
                rect(u - 10 + j * 8, v - (j == 1 ? 9 : j * 3), 5, 9 + (j == 1 ? 9 : j * 3), col);
        if (page == 2) {
            DrawRectangleLines(u - 6, v - 11, 13, 22, col);
            for (int j = -1; j < 2; j++)
                DrawCircle(u, v + j * 6, 2, col);
        }
        if (page == 16)
            for (int j = -1; j <= 1; j++)
                DrawCircle(u + 8 * j, v, 2.5f, col);
        if (page == 7 || page == 11) {
            Vector2 p[] = {PT(u - 9, v + 7), PT(u, v - 8), PT(u + 9, v + 7)};
            DrawLineStrip(p, 3, col);
            for (int j = 0; j < 3; j++)
                DrawCircleV(p[j], 3, col);
        }
        if (page == 12 || page == 15)
            for (int j = -1; j <= 1; j++) {
                rect(u - 10, v + 7 * j, 20, 1, col);
                DrawCircle(u + j * 5, v + 7 * j, 3, col);
            }
        if (page == 13)
            for (int j = -1; j <= 1; j++)
                rect(u - 9, v + 6 * j, 18, 2, col);
        if (page == 14)
            DrawTriangle(PT(u - 6, v - 9), PT(u - 6, v + 10), PT(u + 9, v), col);
        label(a, 36 - width(a, 14, shorts[i]) / 2, v + 13, 14, shorts[i], col);
        if (hot && left_press()) {
            if (page == 16) {
                a->more = !a->more;
                if (!a->more && rail_index(a, a->page) == 5)
                    a->page = 0;
                continue;
            }
            a->present = page == 14;
            if (a->present)
                a->learnMode = 0;
            a->page = a->present ? 0 : page;
            if (a->present)
                a->slide = 0;
            a->slideTime = 0;
            a->scroll = 0;
            a->source = false;
        }
    }
    if (a->present) {
        a->slideTime += GetFrameTime();
        talk(a);
    } else if (a->page == 11)
        laboratory(a);
    else {
        if (a->page > 0) {
            inspector(a);
        } else {
            tile(94, 80, 206, 62, (Color){12, 23, 36, 235});
            rect(94, 89, 3, 43, BLUE2);
            label(a, 108, 88, 19, F("Junction %d", a->node), TEXT);
            label(a, 108, 116, 15, "Simulated traffic", BLUE2);
        }
        int y = H - (a->page ? 54 : 157);
        if (button(a, 96, y, 95, "Reset", false))
            reset(a, c->preset);
        if (button(a, 199, y, 124, "Learn ASTRA", false)) {
            a->learnMode = 1;
            openedLearn = true;
            a->learnStep = 0;
        }
        if (a->more) {
            if (button(a, 331, y, 103, "Camera", false))
                a->orbit.mode = (a->orbit.mode + 1) % 6;
            if (button(a, 442, y, 105, "Labels", a->overlay))
                a->overlay = !a->overlay;
            if (button(a, 555, y, 108, "Full view", false)) {
                a->hidden = true;
                info(a, "H restores the interface");
            }
        }
        if ((a->page == 1 || a->page == 7 || (a->page == 2 && a->more)) && GetMouseX() > 75 &&
            GetMouseX() < W - 340 && GetMouseY() > 120 && GetMouseY() < H - 72 && left_press()) {
            Ray ray = GetScreenToWorldRay(GetMousePosition(), a->camera);
            if (ray.direction.y < -.01f) {
                Vector3 pos = Vector3Add(
                    ray.position, Vector3Scale(ray.direction, -ray.position.y / ray.direction.y));
                int i = Clamp(roundf(pos.x / 100) + 2, 0, 4) +
                        5 * (int)Clamp(roundf(pos.z / 100) + 2, 0, 4);
                if (a->page == 7)
                    a->dest = i;
                else
                    focus(a, i);
            }
        }
    }
    if (a->search) {
        int ch;
        while ((ch = GetCharPressed()) != 0) {
            size_t len = strlen(a->query);
            if (ch >= '0' && ch <= '9' && len < 8) {
                a->query[len] = (char)ch;
                a->query[len + 1] = 0;
            }
        }
        if (key_press(KEY_BACKSPACE) && strlen(a->query))
            a->query[strlen(a->query) - 1] = 0;
        tile(W / 2 - 178, 78, 356, 74, PANEL);
        label(a, W / 2 - 157, 91, 19, F("Vehicle ID   %s_", a->query), TEXT);
        label(a, W / 2 - 157, 121, 15, "Enter to inspect    /    Esc to close", MUTED);
        if (key_press(KEY_ENTER) || key_press(KEY_ESCAPE)) {
            int id = atoi(a->query);
            if (key_press(KEY_ENTER)) {
                if (lookup(&c->fleet, id)) {
                    a->vehicle = id;
                    a->more = true;
                    a->page = 1;
                    a->orbit.mode = 4;
                } else
                    info(a, "No active vehicle with this ID");
            }
            a->query[0] = 0;
            a->search = false;
        }
    }
    if (a->page != 11 && !a->present && GetMouseX() < 74 && GetMouseY() > 70) {
        int index = (GetMouseY() - 70) / gap;
        if (index >= 0 && index < count) {
            const char *tip = names[pages[index]];
            tile(79, GetMouseY() - 19, width(a, 16, tip) + 22, 31, SOFT);
            label(a, 90, GetMouseY() - 13, 16, tip, TEXT);
        }
    }
    if (a->notice > 0) {
        int n = width(a, 16, a->message) + 40;
        tile(W / 2 - n / 2, 75, n, 38, RGB(0x174565));
        label(a, W / 2 - n / 2 + 20, 85, 16, a->message, WHITE);
    }
    suppress_ui_input(false);
    if (a->learnMode && !openedLearn)
        learning_ui(a);
}
