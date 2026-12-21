#include "scene.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>

// Interleaved logical vertices use raylib's separate position, normal, colour and UV streams.
// Grow only during initial construction, then keep GPU meshes for the life of the scene.
static void reserve(Batch *b) {
    if (b->n + 6 <= b->capacity)
        return;
    int count = b->capacity ? 2 * b->capacity : 1536;
    Mesh *m = &b->mesh;
    m->vertices = MemRealloc(m->vertices, 12 * count);
    m->normals = MemRealloc(m->normals, 12 * count);
    m->texcoords = MemRealloc(m->texcoords, 8 * count);
    m->colors = MemRealloc(m->colors, 4 * count);
    if (!m->vertices || !m->normals || !m->texcoords || !m->colors) {
        TraceLog(LOG_FATAL, "Static geometry allocation failed");
        exit(2);
    }
    b->capacity = count;
}
static void mapped(Batch *b, Vector3 a, Vector3 d, Vector3 e, Vector3 f, Color col, float u,
                   float v, float w, float h) {
    Vector3 p[] = {a, d, e, a, e, f};
    Vector2 uv[] = {{u, v}, {u + w, v}, {u + w, v + h}, {u, v}, {u + w, v + h}, {u, v + h}};
    Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(d, a), Vector3Subtract(e, a)));
    reserve(b);
    for (int i = 0; i < 6; i++) {
        int j = b->n++;
        memcpy(b->mesh.vertices + j * 3, p + i, 12);
        memcpy(b->mesh.normals + j * 3, &n, 12);
        memcpy(b->mesh.colors + j * 4, &col, 4);
        memcpy(b->mesh.texcoords + j * 2, uv + i, 8);
    }
}
void face(Batch *b, Vector3 a, Vector3 d, Vector3 e, Vector3 f, Color col, float w, float h) {
    mapped(b, a, d, e, f, col, 0, 0, w, h);
}
void slab(Batch *b, float x, float z, float w, float d, float y, Color c) {
    face(b, V(x - w / 2, y, z + d / 2), V(x + w / 2, y, z + d / 2), V(x + w / 2, y, z - d / 2),
         V(x - w / 2, y, z - d / 2), c, w, d);
}
void box(Batch *b, float x, float z, float w, float d, float y, float h, Color c) {
    Vector3 p[] = {V(x - w / 2, y, z + d / 2), V(x + w / 2, y, z + d / 2),
                   V(x + w / 2, y, z - d / 2), V(x - w / 2, y, z - d / 2)};
    for (int i = 0; i < 4; i++) {
        Vector3 a = p[i], u = p[(i + 1) % 4];
        face(b, a, u, Vector3Add(u, V(0, h, 0)), Vector3Add(a, V(0, h, 0)), c, i % 2 ? d : w, h);
    }
    slab(b, x, z, w, d, y + h, c);
}
void finish_mesh(Batch *b, bool lit) {
    Mesh *m = &b->mesh;
    if (!lit)
        for (int i = 0; i < b->n; i++) {
            Color *c = (Color *)(m->colors + 4 * i);
            Vector3 normal;
            memcpy(&normal, m->normals + 3 * i, sizeof normal);
            float l = .66f + .3f * fmaxf(0, Vector3DotProduct(normal, V(.6f, .75f, .25f)));
            if (c->a == LEAF)
                *c = RGB(0x507643);
            if (c->a == CAR_PAINT)
                *c = RGB(0x9fbbc9);
            c->r *= l;
            c->g *= l;
            c->b *= l;
            c->a = 255;
        }
    m->vertexCount = b->n;
    m->triangleCount = b->n / 3;
    b->bounds = GetMeshBoundingBox(*m);
    UploadMesh(m, false);
    MemFree(m->vertices);
    MemFree(m->texcoords);
    MemFree(m->colors);
    MemFree(m->normals);
    m->vertices = NULL;
    m->texcoords = NULL;
    m->colors = NULL;
    m->normals = NULL;
}
static void spray(Batch *b, float x, float y, float z, float angle, float size, float slope,
                  Color col) {
    Vector3 mid = V(x, y, z), right = V(cosf(angle) * size, 0, sinf(angle) * size);
    Vector3 up = V(-slope * right.z, size * .89f, slope * right.x);
    Vector3 l = Vector3Subtract(mid, right), r = Vector3Add(mid, right);
    mapped(b, Vector3Subtract(l, up), Vector3Subtract(r, up), Vector3Add(r, up), Vector3Add(l, up),
           surface(col, LEAF), .003f, .005f, .49f, .99f);
}
static void tree(Batch *b, float x, float z, int seed) {
    float h = 4.3f + .32f * (seed % 7);
    box(b, x, z, .28f, .28f, .14f, h, RGB(0x594a40));
    box(b, x, z, 2.05f, 2.05f, .17f, .06f, MAT(0x524331, SOIL));
    Color leaves[] = {RGB(0x719076), RGB(0x8eac81), RGB(0x869c86), RGB(0xa8b480)};
    for (int i = 0; i < 11; i++) {
        float a = 2.39996f * i + seed, r = (i % 4) * .46f;
        float y = h + (float)i * .184f - .5f;
        spray(b, x + cosf(a) * r, y, z + sinf(a) * r, a, 1.57f + (i % 3) * .16f, i % 2 ? .8f : -.5f,
              leaves[(i / 4 + seed) % 4]);
    }
}
static void shrub(Batch *b, float x, float z, int n) {
    for (int i = 0; i < n; i++)
        spray(b, x + .6f * cosf(i * 1.2f), .81f, z + .58f * sinf(i * 1.2f), i * 2.4f, .79f, .65f,
              RGB(0x7fa261));
}
static void fascia(Batch *b, float x, float z, int side, float length, float y, float height,
                   int name) {
    const int sx[] = {1, 0, -1, 0}, sz[] = {0, -1, 0, 1};
    Vector3 mid = V(x, y, z), r = V(sx[side] * length / 2, 0, sz[side] * length / 2);
    Vector3 a = Vector3Subtract(mid, r), d = Vector3Add(mid, r);
    mapped(b, a, d, Vector3Add(d, V(0, height, 0)), Vector3Add(a, V(0, height, 0)),
           MAT(0xffffff, SIGN), .503f, (name + 1) * .125f - .003f, .493f, -.119f);
}
static void tower(Batch *b, float x, float z, int seed, bool hospital) {
    int style = seed % 5;
    int floors = 4 + seed % 7;
    float w = 31 + (seed % 4), d = 30 + (seed % 5);
    float h = floors * 3.32f, top = h + 4.62f;
    Color colors[] = {MAT(0xc6bcaa, STONE), MAT(0x916c5c, BRICK), MAT(0xa0a5a4, METAL),
                      MAT(0xdbcdbb, PLASTER), MAT(0xb3b9be, STONE)};
    Color wall = colors[style], trim = MAT(0xc9c4b7, STONE), steel = MAT(0x384452, METAL);
    Color band[] = {RGB(0x344864), RGB(0x833f33), RGB(0x2d4146), RGB(0x274769), RGB(0x32564d)};
    const int sx[] = {0, 1, 0, -1}, sz[] = {1, 0, -1, 0};
    for (int side = 0; side < 4; side++) {
        int nx = sx[side], nz = sz[side];
        float along = nx ? d : w, depth = (nx ? w : d) / 2;
        int count = style == 2 ? 17 : style == 3 ? 8 : 10;
        float px = x + nx * depth, pz = z + nz * depth;
        Vector3 r = V(nz * along / 2, 0, -nx * along / 2), base = V(px, .18f, pz);
        Vector3 a = Vector3Subtract(base, r), u = Vector3Add(base, r);
        face(b, a, u, Vector3Add(u, V(0, 4, 0)), Vector3Add(a, V(0, 4, 0)), MAT(0x283e4a, SHOP), 14,
             1);
        a.y = u.y = 4.56f;
        mapped(b, a, u, Vector3Add(u, V(0, h + .08f, 0)), Vector3Add(a, V(0, h + .08f, 0)),
               MAT(0x304957, GLAZING), seed, 0, count, floors);
        // Continuous slab edges and piers stand proud of the inset glazing.
        float pier = style == 2 ? .14f : style == 3 ? .93f : .65f;
        for (int j = 0; j <= count; j++) {
            float t = (along - pier) * (j / (float)count - .5f);
            box(b, px + nz * t + nx * .17f, pz - nx * t + nz * .17f, nx ? .42f : pier,
                nx ? pier : .42f, 4.52f, h + .15f, wall);
        }
        for (int j = -4; j <= 4; j++) {
            float t = along * j / 9;
            box(b, px + nz * t + nx * .18f, pz - nx * t + nz * .18f, nx ? .58f : .38f,
                nx ? .38f : .58f, .18f, 3.96f, trim);
        }
        for (int j = -1; j <= 1; j++) {
            float t = j * along * .32f;
            float cx = px + nz * t, cz = pz - nx * t;
            box(b, cx + nx * .68f, cz + nz * .68f, nx ? 1.65f : along * .297f,
                nx ? along * .297f : 1.65f, 3.19f, .35f, band[style]);
            box(b, cx + nx * .28f, cz + nz * .28f, nx ? .63f : along * .296f,
                nx ? along * .296f : .63f, 3.56f, .78f, steel);
            fascia(b, cx + nx * .61f, cz + nz * .61f, side, 5.8f, 3.59f, .71f,
                   hospital ? 1 : (seed + j + 7) % 6);
            if (j == 0) {
                for (int k = -1; k <= 1; k++) {
                    box(b, cx + nx * .08f + nz * k * 1.14f, cz + nz * .08f - nx * k * 1.14f, .1f,
                        .11f, .18f, 2.8f, steel);
                }
                box(b, cx + nx * .24f, cz + nz * .24f, nx ? .71f : 2.8f, nx ? 2.8f : .71f, .18f,
                    .065f, trim);
            }
        }
        if (style == 3 || style == 4)
            for (int j = 1; j < floors; j += 2) {
                float y = 4.63f + j * 3.32f;
                for (int k = -1; k <= 1; k += 2) {
                    float tx = px + nz * along * .235f * k, tz = pz - nx * along * .235f * k;
                    box(b, tx + nx * .94f, tz + nz * .94f, nx ? 1.4f : 6.75f, nx ? 6.75f : 1.4f, y,
                        .19f, trim);
                    box(b, tx + nx * 1.59f, tz + nz * 1.59f, nx ? .11f : 6.6f, nx ? 6.6f : .11f,
                        y + .19f, .82f, MAT(0x475c64, METAL));
                }
            }
    }
    box(b, x, z, w + .89f, d + .89f, 4.31f, .32f, trim);
    for (int j = 0; j < floors; j++) {
        float y = 4.58f + j * 3.32f;
        box(b, x, z, w + .37f, d + .37f, y, style == 2 ? .29f : .87f, wall);
        if (style != 2)
            box(b, x, z, w + .57f, d + .57f, y + .84f, .105f, style == 1 ? trim : wall);
    }
    box(b, x, z, w + 1, d + 1, top, .5f, trim);
    slab(b, x, z, w - .16f, d - .16f, top + .53f, MAT(0x858889, STONE));
    box(b, x - 4, z + 2, 9, 11, top + .53f, 2.76f, wall);
    for (int j = -1; j <= 1; j += 2) {
        box(b, x + j * (w - .23f) * .5f, z, .24f, d, top + .5f, .67f, trim);
        box(b, x, z + j * (d - .23f) * .5f, w, .24f, top + .5f, .67f, trim);
    }
    for (int j = 0; j < 4; j++) {
        box(b, x + 6, z - 6 + j * 4.2f, 4.6f, 3.1f, top + .54f, 1.2f, MAT(0xbec4c2, VENT));
        slab(b, x + 6, z - 6 + j * 4.2f, 2.13f, 2.13f, top + 1.77f, steel);
    }
    if (hospital) {
        slab(b, x - 4, z + 2, 2, 7, top + 3.31f, RED);
        slab(b, x - 4, z + 2, 7, 2, top + 3.33f, RED);
    }
}
static void block(Batch *b, int i) {
    float x = (i % 6 - 2.5f) * 100, z = (i / 6 - 2.5f) * 100;
    b->center = V(x, 0, z);
    slab(b, x, z, 100, 100, -.25f, MAT(0xaaa79f, PAVERS));
    for (int j = 0; j < 4; j++) {
        int seed = (i * 37 + j * 17 + 11) % 79;
        if (i == 14 && j == 3)
            seed = 15;
        if (i == 15 && j == 2)
            seed = 26;
        if (i == 20 && j == 1)
            seed = 9;
        float u = x + (j % 2 ? 19 : -19), v = z + (j < 2 ? -19 : 19);
        if ((i == 21 && j == 0) || seed % 11 == 0) {
            slab(b, u, v, 35, 35, .20f, MAT(0x809455, GRASS));
            slab(b, u, v, 2, 35, .224f, MAT(0xd3c9ae, STONE));
            slab(b, u, v, 35, 2, .23f, MAT(0xd3c9ae, STONE));
            for (int k = 0; k < 6; k++) {
                tree(b, u - 12 + k % 3 * 12, v - 11 + k / 3 * 22, seed + k);
                shrub(b, u - 13 + k % 3 * 12, v - 8 + k / 3 * 16, 4);
            }
        } else
            tower(b, u, v, seed, (i == 14 && j == 0) || (i == 21 && j == 3));
    }
}
static void approach(Batch *b, int j, bool connected) {
    Color stripe = MAT(0xe9e8de, LINE_PAINT), yellow = MAT(0xeeba53, LINE_PAINT),
          steel = MAT(0x465361, METAL);
    int dx[] = {1, 0, -1, 0}, dz[] = {0, 1, 0, -1};
    int x = dx[j], z = dz[j];
    Vector3 o = b->center;
#define P(t, k, y) V(o.x + x * (t) - z * (k), (y), o.z + z * (t) + x * (k))
#define PAD(t, k, l, w, y, color)                                                                  \
    slab(b, o.x + x * (t) - z * (k), o.z + z * (t) + x * (k), x ? (l) : (w), x ? (w) : (l), y,     \
         color)
#define CUBE(t, k, l, w, y, h, color)                                                              \
    box(b, o.x + x * (t) - z * (k), o.z + z * (t) + x * (k), x ? (l) : (w), x ? (w) : (l), y, h,   \
        color)
    if (!connected) {
        PAD(29, 0, 42, 16, .17f, MAT(0x7b9459, GRASS));
        CUBE(8.5f, 0, 1, 16, 0, .19f, MAT(0xb8b6af, STONE));
        for (int k = -6; k <= 6; k += 3)
            CUBE(8.55f, k, .19f, .18f, .18f, .85f, steel);
        CUBE(8.55f, 0, .11f, 12, .94f, .15f, steel);
        return;
    }
    PAD(29, 0, 42, 16, 0, MAT(0x54565a, ROAD));
    for (int k = -7; k <= 7; k++)
        PAD(9.95f, k, 3.05f, .52f, .019f, stripe);
    PAD(12.37f, -3.92f, .43f, 7.45f, .022f, stripe);
    for (int s = -1; s <= 1; s += 2) {
        PAD(31.1f, s * .14f, 37.8f, .108f, .021f, yellow);
        PAD(31.2f, s * 7.53f, 37.6f, .112f, .022f, stripe);
        for (int k = 16; k < 50; k += 6)
            PAD(k, s * 3.8f, 2.97f, .14f, .023f, stripe);
        CUBE(29, 8.13f * s, 41.985f, .26f, .01f, .18f, MAT(0xd0cec6, STONE));
        for (int k = 16; k < 50; k += 16) {
            PAD(k, 7.776f * s, .89f, .35f, .023f, steel);
            for (int p = -3; p <= 3; p++)
                PAD(k + p * .095f, 7.776f * s, .041f, .28f, .03f, RGB(0x202934));
        }
    }
    for (int q = 0; q < 2; q++) {
        float lane = -1.9f - 3.8f * q;
        PAD(22, lane, 3.0f, .22f, .028f, stripe);
        face(b, P(19.1f, lane, .028f), P(20.68f, lane + .73f, .028f), P(20.68f, lane - .73f, .028f),
             P(19.1f, lane, .028f), stripe, 1, 1);
        if (q) {
            PAD(21.99f, lane - .49f, .2f, 1, .028f, stripe);
            face(b, P(22, lane - 1.5f, .028f), P(22.6f, lane - .73f, .028f),
                 P(21.4f, lane - .73f, .028f), P(22, lane - 1.5f, .028f), stripe, 1, 1);
        }
    }
    for (int p = 31; p < 50; p += 6)
        PAD(p, 6.59f, .13f, 1.87f, .024f, stripe);
    // Central pedestrian refuge and bollards on the boulevard.
    if ((x && o.z == 0) || (z && o.x == 0)) {
        CUBE(39, 0, 12, .71f, .023f, .14f, MAT(0xb0afa7, STONE));
        PAD(39, 0, 11.2f, .46f, .182f, MAT(0x5f774b, GRASS));
        CUBE(33.28f, 0, .17f, .14f, .17f, .91f, yellow);
    }
    // The right-side pole faces approaching cars. The mast reaches across both lanes.
    CUBE(8.58f, -8.58f, .195f, .195f, .15f, 5.74f, steel);
    CUBE(8.58f, -5.03f, .158f, 7.22f, 5.78f, .148f, steel);
    CUBE(8.58f, -8.58f, .37f, .37f, .15f, .58f, steel);
    for (int k = 0; k < 2; k++) {
        float lane = k ? -5.6f : -1.93f;
        CUBE(8.58f, lane, .38f, .65f, 4.20f, 1.61f, RGB(0x161e24));
        CUBE(8.79f, lane, .04f, .55f, 4.29f, 1.43f, RGB(0x090e12));
        for (int l = 0; l < 3; l++)
            CUBE(8.88f, lane, .27f, .45f, 4.7f + l * .45f, .067f, RGB(0x25292a));
    }
    CUBE(8.58f, -7.23f, .19f, 2.27f, 5.33f, .45f, RGB(0x295c56));
    Vector3 tag = P(8.69f, -7.23f, 5.35f);
    fascia(b, tag.x, tag.z, (j == 0 ? 1 : j == 1 ? 0 : j == 2 ? 3 : 2), 2.2f, 5.35f, .395f, 6);
    for (int t = 25; t <= 45; t += 20) {
        CUBE(t, 8.65f, .14f, .14f, .16f, 7.31f, steel);
        CUBE(t, 7.75f, .13f, 1.91f, 7.41f, .11f, steel);
        CUBE(t, 6.74f, .42f, 1.16f, 7.33f, .17f, steel);
        CUBE(t, 6.74f, .36f, 1.07f, 7.25f, .08f, MAT(0xffecd0, LUMINAIRE));
        CUBE(t, 8.65f, .29f, .29f, .16f, .81f, steel);
    }
    for (int t = 14; t <= 49; t += 12) {
        Vector3 p = P(t, 10.6f, 0);
        tree(b, p.x, p.z, t + j);
        shrub(b, p.x + 1.06f * x, p.z + 1.06f * z, 3);
    }
    for (int t = 9; t <= 14; t += 2)
        CUBE(t, 8.37f, .15f, .15f, .17f, .78f, steel);
    CUBE(16.7f, -8.9f, .75f, .68f, .17f, 1.28f, MAT(0x2c474c, METAL));
    CUBE(16.7f, -8.9f, .78f, .71f, 1.45f, .07f, steel);
#undef PAD
#undef CUBE
#undef P
}
static void junction(Batch *b, const City *c, int i) {
    b->center = node_pos(i);
    float x = b->center.x, z = b->center.z;
    Color paving = MAT(0xc3c2bc, PAVERS);
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2) {
            box(b, x + sx * 29, z + sz * 29, 42, 42, 0, .168f, paving);
            slab(b, x + sx * 31.9f, z + sz * 31.9f, 36.18f, 36.18f, .194f, MAT(0x9a9991, STONE));
        }
    slab(b, x, z, 16, 16, 0, MAT(0x54565a, ROAD));
    int adjacent[] = {i + 1, i + 5, i - 1, i - 5};
    for (int j = 0; j < 4; j++) {
        int n = adjacent[j];
        approach(b, j, n >= 0 && n < N && edge(&c->g, i, n) >= 0);
    }
    for (int j = 0; j < 3; j++)
        if (i == busStop[j]) {
            Color steel = MAT(0x364650, METAL);
            for (int s = -1; s <= 1; s += 2) {
                box(b, x + 10.74f, z + 19 + s * 3.37f, .135f, .14f, .17f, 2.8f, steel);
                box(b, x + 9.28f, z + 19 + s * 3.37f, .135f, .14f, .17f, 2.8f, steel);
            }
            box(b, x + 10.72f, z + 19, .095f, 6.74f, .48f, 2.36f, MAT(0x83989f, AUTO_GLASS));
            box(b, x + 10, z + 19, 2.17f, 7.15f, 2.9f, .16f, steel);
            for (int j2 = 0; j2 < 4; j2++)
                slab(b, x + 10, z + 16.44f + j2 * 1.69f, 1.96f, 1.63f, 3.095f,
                     MAT(0x64818d, AUTO_GLASS));
            box(b, x + 10.3f, z + 19, .61f, 5.2f, .46f, .25f, RGB(0xb89b72));
            fascia(b, x + 8.88f, z + 19, 3, 5.7f, 2.49f, .59f, 7);
        }
}
void build_world(World *w, const City *c) {
    init_lighting(w);
    for (int i = 0; i < N + 36; i++) {
        Batch *b = i < N ? w->roads + i : w->blocks + i - N;
        if (i < N)
            junction(b, c, i);
        else
            block(b, i - N);
        finish_mesh(b, w->lit);
        w->triangles += b->mesh.triangleCount;
    }
    make_vehicles(w);
}
void unload_world(World *w) {
    for (int i = 0; i < N; i++)
        UnloadMesh(w->roads[i].mesh);
    for (int i = 0; i < 36; i++)
        UnloadMesh(w->blocks[i].mesh);
    for (int i = 0; i <= RESCUE; i++)
        for (int detail = 0; detail < 2; detail++)
            UnloadMesh(w->cars[detail][i].mesh);
    free_lighting(w);
}
