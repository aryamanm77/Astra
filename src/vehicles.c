#include "scene.h"
#include "rlgl.h"
#include <math.h>

// The long axis is +X. Separate cross sections form the sill, shoulders, glass and roof.
static void ring(Vector3 *p, float x, float half, float base, float shoulder, float crown,
                 float taper) {
    float width = half * taper;
    p[0] = V(x, base, -.88f * half);
    p[1] = V(x, base, .88f * half);
    p[2] = V(x, base + .11f, half);
    p[3] = V(x, shoulder, half);
    p[4] = V(x, crown - .048f, width);
    p[5] = V(x, crown, width * .79f);
    p[6] = V(x, crown, -width * .79f);
    p[7] = V(x, crown - .048f, -width);
    p[8] = V(x, shoulder, -half);
    p[9] = V(x, base + .11f, -half);
}
static void section(Batch *b, Vector3 p[10], Vector3 q[10], Color c, bool window, bool wind) {
    for (int j = 0; j < 10; j++) {
        int k = (j + 1) % 10;
        Color mat = c;
        if ((window && (j == 3 || j == 7)) || (wind && j >= 3 && j <= 7))
            mat = MAT(0x142635, AUTO_GLASS);
        face(b, p[j], q[j], q[k], p[k], mat, 1, 1);
    }
}
static void cap(Batch *b, Vector3 p[10], Color c, bool rear) {
    for (int j = 1; j < 9; j++) {
        if (rear)
            face(b, p[0], p[j], p[j + 1], p[0], c, 1, 1);
        else
            face(b, p[0], p[j + 1], p[j], p[0], c, 1, 1);
    }
}
static void wheel(Batch *b, float x, float z, float r, int steps) {
    int sign = z > 0 ? 1 : -1;
    int tire = x > 0 ? FRONT_TYRE : TYRE, rim = x > 0 ? FRONT_RIM : RIM;
    int start = b->n;
    for (int j = 0; j < steps; j++) {
        float a = j * 2 * PI / steps, t = (j + 1) * 2 * PI / steps;
        Vector3 center = V(x, r, z + sign * .098f);
        Vector3 d = V(cosf(a) * r, sinf(a) * r, 0), e = V(cosf(t) * r, sinf(t) * r, 0);
        Vector3 l = Vector3Add(center, d), u = Vector3Add(center, e);
        Vector3 ll = Vector3Add(center, Vector3Scale(d, .62f)),
                uu = Vector3Add(center, Vector3Scale(e, .62f));
        face(b, l, u, Vector3Add(u, V(0, 0, -.235f * sign)), Vector3Add(l, V(0, 0, -.235f * sign)),
             MAT(0x181a1e, tire), 1, 1);
        face(b, l, u, uu, ll, MAT(0x242529, tire), 1, 1);
        if (sign == 1)
            face(b, center, ll, uu, center, j % 2 ? MAT(0x55585d, rim) : MAT(0xc0c4c8, rim), 1, 1);
        else
            face(b, center, uu, ll, center, j % 2 ? MAT(0x55585d, rim) : MAT(0xc0c4c8, rim), 1, 1);
    }
    for (int j = start; j < b->n; j++) {
        b->mesh.texcoords[j * 2] = x;
        b->mesh.texcoords[j * 2 + 1] = r;
    }
}
static float length_of(int k) {
    const float lengths[] = {4.66f, 4.89f, 4.05f, 6.82f, 2.16f, 9.7f, 5.83f, 6.83f, 4.86f, 5.27f};
    return lengths[k];
}
static float width_of(int k) {
    return k == BIKE                                                 ? .58f
           : k == BUS || k == ENGINE || k == TRUCK || k == AMBULANCE ? 2.39f
                                                                     : 1.91f;
}
static void model(Batch *b, int k, bool detailed) {
    bool bus = k == BUS, truck = k == TRUCK || k == ENGINE || k == AMBULANCE;
    bool van = k == HATCH || k == SUV || k == RESCUE;
    float l = length_of(k), w = width_of(k) * .5f,
          h = bus     ? 3.14f
              : truck ? 2.84f
              : van   ? 1.74f
                      : 1.51f;
    Color paint = MAT(0xbdc3ca, CAR_PAINT), glass = MAT(0x1a2b33, AUTO_GLASS),
          rubber = RGB(0x141c22), steel = MAT(0x899198, METAL);
    if (k == BIKE) {
        box(b, 0, 0, 1.38f, .39f, .34f, .49f, paint);
        box(b, -.28f, 0, .94f, .43f, .82f, .12f, rubber);
        box(b, .58f, 0, .19f, .68f, 1.08f, .07f, steel);
        box(b, .58f, 0, .12f, .14f, .62f, .47f, steel);
        box(b, .68f, 0, .11f, .24f, .87f, .18f, MAT(0xffffee, HEAD));
        box(b, -.045f, 0, .4f, .5f, .92f, .55f, RGB(0x334152));
        box(b, .08f, 0, .35f, .36f, 1.47f, .34f, RGB(0xd5dadc));
        box(b, .22f, 0, .09f, .37f, 1.54f, .16f, glass);
        for (int s = -1; s <= 1; s += 2) {
            box(b, .1f, s * .24f, .26f, .17f, .45f, .54f, rubber);
            box(b, .33f, s * .26f, .53f, .15f, 1.18f, .13f, RGB(0x334152));
            wheel(b, s * .73f, .01f, .34f, 12);
        }
        return;
    }
    float radius = bus || truck ? .46f : .352f;
    if (bus || truck) {
        Color accent = k == ENGINE ? RGB(0xdfd9cb) : k == AMBULANCE ? RGB(0xc83830) : RGB(0x134857);
        float cab = bus ? l : 2.38f, cx = l * .5f - cab * .5f;
        box(b, 0, 0, l - .11f, w * 1.89f, .29f, .53f, rubber);
        box(b, cx, 0, cab, w * 1.975f, .58f, h - .64f, paint);
        if (truck) {
            box(b, -cab * .5f - .015f, 0, l - cab - .09f, w * 2, .82f, h - .69f,
                k == TRUCK ? RGB(0xd4d1c7) : paint);
            if (k == ENGINE) {
                for (int j = 0; j < 3; j++)
                    for (int s = -1; s <= 1; s += 2)
                        box(b, -l * .5f + .85f + 1.32f * j, s * w, 1.23f, .034f, 1.14f, 1.33f,
                            MAT(0xb0b3b5, VENT));
                for (int s = -1; s <= 1; s += 2)
                    box(b, -.67f, s * .46f, l - .74f, .085f, h + .14f, .14f, steel);
                for (int j = 0; j < 13; j++)
                    box(b, -3.27f + .423f * j, 0, .073f, .9f, h + .15f, .08f, steel);
            }
            if (k == AMBULANCE) {
                slab(b, -1, 0, 1.23f, .37f, h + .16f, RED);
                slab(b, -1, 0, .37f, 1.23f, h + .17f, RED);
            }
        } else {
            box(b, -.8f, 0, 3.84f, 1.7f, h - .05f, .26f, RGB(0xb9bfc0));
            for (int j = 0; j < 5; j++)
                slab(b, -1.95f + .57f * j, 0, .28f, 1.24f, h + .23f, steel);
        }
        for (int s = -1; s <= 1; s += 2) {
            int count = bus ? 8 : 1;
            for (int j = 0; j < count; j++)
                box(b, cx - cab * .5f + cab * (j + .5f) / count, s * w * .994f, cab / count - .105f,
                    .045f, 1.44f, h - 1.77f, glass);
            box(b, 0, s * w * 1.007f, l - .14f, .044f, 1.06f, .21f, accent);
            if (k == AMBULANCE) {
                box(b, -1, s * w * 1.02f, .8f, .04f, 1.89f, .24f, RED);
                box(b, -1, s * w * 1.02f, .24f, .045f, 1.61f, .8f, RED);
            }
        }
        box(b, l * .5f, 0, .065f, w * 1.79f, 1.34f, h - 1.66f, glass);
        if (bus)
            box(b, -l * .5f, 0, .053f, w * 1.84f, 1.54f, h - 1.89f, glass);
    } else {
        Vector3 p[7][10];
        ring(p[0], -.5f * l, w * .89f, .27f, .79f, .95f, .95f);
        ring(p[1], -.428f * l, w, .21f, .93f, 1.02f, .95f);
        ring(p[2], l * (van ? -.369f : -.229f), w, .18f, .97f, h - .05f, .81f);
        ring(p[3], -.029f * l, w, .18f, .94f, h, .83f);
        ring(p[4], .127f * l, w, .18f, .91f, h - .055f, .835f);
        ring(p[5], .305f * l, w, .2f, .847f, .97f, .94f);
        ring(p[6], .5f * l, w * .87f, .248f, .68f, .8f, .96f);
        for (int j = 0; j < 6; j++)
            section(b, p[j], p[j + 1], paint, j >= 1 && j <= 4, j == 1 || j == 4);
        cap(b, p[0], paint, true);
        cap(b, p[6], paint, false);
        for (int s = -1; s <= 1; s += 2) {
            box(b, 0, s * w * .998f, l * .78f, .06f, .24f, .122f, rubber);
            float z = s * w;
            face(b, V(-.21f, .94f, z), V(-.085f, .94f, z), V(-.085f, h - .04f, z * .84f),
                 V(-.215f, h - .04f, z * .84f), rubber, 1, 1);
            if (detailed) {
                for (int j = -1; j <= 0; j++)
                    box(b, j * 1.11f + .16f, z, .2f, .041f, .81f, .056f, steel);
                box(b, -.14f, z, .025f, .024f, .37f, .55f, rubber);
            }
            if (k == POLICE)
                box(b, -.1f, s * w, 2.13f, .043f, .46f, .32f, RGB(0x21478d));
        }
    }
    if (k >= AMBULANCE) {
        float x = k == ENGINE || k == AMBULANCE ? l * .5f - 1.05f : .05f;
        box(b, x, 0, .36f, w * 1.6f, h - .04f, .11f, rubber);
        for (int s = -1; s <= 1; s += 2)
            box(b, x, s * .4f, .31f, .72f, h + .064f, .169f,
                s > 0 ? MAT(0xe62524, BEACON) : MAT(0x2866ff, BEACON));
    }
    box(b, l * .5f + .006f, 0, .068f, w * .91f, .394f, .316f, rubber);
    box(b, l * .5f + .052f, 0, .015f, .46f, .41f, .131f, RGB(0xe7e4dd));
    box(b, -l * .5f - .027f, 0, .048f, .49f, .48f, .146f, RGB(0xd4d1be));
    for (int s = -1; s <= 1; s += 2) {
        box(b, l * .5f + .026f, s * w * .689f, .076f, w * .377f, .646f, .133f, MAT(0xf2f6fd, HEAD));
        box(b, -l * .5f - .036f, s * w * .664f, .095f, w * .445f, .65f, .186f, MAT(0xad151c, TAIL));
        box(b, l * .494f, s * w * .89f, .117f, .103f, .61f, .09f, MAT(0xfa9c35, BLINK));
        if (detailed)
            box(b, l * (bus || truck ? .418f : .239f), s * w * 1.081f, .244f, .267f,
                1.055f + (bus || truck ? .88f : 0), .141f, paint);
        for (int j = -1; j <= 1; j += 2)
            wheel(b, j * l * .317f, s * (w - .052f), radius, detailed ? 14 : 6);
    }
}
void make_vehicles(World *w) {
    for (int k = 0; k <= RESCUE; k++)
        for (int i = 0; i < 2; i++) {
            Batch *b = &w->cars[i][k];
            model(b, k, i != 0);
            finish_mesh(b, w->lit);
        }
}
void draw_vehicle(App *a, int p, Vector3 pos, float angle, float distance) {
    World *w = &a->world;
    City *c = a->c;
    Vehicle *v = c->car + p;
    int k = v->kind, id = c->fleet.at[p].id;
    bool detail = distance < 70 + 10 * a->quality;
    Color paints[] = {RGB(0xc6cdd2), RGB(0x255479), RGB(0x365980), RGB(0xe9e7e1), RGB(0xac302c),
                      RGB(0x9e3331), RGB(0xecebe6), RGB(0x34494c), RGB(0xdca73c), RGB(0x262c39)};
    Color col = k == ENGINE      ? RGB(0xd12c21)
                : k == BUS       ? RGB(0xe7a342)
                : k >= AMBULANCE ? RGB(0xf5f5ec)
                                 : paints[id % 10];
    float l = length_of(k), half = width_of(k) * .5f;
    float turn = 0;
    if (v->e >= 0 && v->from != v->node && v->pos < 16) {
        Vector3 in = Vector3Subtract(node_pos(v->node), node_pos(v->from));
        Vector3 out = Vector3Subtract(node_pos(c->g.e[v->e].b), node_pos(v->node));
        turn = (in.x * out.z - in.z * out.x) * .000045f;
    }
    Matrix modelMatrix = MatrixMultiply(MatrixRotateY(angle * DEG2RAD),
                                        MatrixTranslate(pos.x, pos.y + .035f, pos.z));
    if (w->lit) {
        Vector4 paint = {col.r / 255.f, col.g / 255.f, col.b / 255.f,
                         k == BIKE ? .01f : half - .052f};
        float r = k == BUS || k == TRUCK || k == ENGINE || k == AMBULANCE ? .46f : .352f;
        Vector4 drive = {(v->travel + a->alpha * v->speed * .1f) / r, turn,
                         v->speed < .5f ? .94f : 0,
                         turn && c->tick % 10 < 5 ? copysignf(1.25f, turn) : 0};
        SetShaderValue(w->shader, w->loc[BODY], &paint, SHADER_UNIFORM_VEC4);
        SetShaderValue(w->shader, w->loc[DRIVE], &drive, SHADER_UNIFORM_VEC4);
    }
    Batch *car = &w->cars[detail][k];
    DrawMesh(car->mesh, w->mat, modelMatrix);
    w->dynamic += car->mesh.triangleCount;
    w->draws++;
    if (distance > 155)
        return;
    rlPushMatrix();
    rlTranslatef(pos.x, 0, pos.z);
    rlRotatef(angle, 0, 1, 0);
    // Layered, fading footprints give dynamic objects contact at road resolution.
    float height = k == BUS || k == TRUCK || k == ENGINE ? 2.6f : 1.48f;
    Vector3 off = Vector3Transform(Vector3Scale(w->sun, -height * .55f / w->sun.y),
                                   MatrixRotateY(-angle * DEG2RAD));
    float scale = Clamp(w->daylight * (1 - .23f * c->weather), 0, 1);
    for (int j = 0; j < 4; j++) {
        float d = j * .12f;
        DrawCube(V(off.x * scale, .044f + j * .003f, off.z * scale), l + d, .002f, half * 2 + d,
                 (Color){13, 21, 34, (unsigned char)(18 * scale + 5)});
    }
    DrawCube(V(0, .059f, 0), l * .98f, .004f, half * 1.96f, (Color){7, 12, 23, 111});
    if (v->incident) {
        float x = (k == ENGINE || k == AMBULANCE) ? l * .5f - 1.05f : .05f;
        DrawCube(V(x,
                   height + .163f +
                       (k == AMBULANCE ? 1.34f
                        : k == ENGINE  ? .27f
                                       : 0),
                   0),
                 .32f, .21f, 1.49f, c->tick % 6 < 3 ? RED : SKYBLUE);
    }
    if (w->daylight < .75f) {
        for (int side = -1; side <= 1; side += 2) {
            float center = half * .65f * side;
            rlBegin(RL_QUADS);
            rlColor4ub(255, 232, 180, (unsigned char)(108 * (1 - w->daylight)));
            rlVertex3f(l / 2, .086f, center + .34f);
            rlVertex3f(l / 2, .086f, center - .34f);
            rlColor4ub(255, 245, 222, 0);
            rlVertex3f(l / 2 + 10, .086f, center - 2.4f);
            rlVertex3f(l / 2 + 10, .086f, center + 2.4f);
            rlEnd();
        }
    }
    rlPopMatrix();
}
