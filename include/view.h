#ifndef VIEW_H
#define VIEW_H
#include "city.h"
#include "raylib.h"
#include "raymath.h"
#define V(x, y, z)                                                                                 \
    (Vector3) {                                                                                    \
        (x), (y), (z)                                                                              \
    }
#define PT(x, y)                                                                                   \
    (Vector2) {                                                                                    \
        (x), (y)                                                                                   \
    }
#define RGB(hex) CLITERAL(Color){((hex) >> 16) & 255, ((hex) >> 8) & 255, (hex) & 255, 255}
#define F TextFormat
typedef struct {
    Mesh mesh;
    BoundingBox bounds;
    Vector3 center;
    int n, capacity;
} Batch;
typedef struct {
    RenderTexture2D target;
    Matrix vp;
    Vector3 focus, light;
    float span;
    bool valid;
} Shadow;
typedef struct {
    RenderTexture2D layer, wet;
    Shader composite;
    Camera view;
    int key[7], depthLoc, rateLoc, hits, misses;
    bool ready, supported, hdr, allowHDR, moving;
    int hdrLoc;
} Backdrop;
typedef struct {
    Batch roads[N], blocks[36], cars[2][RESCUE + 1];
    Backdrop background;
    Material mat, depth;
    Shader shader, motion;
    int motionLoc[3];
    Shadow shadows[2];
    Texture2D detail, reflection, smoke;
    int triangles, visible, softness, dynamic, draws;
    int loc[12];
    Vector3 sun;
    unsigned long long hidden;
    float daylight;
    bool lit, mapped;
} World;
typedef struct {
    Vector3 target;
    float yaw, pitch, dist;
    int mode;
} Orbit;
typedef struct {
    RenderTexture2D target;
    int mode, frames;
    float seconds;
    bool scaled, failed;
} Resolution;
typedef struct {
    City *c, *practice;
    Resolution resolution;
    World world;
    Camera camera;
    Orbit orbit, bookmark;
    Font font, bold;
    int page, node, road, vehicle, origin, dest, quality, seed, speed, slide, lab, op, filter,
        sorter, entry, frame, scroll, codeLine;
    bool more, paused, overlay, hidden, reduced, sandbox, distance, search, present, source,
        playing, notes;
    float alpha, elapsed, ms, notice, slideTime, sensitivity, meanFrame;
    char message[108], query[10];
    Array values;
    SortTrace sorting;
    int check;
    int learnMode, learnStep, learnEvent, quizIndex, quizAnswer, learnLastLog;
    bool learnTechnical, learnFollow, learnReplay;
} App;
static inline Vector3 node_pos(int n) {
    return V((n % 5 - 2) * 100, 0, (n / 5 - 2) * 100);
}
static inline int hour(const City *c) {
    return (c->hour + c->tick / 36000) % 24;
}
Vector3 vehicle_pos(const City *c, int p, float t, float *angle);
void build_world(World *w, const City *c);
void unload_world(World *w);
void render(App *a);
enum { SLIDE_COUNT = 6 };
int rail_index(const App *a, int page);
int rail_gap(const App *a);
void ui(App *a);
Rectangle learning_bounds(const App *a);
void learning_ui(App *a);
void suppress_ui_input(bool value);
void bind_input(void);
bool can_scale(void);
void clear_input(void);
bool left_press(void);
bool key_press(int key);
void focus(App *a, int n);
void info(App *a, const char *s);
void reset(App *a, int preset);
#endif
