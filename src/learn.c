#include "view.h"
#include <stdio.h>
#include <string.h>
typedef struct {
    const char *question;
    bool answer;
    const char *explanation;
} Question;
static const Question questions[] = {
#include "quiz_bank.inc"
};
typedef struct {
    const char *title, *simple, *action, *technical;
    int page;
} Lesson;
static const Lesson lessons[] = {
    {"Count the cars", "Start with eight cars, two on each side of the junction.",
     "Open Home. Watch the car count as the cars make repeat trips.",
     "The default run creates eight entries in the vehicle registry.", 0},
    {"Freeze the scene", "Pause gives you time to see which light is green.",
     "Click Pause, then Step to move a tenth of a second.",
     "Each step advances one tick. Ten ticks make a second.", 0},
    {"Read the lights", "Green gives one pair of directions a turn.",
     "Press Run. Look for amber, then a short pause with both lights red.",
     "The signal changes from GO to AMBER to CLEAR before switching.", 0},
    {"Watch a queue", "Cars line up in the order they arrive.",
     "Pick one lane. Watch which car gets to leave first.",
     "A FIFO queue removes the oldest entry first.", 0},
    {"Count stops", "Stopped now counts cars at rest on roads across the city.",
     "Watch the number change as cars start moving again.",
     "A car on a road counts as stopped below 0.1 metres per second.", 0},
    {"Count crossings", "A single car can cross the same junction many times.",
     "Wait until crossings outnumber the cars in the demo.",
     "The signal counts each departure through the junction.", 0},
    {"Try more cars", "A longer line can take several turns to clear.",
     "Open Traffic and select 12 cars to start a fresh run.",
     "The three starting sizes place one, two or three cars on each side.", 2},
    {"Compare the lights", "Adaptive lights consider line length and waiting time.",
     "In Traffic, select Fixed timer and watch it change.",
     "Fixed mode uses a timer. A long wait can still trigger a change.", 2},
    {"Read a trend", "A higher line means more cars were stopped.",
     "Open Trends. Look at how the line changes after a green light.",
     "The history holds up to 120 samples, one per simulated second.", 10},
    {"Explain it", "Cars line up, the lights take turns and we count each pass.",
     "Choose Go there to open the six-part Talk or try Viva practice.",
     "More opens the route search, activity log and data structures lab.", 14}};
