#include "view.h"
#include "scene.h"
#include "rlgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
const unsigned char *embedded_font(int *length);
void missing_assets_warning(void);
static Font interface_font(int size) {
    int length = 0;
    const unsigned char *bytes = embedded_font(&length);
    if (bytes && length) {
        Font font = LoadFontFromMemory(".ttf", bytes, length, size, NULL, 0);
        if (font.texture.id && font.texture.id != GetFontDefault().texture.id)
            return font;
    }
    if (FileExists("assets/plex.ttf"))
        return LoadFontEx("assets/plex.ttf", size, NULL, 0);
#ifdef _WIN32
    if (FileExists("C:/Windows/Fonts/segoeui.ttf"))
        return LoadFontEx("C:/Windows/Fonts/segoeui.ttf", size, NULL, 0);
#endif
    return GetFontDefault();
}
void info(App *a, const char *s) {
    snprintf(a->message, sizeof a->message, "%s", s);
    a->notice = 3;
}
void focus(App *a, int n) {
    a->node = n;
    a->orbit.target = node_pos(n);
    a->road = a->c->g.head[n];
    a->orbit.mode = 0;
}
void reset(App *a, int preset) {
    init(a->c, a->seed, preset);
    a->vehicle = 0;
    a->learnEvent = 0;
    a->op = 0;
    a->paused = false;
    a->alpha = 0;
    focus(a, 12);
    a->road = edge(&a->c->g, 11, 12);
    a->orbit = (Orbit){.yaw = .78f, .pitch = .732f, .dist = 78};
    info(a, presets[preset]);
}
static void controls(App *a, float dt) {
    Orbit *o = &a->orbit;
    City *c = a->c;
    if (!a->search) {
        if (key_press(KEY_SPACE))
            a->paused = !a->paused;
        if (key_press(KEY_PERIOD)) {
            a->paused = true;
            step(c);
        }
        if (key_press(KEY_R))
            reset(a, c->preset);
        if (key_press(KEY_H))
            a->hidden = !a->hidden;
        if (key_press(KEY_F11))
            ToggleBorderlessWindowed();
        if (key_press(KEY_HOME)) {
            focus(a, 12);
            a->road = edge(&a->c->g, 11, 12);
            *o = (Orbit){.yaw = .78f, .pitch = .732f, .dist = 78};
        }
        if (key_press(KEY_B))
            a->bookmark = *o;
        if (key_press(KEY_V) && a->bookmark.dist)
            *o = a->bookmark;
        if (key_press(KEY_C))
            o->mode = (o->mode + 1) % 6;
        if (key_press(KEY_O))
            a->overlay = !a->overlay;
        if (key_press(KEY_F))
            a->search = true;
        if (key_press(KEY_ESCAPE)) {
            a->page = 0;
            a->learnMode = 0;
            a->present = false;
            a->hidden = false;
            a->source = false;
        }
        if (key_press(KEY_P)) {
            a->learnMode = 0;
            a->present = !a->present;
            a->source = false;
            a->page = 0;
            a->slideTime = 0;
        }
        if (key_press(KEY_L)) {
            a->more = true;
            a->present = false;
            a->page = 11;
        }
        if (key_press(KEY_G)) {
            a->present = a->source = false;
            a->learnMode = a->learnMode ? 0 : 1;
            a->learnStep = 0;
        }
        if (key_press(KEY_RIGHT) && a->present)
            a->slide = (a->slide + 1) % SLIDE_COUNT;
        if (key_press(KEY_LEFT) && a->present)
            a->slide = (a->slide + SLIDE_COUNT - 1) % SLIDE_COUNT;
        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            o->mode = 0;
            Vector2 d = GetMouseDelta();
            o->yaw += d.x * .006f * a->sensitivity;
            o->pitch = Clamp(o->pitch + d.y * .005f * a->sensitivity, .09f, 1.56f);
        }
        if (!a->source && (GetMouseX() < GetScreenWidth() - 344 || a->page == 0))
            o->dist = Clamp(o->dist * powf(.88f, GetMouseWheelMove()), 15, 650);
        float x = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * dt * o->dist,
              z = (IsKeyDown(KEY_S) - IsKeyDown(KEY_W)) * dt * o->dist;
        if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
            Vector2 d = GetMouseDelta();
            x = -d.x * o->dist * .001f;
            z = -d.y * o->dist * .001f;
        }
        o->target.x = Clamp(o->target.x + x * cosf(o->yaw) + z * sinf(o->yaw), -200, 200);
        o->target.z = Clamp(o->target.z + z * cosf(o->yaw) - x * sinf(o->yaw), -200, 200);
    }
    if (o->mode == 5 && !a->reduced)
        o->yaw += dt * .12f;
    Vector3 target = o->target;
    float pitch = o->pitch, dist = o->dist;
    if (o->mode == 1)
        pitch = 1.569f;
    if (o->mode == 2) {
        pitch = .614f;
    }
    if (o->mode == 3) {
        pitch = .013f;
        // Choose the nearest avenue on entry to street view.
        o->yaw = roundf(o->yaw / (PI * .5f)) * PI * .5f;
        dist = 31;
        target.y = 1.56f;
        target.x -= cosf(o->yaw) * 5.1f;
        target.z += sinf(o->yaw) * 5.1f;
    }
    if (o->mode == 4) {
        int p = lookup(&c->fleet, a->vehicle);
        if (p)
            target = vehicle_pos(c, p, a->alpha, NULL);
        else
            o->mode = 0;
    }
    // Keep the central crossing above the lesson or presentation controls.
    if (!a->hidden && !o->mode && (a->present || (a->learnMode == 1 && !a->page))) {
        float shift = dist * .115f;
        target = Vector3Add(target, V(sinf(o->yaw) * shift, 0, cosf(o->yaw) * shift));
    }
    a->camera = (Camera){Vector3Add(target, V(sinf(o->yaw) * cosf(pitch) * dist, sinf(pitch) * dist,
                                              cosf(o->yaw) * cosf(pitch) * dist)),
                         target, V(0, 1, 0), o->mode == 2 ? dist * .84f : 44,
                         o->mode == 2 ? CAMERA_ORTHOGRAPHIC : CAMERA_PERSPECTIVE};
}
// Hysteresis prevents rapid switching as the load changes. Only the city
// pass is resampled. Labels, text and pointer coordinates stay native.
static void draw_city(App *a) {
    Resolution *r = &a->resolution;
    if (r->mode)
        r->scaled = r->mode == 2;
    else if (!IsWindowMinimized() && GetFrameTime() < .5f) {
        r->seconds += GetFrameTime();
        r->frames++;
        if (r->seconds >= (r->scaled ? 4.f : 1.5f)) {
            float fps = r->frames / r->seconds;
            if (fps < 26)
                r->scaled = true;
            else if (fps > 53)
                r->scaled = false;
            r->frames = 0;
            r->seconds = 0;
        }
    }
    int w = GetScreenWidth() * 7 / 10, h = GetScreenHeight() * 7 / 10;
    if (!r->scaled || r->failed || w <= 0 || h <= 0) {
        r->scaled = false;
        prepare_backdrop(a, GetScreenWidth(), GetScreenHeight());
        render(a);
        return;
    }
    if (r->target.texture.width != w || r->target.texture.height != h) {
        if (r->target.id)
            UnloadRenderTexture(r->target);
        r->target = LoadRenderTexture(w, h);
        if (!IsRenderTextureValid(r->target) || !rlFramebufferComplete(r->target.id)) {
            r->failed = true;
            r->scaled = false;
            prepare_backdrop(a, GetScreenWidth(), GetScreenHeight());
            render(a);
            return;
        }
        SetTextureFilter(r->target.texture, TEXTURE_FILTER_BILINEAR);
    }
    prepare_backdrop(a, w, h);
    BeginTextureMode(r->target);
    render(a);
    EndTextureMode();
    rlDisableColorBlend();
    DrawTexturePro(r->target.texture, (Rectangle){0, 0, w, -h},
                   (Rectangle){0, 0, GetScreenWidth(), GetScreenHeight()}, PT(0, 0), 0, WHITE);
    rlDrawRenderBatchActive();
    rlEnableColorBlend();
}
// Exercise all directed pairs at the central junction without mutating the live model.
static bool check_turns(City *copy, const City *live) {
    memcpy(copy, live, sizeof *live);
    int n[] = {7, 11, 13, 17};
    int p = copy->fleet.head;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            int arrive = edge(&copy->g, n[i], 12), leave = edge(&copy->g, 12, n[j]);
            if (arrive < 0 || leave < 0)
                return false;
            Vehicle *v = copy->car + p;
            *v = (Vehicle){.node = n[i], .from = n[i], .pos = 85, .e = arrive};
            Vector3 last = vehicle_pos(copy, p, 0, NULL);
            v->from = n[i];
            v->node = 12;
            v->e = leave;
            for (int t = 0; t <= 160; t++) {
                v->pos = .1f * t;
                float heading;
                Vector3 point = vehicle_pos(copy, p, 0, &heading);
                float distance = Vector3Distance(point, last);
                if (!isfinite(heading) || !isfinite(distance) || distance > .41f ||
                    (t == 0 && distance > .001f))
                    return false;
                last = point;
            }
        }
    return true;
}
int main(int argc, char **argv) {
    App *a = calloc(1, sizeof *a);
    if (!a)
        return 1;
    a->c = calloc(1, sizeof(City));
    a->practice = calloc(1, sizeof(City));
    if (!a->c || !a->practice) {
        free(a->c);
        free(a->practice);
        free(a);
        return 1;
    }
    a->quality = 2;
    a->speed = 1;
    a->overlay = false;
    a->seed = 42;
    a->dest = 18;
    a->origin = 6;
    a->sensitivity = 1;
    bool capture = argc > 1 && !strcmp(argv[1], "--capture");
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1440, 810, "ASTRA    /    Meridian District");
    if (!IsWindowReady()) {
        free(a->practice);
        free(a->c);
        free(a);
        return 2;
    }
    bind_input();
    rlSetClipPlanes(.24, 1000.);
    a->resolution.failed = !can_scale();
    if (capture)
        a->resolution.mode = 1;
    SetWindowMinSize(1100, 680);
    if (!capture && (GetMonitorWidth(GetCurrentMonitor()) < 1440 ||
                     GetMonitorHeight(GetCurrentMonitor()) < 850)) {
        SetWindowSize((int)fmaxf(1100, GetMonitorWidth(GetCurrentMonitor()) - 48),
                      (int)fmaxf(680, GetMonitorHeight(GetCurrentMonitor()) - 86));
        SetWindowPosition(16, 28);
    }
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    install_embedded_assets();
    if (!capture) {
        FILE *prefs = fopen("settings.ast", "r");
        if (prefs) {
            int q, m, e, scale = 0;
            char line[80];
            if (fgets(line, sizeof line, prefs) &&
                (sscanf(line, "PREF2 %1d %1d %1d %1d", &q, &m, &e, &scale) >= 3 ||
                 sscanf(line, "PREF1 %1d %1d %1d %1d", &q, &m, &e, &scale) >= 3) &&
                q <= 5 && m <= 1 && e <= 1) {
                if (scale <= 2)
                    a->resolution.mode = scale;
                a->quality = q;
                a->reduced = m != 0;
                a->overlay = line[4] == '2' && e != 0;
            }
            fclose(prefs);
        }
    }
    reset(a, CLASSROOM);
    init(a->practice, 8, CLASSROOM);
    a->notice = 0;
    a->font = interface_font(32);
    a->bold =
        LoadFontEx(FileExists("C:/Windows/Fonts/segoeuib.ttf") ? "C:/Windows/Fonts/segoeuib.ttf"
                                                               : "C:/Windows/Fonts/segoeui.ttf",
                   36, NULL, 0);
    if (a->bold.texture.id == GetFontDefault().texture.id)
        a->bold = interface_font(36);
    SetTextureFilter(a->font.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(a->bold.texture, TEXTURE_FILTER_BILINEAR);
    build_world(&a->world, a->c);
    // Keep a separate byte snapshot so even a stray write to a queue or statistic
    // fails the automated graphics exercise. UI edits happen after this check.
    City *before = capture ? malloc(sizeof(City)) : NULL;
    int result = capture && !before ? 2 : 0;
    if (before) {
        bool passed = check_turns(before, a->c);
        printf("ASTRA: %s 16 directed junction paths\n", passed ? "PASS" : "FAIL");
        if (!passed)
            result = 6;
    }
    bool shortRun = capture && argc > 2 && !strcmp(argv[2], "--short");
    if (capture) {
        for (int kind = 0; kind <= RESCUE; kind++)
            for (int level = 0; level < 2; level++)
                if (!a->world.cars[level][kind].mesh.triangleCount)
                    result = 3;
    }
    double stamp = GetTime();
    while (!WindowShouldClose()) {
        float frame = GetFrameTime();
        if (frame > 0)
            a->meanFrame = a->meanFrame > 0 ? a->meanFrame * .92f + frame * .08f : frame;
        float dt = Clamp(GetFrameTime(), 0, .25f);
        a->elapsed += dt;
        a->notice -= dt;
        if (capture) {
            dt = 1.f / 30;
            a->elapsed = 4;
        }
        controls(a, dt);
        double start = GetTime();
        if (!a->paused)
            a->alpha += dt * HZ * a->speed;
        while (a->alpha >= 1) {
            step(a->c);
            a->alpha -= 1;
            if (a->c->limit && a->c->tick >= a->c->limit * 10) {
                a->paused = true;
                a->alpha = 0;
                break;
            }
        }
        a->ms = (float)((GetTime() - start) * 1000);
        BeginDrawing();
        if (before)
            memcpy(before, a->c, sizeof *before);
        prepare_lighting(a);
        draw_city(a);
        if (before && memcmp(before, a->c, sizeof *before))
            result = 4;
        ui(a);
        if (key_press(KEY_F9)) {
            rlDrawRenderBatchActive();
            TakeScreenshot("astra-view.png");
        }
        if (capture) {
            rlDrawRenderBatchActive();
            switch (a->frame) {
            case 6:
                TakeScreenshot("overview.png");
                break;
            case 9:
                a->more = true;
                a->page = 11;
                a->lab = 6;
                a->entry = 4;
                break;
            case 11:
                TakeScreenshot("lab.png");
                break;
            case 12:
                a->more = false;
                a->page = 2;
                SetWindowSize(1280, 720);
                break;
            case 15:
                TakeScreenshot("traffic.png");
                break;
            case 16:
                a->page = 0;
                SetWindowSize(1100, 680);
                for (int j = 0; j < 55; j++)
                    step(a->c);
                break;
            case 19:
                TakeScreenshot("small-home.png");
                SetWindowSize(1280, 720);
                break;
            case 20:
                a->present = true;
                a->slide = 2;
                break;
            case 22:
                TakeScreenshot("talk.png");
                break;
            case 24:
                a->present = false;
                a->page = 0;
                reset(a, BUSY_TRAFFIC);
                a->quality = 1;
                a->notice = 0;
                stamp = GetTime();
                break;
            case 74:
                printf("ASTRA: performance %.1f fps at %dx%d\n", 50 / (GetTime() - stamp),
                       GetScreenWidth(), GetScreenHeight());
                TakeScreenshot("rush.png");
                break;
            case 75:
                a->quality = 2;
                command(a->c, HOUR, 0, 22, 0);
                command(a->c, WEATHER, 0, 3, 0);
                break;
            case 78:
                TakeScreenshot("night.png");
                break;
            case 79:
                reset(a, CLASSROOM);
                a->notice = 0;
                a->more = true;
                a->page = 7;
                a->orbit = (Orbit){.mode = 1, .dist = 640};
                break;
            case 82:
                TakeScreenshot("navigation.png");
                break;
            case 83:
                a->page = 0;
                a->orbit = (Orbit){.yaw = .78f, .pitch = .732f, .dist = 78};
                break;
            case 86:
                TakeScreenshot("tools.png");
                break;
            case 87:
                a->page = 11;
                a->lab = 2;
                a->sandbox = true;
                break;
            case 90:
                TakeScreenshot("priority.png");
                break;
            case 91:
                a->page = 0;
                a->sandbox = false;
                reset(a, BUSY_TRAFFIC);
                a->notice = 0;
                for (int i = 0; i < 1100; i++)
                    step(a->c);
                break;
            case 94:
                TakeScreenshot("history.png");
                break;
            case 95:
                a->more = false;
                a->page = 10;
                break;
            case 98:
                TakeScreenshot("analytics.png");
                break;
            case 99:
                a->page = 0;
                a->hidden = true;
                reset(a, CLASSROOM);
                a->elapsed = 5;
                break;
            case 102:
                TakeScreenshot("district.png");
                break;
            case 103:
                a->hidden = false;
                a->more = true;
                a->page = 12;
                break;
            case 106:
                TakeScreenshot("scenario.png");
                break;
            case 107:
                a->page = 11;
                a->lab = 1;
                a->entry = 0;
                a->road = edge(&a->c->g, 11, 12);
                break;
            case 110:
                TakeScreenshot("queue.png");
                break;
            case 112:
                reset(a, BUSY_TRAFFIC);
                a->page = 0;
                a->quality = 1;
                a->notice = 0;
                a->resolution.mode = 2;
                break;
            case 115:
                reset(a, BUSY_TRAFFIC);
                a->notice = 0;
                stamp = GetTime();
                break;
            case 165:
                printf("ASTRA: scene %d%% %.1f fps at %dx%d\n", a->resolution.scaled ? 70 : 100,
                       50 / (GetTime() - stamp), GetScreenWidth(), GetScreenHeight());
                TakeScreenshot("scaled.png");
                a->page = 15;
                break;
            case 168:
                TakeScreenshot("settings.png");
                SetWindowSize(1200, 700);
                break;
            case 172:
                TakeScreenshot("resized.png");
                if (shortRun)
                    break;
                SetWindowSize(1280, 720);
                a->resolution.mode = 1;
                a->quality = 4;
                a->hidden = true;
                a->page = 0;
                a->orbit.mode = 3;
                a->orbit.yaw = 0;
                command(a->c, HOUR, 0, 17, 0);
                break;
            case 176:
                TakeScreenshot("street.png");
                command(a->c, WEATHER, 0, 3, 0);
                command(a->c, HOUR, 0, 21, 0);
                break;
            case 179:
                TakeScreenshot("rain.png");
                a->quality = 5;
                a->orbit = (Orbit){.yaw = .53f, .pitch = .53f, .dist = 49};
                command(a->c, WEATHER, 0, 0, 0);
                command(a->c, HOUR, 0, 17, 0);
                break;
            case 182:
                TakeScreenshot("golden.png");
                a->quality = 1;
                a->orbit = (Orbit){.yaw = .78f, .pitch = .75f, .dist = 71, .mode = 5};
                a->resolution.mode = 2;
                break;
            case 185:
                stamp = GetTime();
                break;
            case 210:
                printf("ASTRA: moving orbit at %d%% %.1f fps over 25 frames\n",
                       a->resolution.scaled ? 70 : 100, 25 / (GetTime() - stamp));
                TakeScreenshot("orbit.png");
                break;
            case 211:
                reset(a, CLASSROOM);
                a->notice = 0;
                a->more = false;
                a->hidden = false;
                a->page = 0;
                a->present = false;
                a->learnMode = 1;
                a->learnStep = 0;
                break;
            case 214:
                TakeScreenshot("learn-tour.png");
                a->learnMode = 2;
                a->learnFollow = true;
                break;
            case 217:
                TakeScreenshot("learn-events.png");
                a->learnMode = 3;
                a->quizIndex = 0;
                a->quizAnswer = 2;
                break;
            case 220:
                TakeScreenshot("learn-viva.png");
                break;
            }
        }
        clear_input();
        EndDrawing();
        a->frame++;
        if (capture && a->frame == (shortRun ? 174 : 222))
            break;
    }
    if (capture && a->frame != (shortRun ? 174 : 222))
        result = 5;
    printf("ASTRA: %d frames, %d static triangles, %d cached frames, %d cache rebuilds\n", a->frame,
           a->world.triangles, a->world.background.hits, a->world.background.misses);
    if (!capture) {
        FILE *prefs = fopen("settings.ast", "w");
        if (prefs) {
            fprintf(prefs, "PREF2 %d %d %d %d\n", a->quality, a->reduced, a->overlay,
                    a->resolution.mode);
            fclose(prefs);
        }
    }
    if (capture)
        printf("ASTRA: %s renderer state isolation and vehicle mesh checks (code %d)\n",
               result ? "FAIL" : "PASS", result);
    free(before);
    if (a->resolution.target.id)
        UnloadRenderTexture(a->resolution.target);
    unload_world(&a->world);
    UnloadFont(a->font);
    UnloadFont(a->bold);
    CloseWindow();
    free(a->practice);
    free(a->c);
    free(a);
    return result;
}
