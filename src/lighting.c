#include "scene.h"
#include "rlgl.h"
#include "external/glad.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned roll(unsigned *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 9;
}
static Texture2D upload(Image sheet) {
    Texture2D t = LoadTextureFromImage(sheet);
    UnloadImage(sheet);
    if (t.id) {
        GenTextureMipmaps(&t);
        SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
        if (rlGetVersion() != RL_OPENGL_11)
            SetTextureFilter(t, TEXTURE_FILTER_ANISOTROPIC_4X);
    }
    return t;
}
static Texture2D material_page(const char *suffix, Color fallback) {
    const char *names[] = {"asphalt_02", "concrete_wall_004", "red_brick_03", "grass_path_2"};
    Image sheet = GenImageColor(1024, 1024, fallback);
    for (int i = 0; i < 4; i++) {
        char path[128];
        snprintf(path, sizeof path, "assets/materials/%s_%s_1k.jpg", names[i], suffix);
        Image map = LoadImage(path);
        if (!map.data)
            continue;
        ImageResize(&map, 512, 512);
        ImageDraw(&sheet, map, (Rectangle){0, 0, 512, 512},
                  (Rectangle){i % 2 * 512, i / 2 * 512, 512, 512}, WHITE);
        UnloadImage(map);
    }
    return upload(sheet);
}
// Make cut-out sprays and local business fascias once, in the same small atlas.
static Texture2D details(void) {
    Image im = GenImageColor(1024, 512, BLANK);
    unsigned s = 64;
    for (int b = 0; b < 48; b++) {
        float a = b * 2.39996f, r = 178 * sqrtf((b + .1f) / 48);
        int cx = 256 + cosf(a) * r, cy = 255 + sinf(a) * r;
        ImageDrawLineEx(&im, PT(256, 235), PT(cx, cy), 3, RGB(0x504832));
        for (int j = 0; j < 320; j++) {
            float t = roll(&s) * .0001f, d = roll(&s) % 72;
            int x = cx + cosf(t) * d, y = cy + sinf(t) * d;
            int k = 88 + roll(&s) % 98 + 44 * y / 512;
            Color v = {(unsigned char)(k * .87f), (unsigned char)k, (unsigned char)(k * .57f), 255};
            ImageDrawLineEx(&im, PT(x, y), PT(x + cosf(t) * 10, y + sinf(t) * 10), 4 + roll(&s) % 5,
                            v);
        }
    }
    const char *names[] = {"M E R I D I A N", "CITY  PHARMACY", "UNION  COFFEE", "NORTH  BANK",
                           "BOOKS  &  CO.",   "MARKET  12",     "CENTRAL  AVE",  "CITY  TRANSIT"};
    Color colors[] = {RGB(0x212d39), RGB(0x176863), RGB(0x75422f), RGB(0x274d75),
                      RGB(0x424342), RGB(0x315647), RGB(0x226756), RGB(0x205589)};
    Font font = LoadFontEx("assets/plex.ttf", 54, NULL, 0);
    for (int i = 0; i < 8; i++) {
        ImageDrawRectangle(&im, 512, i * 64, 512, 64, colors[i]);
        Vector2 sz = MeasureTextEx(font, names[i], 44, 2);
        ImageDrawTextEx(&im, font, names[i], PT(768 - sz.x / 2, i * 64 + 9), 44, 2, RGB(0xf6f0da));
    }
    UnloadFont(font);
    return upload(im);
}
// A low-cost cylindrical reflection probe. Mip levels provide a roughness-dependent blur.
// Integrate the specular split-sum terms over the hemisphere at startup. The
// table and the diffuse probe occupy unused parts of the reflection atlas.
static void integrate(Image *atlas) {
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            float nv = (x + .5f) / 64, rough = (y + .5f) / 64, alpha = rough * rough,
                  k = alpha * .5f;
            Vector3 v = V(sqrtf(1 - nv * nv), 0, nv);
            float scale = 0, bias = 0;
            for (int j = 0; j < 64; j++) {
                float u = (j + .5f) / 64, az = 2.399963f * j;
                float ct = sqrtf((1 - u) / (1 + (alpha * alpha - 1) * u)),
                      st = sqrtf(fmaxf(0, 1 - ct * ct));
                Vector3 h = V(st * cosf(az), st * sinf(az), ct);
                float vh = fmaxf(0, Vector3DotProduct(h, v)), nl = fmaxf(0, 2 * vh * ct - nv);
                if (nl == 0)
                    continue;
                float g = nv / (nv * (1 - k) + k) * nl / (nl * (1 - k) + k);
                float vis = g * vh / (ct * nv), fc = powf(1 - vh, 5);
                scale += (1 - fc) * vis;
                bias += fc * vis;
            }
            ImageDrawPixel(atlas, 512 + x, y,
                           (Color){(unsigned char)(255 * Clamp(scale / 64, 0, 1)),
                                   (unsigned char)(255 * Clamp(bias / 64, 0, 1)), 0, 255});
        }
    Color *src = LoadImageColors(*atlas);
    if (!src)
        return;
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 32; x++) {
            float phi = (x + .5f) * 2 * PI / 32, ct = 2 * (y + .5f) / 16 - 1,
                  st = sqrtf(1 - ct * ct);
            Vector3 n = V(st * cosf(phi), ct, st * sinf(phi));
            Vector3 rgb = V(0, 0, 0);
            float weight = 0;
            for (int j = 0; j < 256; j++) {
                float cy = (j + .5f) / 128 - 1, r = sqrtf(1 - cy * cy), angle = 2.399963f * j;
                float cosInc =
                    fmaxf(0, Vector3DotProduct(n, V(r * cosf(angle), cy, r * sinf(angle))));
                int u = (int)(angle * 512 / (2 * PI)) % 512;
                Color c = src[j * 1024 + u];
                rgb = Vector3Add(rgb, Vector3Scale(V(c.r * c.r, c.g * c.g, c.b * c.b), cosInc));
                weight += cosInc;
            }
            ImageDrawPixel(atlas, 512 + x, 80 + y,
                           (Color){(unsigned char)sqrtf(rgb.x / weight),
                                   (unsigned char)sqrtf(rgb.y / weight),
                                   (unsigned char)sqrtf(rgb.z / weight), 255});
        }
    UnloadImageColors(src);
}
static Texture2D environment(void) {
    Image im = GenImageGradientLinear(512, 256, 180, RGB(0x6385a2), RGB(0xf1f0e1));
    unsigned s = 308;
    for (int x = 0; x < 512;) {
        int h = 25 + roll(&s) % 111, w = 16 + roll(&s) % 39;
        ImageDrawRectangle(&im, x, 0, w - 2, h, RGB(0x253140));
        for (int i = 3; i < w - 5; i += 6)
            for (int j = 4; j < h - 5; j += 8)
                ImageDrawRectangle(&im, x + i, j, 4, 5,
                                   roll(&s) % 3 ? RGB(0x556577) : RGB(0x37485a));
        x += w;
    }
    Image atlas = GenImageColor(1024, 256, BLACK);
    ImageDraw(&atlas, im, (Rectangle){0, 0, 512, 256}, (Rectangle){0, 0, 512, 256}, WHITE);
    UnloadImage(im);
    integrate(&atlas);
    return upload(atlas);
}
static bool usable(Shader s) {
    return s.id && s.id != rlGetShaderIdDefault();
}
static Shader program(const char *vs, const char *fs) {
    if ((vs && !FileExists(vs)) || !FileExists(fs)) {
        TraceLog(LOG_WARNING, "ASTRA: Shader source missing for %s, using fallback", fs);
        return (Shader){0};
    }
    Shader s = LoadShader(vs, fs);
    if (usable(s))
        return s;
    // raylib allocates locations even when linking falls back to the default program.
    if (s.locs && s.locs != rlGetShaderLocsDefault())
        MemFree(s.locs);
    return (Shader){0};
}
void init_lighting(World *w) {
    w->mat = LoadMaterialDefault();
    w->depth = LoadMaterialDefault();
    w->softness = 1;
    Image smoke = GenImageColor(128, 128, BLANK);
    if (smoke.data) {
        for (int y = 0; y < 128; y++)
            for (int x = 0; x < 128; x++) {
                float dx = x - 63.5f, dy = y - 63.5f;
                float edge = 1 - sqrtf(dx * dx + dy * dy) / 64;
                float swirl =
                    .84f + .13f * sinf(x * .24f + y * .08f) + .11f * cosf(y * .37f - x * .13f);
                ((Color *)smoke.data)[128 * y + x] = (Color){
                    255, 255, 255,
                    (unsigned char)(255 * Clamp(2.3f * edge * edge * swirl * (edge > 0), 0, 1))};
            }
        w->smoke = upload(smoke);
    }
    w->shader = program("shaders/district.vs", "shaders/district.fs");
    w->lit = usable(w->shader);
    if (!w->lit)
        return;
    w->mat.shader = w->shader;
    w->mat.maps[0].texture = material_page("diff", RGB(0x939393));
    w->mat.maps[1].texture = material_page("nor_gl", RGB(0x8080ff));
    w->mat.maps[2].texture = material_page("arm", RGB(0xffb300));
    w->detail = details();
    w->reflection = environment();
    w->mat.maps[4].texture = w->detail;
    w->mat.maps[5].texture = w->reflection;
    for (int i = 0; i < 7; i++) {
        w->shader.locs[SHADER_LOC_MAP_DIFFUSE + i] =
            GetShaderLocation(w->shader, TextFormat("texture%d", i));
    }
    const char *names[] = {"sun",  "sky",   "eye",     "sunVP", "farVP",     "shadows",
                           "body", "drive", "quality", "fire",  "hdrTarget", "wetMode"};
    for (int i = 0; i < 12; i++)
        w->loc[i] = GetShaderLocation(w->shader, names[i]);
    w->motion = program("shaders/district.vs", "shaders/motion.fs");
    if (usable(w->motion)) {
        for (int i = 0; i < 7; i++)
            w->motion.locs[SHADER_LOC_MAP_DIFFUSE + i] =
                GetShaderLocation(w->motion, TextFormat("texture%d", i));
        w->motionLoc[0] = GetShaderLocation(w->motion, "sun");
        w->motionLoc[1] = GetShaderLocation(w->motion, "shadows");
        w->motionLoc[2] = GetShaderLocation(w->motion, "eye");
    }
    if (!can_scale())
        return;
    if (can_cache()) {
        Backdrop *b = &w->background;
        b->composite = program(NULL, "shaders/composite.fs");
        b->supported = usable(b->composite);
        if (b->supported) {
            b->allowHDR = GLAD_GL_ARB_texture_float != 0;
            b->hdrLoc = GetShaderLocation(b->composite, "hdrTarget");
            b->depthLoc = GetShaderLocation(b->composite, "sceneDepth");
            b->rateLoc = GetShaderLocation(b->composite, "pixel");
        }
    }
    Shader depth = program("shaders/depth.vs", "shaders/depth.fs");
    if (!usable(depth))
        return;
    w->depth.shader = depth;
    w->depth.maps[0].texture = w->detail;
    w->mapped = true;
}
void free_lighting(World *w) {
    if (w->smoke.id)
        UnloadTexture(w->smoke);
    if (w->background.wet.id)
        UnloadRenderTexture(w->background.wet);
    if (w->background.layer.id)
        UnloadRenderTexture(w->background.layer);
    if (usable(w->background.composite))
        UnloadShader(w->background.composite);
    if (w->lit) {
        for (int i = 0; i <= 2; i++)
            UnloadTexture(w->mat.maps[i].texture);
        UnloadTexture(w->reflection);
        UnloadTexture(w->detail);
    }
    for (int i = 0; i < 2; i++)
        if (w->shadows[i].target.id)
            UnloadRenderTexture(w->shadows[i].target);
    // Maps are shared with the shadow pass. Release only the shader and map table here.
    if (usable(w->motion))
        UnloadShader(w->motion);
    if (usable(w->mat.shader))
        UnloadShader(w->mat.shader);
    if (usable(w->depth.shader))
        UnloadShader(w->depth.shader);
    MemFree(w->mat.maps);
    MemFree(w->depth.maps);
}
static bool cascade(App *a, int index, int size, float span) {
    World *w = &a->world;
    Shadow *s = w->shadows + index;
    Vector3 center = a->camera.target;
    float grid = span * .14f;
    center = V(roundf(center.x / grid) * grid, 0, roundf(center.z / grid) * grid);
    if (s->target.texture.width != size) {
        if (s->target.id)
            UnloadRenderTexture(s->target);
        s->valid = false;
        s->target = LoadRenderTexture(size, size);
        if (!IsRenderTextureValid(s->target) || !rlFramebufferComplete(s->target.id)) {
            w->mapped = false;
            return false;
        }
        SetTextureFilter(s->target.texture, TEXTURE_FILTER_POINT);
        SetTextureWrap(s->target.texture, TEXTURE_WRAP_CLAMP);
    }
    if (!s->valid || Vector3Distance(s->light, w->sun) > .003f ||
        Vector3Distance(center, s->focus) > 1 || fabsf(s->span - span) > .1f) {
        s->focus = center;
        s->light = w->sun;
        s->span = span;
        Camera3D cam = {Vector3Add(center, Vector3Scale(w->sun, 370)), center, V(0, 1, 0), span,
                        CAMERA_ORTHOGRAPHIC};
        BeginTextureMode(s->target);
        ClearBackground(WHITE);
        BeginMode3D(cam);
        rlDisableBackfaceCulling();
        s->vp = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
        for (int i = 0; i < N + 36; i++) {
            Batch *b = i < N ? w->roads + i : w->blocks + i - N;
            if (!(w->hidden & (1ULL << i)) && !outside(b->bounds, s->vp))
                DrawMesh(b->mesh, w->depth, MatrixIdentity());
        }
        rlEnableBackfaceCulling();
        EndMode3D();
        EndTextureMode();
        s->valid = true;
    }
    w->mat.maps[index ? 6 : 3].texture = s->target.texture;
    SetShaderValueMatrix(w->shader, w->loc[index ? VP1 : VP0], s->vp);
    return true;
}
static void uniform4(World *w, int key, Vector4 v) {
    SetShaderValue(w->shader, w->loc[key], &v, SHADER_UNIFORM_VEC4);
}
void prepare_lighting(App *a) {
    World *w = &a->world;
    City *c = a->c;
    float h = c->hour + (c->tick + a->alpha) / 36000.f;
    float theta = (fmodf(h, 24.f) - 6.2f) * PI / 13.2f;
    float elev = sinf(theta);
    float day = Clamp((elev + .18f) * 3.6f, 0, 1);
    w->daylight = day * day * (3 - 2 * day);
    w->sun = Vector3Normalize(V(cosf(theta) * .87f + .35f * sinf(theta), fmaxf(.17f, elev),
                                -.51f * sinf(theta) - .19f * cosf(theta)));
    unsigned long long hidden = 0;
    if (a->orbit.dist < 135 && a->orbit.pitch < 1.18f && a->orbit.mode != 1) {
        Vector3 mid = Vector3Lerp(a->camera.target, a->camera.position, .52f);
        for (int j = 0; j < 36; j++) {
            Vector3 p = w->blocks[j].center;
            if (fabsf(p.x - mid.x) < 38 && fabsf(p.z - mid.z) < 38 &&
                Vector3Distance(p, a->camera.target) > 42)
                hidden |= 1ULL << (j + N);
        }
    }
    if (hidden != w->hidden) {
        w->hidden = hidden;
        w->shadows[0].valid = w->shadows[1].valid = false;
    }
    if (!w->lit)
        return;
    float power = Clamp((elev + .045f) * 4, 0, 1) * (c->weather == 0   ? 1
                                                     : c->weather == 1 ? .32f
                                                                       : .13f);
    bool near = false, far = false;
    int size = a->quality >= 3 ? 2048 : a->quality == 2 ? 1536 : 1024;
    bool wide = a->orbit.dist > 240;
    if (w->mapped && a->quality > 0 && power > .02f) {
        near = cascade(a, 0, size, wide ? 590 : 114);
        if (near && !wide && a->quality >= 3 && c->weather != 3)
            far = cascade(a, 1, 1024, 410);
    }
    uniform4(w, SHADOWS,
             (Vector4){near ? 1.f / size : 0, far ? 1.f / 1024 : 0,
                       w->softness == 0   ? 0
                       : w->softness == 1 ? .48f
                                          : .94f,
                       wide ? 1 : 0});
    uniform4(w, SUN, (Vector4){w->sun.x, w->sun.y, w->sun.z, power});
    uniform4(w, SKY,
             (Vector4){w->daylight, c->weather, Clamp(1.15f - 1.7f * elev, 0, 1),
                       a->orbit.mode == 1 ? 0 : 1});
    SetShaderValue(w->shader, w->loc[EYE], &a->camera.position, SHADER_UNIFORM_VEC3);
    float q = a->quality;
    SetShaderValue(w->shader, w->loc[LOD], &q, SHADER_UNIFORM_FLOAT);
    Vector4 point = {0};
    for (int i = 0; i < CASES; i++) {
        Incident x = c->cases[i];
        if (x.type != FIRE || x.state == EMPTY || x.state == DONE)
            continue;
        Vector3 p = node_pos(x.node);
        point = (Vector4){p.x - 13, 4, p.z - 13, 1 + .13f * sinf(c->tick * .81f)};
        break;
    }
    uniform4(w, WEATHERLIGHT, point);
    uniform4(w, BODY, (Vector4){0, 0, 0, 0});
}
