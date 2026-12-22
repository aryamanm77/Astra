#ifndef CITY_H
#define CITY_H
#include "ds.h"
#define HZ 10
// Keep the original ten academic scenario IDs stable in saved sessions.
enum { LIGHT_TRAFFIC = 10, CLASSROOM, BUSY_TRAFFIC, PRESET_COUNT };
static inline bool classroom(int preset) {
    return preset >= LIGHT_TRAFFIC && preset < PRESET_COUNT;
}
#define PEOPLE 64
#define CASES 48
#define LOG 512
#define COMMANDS 1024
#define EACH(p, c) for (int p = (c)->fleet.head; p; p = (c)->fleet.at[p].next)
enum Kind { CAR, SUV, HATCH, TRUCK, BIKE, BUS, AMBULANCE, ENGINE, POLICE, RESCUE };
enum Event { CRASH, MEDICAL, FIRE, OBSTRUCTION, FLOOD };
enum State { EMPTY, PENDING, RESPONDING, SCENE, TRANSPORT, DONE };
enum Phase { GO, AMBER, CLEAR, WALK };
enum Action {
    SPAWN,
    DELETE_CAR,
    REPORT,
    CLOSE,
    WEIGHT,
    BEDS,
    FAIL,
    MODE,
    PERIOD,
    DENSITY,
    WEATHER,
    HOUR,
    LIMIT,
    MIX,
    UNDO,
    DISCHARGE,
    AUTO_EVENTS,
    PRIORITY
};
typedef struct {
    int kind, node, dest, e, from, incident, born, wait, hold, load;
    float pos, speed, travel;
} Vehicle;
typedef struct {
    int id, type, node, severity, state, unit, start, arrive, hospital, blocked, heat;
} Incident;
typedef struct {
    int axis, phase, age, red[2], busy, request, priority, demand[2], passed;
    char why[72];
} Signal;
typedef struct {
    int node, beds, used, reserved, admit;
    Queue waiting;
} Hospital;
typedef struct {
    int node, dest, next, side, safe, evac;
    float pos;
    bool crossing;
} Person;
typedef struct {
    bool failed;
    int values[60], samples;
} Sensor;
typedef struct {
    int time, id, before, after;
    char fn[24], msg[88];
} Operation;
typedef struct {
    int tick, op, a, b, d;
} Command;
typedef struct {
    int vehicles, queued, active, done, through, occupied, available[4], samples[120], hist[6],
        maxwait, busDelay, buses, sensors, rank[E];
    double wait;
} Metrics;
typedef struct {
    unsigned seed, rng;
    int tick, preset, nextId, seq, mode, period, density, weather, hour, limit, mix, autoEvents;
    Registry fleet;
    Vehicle car[CAP + 1];
    Graph g;
    Signal light[N];
    Sensor sensors[N];
    Heap pending;
    Incident cases[CASES];
    Hospital hosp[2];
    Queue stops[3];
    Person people[PEOPLE];
    int shelters[2], zone;
    int resolved, arrived, reroutes, passengers, admissions, flow, lastFlow;
    double response, journey;
    Metrics stats;
    Operation log[LOG];
    int logged;
    Command edits[COMMANDS], undo[CAP];
    int count;
    Array history;
} City;
extern const char *const presets[],
    *const kinds[], *const events[], *const states[], *const phases[], *const weather[];
extern const int busStop[], shelter[];
void note(City *c, const char *fn, int id, int before, int after, const char *fmt, ...);
void init(City *c, unsigned seed, int preset);
void step(City *c);
bool command(City *c, int op, int a, int b, int d);
int spawn(City *c, int kind, int node, int dest);
bool retire(City *c, int p);
void traffic(City *c);
void dispatch(City *c);
int report(City *c, int type, int node, int severity);
void people(City *c);
int stopped(const City *c);
void measure(City *c);
void costs(City *c);
bool snapshot(const City *c, const char *file);
bool restore(City *c, const char *file);
bool restore_classroom(City *c, const char *file);
bool export_results(const City *c);
#endif
