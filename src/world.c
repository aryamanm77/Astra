#include "view.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define MAXV 30000
static Color shade(Color c, float k) {
    return (Color){(unsigned char)(c.r * k), (unsigned char)(c.g * k), (unsigned char)(c.b * k),
                   c.a};
}
static void face(Batch *b, Vector3 a, Vector3 d, Vector3 e, Vector3 f, Color col, float w,
                 float h) {
    Vector3 p[] = {a, d, e, a, e, f};
    Vector2 uv[] = {{0, 0}, {w, 0}, {w, h}, {0, 0}, {w, h}, {0, h}};
    if (b->n + 6 > MAXV)
        return;
    for (int i = 0; i < 6; i++) {
        int n = b->n++;
        memcpy(b->mesh.vertices + n * 3, p + i, sizeof(Vector3));
        memcpy(b->mesh.colors + n * 4, &col, 4);
        memcpy(b->mesh.texcoords + n * 2, uv + i, sizeof(Vector2));
    }
}
static void slab(Batch *b, float x, float z, float w, float d, float y, Color c) {
    face(b, V(x - w / 2, y, z + d / 2), V(x + w / 2, y, z + d / 2), V(x + w / 2, y, z - d / 2),
         V(x - w / 2, y, z - d / 2), c, w, d);
}
static void box(Batch *b, float x, float z, float w, float d, float y, float h, Color c) {
    Vector3 p[4] = {V(x - w / 2, y, z + d / 2), V(x + w / 2, y, z + d / 2),
                    V(x + w / 2, y, z - d / 2), V(x - w / 2, y, z - d / 2)};
    float light[] = {.98f, .70f, .61f, .89f};
    for (int i = 0; i < 4; i++) {
        Vector3 a = p[i], u = p[(i + 1) % 4];
        face(b, a, u, Vector3Add(u, V(0, h, 0)), Vector3Add(a, V(0, h, 0)), shade(c, light[i]),
             i % 2 ? d : w, h);
    }
    c.a = 255;
    slab(b, x, z, w, d, y + h, c);
}
static void tree(Batch *b, float x, float z, int seed) {
    float h = 4 + .4f * (seed % 6);
    box(b, x, z, .27f, .27f, .16f, h, RGB(0x604f44));
    for (int j = 0; j < 12; j++) {
        float a = j * PI / 6, d = (j + 1) * PI / 6;
        face(b, V(x - 1.5f, .215f, z + .9f),
             V(x - 1.5f + cosf(a) * 2.7f, .215f, z + .9f + sinf(a) * 2.1f),
             V(x - 1.5f + cosf(d) * 2.7f, .215f, z + .9f + sinf(d) * 2.1f),
             V(x - 1.5f, .215f, z + .9f), RGB(0x828885), 1, 1);
    }
    for (int k = 0; k < 7; k++) {
        float angle = k * 2.4f, u = x + sinf(angle) * 1.1f, v = z + cosf(angle) * 1.1f,
              y = h + (k % 3) * .8f;
        for (int j = 0; j < 7; j++) {
            float a = j * 2 * PI / 7, t = (j + 1) * 2 * PI / 7;
            Vector3 l = V(u + 1.65f * cosf(a), y, v + 1.46f * sinf(a)),
                    r = V(u + 1.46f * cosf(t), y, v + 1.46f * sinf(t));
            Color col = shade(k % 2 ? RGB(0x78944b) : RGB(0x557d49), .74f + .24f * sinf(a));
            face(b, l, V(u, y + 1.7f, v), r, V(u, y - 1.58f, v), col, 1, 1);
        }
    }
}
static void block(Batch *b, int i) {
    float x = (i % 6 - 2.5f) * 100, z = (i / 6 - 2.5f) * 100;
    b->center = V(x, 0, z);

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
            slab(b, u, v, 36, 36, .2f, RGB(0x759258));
            slab(b, u, v, 2, 36, .215f, RGB(0xd3c9ae));
            slab(b, u, v, 36, 2, .215f, RGB(0xd3c9ae));
            for (int k = 0; k < 6; k++)
                tree(b, u - 12 + k % 3 * 12, v - 11 + k / 3 * 22, seed + k);
            continue;
        }
        Color wall[] = {RGB(0xbebbb4), RGB(0x9f7969), RGB(0x8399a4), RGB(0xe1d6c2), RGB(0xabb2b5)};
        int floors = 3 + seed % 8;
        if (i == 21)
            floors = 2;
        float h = floors * 3.35f, w = 31 + seed % 5, d = 31 + seed % 4;
        Color c = wall[seed % 5];
        c.a = seed % 5 == 2 ? 2 : seed % 5 == 1 ? 3 : 1;
        slab(b, u, v, w + 2, d + 2, .28f, RGB(0x757c82));
        box(b, u, v, w, d, .18f, 4.3f, RGB(0x324551));
        box(b, u, v, w + .5f, d + .5f, 4, .5f, RGB(0xd0c8b8));
        box(b, u, v, w, d, 4.5f, h, c);
        for (int k = -4; k <= 4; k++) {
            for (int sign = -1; sign <= 1; sign += 2) {
                box(b, u + k * w / 9, v + sign * d / 2, .45f, .48f, .2f, 4, RGB(0xb9b6ae));
                box(b, u + sign * w / 2, v + k * d / 9, .48f, .45f, .2f, 4, RGB(0xb9b6ae));
            }
        }
        for (int k = -1; k <= 1; k += 2) {
            Color band = seed % 2 ? RGB(0x3f6978) : RGB(0x9b5642);
            box(b, u, v + k * (d / 2 + .45f), w - 2, 1.8f, 3.35f, .41f, band);
            box(b, u + k * (w / 2 + .45f), v, 1.8f, d - 2, 3.35f, .41f, band);
        }
        if (seed % 3 == 0)
            for (int k = 1; k < floors; k++)
                box(b, u, v, w + 1, d + 1, 4.5f + k * 3.35f, .2f, RGB(0xb8babc));
        box(b, u, v, w + .6f, d + .6f, h + 4.5f, .5f, RGB(0xd2cfc6));
        slab(b, u, v, w - 1, d - 1, h + 5.05f, RGB(0x838788));
        box(b, u - 3, v, 9, 12, h + 5, 3, RGB(0xaaa8a1));
        for (int k = 0; k < 4; k++) {
            box(b, u + 7, v - 6 + k * 4, 4, 3, h + 5, 1.35f, RGB(0xd3d0ca));
            slab(b, u + 7, v - 6 + k * 4, 2, 2, h + 6.4f, RGB(0x505760));
        }
        if ((i == 14 && j == 0) || (i == 21 && j == 3)) {
            slab(b, u, v, 3, 12, h + 8.1f, RED);
            slab(b, u, v, 9, 3, h + 8.11f, RED);
        }
    }
    for (int k = -30; k <= 30; k += 15)
        for (int s = -1; s <= 1; s += 2) {
            tree(b, x + s * 40, z + k, i + k + 50);
            tree(b, x + k, z + s * 40, i + k + 48);
        }
}
static void junction(Batch *b, int i) {
    Vector3 pos = node_pos(i);
    float x = pos.x, z = pos.z;
    b->center = pos;
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2) {
            float u = x + sx * 29, v = z + sz * 29;
            box(b, u, v, 42, 42, .0f, .16f, RGB(0xbabbba));
            slab(b, u + sx * 2.6f, v + sz * 2.6f, 36.8f, 36.8f, .19f, RGB(0x799062));
            for (int h = 9; h < 49; h += 3) {
                slab(b, x + sx * h, z + sz * 10, .045f, 4, .19f, RGB(0xa1a4a7));
                slab(b, x + sx * 10, z + sz * h, 4, .045f, .19f, RGB(0xa1a4a7));
            }
        }
    Color asphalt = RGB(0x50555d);
    asphalt.a = 5;
    slab(b, x, z, 100, 100, -.02f, asphalt);
    Color stripe = RGB(0xf2f1e6), steel = RGB(0x495661);
    for (int s = -1; s <= 1; s += 2) {
        for (int j = -7; j <= 7; j++) {
            slab(b, x + j, z + s * 10, .53f, 3.2f, .025f, stripe);
            slab(b, x + s * 10, z + j, 3.2f, .53f, .025f, stripe);
        }
        for (int k = 16; k < 50; k += 6) {
            slab(b, x + s * k, z + 3.8f, .0f + 3, .14f, .02f, stripe);
            slab(b, x + s * k, z - 3.8f, 3, .14f, .02f, stripe);
            slab(b, x + 3.8f, z + s * k, .14f, 3, .02f, stripe);
            slab(b, x - 3.8f, z + s * k, .14f, 3, .02f, stripe);
        }
        slab(b, x + s * 12.7f, z - s * 3.9f, .48f, 7.4f, .03f, stripe);
        slab(b, x + s * 3.9f, z + s * 12.7f, 7.4f, .48f, .03f, stripe);
        for (int t = -1; t <= 1; t += 2) {
            slab(b, x + s * 31, z + t * .15f, 38, .12f, .02f, RGB(0xffcc67));
            slab(b, x + t * .15f, z + s * 31, .12f, 38, .02f, RGB(0xffcc67));
            float u = x + s * 8.6f, v = z + t * 8.6f;
            box(b, u, v, .16f, .16f, .13f, 4.4f, steel);
            box(b, u, v, .57f, .57f, 3.5f, 1.6f, RGB(0x1b242b));
            box(b, x + s * 8.65f, z + t * 25, .18f, .18f, 0, 7, steel);
            box(b, x + s * 7.6f, z + t * 25, 2.3f, .33f, 7, .14f, steel);
            box(b, x + s * 6.65f, z + t * 25, 1, .44f, 6.91f, .1f, WHITE);
        }
    }
    if (i == 5 || i == 12 || i == 19) {
        box(b, x + 10, z + 19, .14f, 7, .17f, 2.8f, RGB(0x537282));
        box(b, x + 9.6f, z + 19, 2.1f, 7.3f, 2.97f, .19f, RGB(0x3485a3));
        box(b, x + 9.6f, z + 19, .7f, 6, .4f, .32f, steel);
    }
}
void build_world(World *w, const City *c) {
    (void)c;
    w->mat = LoadMaterialDefault();
    w->shader = LoadShader("shaders/district.vs", "shaders/district.fs");
    w->lit = w->shader.id != w->mat.shader.id && w->shader.id != 0;
    if (w->lit) {
        w->mat.shader = w->shader;
        w->loc = GetShaderLocation(w->shader, "sky");
    }
    for (int i = 0; i < N + 36; i++) {
        Batch *b = i < N ? w->roads + i : w->blocks + i - N;
        Mesh *m = &b->mesh;
        m->vertices = MemAlloc(MAXV * 12);
        m->texcoords = MemAlloc(MAXV * 8);
        m->colors = MemAlloc(MAXV * 4);
        if (!m->vertices || !m->texcoords || !m->colors)
            exit(2);
        if (i < N)
            junction(b, i);
        else
            block(b, i - N);
        if (!w->lit)
            for (int k = 0; k < b->n; k++)
                m->colors[k * 4 + 3] = 255;
        m->vertexCount = b->n;
        m->triangleCount = b->n / 3;
        w->triangles += m->triangleCount;
        b->bounds = GetMeshBoundingBox(*m);
        UploadMesh(m, false);
        MemFree(m->vertices);
        MemFree(m->texcoords);
        MemFree(m->colors);
        m->vertices = NULL;
        m->texcoords = NULL;
        m->colors = NULL;
    }
}
void unload_world(World *w) {
    for (int i = 0; i < N; i++)
        UnloadMesh(w->roads[i].mesh);
    for (int i = 0; i < 36; i++)
        UnloadMesh(w->blocks[i].mesh);
    UnloadMaterial(w->mat);
}
