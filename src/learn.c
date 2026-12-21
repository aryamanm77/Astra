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
    int page, rail;
} Lesson;
static const Lesson lessons[] = {
    {"Welcome to ASTRA", "This fictional city shows traffic and emergency decisions.",
     "Watch vehicles, signals and the counts below.",
     "City state is held in C. step() advances 100 ms.", 0, 0},
    {"Pause and step", "Pause freezes the city so you can inspect it.",
     "Click Pause at the top, then Step to move one tick.",
     "The Space key toggles pause. Step calls step(City *).", 0, 0},
    {"Traffic signals", "A signal chooses which direction may move.",
     "Click Traffic on the left and inspect a junction.",
     "signals() uses lane pressure, waiting time and phase rules.", 2, 2},
    {"Emergency response", "A reported incident waits for a suitable unit.",
     "Open Rescue, choose a junction and report an incident.",
     "report() inserts a severity key into the pending binary heap.", 3, 3},
    {"Hospitals", "A patient needs an available bed at a reachable hospital.",
     "Open Hospitals from an inspector and inspect bed counts.",
     "dispatch() reserves a bed before transporting the patient.", 4, 3},
    {"Routes", "A route compares roads and chooses a reachable path.",
     "Open Route, set endpoints and try closing a road.",
     "route() uses Dijkstra with nonnegative dynamic edge costs.", 7, 4},
    {"Trends", "The chart shows counts produced by this simulation.",
     "Open Trends and inspect road occupancy and completed trips.",
     "measure() samples the active fleet and stores bounded histories.", 10, 5},
    {"Data structures", "The laboratory exposes the containers used by the city.",
     "Open DSA, select a tab and try the practice copy.",
     "Arrays, FIFO, heap, list, stack, BST and graph are implemented in C.", 11, 6},
    {"Presentation", "Talk gives a guided overview of the project.",
     "Open Talk or press P. Use Run demonstration to try a scenario.",
     "The presentation uses the same City state and C functions.", 0, 9},
    {"What to remember", "This is a teaching model of a fictional district.",
     "Use Live events or Viva below to continue learning.",
     "The lane, movement, sensors and incident models are simplified.", 0, 0}};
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
    if (!strcmp(fn, "offer"))
        return "Pending heap / report() / O(log n) insertion";
    if (!strcmp(fn, "extract"))
        return "Pending heap / allocate_units() / O(log n) extraction";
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
static const char *why(const char *fn) {
    if (!strcmp(fn, "offer"))
        return "Why: rank a new incident by severity. Next: seek an available unit.";
    if (!strcmp(fn, "extract"))
        return "Why: a compatible reachable unit was selected. Next: travel to the scene.";
    if (!strcmp(fn, "route"))
        return "Why: select or update a route. Next: follow open roads when possible.";
    if (!strcmp(fn, "dispatch"))
        return "Why: the unit reached a service stage. Next: continue the case or release it.";
    if (!strcmp(fn, "resolve"))
        return "Why: service finished. Next: the unit can become available again.";
    if (!strcmp(fn, "enqueue"))
        return "Why: preserve the order of arrivals. Next: the front item may leave.";
    if (!strcmp(fn, "dequeue"))
        return "Why: the front item was served. Next: remaining items keep their order.";
    return "The recorded operation updates part of the simulated city.";
}
void learning_ui(App *a) {
    int w = GetScreenWidth(), h = GetScreenHeight(), x = 85, y = h - 254, panel = w - 100;
    City *c = a->c;
    DrawRectangle(x, y, panel, 246, (Color){10, 19, 29, 250});
    DrawRectangleLinesEx((Rectangle){(float)x, (float)y, (float)panel, 246}, 1, RGB(0x486479));
    if (a->learnMode == 1) {
        Lesson l = lessons[a->learnStep];
        int gap = (h - 76) / 11;
        DrawRectangleLinesEx((Rectangle){5, 70 + l.rail * gap, 64, gap - 4}, 3, RGB(0x6abbfa));
        text_at(a, x + 18, y + 12, 20,
                F("LEARN ASTRA    %d / %d    %s", a->learnStep + 1,
                  (int)(sizeof lessons / sizeof lessons[0]), l.title),
                RAYWHITE);
        text_at(a, x + 18, y + 43, 17, l.simple, RAYWHITE);
        text_at(a, x + 18, y + 70, 16, l.action, RGB(0x69c5ff));
        text_at(a, x + 18, y + 97, 16,
                a->learnTechnical ? l.technical
                                  : "Blue outline marks the relevant navigation button. The city "
                                    "remains interactive.",
                RGB(0xa9bdca));
        if (press(a, x + 18, y + 132, 100, "Previous", false))
            choose_step(a, a->learnStep - 1);
        if (press(a, x + 126, y + 132, 100, "Next", true))
            choose_step(a, a->learnStep + 1);
        if (press(a, x + 234, y + 132, 105, "Go there", false)) {
            a->present = false;
            a->page = l.page;
            if (l.rail == 9) {
                a->present = true;
                a->page = 0;
            }
        }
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
        text_at(a, x + 18, y + 12, 20, "LIVE EVENTS    /    recorded engine operations", RAYWHITE);
        if (total) {
            Operation *o = &c->log[(c->logged - 1 - a->learnEvent) % LOG];
            text_at(a, x + 18, y + 45, 17, F("Tick %d   /   %s   /   ID %d", o->time, o->fn, o->id),
                    RGB(0x69c5ff));
            text_at(a, x + 18, y + 72, 17, o->msg, RAYWHITE);
            text_at(a, x + 18, y + 99, 15, a->learnTechnical ? detail(o->fn) : why(o->fn),
                    RGB(0xa9bdca));
            text_at(a, x + 570, y + 45, 16, F("Recorded values %d  >  %d", o->before, o->after),
                    RGB(0x4ce2b0));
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
        if (total && press(a, x + 671, y + 132, 110, "Find case", false)) {
            Operation *o = &c->log[(c->logged - 1 - a->learnEvent) % LOG];
            bool isCase = !strcmp(o->fn, "offer") || !strcmp(o->fn, "extract") ||
                          !strcmp(o->fn, "dispatch") || !strcmp(o->fn, "resolve");
            int found = -1;
            if (isCase)
                for (int i = 0; i < CASES; i++)
                    if (c->cases[i].id == o->id && c->cases[i].state) {
                        found = i;
                        break;
                    }
            if (found >= 0) {
                a->incident = found;
                a->page = 3;
                a->present = false;
                focus(a, c->cases[found].node);
            } else
                info(a, "No current incident linked to this record");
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
    text_at(a, x + 620, by + 6, 14, "G closes Learn. Live events do not rewind the city.",
            RGB(0xa9bdca));
}
