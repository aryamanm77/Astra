#include "view.h"
#include "rlgl.h"
#include <math.h>
static Vector3 lane(Vector3 u, Vector3 dir, float t) {
    return Vector3Add(u, V(dir.x * t - dir.z * 2, 0, dir.z * t + dir.x * 2));
}
Vector3 vehicle_pos(const City *c, int p, float t, float *angle) {
    Vehicle v = c->car[p];
    Vector3 a = node_pos(v.node);
    if (angle)
        *angle = 0;
    if (v.e < 0)
        return Vector3Add(a, V(6, .04f, 15 + (p % 4) * 7));
    Vector3 d = Vector3Scale(Vector3Subtract(node_pos(c->g.e[v.e].b), a), .01f);
    float s = v.pos + t * v.speed * .1f;
    Vector3 result = lane(a, d, s);
    if (v.from != v.node && s < 14) {
        Vector3 prev = Vector3Scale(Vector3Subtract(a, node_pos(v.from)), .01f);
        Vector3 u = lane(a, prev, -14), end = lane(a, d, 14);
        Vector3 mid = Vector3Scale(Vector3Add(lane(a, d, 0), lane(a, prev, 0)), .5f);
        float k = s / 14;
        Vector3 l = Vector3Lerp(u, mid, k), r = Vector3Lerp(mid, end, k);
        result = Vector3Lerp(l, r, k);
        d = Vector3Subtract(r, l);
    }
    if (angle)
        *angle = -atan2f(d.z, d.x) * RAD2DEG;
    return result;
}
static void panel(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col) {
    rlBegin(RL_QUADS);
    rlColor4ub(col.r, col.g, col.b, col.a);
    rlVertex3f(a.x, a.y, a.z);
    rlVertex3f(b.x, b.y, b.z);
    rlVertex3f(c.x, c.y, c.z);
    rlVertex3f(d.x, d.y, d.z);
    rlEnd();
}
static void auto_model(const Vehicle *v, int id, int tick, bool night, bool detail) {
    Color colors[] = {RGB(0xc6ccd1), RGB(0x216b91), RGB(0x364456), RGB(0xd8d6cf), RGB(0xa73f31),
                      RGB(0x657889), RGB(0xe1dfd6), RGB(0x354a4d), RGB(0xe2aa45), RGB(0x222d3b)};
    Color tire = RGB(0x1b2126), glass = RGB(0x243b4b);
    int k = v->kind;
    bool bus = k == BUS, heavy = bus || k == TRUCK || k == ENGINE || k == AMBULANCE;
    Color c = k == ENGINE      ? RGB(0xe14235)
              : bus            ? RGB(0xdc8d2b)
              : k >= AMBULANCE ? RAYWHITE
                               : colors[id % 10];
    float l = bus                         ? 9
              : k == TRUCK || k == ENGINE ? 6.9f
              : k == AMBULANCE            ? 5.5f
              : k == BIKE                 ? 2.3f
              : k == HATCH                ? 3.9f
                                          : 4.65f,
          w = heavy       ? 2.35f
              : k == BIKE ? .75f
                          : 1.88f,
          h = heavy      ? 2.85f
              : k == SUV ? 1.84f
                         : 1.53f;
    DrawCube(V(-.25f, .068f, .28f), l + .7f, .03f, w + .45f, (Color){20, 26, 38, 145});
    DrawCube(V(0, .52f, 0), l, .65f, w, c);
    DrawCube(V(0, .31f, 0), l + .07f, .18f, w + .04f, tire);
    float rear = -l * (heavy                    ? .49f
                       : k == SUV || k == HATCH ? .43f
                                                : .37f),
          front = l * (heavy ? .48f : .29f), r = rear + (heavy ? .12f : .63f),
          f = front - (heavy ? .22f : .81f);
    float z = w * .49f, t = w * .43f;
    for (int s = -1; s <= 1; s += 2) {
        panel(V(rear, .83f, z * s), V(front, .83f, z * s), V(f, h, t * s), V(r, h, t * s), glass);
        DrawCube(V((r + f) / 2, h - .04f, 0), f - r, .13f, w * .89f, c);
        DrawCube(V(-.3f, h * .5f + .38f, s * w * .469f), .12f, h - .84f, .13f, c);
        if (bus || k == ENGINE) {
            for (int col = -3; col < 4; col++)
                DrawCube(V(col * l / 8, 2.1f, w * .495f * s), .09f, 1.3f, .07f, c);
        }
        if (heavy) {
            DrawCube(V(-.67f, 1.17f, s * w * .48f), l - 1.6f, .85f, .14f, c);
            if (k == AMBULANCE || k == ENGINE || k == POLICE)
                DrawCube(V(-.6f, 1.28f, s * w * .52f), l - 1.55f, .24f, .06f,
                         k == ENGINE ? WHITE : RED);
        }
        if (detail)
            for (int m = -1; m <= 1; m += 2) {
                float x = l * .315f * m;
                Vector3 u = V(x, .37f, s * w * .47f);
                DrawCylinderEx(u, V(x, .37f, s * w * .54f), .366f, .366f, 10, tire);
                DrawCylinderEx(V(x, .37f, s * w * .54f), V(x, .37f, s * w * .55f), .19f, .19f, 8,
                               LIGHTGRAY);
            }
        DrawCube(V(l * .5f, .68f, w * .32f * s), .09f, .18f, w * .25f,
                 night ? RGB(0xffefba) : WHITE);
        DrawCube(V(-l * .5f, .68f, w * .32f * s), .09f, .2f, w * .24f, v->speed < 1 ? RED : MAROON);
    }
    panel(V(front, .84f, -z), V(front, .84f, z), V(f, h, t), V(f, h, -t), RGB(0x456378));
    panel(V(rear, .84f, -z), V(rear, .84f, z), V(r, h, t), V(r, h, -t), glass);
    if (k == AMBULANCE) {
        DrawCube(V(-1, h + .04f, 0), 1, .09f, .35f, RED);
        DrawCube(V(-1, h + .05f, 0), .35f, .1f, 1, RED);
    }
    if (v->incident) {
        DrawCube(V(.5f, h + .12f, 0), .42f, .23f, w * .82f, tick % 6 < 3 ? RED : SKYBLUE);
    }
    if (night)
        panel(V(l / 2, .11f, -.6f), V(l / 2, .11f, .6f), V(l / 2 + 6, .11f, 1.9f),
              V(l / 2 + 6, .11f, -1.9f), (Color){251, 229, 161, 65});
}
static void path_draw(const Array *path, Color color) {
    for (int i = 1; i < path->n; i++) {
        Vector3 u = node_pos(path->v[i - 1]), v = node_pos(path->v[i]);
        u.y = v.y = .17f;
        DrawCylinderEx(u, v, .27f, .27f, 5, color);
        Vector3 d = Vector3Normalize(Vector3Subtract(v, u));
        for (int j = 0; j < 5; j++) {
            Vector3 p = Vector3Lerp(u, v, .1f + j * .2f);
            for (int k = -1; k <= 1; k += 2)
                DrawCylinderEx(p, Vector3Add(p, V(-d.x * 2 + k * d.z, .02f, -d.z * 2 - k * d.x)),
                               .18f, .18f, 5, color);
        }
    }
}
// Display the same next hop that traffic() would use at the stop line.
static void movement_arrows(const City *c, int node) {
    Vector3 center = node_pos(node);
    center.y = .25f;
    for (int i = 0; i < E; i++) {
        const Road *e = c->g.e + i;
        if (e->b != node || !e->lane.n)
            continue;
        const Vehicle *v = &c->car[item(&e->lane, 0)];
        if (v->pos < 43)
            continue;
        Array path;
        route(&c->g, node, v->dest, false, &path, NULL);
        Vector3 in = Vector3Scale(Vector3Subtract(node_pos(node), node_pos(e->a)), .01f);
        Vector3 out =
            path.n < 2 ? in
                       : Vector3Scale(Vector3Subtract(node_pos(path.v[1]), node_pos(node)), .01f);
        bool go = c->light[node].phase == GO && c->light[node].axis == (e->a / 5 != node / 5);
        Color col = go ? RGB(0x38eb96) : RGB(0xff6361);
        Vector3 start = lane(center, in, -9), end = lane(center, out, path.n < 2 ? 0 : 9),
                prev = start;
        Vector3 mid = Vector3Scale(Vector3Add(lane(center, in, 0), lane(center, out, 0)), .5f);
        for (int j = 1; j <= 10; j++) {
            float k = .1f * j;
            Vector3 p = Vector3Lerp(Vector3Lerp(start, mid, k), Vector3Lerp(mid, end, k), k);
            DrawCylinderEx(prev, p, .127f, .127f, 5, col);
            prev = p;
        }
        for (int s = -1; s <= 1; s += 2)
            DrawCylinderEx(end,
                           Vector3Add(end, V(-out.x * 1.2f + out.z * .68f * s, 0,
                                             -out.z * 1.2f - out.x * .68f * s)),
                           .15f, .15f, 6, col);
    }
}
// A box is invisible if all eight corners lie outside a common clip plane.
// This conservative test works for both perspective and orthographic cameras.
static bool outside(BoundingBox box, Matrix vp) {
    int common = 63;
    for (int i = 0; i < 8 && common; i++) {
        float x = (i & 1) ? box.max.x : box.min.x;
        float y = (i & 2) ? box.max.y : box.min.y;
        float z = (i & 4) ? box.max.z : box.min.z;
        Vector3 p = Vector3Transform(V(x, y, z), vp);
        float w = x * vp.m3 + y * vp.m7 + z * vp.m11 + vp.m15;
        common &= (p.x < -w) | ((p.x > w) << 1) | ((p.y < -w) << 2) | ((p.y > w) << 3) |
                  ((p.z < -w) << 4) | ((p.z > w) << 5);
    }
    return common != 0;
}
void render(App *a) {
    City *c = a->c;
    World *w = &a->world;
    int hr = hour(c);
    bool night = hr < 6 || hr >= 20;
    float day = night ? .06f : hr == 6 || hr == 19 ? .52f : 1.f;
    Vector4 sky = {day, (float)c->weather, a->orbit.mode == 1 ? .91f : 0,
                   hr == 6 || hr >= 17 ? 0.f : 1.f};
    if (w->lit)
        SetShaderValue(w->shader, w->loc, &sky, SHADER_UNIFORM_VEC4);
    ClearBackground(night ? RGB(0x101e31) : RGB(0xb9cfdc));
    BeginMode3D(a->camera);
    Matrix vp = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
    rlDisableBackfaceCulling();
    w->visible = 0;
    float radius = 54 + a->quality * 10 + a->orbit.dist * .86f;
    for (int i = 0; i < 36 + N; i++) {
        Batch *b = i < N ? w->roads + i : w->blocks + i - N;
        if (Vector3Distance(b->center, a->camera.target) > radius || outside(b->bounds, vp))
            continue;
        if (i >= N && a->orbit.dist < 135 && a->orbit.pitch < 1.18f) {
            Vector3 mid = Vector3Lerp(a->camera.target, a->camera.position, .52f);
            if (fabsf(b->center.x - mid.x) < 38 && fabsf(b->center.z - mid.z) < 38 &&
                Vector3Distance(b->center, a->camera.target) > 42)
                continue;
        }
        DrawMesh(b->mesh, w->mat, MatrixIdentity());
        w->visible += b->mesh.triangleCount;
    }
    if (a->page == 0 && a->overlay)
        movement_arrows(c, a->node);
    for (int i = 0; i < N; i++) {
        Vector3 u = node_pos(i);
        Signal *s = c->light + i;
        if (Vector3Distance(u, a->camera.target) > radius * .68f)
            continue;
        for (int j = -1; j <= 1; j += 2)
            for (int k = -1; k <= 1; k += 2) {
                bool active = (j == k) == s->axis;
                Color lamp = active && s->phase == GO      ? RGB(0x23ee90)
                             : active && s->phase == AMBER ? ORANGE
                                                           : RGB(0xff4733);
                DrawCube(Vector3Add(u, V(j * 8.6f, lamp.g > 200 ? 3.83f : 4.82f, k * 8.6f)), .62f,
                         .32f, .62f, lamp);
                if (a->quality > 0 && j == 1)
                    panel(Vector3Add(u, V(j * 14, .32f, k * 13)),
                          Vector3Add(u, V(j * 43, .32f, k * 13)),
                          Vector3Add(u, V(j * 43 - 11, .32f, k * 13 + 6)),
                          Vector3Add(u, V(j * 14 - 11, .32f, k * 13 + 6)), (Color){12, 23, 43, 88});
                if (night)
                    DrawCylinderEx(Vector3Add(u, V(j * 6.6f, .04f, k * 25)),
                                   Vector3Add(u, V(j * 6.6f, .08f, k * 25)), 4, 4, 12,
                                   (Color){255, 194, 93, 34});
            }
    }
    for (int i = 0; i < E; i++)
        if (c->g.e[i].closed) {
            Road *e = &c->g.e[i];
            Vector3 p = Vector3Lerp(node_pos(e->a), node_pos(e->b), .17f);
            DrawCube(V(p.x, .6f, p.z), e->a / 5 == e->b / 5 ? .6f : 7, 1,
                     e->a / 5 == e->b / 5 ? 7 : .6f, ORANGE);
        }
    if (a->page == 7 || a->page == 11) {
        Array path;
        route(&c->g, a->origin, a->dest, a->distance, &path, NULL);
        path_draw(&path, RGB(0x09d5ff));
    }
    EACH(p, c) {
        Vehicle *v = c->car + p;
        float ang;
        Vector3 pos = vehicle_pos(c, p, a->alpha, &ang);
        float distance = Vector3Distance(pos, a->camera.position);
        if (distance > radius + 70)
            continue;
        if ((a->overlay && v->incident) || a->vehicle == c->fleet.at[p].id) {
            Array path;
            int u = v->e < 0 ? v->node : c->g.e[v->e].b;
            route(&c->g, u, v->dest, false, &path, NULL);
            if (v->e >= 0)
                insert(&path, 0, v->node);
            path_draw(&path, v->kind == ENGINE ? RGB(0xff644f) : RGB(0x30cafa));
        }
        rlPushMatrix();
        rlTranslatef(pos.x, pos.y, pos.z);
        rlRotatef(ang, 0, 1, 0);
        auto_model(v, c->fleet.at[p].id, c->tick, night, distance < 90 + 15 * a->quality);
        rlPopMatrix();
    }
    for (int i = 0; i < PEOPLE; i++) {
        Person p = c->people[i];
        Vector3 pos = node_pos(p.node);
        if (p.next >= 0) {
            Vector3 d = Vector3Scale(Vector3Subtract(node_pos(p.next), pos), .01f);
            pos = lane(pos, d, p.pos - 9);
            pos.x -= d.z * 7.3f;
            pos.z += d.x * 7.3f;
        } else
            pos = Vector3Add(pos, V(p.side ? 9.5f : -9.5f, 0, 9 + i % 5));
        if (Vector3Distance(pos, a->camera.position) > radius * .8f)
            continue;
        DrawCube(Vector3Add(pos, V(0, 1.22f, 0)), .47f, .72f, .33f,
                 p.evac  ? ORANGE
                 : i % 2 ? DARKBLUE
                         : MAROON);
        DrawCube(Vector3Add(pos, V(0, 1.79f, 0)), .31f, .36f, .31f, BEIGE);
        for (int k = -1; k <= 1; k += 2)
            DrawCube(
                Vector3Add(pos, V(.13f * k, .52f, p.next < 0 ? 0 : .14f * sinf(c->tick * .6f) * k)),
                .18f, .74f, .22f, DARKGRAY);
    }
    for (int i = 0; i < CASES; i++) {
        Incident x = c->cases[i];
        if (!x.state || x.state == DONE)
            continue;
        Vector3 u = node_pos(x.node);
        DrawCircle3D(Vector3Add(u, V(0, .2f, 0)), 6, V(1, 0, 0), 90, RED);
        if (x.type == FLOOD)
            DrawCylinderEx(u, Vector3Add(u, V(0, .15f, 0)), 13, 13, 24, (Color){30, 138, 214, 143});
        if (x.type == FIRE)
            for (int j = 0; j < 65; j++) {
                float t = ((c->tick + 7 * j) % 62) / 62.f;
                DrawSphereEx(
                    Vector3Add(u, V(-11 + sinf(j * 8.f) * 2 + t * 4, 1 + t * (12 + x.heat * .13f),
                                    -11 + cosf(j * 4.f) * 2)),
                    .48f + 1.92f * t, 6, 8,
                    t < .23f ? (Color){255, (unsigned char)(210 - 530 * t), 26, 161}
                             : (Color){56, 57, 62, (unsigned char)(113 - 99 * t)});
            }
    }
    rlEnableBackfaceCulling();
    EndMode3D();
    if (c->weather == 3)
        for (int i = 0; i < 80 * (1 + a->quality); i++) {
            int x = i * 317 % rlGetFramebufferWidth(),
                y = (i * 673 + c->tick * 19) % rlGetFramebufferHeight();
            DrawLine(x, y, x - 3, y + 16, (Color){190, 222, 251, 95});
        }
}
