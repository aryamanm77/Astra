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
static const char *const names[] = {"Overview",  "Live city",     "Traffic",      "Response",
                                    "Hospitals", "Fire & rescue", "Evacuation",   "Navigation",
                                    "Sensors",   "Transit",       "Analytics",    "DSA laboratory",
                                    "Scenarios", "Timeline",      "Presentation", "Settings"};
static const char *const modes[] = {"Fixed", "Adaptive", "Manual EW", "Manual NS"};
static const char *const qualities[] = {"Low",  "Performance", "Balanced",
                                        "High", "Ultra",       "Cinematic"};
static const char *const camera_names[] = {"Orbit",  "Top view",  "Isometric", "Street",
                                           "Follow", "Cinematic", "Incident"};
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
    City *c = a->c;
    Metrics *m = &c->stats;
    int y = H - 156, x = 92, b = W * .247f, d = W * .526f, e = W * .764f;
    rect(74, y, W - 74, 156, NAV);
    rect(74, y, W - 74, 1, LINE);
    for (int i = 0; i < 4; i++) {
        int left = i == 0 ? 83 : i == 1 ? b : i == 2 ? d : e;
        int right = i == 0 ? b : i == 1 ? d : i == 2 ? e : W;
        tile(left, y + 9, right - left - 8, 138, PANEL);
        rect(left + 13, y + 40, right - left - 34, 1, LINE);
    }
    label(a, x + 5, y + 15, 15, "District network", TEXT);
    label(a, b - 77, y + 16, 13, F("%d / %d", m->sensors, N), MINT);
    graph(a, c, x + 18, y + 55, b - x - 53, 77, false);
    label(a, b + 15, y + 15, 15, "Traffic flow", TEXT);
    label(a, b + 15, y + 47, 28, F("%d", c->fleet.n), TEXT);
    label(a, b + 15, y + 81, 14, "Vehicles", MUTED);
    label(a, b + 15, y + 114, 14, F("%d trips", m->done), MINT);
    int middle = b + (d - b) * .45f;
    label(a, middle, y + 47, 28, F("%.1f s", m->wait / (c->fleet.n ? c->fleet.n : 1)), TEXT);
    label(a, middle, y + 81, 14, "Mean wait", MUTED);
    label(a, middle, y + 114, 14, F("%d crossings", c->flow), BLUE2);
    label(a, d + 15, y + 15, 15, "Stopped vehicles", TEXT);
    label(a, e - 59, y + 15, 15, F("%d", m->queued), BLUE2);
    chart(a, d + 15, y + 51, e - d - 39, 62);
    label(a, d + 15, y + 120, 13, "-120 s", MUTED);
    label(a, e - 55, y + 120, 13, "Now", MUTED);
    label(a, e + 15, y + 15, 15, "Response capacity", TEXT);
    const char *title[] = {"Ambulances", "Fire engines", "Hospital beds"};
    for (int i = 0; i < 3; i++) {
        int n = i < 2 ? m->available[i]
                      : c->hosp[0].beds + c->hosp[1].beds - c->hosp[0].used - c->hosp[1].used -
                            c->hosp[0].reserved - c->hosp[1].reserved;
        int total = i == 2 ? c->hosp[0].beds + c->hosp[1].beds : 0;
        if (i < 2) {
            EACH(p, c) if (c->car[p].kind == AMBULANCE + i) total++;
        }
        int row = y + 53 + i * 30;
        label(a, e + 15, row, 15, title[i], MUTED);
        int start = e + 125, len = W - start - 83;
        if (len > 12) {
            rect(start, row + 7, len, 4, LINE);
            if (total)
                rect(start, row + 7, len * n / total, 4, n ? MINT : GOLD2);
        }
        label(a, W - 71, row - 1, 15, F("%d / %d", n, total), n ? MINT : GOLD2);
    }
}
static void overview(App *a) {
    City *c = a->c;
    Signal *s = &c->light[a->node];
    int x = W - 275;
    tile(x, 80, 255, 157, (Color){13, 23, 33, 242});
    label(a, x + 15, 93, 18, "Signal control", TEXT);
    label(a, x + 157, 95, 14, modes[c->mode], BLUE2);
    rect(x + 14, 119, 226, 1, LINE);
    for (int i = 0; i < 2; i++) {
        int y = 130 + i * 26, phase = s->axis == i ? s->phase : CLEAR;
        Color col = phase == GO ? MINT : phase == AMBER ? GOLD2 : CORAL;
        DrawCircle(x + 21, y + 8, 4, col);
        label(a, x + 33, y, 15, i ? "North - South" : "East - West", TEXT);
        label(a, x + 181, y, 15, phase == CLEAR || phase == WALK ? "Red" : phases[phase], col);
    }
    label(a, x + 15, 184, 14, F("%.1f s in phase    /    %d passed", s->age * .1f, s->passed),
          MUTED);
    label(a, x + 15, 208, 13, s->why, BLUE2);
    if (click(x, 80, 255, 157))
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
        if (Vector3Distance(world, a->camera.target) > 48 && !v->incident)
            continue;
        Vector2 pt = GetWorldToScreen(world, a->camera);
        int x = pt.x, y = pt.y, id = c->fleet.at[p].id;
        if ((x < 368 && y < 194) || x < 125 || y < 135 || x > W - 60 || y > H - 203 ||
            (x > W - 335 && y < 290))
            continue;
        if (click(x - 24, y - 26, 48, 46) && a->page == 0) {
            a->vehicle = id;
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
        label(a, x - 39, y - 46, 14, F("#%d  %.0f km/h", id, v->speed * 3.6),
              v->incident ? CORAL : TEXT);
    }
    for (int i = 0; i < CASES; i++) {
        Incident v = c->cases[i];
        if (!v.state || v.state == DONE)
            continue;
        Vector2 p = GetWorldToScreen(node_pos(v.node), a->camera);
        if (p.x > 130 && p.x < W - 100 && p.y > 145 && p.y < H - 140) {
            tile(p.x - 72, p.y - 65, 144, 28, RGB(0x9b363b));
            label(a, p.x - 64, p.y - 60, 15, F("%s  /  J%d", events[v.type], v.node), WHITE);
            if (click(p.x - 72, p.y - 65, 144, 28)) {
                a->incident = i;
                a->page = 3;
            }
        }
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
    if (a->page > 0 && a->page < 10 && a->page != 4 && a->page != 7) {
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
            ROW(F("Wait %.1f s   /   %s", v.wait * .1,
                  v.incident ? "Assigned"
                  : v.e < 0  ? "Staged"
                             : "In traffic"));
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
            a->orbit.mode = (a->orbit.mode + 1) % 7;
        NEXT;
        ROW("B   Save view       V   Recall");
        ROW("WASD   Pan      Right drag   Orbit");
        ROW("Home   Reset      H   Hide interface");
        break;
    }
    case 2: {
        ROW(F("%s    %s    /    %.1f s", s->axis ? "NS" : "EW", phases[s->phase], s->age * .1));
        ROW(s->why);
        if (BTN(F("Mode    /    %s", modes[c->mode])))
            act(a, MODE, 0, (c->mode + 1) % 4, 0);
        NEXT;
        edit(a, x, y, "Green time (s)", PERIOD, 0, c->period, 5, 30, 1);
        NEXT;
        edit(a, x, y, "Traffic rate", DENSITY, 0, c->density, 0, 100, 5);
        NEXT;
        ROW(F("%d crossings   /   Priority %d", s->passed, s->priority));
    } // Shared road editor
    /* fall through */
    case 7: {
        if (a->page == 7) {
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
        }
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
    case 3:
    case 5:
    case 6: {
        if (BTN(F("Incident   /   %s", events[a->kind])))
            a->kind = (a->kind + 1) % 5;
        NEXT;
        a->severity = change(a, x, y, "Severity", a->severity, 1, 5, 1);
        NEXT;
        if (BTN(F("Report at J%d", i)))
            act(a, REPORT, a->kind, i, a->severity);
        NEXT;
        if (button(a, x, y, 143, "+ Ambulance", false))
            act(a, SPAWN, AMBULANCE, i, i);
        if (button(a, x + 149, y, 143, "+ Fire engine", false))
            act(a, SPAWN, ENGINE, i, i);
        NEXT;
        if (a->page == 6) {
            int count = 0;
            for (int j = 0; j < PEOPLE; j++)
                count += c->people[j].evac;
            ROW(F("Safe %d / %d    /    zone J%d", c->shelters[0] + c->shelters[1], count,
                  c->zone));
            ROW(F("J4    %d/32       J20    %d/32", c->shelters[0], c->shelters[1]));
            ROW(F("Reachable from J%d    %d/%d", i, explore(&c->g, i, false).n, N));
        }
        ROW(F("Pending %d    /    Resolved %d", c->pending.n, c->resolved));
        for (int j = 0; j < CASES && y < H - 70; j++) {
            Incident v = c->cases[j];
            if (!v.state)
                continue;
            if (BTN(F("#%d   %s  J%d   /   %s", v.id, events[v.type], v.node, states[v.state]))) {
                a->incident = j;
                focus(a, v.node);
                a->orbit.mode = 6;
            }
            NEXT;
        }
        break;
    }
    case 4:
        for (int k = 0; k < 2; k++) {
            Hospital h = c->hosp[k];
            ROW(F("%s   /   J%d", k ? "South General" : "Meridian Medical", h.node));
            ROW(F("%d occupied     %d reserved     %d waiting", h.used, h.reserved, h.waiting.n));
            edit(a, x, y, "Beds", BEDS, k, h.beds, h.used + h.reserved, 99, 1);
            NEXT;
            if (button(a, x, y, 143, "Discharge", false))
                act(a, DISCHARGE, k, 0, 0);
            if (button(a, x + 150, y, 142, "Locate", false))
                focus(a, h.node);
            y += 60;
        }
        ROW(F("Total admissions     %d", c->admissions));
        break;
    case 8: {
        Sensor *z = &c->sensors[i];
        ROW(F("%d of %d counters online", c->stats.sensors, N));
        ROW(z->failed || !z->samples ? "Reading unavailable"
                                     : F("%d outbound vehicles", z->values[(z->samples - 1) % 60]));
        for (int j = 0; j < 60 && j < z->samples; j++) {
            int h = z->values[(z->samples - 1 - j) % 60] * 4;
            rect(x + 280 - j * 4, y + 104 - h, 3, h, BLUE2);
        }
        y += 118;
        if (BTN(z->failed ? "Restore sensor" : "Simulate failure"))
            act(a, FAIL, i, !z->failed, 0);
        NEXT;
        ROW("Failed sensors use fixed timing.");
        break;
    }
    case 9:
        ROW("Line 1     J5  >  J12  >  J19");
        ROW("Departure interval    30 s");
        ROW("Capacity    30 riders");
        for (int j = 0; j < 3; j++) {
            if (BTN(F("J%d    /    %d waiting", busStop[j], c->stops[j].n)))
                focus(a, busStop[j]);
            NEXT;
        }
        ROW(F("%d passengers boarded", c->passengers));
        ROW(F("%d active buses", c->stats.buses));
        ROW(F("Active bus wait   %.1f s total", c->stats.busDelay * .1));
        break;
    case 10: {
        Metrics m = c->stats;
        ROW(F("Active %d     /     Finished %d", m.vehicles, m.done));
        ROW(F("Peak active wait     %.1f s", m.maxwait * .1));
        ROW(m.done ? F("Mean trip     %.1f s", c->journey * .1 / m.done) : "Mean trip     --");
        ROW(c->arrived ? F("Mean response     %.1f s", c->response * .1 / c->arrived)
                       : "Mean response     --");
        ROW(F("Last full minute    %d crossings", m.through));
        ROW("Active wait   /   10 s bins to 50+");
        for (int j = 0; j < 6; j++) {
            int h = m.hist[j] * 93 / (c->fleet.n ? c->fleet.n : 1);
            rect(x + 47 * j, y + 100 - h, 36, h, BLUE2);
            label(a, x + 47 * j, y + 100, 14, F("%d", m.hist[j]), TEXT);
        }
        y += 127;
        ROW("Busiest lanes");
        for (int j = E - 1; j > E - 4; j--)
            ROW(F("R%d     %d vehicles", m.rank[j] % 100, m.rank[j] / 100));
        if (BTN("Export CSV, JSON and text"))
            info(a, export_results(c) ? "Reports exported" : "Export failed");
        break;
    }
    case 12: {
        if (BTN(F("%02d    %s    >", c->preset + 1, presets[c->preset])))
            reset(a, (c->preset + 1) % 10);
        NEXT;
        a->seed = change(a, x, y, "Next seed", a->seed, 1, 99999, 1);
        NEXT;
        if (BTN("Restart with seed"))
            reset(a, c->preset);
        NEXT;
        edit(a, x, y, "Traffic rate", DENSITY, 0, c->density, 0, 100, 5);
        NEXT;
        edit(a, x, y, "Truck share %", MIX, 0, c->mix, 0, 100, 5);
        NEXT;
        edit(a, x, y, "Time limit (s)", LIMIT, 0, c->limit, 0, 3600, 60);
        NEXT;
        if (BTN(c->autoEvents ? "Automatic incidents on" : "Automatic incidents off"))
            act(a, AUTO_EVENTS, 0, !c->autoEvents, 0);
        NEXT;
        if (BTN("Undo last configuration edit"))
            act(a, UNDO, 0, 0, 0);
        NEXT;
        if (button(a, x, y, 140, "Save session", false))
            info(a, snapshot(c, "session.ast") ? "Session saved" : "Write failed");
        if (button(a, x + 150, y, 142, "Load session", false)) {
            bool ok = restore(c, "session.ast");
            if (ok) {
                a->seed = c->seed;
                a->paused = true;
                a->alpha = 0;
            }
            info(a, ok ? "Restored and paused" : "Missing or invalid session");
        }
        NEXT;
        ROW(F("Seed %u    /    %d edits", c->seed, c->count));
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
        ROW(F("%.1f fps    /    %.1f ms per frame", a->meanFrame > 0 ? 1.f / a->meanFrame : 0,
              a->meanFrame * 1000));
        ROW(F("Update %.3f ms    /    %d people", a->ms, PEOPLE));
        ROW(F("%d static   /   %d vehicle triangles", a->world.visible, a->world.dynamic));
        ROW(F("City state    %d KiB", (int)sizeof(City) / 1024));
        ROW(!a->world.lit                                          ? "Basic material fallback"
            : a->world.background.hdr && a->world.background.ready ? "HDR district   /   RGBA16F"
            : a->world.background.ready ? "District cache   /   GLSL 1.20"
                                        : "Direct lighting   /   GLSL 1.20");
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
    const char *why[] = {"Direct indexing",  "Arrival order",   "Highest severity first",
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
        Queue *q = a->entry ? &c->hosp[0].waiting : &c->g.e[a->road].lane;
        if (button(a, x, y, 210, a->entry ? "Patient FIFO J6" : F("Lane FIFO R%d", a->road), false))
            a->entry = !a->entry;
        label(a, x, y + 52, 17,
              F("Front %d     Rear %d     Size %d / %d", q->front,
                q->n ? (q->front + q->n - 1) % CAP : -1, q->n, CAP),
              MINT);
        for (int j = 0; j < q->n; j++)
            push(&list, a->entry ? item(q, j) : r->at[item(q, j)].id);
        sequence(a, list, x, y + 96, 32);
        if (a->sandbox && a->entry) {
            if (button(a, x, y + 299, 124, "Enqueue", false))
                enqueue(q, ++c->passengers);
            if (button(a, x + 133, y + 299, 124, "Dequeue", false))
                dequeue(q);
        }
    } else if (k == 2) {
        label(a, x, y, 17, F("Dispatch heap     %d waiting     lower key first", c->pending.n),
              TEXT);
        for (int j = 0; j < c->pending.n && j < 15; j++) {
            int depth = (int)log2f(j + 1.f), n = 1 << depth,
                u = x + (j - n + 1) * 536 / n + 268 / n, v = y + 62 + depth * 71;
            if (j)
                DrawLine(u, v - 15, u + (j % 2 ? 268 / n : -268 / n), v - 56, BLUE2);
            int idx = c->pending.v[j].id;
            tile(u - 30, v - 15, 60, 30, SOFT);
            label(a, u - 26, v - 9, 16, F("#%d / %d", c->cases[idx].id, c->pending.v[j].key),
                  GOLD2);
        }
        if (a->sandbox && button(a, x, y + 315, 146, "Insert incident", false))
            report(c, CRASH, 12, 1 + c->seq % 5);
        if (a->sandbox && button(a, x + 155, y + 315, 152, "Raise last", false) && c->pending.n)
            command(c, PRIORITY, c->pending.v[c->pending.n - 1].id, 5, 0);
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
        if (button(a, x, y + 285, 148, "Push density", false))
            command(c, DENSITY, 0, (c->density + 10) % 101, 0);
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
        if (!strcmp(o->fn, "offer") || !strcmp(o->fn, "extract") || !strcmp(o->fn, "rekey")) {
            detail = !strcmp(o->fn, "rekey") ? "Search and heapify    O(n)    O(1)"
                                             : "Binary heap    O(log n)    O(1)";
            reason = "Schedule by severity and arrival";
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
    const char *titles[] = {"ASTRA",
                            "The problem",
                            "Objectives",
                            "Why travel time matters",
                            "Fixed control",
                            "Proposed system",
                            "Architecture",
                            "Data structures",
                            "C17 implementation",
                            "Live city",
                            "Normal traffic",
                            "Heavy traffic",
                            "Adaptive signals",
                            "Emergency dispatch",
                            "Ambulance routing",
                            "Blocked roads",
                            "Hospital allocation",
                            "Fire response",
                            "DSA laboratory",
                            "Results",
                            "Limitations",
                            "Conclusion"};
    const char *cue[] = {"One City. Infinite Intelligence.",
                         "How can a dispatcher move through a busy district?",
                         "Keep traffic ordered and find a reachable unit.",
                         "The closest unit by distance may face a long queue.",
                         "A timer alone cannot see waiting vehicles.",
                         "Use live queue pressure and weighted routes.",
                         "Both clients read the same fixed-step model.",
                         "Trace a FIFO lane, a priority heap and the road graph.",
                         "Integer handles link the registry to each lane.",
                         "Select a junction on the map to inspect its state.",
                         "Track the number of stopped vehicles.",
                         "Compare active wait against the normal scenario.",
                         "Read the demand and reason for the last phase change.",
                         "Severity orders requests. Ties preserve arrival order.",
                         "Choose the cheapest reachable ambulance.",
                         "Remove an edge from the next route search.",
                         "Reserve capacity before the patient leaves the scene.",
                         "Water response reduces a bounded heat counter.",
                         "Step through the real frontier in Dijkstra's algorithm.",
                         "Read completed trips and response time in Analytics.",
                         "This district uses simplified lanes and vehicle motion.",
                         "One incident connects routing, scheduling and admission."};
    int scene[] = {0, 0, 0, 0, 0, 0, 9, 5, 0, 0, 0, 1, 1, 5, 3, 6, 7, 4, 5, 9, 8, 9};
    const char *file[] = {"city",       "response", "traffic",  "response",   "traffic",
                          "city",       "city",     "ds",       "ds",         "city",
                          "traffic",    "traffic",  "traffic",  "response",   "algorithms",
                          "algorithms", "response", "response", "algorithms", "city",
                          "traffic",    "response"};
    int n = a->slide;
    rect(76, H - 188, W - 76, 188, NAV);
    label(a, 106, H - 167, 15,
          F("ASTRA    /    %02d of 22       %02d:%02d", n + 1, (int)a->slideTime / 60,
            (int)a->slideTime % 60),
          BLUE2);
    label(a, 106, H - 136, 26, titles[n], TEXT);
    label(a, 106, H - 96, 18, cue[n], TEXT);
    if (button(a, 106, H - 51, 105, "Previous", false))
        a->slide = (n + 21) % 22;
    if (button(a, 219, H - 51, 99, "Next", true))
        a->slide = (n + 1) % 22;
    if (button(a, 326, H - 51, 189, "Run demonstration", false)) {
        reset(a, scene[n]);
        if (n == 18) {
            a->present = false;
            a->page = 11;
            a->lab = 6;
        }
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
        label(a, 116, 100, 16, F("Say: %s", cue[n]), TEXT);
        label(a, 116, 125, 15, F("Show: %s. Discuss src/%s.c.", presets[scene[n]], file[n]), BLUE2);
        label(a, 116, 150, 15, "Ask: Is this real data? No. The district is simulated in C.", MUTED);
        label(a, 116, 175, 15, "Run demonstration resets the current city. Explain the visible state.", MUTED);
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
                while (*cursor == '\r' || *cursor == '\n') cursor++;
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
    label(a, x - 109, y + 26, 18, "One City. Infinite Intelligence.", MINT);
    label(a, x - 70, y + 104, 14, "Click to skip", MUTED);
}
void ui(App *a) {
    suppress_ui_input(a->learnMode && GetMouseY() >= H - 264 && GetMouseX() >= 76);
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
    int w = W;
    if (!a->present && a->page == 0) {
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
    label(a, 199, 12, 17, "Meridian District", TEXT);
    label(a, 199, 33, 13, "SIMULATED DATA", BLUE2);
    DrawCircle(373, 30, 4, a->paused ? GOLD2 : MINT);
    label(a, 387, 20, 17, a->paused ? "Paused" : "Running", TEXT);
    label(a, 482, 19, 19, F("%02d:%02d:%02d", hour(c), c->tick / 600 % 60, c->tick / 10 % 60),
          TEXT);
    if (w > 1160)
        label(a, 604, 22, 15, weather[c->weather], MUTED);
    if (button(a, w - 481, 16, 110,
               F("%d %s", c->stats.active, c->stats.active == 1 ? "incident" : "incidents"),
               c->stats.active > 0))
        a->page = 3;
    if (button(a, w - 360, 16, 75, "Find", false))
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
    const int pages[] = {0, 1, 2, 3, 7, 10, 11, 12, 13, 14, 15};
    const char *shorts[] = {"Home", "City",  "Traffic", "Rescue", "Route", "Trends",
                            "DSA",  "Build", "Log",     "Talk",   "Setup"};
    int gap = (H - 76) / 11;
    for (int i = 0; i < 11; i++) {
        int y = 70 + i * gap;
        bool on =
            a->present ? i == 9 : (i == 3 ? a->page >= 3 && a->page <= 6 : a->page == pages[i]);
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
        if (i == 1 || i == 5)
            for (int j = 0; j < 3; j++)
                rect(u - 10 + j * 8, v - (j == 1 ? 9 : j * 3), 5, 9 + (j == 1 ? 9 : j * 3), col);
        if (i == 2) {
            DrawRectangleLines(u - 6, v - 11, 13, 22, col);
            for (int j = -1; j < 2; j++)
                DrawCircle(u, v + j * 6, 2, col);
        }
        if (i == 3) {
            rect(u - 3, v - 10, 6, 20, col);
            rect(u - 10, v - 3, 20, 6, col);
        }
        if (i == 4 || i == 6) {
            Vector2 p[] = {PT(u - 9, v + 7), PT(u, v - 8), PT(u + 9, v + 7)};
            DrawLineStrip(p, 3, col);
            for (int j = 0; j < 3; j++)
                DrawCircleV(p[j], 3, col);
        }
        if (i == 7 || i == 10)
            for (int j = -1; j <= 1; j++) {
                rect(u - 10, v + 7 * j, 20, 1, col);
                DrawCircle(u + j * 5, v + 7 * j, 3, col);
            }
        if (i == 8)
            for (int j = -1; j <= 1; j++)
                rect(u - 9, v + 6 * j, 18, 2, col);
        if (i == 9)
            DrawTriangle(PT(u - 6, v - 9), PT(u - 6, v + 10), PT(u + 9, v), col);
        label(a, 36 - width(a, 14, shorts[i]) / 2, v + 13, 14, shorts[i], col);
        if (hot && left_press()) {
            a->present = i == 9;
            a->page = i == 9 ? 0 : pages[i];
            a->slideTime = 0;
            a->scroll = 0;
            a->source = false;
            if (i == 3)
                a->kind = CRASH;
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
            const int more[] = {4, 5, 6, 8, 9};
            for (int j = 0; j < 5; j++)
                if (button(a, 94 + j * 112, 80, 104, names[more[j]], a->page == more[j])) {
                    a->page = more[j];
                    if (j < 3)
                        a->kind = j == 1 ? FIRE : FLOOD;
                }
        } else {
            tile(94, 80, 227, 60, (Color){12, 23, 36, 235});
            rect(94, 89, 3, 41, BLUE2);
            label(a, 108, 88, 19, F("J%02d   /   %.18s", a->node, presets[c->preset]), TEXT);
            label(a, 108, 115, 14,
                  F("%s view     %d sensors online", camera_names[a->orbit.mode], c->stats.sensors),
                  MUTED);
        }
        int y = H - (a->page ? 54 : 202);
        if (button(a, 96, y, 95, "Reset", false))
            reset(a, c->preset);
        if (button(a, 199, y, 103, "Camera", false))
            a->orbit.mode = (a->orbit.mode + 1) % 7;
        if (button(a, 310, y, 105, "Labels", a->overlay))
            a->overlay = !a->overlay;
        if (button(a, 423, y, 108, "Full view", false)) {
            a->hidden = true;
            info(a, "H restores the interface");
        }
        if (a->page > 0 && GetMouseX() > 75 && GetMouseX() < W - 340 && GetMouseY() > 120 &&
            GetMouseY() < H - 72 && left_press()) {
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
        if (index >= 0 && index < 11) {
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
    if (a->learnMode) learning_ui(a);
    else if (!a->present && !a->hidden && a->page == 0 && button(a, 540, H - 202, 125, "Learn ASTRA", false)) {
        a->learnMode = 1;
        a->learnStep = 0;
    }
}