static void text_at(App *a, int x, int y, int size, const char *s, Color col) {
    DrawTextEx(size >= 19 ? a->bold : a->font, s, PT(x, y), size * 1.11f, 0, col);
}
static bool press(App *a, int x, int y, int w, const char *s, bool selected) {
    Rectangle r = {(float)x, (float)y, (float)w, 28};
    bool hot = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRounded(r, .18f, 5,
                         hot        ? RGB(0x305274)
                         : selected ? RGB(0x1e5078)
                                    : RGB(0x203447));
    int size = 15;
    float width = MeasureTextEx(a->font, s, size * 1.11f, 0).x;
    text_at(a, x + (int)((w - width) / 2), y + 5, size, s, RAYWHITE);
    return hot && left_press();
}
static void choose_step(App *a, int step) {
    int n = (int)(sizeof lessons / sizeof lessons[0]);
    a->learnStep = (step + n) % n;
}
static const char *detail(const char *fn) {
    if (!strcmp(fn, "route"))
        return "Road graph / route() / Dijkstra with a binary heap";
    if (!strcmp(fn, "enqueue") || !strcmp(fn, "dequeue"))
        return "FIFO queue / enqueue() or dequeue() / O(1) at ends";
    if (!strcmp(fn, "push") || !strcmp(fn, "pop"))
        return "Configuration stack / push() or pop() / O(1) at top";
    if (!strcmp(fn, "add") || !strcmp(fn, "drop"))
        return "Registry / list, BST and hash / O(n) worst case";
    return "Simulation event / inspect its recorded values below";
}
static const char *describe(const Operation *o) {
    if (!strcmp(o->fn, "enqueue"))
        return F("Car %d joined a lane. It now has %d car%s.", o->id, o->after,
                 o->after == 1 ? "" : "s");
    if (!strcmp(o->fn, "dequeue"))
        return F("Car %d left the front of a line. Cars left in that lane: %d.", o->id, o->after);
    if (!strcmp(o->fn, "add"))
        return F("Car %d joined the demo.", o->id);
    if (!strcmp(o->fn, "drop"))
        return F("Car %d left the demo.", o->id);
    if (!strcmp(o->fn, "push"))
        return "A setting changed. You can undo this edit.";
    if (!strcmp(o->fn, "pop"))
        return "The previous setting was restored.";
    return o->msg;
}
Rectangle learning_bounds(const App *a) {
    bool tour = a->learnMode == 1;
    int w = GetScreenWidth() - 100;
    if (tour && a->page && a->page != 11)
        w -= 336;
    return (Rectangle){85, GetScreenHeight() - 254, w, tour && !a->page ? 136 : 246};
}
static void go_there(App *a, int page) {
    a->present = page == 14;
    a->page = a->present ? 0 : page;
    if (a->present) {
        a->learnMode = 0;
        a->slide = 0;
        a->slideTime = 0;
        a->source = false;
    }
}
void learning_ui(App *a) {
    Rectangle bounds = learning_bounds(a);
    int x = bounds.x, y = bounds.y, panel = bounds.width;
    City *c = a->c;
    DrawRectangleRec(bounds, (Color){10, 19, 29, 250});
    DrawRectangleLinesEx(bounds, 1, RGB(0x486479));
    if (a->learnMode == 1) {
        Lesson l = lessons[a->learnStep];
        int gap = rail_gap(a);
        DrawRectangleLinesEx((Rectangle){5, 70 + rail_index(a, l.page) * gap, 64, gap - 4}, 3,
                             RGB(0x6abbfa));
        text_at(a, x + 18, y + 12, 20,
                F("LEARN ASTRA    %d / %d    %s", a->learnStep + 1,
                  (int)(sizeof lessons / sizeof lessons[0]), l.title),
                RAYWHITE);
        text_at(a, x + 18, y + 43, 17, l.simple, RAYWHITE);
        text_at(a, x + 18, y + 70, 16, l.action, RGB(0x69c5ff));
        if (!a->page) {
            int right = x + panel - 365;
            if (a->learnTechnical)
                text_at(a, x + 18, y + 99, 15, l.technical, RGB(0xa9bdca));
            else
                text_at(a, x + 18, y + 99, 15, "Use the blue outline to find the next control.",
                        RGB(0xa9bdca));
            if (press(a, right, y + 13, 104, "Previous", false))
                choose_step(a, a->learnStep - 1);
            if (press(a, right + 112, y + 13, 104, "Next", true))
                choose_step(a, a->learnStep + 1);
            if (press(a, right + 224, y + 13, 123, "Go there", false))
                go_there(a, l.page);
            if (press(a, right, y + 54, 104, "Restart", false))
                choose_step(a, 0);
            if (press(a, right + 112, y + 54, 104, "Skip", false))
                choose_step(a, a->learnStep + 1);
            if (press(a, right + 224, y + 54, 123, "Exit", false))
                a->learnMode = 0;
            if (press(a, right, y + 95, 104, "Live events", false)) {
                a->learnMode = 2;
                a->learnFollow = true;
            }
            if (press(a, right + 112, y + 95, 104, "Viva practice", false))
                a->learnMode = 3;
            if (press(a, right + 224, y + 95, 123, a->learnTechnical ? "Technical" : "Simple",
                      a->learnTechnical))
                a->learnTechnical = !a->learnTechnical;
            return;
        }
        text_at(a, x + 18, y + 97, 16,
                a->learnTechnical ? l.technical : "The blue outline shows where to go.",
                RGB(0xa9bdca));
        if (press(a, x + 18, y + 132, 100, "Previous", false))
            choose_step(a, a->learnStep - 1);
        if (press(a, x + 126, y + 132, 100, "Next", true))
            choose_step(a, a->learnStep + 1);
        if (press(a, x + 234, y + 132, 105, "Go there", false))
            go_there(a, l.page);
        if (press(a, x + 347, y + 132, 100, "Restart", false))
            choose_step(a, 0);
        if (press(a, x + 455, y + 132, 100, "Skip", false))
            choose_step(a, a->learnStep + 1);
    } else if (a->learnMode == 2) {
        int total = c->logged < LOG ? c->logged : LOG;
        if (a->learnReplay && a->frame % 35 == 0) {
            if (a->learnEvent > 0)
                a->learnEvent--;
            else
                a->learnReplay = false;
        }
        if (a->learnFollow)
            a->learnEvent = 0;
        a->learnEvent = (int)Clamp(a->learnEvent, 0, total ? total - 1 : 0);
        text_at(a, x + 18, y + 12, 20, "Live events", RAYWHITE);
        if (total) {
            Operation *o = &c->log[(c->logged - 1 - a->learnEvent) % LOG];
            if (a->learnTechnical) {
                text_at(a, x + 18, y + 45, 17,
                        F("Tick %d   /   %s   /   ID %d", o->time, o->fn, o->id), RGB(0x69c5ff));
                text_at(a, x + 18, y + 72, 17, o->msg, RAYWHITE);
                text_at(a, x + 18, y + 99, 15, detail(o->fn), RGB(0xa9bdca));
                text_at(a, x + 570, y + 45, 16, F("Recorded values %d  >  %d", o->before, o->after),
                        RGB(0x4ce2b0));
            } else {
                text_at(a, x + 18, y + 47, 17, F("%.1f seconds into the demo", o->time * .1),
                        RGB(0x69c5ff));
                text_at(a, x + 18, y + 80, 18, describe(o), RAYWHITE);
            }
        } else
            text_at(a, x + 18, y + 53, 17, "No operations have been recorded yet.", RAYWHITE);
        if (press(a, x + 18, y + 132, 100, "Previous", false)) {
            a->learnFollow = false;
            a->learnEvent++;
        }
        if (press(a, x + 126, y + 132, 100, "Next", false)) {
            a->learnFollow = false;
            if (a->learnEvent)
                a->learnEvent--;
        }
        if (press(a, x + 234, y + 132, 105, a->learnFollow ? "Following" : "Follow live",
                  a->learnFollow))
            a->learnFollow = !a->learnFollow;
        if (press(a, x + 347, y + 132, 100, a->paused ? "Resume" : "Pause", false))
            a->paused = !a->paused;
        if (press(a, x + 455, y + 132, 100, "Step tick", false)) {
            a->paused = true;
            step(c);
        }
        if (press(a, x + 563, y + 132, 100, a->learnReplay ? "Stop" : "Replay log",
                  a->learnReplay)) {
            a->learnFollow = false;
            a->learnReplay = !a->learnReplay;
            if (a->learnReplay && !a->learnEvent)
                a->learnEvent = total ? total - 1 : 0;
        }
    } else {
        int count = (int)(sizeof questions / sizeof questions[0]);
        const Question *q = &questions[a->quizIndex];
        text_at(a, x + 18, y + 12, 20, F("VIVA PRACTICE    /    %d of %d", a->quizIndex + 1, count),
                RAYWHITE);
        text_at(a, x + 18, y + 48, 18, q->question, RAYWHITE);
        if (a->quizAnswer) {
            bool right = (a->quizAnswer == 1) == q->answer;
            text_at(a, x + 18, y + 80, 16,
                    right ? "Correct" : "Try again or review the explanation.",
                    right ? RGB(0x4ce2b0) : RGB(0xffa472));
            text_at(a, x + 18, y + 105, 15, q->explanation, RGB(0xa9bdca));
        } else
            text_at(a, x + 18, y + 90, 16, "Choose True or False. Your answer is checked locally.",
                    RGB(0xa9bdca));
        if (press(a, x + 18, y + 132, 100, "True", false))
            a->quizAnswer = 1;
        if (press(a, x + 126, y + 132, 100, "False", false))
            a->quizAnswer = 2;
        if (press(a, x + 234, y + 132, 105, "Previous", false)) {
            a->quizIndex = (a->quizIndex + count - 1) % count;
            a->quizAnswer = 0;
        }
        if (press(a, x + 347, y + 132, 100, "Next", true)) {
            a->quizIndex = (a->quizIndex + 1) % count;
            a->quizAnswer = 0;
        }
        if (press(a, x + 455, y + 132, 100, "Restart", false)) {
            a->quizIndex = 0;
            a->quizAnswer = 0;
        }
    }
    int by = y + 195;
    if (press(a, x + 18, by, 110, "Guided tour", a->learnMode == 1))
        a->learnMode = 1;
    if (press(a, x + 136, by, 110, "Live events", a->learnMode == 2)) {
        a->learnMode = 2;
        a->learnFollow = true;
    }
    if (press(a, x + 254, by, 110, "Viva practice", a->learnMode == 3))
        a->learnMode = 3;
    if (press(a, x + 372, by, 125, a->learnTechnical ? "Technical" : "Simple", a->learnTechnical))
        a->learnTechnical = !a->learnTechnical;
    if (press(a, x + 505, by, 95, "Exit", false))
        a->learnMode = 0;
    if (panel >= 990)
        text_at(a, x + 620, by + 6, 14, "G closes Learn. Replay only shows past events.",
                RGB(0xa9bdca));
}
