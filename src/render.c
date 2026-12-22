#include "scene.h"
#include "rlgl.h"
#include "external/glad.h"
#include <math.h>
#include <string.h>
static Vector3 lane(Vector3 u, Vector3 dir, float t) {
    return Vector3Add(u, V(dir.x * t - dir.z * 2, 0, dir.z * t + dir.x * 2));
}
Vector3 vehicle_pos(const City *c, int p, float t, float *angle) {
    Vehicle v = c->car[p];
    Vector3 a = node_pos(v.node);
    if (angle)
        *angle = 0;
    if (v.e < 0) {
        // Staged service units occupy numbered curb bays, independent of pooled handles.
        int slot = 0;
        EACH(q, c) {
            if (q == p)
                break;
            if (c->car[q].e < 0 && c->car[q].node == v.node && c->car[q].kind >= BUS)
                slot++;
        }
        int de[] = {1, 5, -1, -5};
        int first = (v.node + 2) % 4;
        for (int j = 0; j < 4; j++) {
            int n = v.node + de[(j + first) % 4];
            if (n < 0 || n >= N || edge(&c->g, v.node, n) < 0)
                continue;
            if (slot >= 3) {
                slot -= 3;
                continue;
            }
            Vector3 axis = Vector3Scale(Vector3Subtract(node_pos(n), a), .01f);
            if (angle)
                *angle = -atan2f(axis.z, axis.x) * RAD2DEG;
            return Vector3Add(lane(a, axis, 21 + slot * 11), V(-axis.z * 3.88f, 0, axis.x * 3.88f));
        }
        return Vector3Add(a, V(0, -8, 0));
    }
    Vector3 d = Vector3Scale(Vector3Subtract(node_pos(c->g.e[v.e].b), a), .01f);
    float s = fminf(85.f, v.pos + t * v.speed * .1f);
    Vector3 result = lane(a, d, s);
    if (v.from != v.node && s < 16) {
        // Tangents at both ends keep the car parallel to its incoming and outgoing lane.
        Vector3 prev = Vector3Scale(Vector3Subtract(a, node_pos(v.from)), .01f);
        Vector3 u = lane(a, prev, -15), end = lane(a, d, 16);
        float bend = Vector3DotProduct(prev, d) < -.5f ? 20.f : 11.f;
        Vector3 p1 = Vector3Add(u, Vector3Scale(prev, bend)),
                p2 = Vector3Subtract(end, Vector3Scale(d, bend));
        float k = s / 16;
        Vector3 l = Vector3Lerp(u, p1, k), m = Vector3Lerp(p1, p2, k), r = Vector3Lerp(p2, end, k);
        Vector3 q1 = Vector3Lerp(l, m, k), q2 = Vector3Lerp(m, r, k);
        result = Vector3Lerp(q1, q2, k);
        d = Vector3Subtract(q2, q1);
    }
    if (angle)
        *angle = -atan2f(d.z, d.x) * RAD2DEG;
    return result;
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
bool outside(BoundingBox box, Matrix vp) {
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
static Material moving_material(const App *a) {
    World const *w = &a->world;
    Material mat = w->mat;
    mat.shader = w->motion;
    Vector4 sun = {w->sun.x, w->sun.y, w->sun.z, 1};
    Vector4 shadow = {a->quality && w->mapped ? 1.f : 0.f, 0, 0, 0};
    SetShaderValue(mat.shader, w->motionLoc[0], &sun, SHADER_UNIFORM_VEC4);
    SetShaderValue(mat.shader, w->motionLoc[1], &shadow, SHADER_UNIFORM_VEC4);
    SetShaderValue(mat.shader, w->motionLoc[2], &a->camera.position, SHADER_UNIFORM_VEC3);
    return mat;
}
static void static_pass(App *a) {
    World *w = &a->world;
    w->visible = 0;
    Color horizon = ColorLerp(RGB(0x111f37), RGB(0xb5cfdf), w->daylight);
    ClearBackground(horizon);
    if (a->orbit.mode == 3 || a->orbit.pitch < .42f) {
        Color zenith = ColorLerp(RGB(0x060f20), RGB(0x406998), w->daylight);
        if (w->background.hdr && !w->background.moving) {
            horizon = ColorLerp(RGB(0x030812), RGB(0x9ab9cb), w->daylight);
            zenith = ColorLerp(RGB(0x010207), RGB(0x1b375f), w->daylight);
        }
        DrawRectangleGradientV(0, 0, rlGetFramebufferWidth(), rlGetFramebufferHeight() * .57f,
                               zenith, horizon);
    }
    BeginMode3D(a->camera);
    Matrix vp = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
    rlDisableBackfaceCulling();
    float radius = a->orbit.mode == 3 ? 275 : 54 + a->quality * 10 + a->orbit.dist * .86f;
    Material mat = w->background.moving ? moving_material(a) : w->mat;
    for (int i = 0; i < 36 + N; i++) {
        Batch *b = i < N ? w->roads + i : w->blocks + i - N;
        if ((w->hidden & (1ULL << i)) || Vector3Distance(b->center, a->camera.target) > radius ||
            outside(b->bounds, vp))
            continue;
        DrawMesh(b->mesh, mat, MatrixIdentity());
        w->visible += b->mesh.triangleCount;
        w->draws++;
    }
    rlEnableBackfaceCulling();
    EndMode3D();
}
static bool make_layer(RenderTexture2D *layer, int width, int height, bool hdr) {
    if (layer->id)
        UnloadRenderTexture(*layer);
    *layer = (RenderTexture2D){0};
    layer->id = rlLoadFramebuffer();
    if (!layer->id)
        return false;
    layer->texture =
        (Texture2D){rlLoadTexture(NULL, width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1), width,
                    height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    if (hdr) {
        // This project's OpenGL 2.1 rlgl backend otherwise selects unsized GL_RGBA.
        glBindTexture(GL_TEXTURE_2D, layer->texture.id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
        GLint actual = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &actual);
        glBindTexture(GL_TEXTURE_2D, 0);
        if (actual != GL_RGBA16F)
            return false;
        layer->texture.format = PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    }
    layer->depth = (Texture2D){rlLoadTextureDepth(width, height, false), width, height, 1, 19};
    rlFramebufferAttach(layer->id, layer->texture.id, RL_ATTACHMENT_COLOR_CHANNEL0,
                        RL_ATTACHMENT_TEXTURE2D, 0);
    rlFramebufferAttach(layer->id, layer->depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D,
                        0);
    bool complete = IsRenderTextureValid(*layer) && rlFramebufferComplete(layer->id);
    rlDisableFramebuffer();
    return complete;
}
// For wet streets the far shadow sampler is reused after disabling that cascade.
// An inverted camera projects the actual static elevations into the pavement.
static bool wet_pass(App *a, int width, int height) {
    World *w = &a->world;
    if (a->quality < 2 || a->c->weather != 3 || a->orbit.dist > 145)
        return false;
    RenderTexture2D *rt = &w->background.wet;
    if (!rt->id || rt->texture.width != width / 2 || rt->texture.height != height / 2) {
        if (rt->id)
            UnloadRenderTexture(*rt);
        *rt = LoadRenderTexture(width / 2, height / 2);
        if (!IsRenderTextureValid(*rt) || !rlFramebufferComplete(rt->id)) {
            if (rt->id)
                UnloadRenderTexture(*rt);
            *rt = (RenderTexture2D){0};
            return false;
        }
        SetTextureFilter(rt->texture, TEXTURE_FILTER_BILINEAR);
    }
    Camera cam = a->camera;
    cam.position.y = -cam.position.y;
    cam.target.y = -cam.target.y;
    cam.up.y = -1;
    float mode = -1;
    SetShaderValue(w->shader, w->loc[WET], &mode, SHADER_UNIFORM_FLOAT);
    w->mat.maps[6].texture = (Texture2D){0};
    BeginTextureMode(*rt);
    ClearBackground(ColorLerp(RGB(0x101f32), RGB(0x889aae), w->daylight));
    BeginMode3D(cam);
    Matrix matrix = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
    rlDisableBackfaceCulling();
    for (int i = 0; i < 36; i++) {
        Batch *b = w->blocks + i;
        if (Vector3Distance(cam.target, b->center) > 155 || outside(b->bounds, matrix))
            continue;
        DrawMesh(b->mesh, w->mat, MatrixIdentity());
        w->draws++;
    }
    rlEnableBackfaceCulling();
    EndMode3D();
    EndTextureMode();
    w->mat.maps[6].texture = rt->texture;
    SetShaderValueMatrix(w->shader, w->loc[VP1], matrix);
    mode = 1;
    SetShaderValue(w->shader, w->loc[WET], &mode, SHADER_UNIFORM_FLOAT);
    return true;
}
// Only opaque architectural surfaces can be reused. Live objects and lamps always run
// through the original depth test, including on frames where the camera is stationary.
void prepare_backdrop(App *a, int width, int height) {
    World *w = &a->world;
    Backdrop *b = &w->background;
    w->dynamic = w->draws = 0;
    bool moved = memcmp(&a->camera, &b->view, sizeof b->view) != 0;
    b->moving = moved && a->frame > 0 && a->quality < 2 && w->daylight > .99f && w->sun.y > .25f &&
                !a->c->weather && w->motion.id && w->motion.id != rlGetShaderIdDefault();
    if (b->moving) {
        b->view = a->camera;
        b->ready = false;
        return;
    }
    if (!b->supported || width <= 0 || height <= 0) {
        b->ready = false;
        return;
    }
    bool hdr = b->allowHDR && a->quality >= 4;
    if (hdr != b->hdr || width != b->layer.texture.width || height != b->layer.texture.height) {
        b->ready = false;
        b->hdr = hdr;
        b->supported = make_layer(&b->layer, width, height, hdr);
        if (!b->supported && hdr) {
            b->hdr = b->allowHDR = false;
            b->supported = make_layer(&b->layer, width, height, false);
        }
        if (b->hdr)
            TraceLog(LOG_INFO, "ASTRA: RGBA16F linear HDR layer active");
        if (!b->supported)
            return;
    }
    City *c = a->c;
    int blaze = -1;
    for (int i = 0; i < CASES; i++) {
        Incident x = c->cases[i];
        if (x.type == FIRE && x.state != EMPTY && x.state != DONE) {
            blaze = x.node;
            break;
        }
    }
    int key[] = {c->weather, c->hour, c->tick / 80, a->quality, w->softness, a->orbit.mode, blaze};
    if (b->ready && !memcmp(key, b->key, sizeof key) &&
        !memcmp(&a->camera, &b->view, sizeof b->view)) {
        b->hits++;
        return;
    }
    memcpy(b->key, key, sizeof key);
    b->view = a->camera;
    b->misses++;
    bool wet = wet_pass(a, width, height);
    BeginTextureMode(b->layer);
    float linear = b->hdr ? 1 : 0;
    SetShaderValue(w->shader, w->loc[HDR_TARGET], &linear, SHADER_UNIFORM_FLOAT);
    static_pass(a);
    linear = 0;
    SetShaderValue(w->shader, w->loc[HDR_TARGET], &linear, SHADER_UNIFORM_FLOAT);
    EndTextureMode();
    if (wet)
        SetShaderValue(w->shader, w->loc[WET], &linear, SHADER_UNIFORM_FLOAT);
    b->ready = true;
}
static void composite(const App *a) {
    const Backdrop *b = &a->world.background;
    float x = b->layer.texture.width, y = b->layer.texture.height;
    Vector2 pixel = PT(1.f / x, 1.f / y);
    if (a->quality < 2)
        pixel = PT(0, 0);
    ClearBackground(BLACK);
    BeginShaderMode(b->composite);
    float hdr = b->hdr ? 1 : 0;
    SetShaderValue(b->composite, b->hdrLoc, &hdr, SHADER_UNIFORM_FLOAT);
    SetShaderValueTexture(b->composite, b->depthLoc, b->layer.depth);
    SetShaderValue(b->composite, b->rateLoc, &pixel, SHADER_UNIFORM_VEC2);
    rlEnableDepthTest();
    rlDisableColorBlend();
    DrawTextureRec(b->layer.texture, (Rectangle){0, 0, x, -y}, PT(0, 0), WHITE);
    rlDrawRenderBatchActive();
    rlEnableColorBlend();
    rlDisableDepthTest();
    EndShaderMode();
}
static void walker(App *a, int i, Vector3 pos, Vector3 d) {
    City *c = a->c;
    Person *p = &c->people[i];
    float phase = (c->tick + a->alpha) * .71f + i, stride = p->next < 0 ? 0 : sinf(phase) * .29f;
    float h = p->crossing ? .025f : .188f;
    Color tops[] = {RGB(0x9c4433), RGB(0x344668), RGB(0x326c6a),
                    RGB(0xaba196), RGB(0x403c42), RGB(0xb99749)};
    Color coat = p->evac ? ORANGE : tops[i % 6], trouser = RGB(0x283442),
          skin = i % 3 == 1 ? RGB(0x956b50) : RGB(0xd3a080);
    float daylight = .44f + .56f * a->world.daylight;
    coat = ColorBrightness(coat, daylight - 1);
    skin = ColorBrightness(skin, daylight - 1);
    rlPushMatrix();
    rlTranslatef(pos.x, h, pos.z);
    rlRotatef(-atan2f(d.z, d.x) * RAD2DEG, 0, 1, 0);
    DrawCylinderEx(V(0, .002f, 0), V(0, .008f, 0), .37f, .37f, 9, (Color){12, 18, 29, 71});
    DrawCylinderEx(V(0, .79f, 0), V(0, 1.42f, 0), .193f, .223f, 8, coat);
    DrawCylinderEx(V(.03f, 1.39f, 0), V(.03f, 1.53f, 0), .085f, .09f, 6, skin);
    DrawSphereEx(V(.04f, 1.626f, 0), .156f, 5, 8, skin);
    DrawSphereEx(V(.002f, 1.7f, 0), .143f, 4, 8, RGB(0x362b24));
    if (i % 3 == 0)
        DrawCube(V(-.194f, 1.18f, 0), .159f, .44f, .31f, RGB(0x393535));
    for (int s = -1; s <= 1; s += 2) {
        Vector3 knee = V(.04f + s * stride * .41f, .44f, s * .106f);
        Vector3 heel = V(s * stride, .111f + fmaxf(0, -stride * s * .36f), s * .105f);
        DrawCylinderEx(V(0, .88f, s * .097f), knee, .108f, .087f, 6, trouser);
        DrawCylinderEx(knee, heel, .088f, .069f, 6, trouser);
        DrawCube(Vector3Add(heel, V(.048f, -.047f, 0)), .244f, .118f, .141f, RGB(0x27262b));
        Vector3 hand = V(.066f - s * stride * .69f, .84f, s * .234f);
        DrawCylinderEx(V(0, 1.366f, s * .189f), hand, .092f, .061f, 6, coat);
        DrawSphereEx(hand, .072f, 3, 6, skin);
    }
    rlPopMatrix();
}
static void plume(App *a, Vector3 center, int heat) {
    float clock = a->c->tick + a->alpha;
    rlDisableDepthMask();
    for (int j = 0; j < 84; j++) {
        float t = fmodf(clock + j * 7.13f, 68.f) / 68.f;
        float angle = j * 2.39996f + t * 1.22f;
        float width = 1.6f + t * 4.8f;
        Vector3 pos =
            Vector3Add(center, V(-13 + cosf(angle) * width * .45f + t * t * 8,
                                 1.5f + t * (11 + heat * .16f), -13 + sinf(angle) * width * .45f));
        float size = 1.88f + 5.35f * t;
        Color col = t < .21f ? (Color){255, (unsigned char)(224 - 750 * t), 24, 204}
                             : (Color){66, 66, 70, (unsigned char)(153 * (1 - t))};
        DrawBillboardPro(a->camera, a->world.smoke, (Rectangle){0, 0, 128, 128}, pos, V(0, 1, 0),
                         PT(size, size * 1.28f), PT(size * .5f, size * .64f), angle * 25, col);
    }
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}

void render(App *a) {
    City *c = a->c;
    World *w = &a->world;
    if (w->background.ready)
        composite(a);
    else
        static_pass(a);
    BeginMode3D(a->camera);
    Matrix vp = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
    rlDisableBackfaceCulling();
    float radius = a->orbit.mode == 3 ? 275 : 54 + a->quality * 10 + a->orbit.dist * .86f;
    if (a->page == 0 && a->overlay && !a->hidden && a->orbit.mode != 3)
        movement_arrows(c, a->node);
    for (int i = 0; i < N; i++) {
        Vector3 u = node_pos(i);
        Signal *s = c->light + i;
        if (Vector3Distance(u, a->camera.target) > radius * .68f)
            continue;

        for (int j = 0; j < 4; j++) {
            int adj[] = {i + 1, i + 5, i - 1, i - 5}, x[] = {1, 0, -1, 0}, z[] = {0, 1, 0, -1};
            if (adj[j] < 0 || adj[j] >= N || edge(&c->g, i, adj[j]) < 0)
                continue;
            bool active = (j % 2) == s->axis;
            int lamp = active && s->phase == GO ? 0 : active && s->phase == AMBER ? 1 : 2;
            Color glow[] = {RGB(0x22fa91), RGB(0xffbe22), RGB(0xff3b31)};
            for (int k = 0; k < 2; k++) {
                float t = k ? 5.6f : 1.93f;
                Vector3 p = Vector3Add(
                    u, V(x[j] * 8.853f + z[j] * t, 4.5f + .45f * lamp, z[j] * 8.853f - x[j] * t));
                DrawCylinderEx(p, Vector3Add(p, V(x[j] * .13f, 0, z[j] * .13f)), .191f, .19f, 10,
                               glow[lamp]);
            }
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
        if (v->e < 0 && v->kind < BUS)
            continue;
        float ang;
        Vector3 pos = vehicle_pos(c, p, a->alpha, &ang);
        float distance = Vector3Distance(pos, a->camera.position);
        if (distance > radius + 70 ||
            outside((BoundingBox){Vector3Subtract(pos, V(5, 1, 5)), Vector3Add(pos, V(5, 4, 5))},
                    vp))
            continue;
        if ((a->overlay && v->incident) || a->vehicle == c->fleet.at[p].id) {
            Array path;
            int u = v->e < 0 ? v->node : c->g.e[v->e].b;
            route(&c->g, u, v->dest, false, &path, NULL);
            if (v->e >= 0)
                insert(&path, 0, v->node);
            path_draw(&path, v->kind == ENGINE ? RGB(0xff644f) : RGB(0x30cafa));
        }
        draw_vehicle(a, p, pos, ang, distance);
    }
    for (int i = 0; !classroom(c->preset) && i < PEOPLE; i++) {
        Person p = c->people[i];
        Vector3 pos = node_pos(p.node), dir = V(1, 0, 0);
        if (p.next >= 0) {
            Vector3 d = Vector3Scale(Vector3Subtract(node_pos(p.next), pos), .01f);
            dir = d;
            pos = lane(pos, d, p.pos + .24f * a->alpha - 9);
            pos.x -= d.z * 7.3f;
            pos.z += d.x * 7.3f;
        } else
            pos = Vector3Add(pos, V(p.side ? 9.5f : -9.5f, 0, 9 + i % 5));
        if (Vector3Distance(pos, a->camera.position) > radius * .8f)
            continue;
        if (!outside((BoundingBox){Vector3Subtract(pos, V(.6f, 0, .6f)),
                                   Vector3Add(pos, V(.6f, 2.1f, .6f))},
                     vp))
            walker(a, i, pos, dir);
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
            plume(a, u, x.heat);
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
