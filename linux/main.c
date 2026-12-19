#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "jni.h"
#include "font.h"

#define W 160
#define H 120
#define LW 640
#define LH 480

void Java_com_shute_guillem_Native_init(JNIEnv *env, jclass c);
void Java_com_shute_guillem_Native_restart(JNIEnv *env, jclass c);
void Java_com_shute_guillem_Native_frame(JNIEnv *env, jclass c, jfloat dt, jfloat mx, jfloat mz,
        jboolean jumpPressed, jboolean jumpHeld, jboolean run, jfloat dyaw, jfloat dpitch, jboolean title, jintArray out);
jint Java_com_shute_guillem_Native_gems(JNIEnv *env, jclass c);
jint Java_com_shute_guillem_Native_total(JNIEnv *env, jclass c);
jint Java_com_shute_guillem_Native_height(JNIEnv *env, jclass c);
jint Java_com_shute_guillem_Native_deaths(JNIEnv *env, jclass c);
jint Java_com_shute_guillem_Native_won(JNIEnv *env, jclass c);
jfloat Java_com_shute_guillem_Native_vy(JNIEnv *env, jclass c);

static void set_region(JNIEnv *env, jintArray arr, jint start, jint len, const jint *buf) {
    (void)env;
    memcpy(arr + start, buf, (size_t)len * sizeof(jint));
}
static const struct JNIN jni_tabla = { set_region };
static JNIEnv envobj = &jni_tabla;
#define ENV (&envobj)
#define NAT(n) Java_com_shute_guillem_Native_##n

static Mix_Chunk *make_tone(float f0, float f1, float dur) {
    int sr = 44100, n = (int)(sr * dur);
    Sint16 *d = malloc((size_t)n * 2 * sizeof(Sint16));
    double ph = 0;
    if (!d) return NULL;
    for (int i = 0; i < n; i++) {
        float t = (float)i / n;
        double f = f0 + (f1 - f0) * t;
        ph += 2 * M_PI * f / sr;
        Sint16 v = (Sint16)(sin(ph) * 9000 * (1 - t));
        d[i * 2] = v; d[i * 2 + 1] = v;
    }
    return Mix_QuickLoad_RAW((Uint8 *)d, (Uint32)n * 2 * sizeof(Sint16));
}

static void draw_text(SDL_Renderer *r, int x, int y, int s, const char *t, Uint8 cr, Uint8 cg, Uint8 cb) {
    for (int pass = 0; pass < 2; pass++) {
        int ox = pass == 0 ? s : 0, oy = pass == 0 ? s : 0;
        if (pass == 0) SDL_SetRenderDrawColor(r, 0, 0, 0, 255); else SDL_SetRenderDrawColor(r, cr, cg, cb, 255);
        int cx = x;
        for (const char *p = t; *p; p++) {
            const unsigned char *g = font_glyph(*p);
            for (int row = 0; row < 5; row++)
                for (int col = 0; col < 3; col++)
                    if (g[row] & (4 >> col)) { SDL_Rect q = { cx + col * s + ox, y + row * s + oy, s, s }; SDL_RenderFillRect(r, &q); }
            cx += 4 * s;
        }
    }
}
static int text_w(const char *t, int s) { return (int)strlen(t) * 4 * s - s; }
static void draw_center(SDL_Renderer *r, int y, int s, const char *t) { draw_text(r, (LW - text_w(t, s)) / 2, y, s, t, 255, 255, 255); }

static float axis(SDL_GameController *gc, SDL_GameControllerAxis a) {
    if (!gc) return 0;
    float v = SDL_GameControllerGetAxis(gc, a) / 32767.0f;
    if (fabsf(v) < 0.22f) return 0;
    return v > 1 ? 1 : (v < -1 ? -1 : v);
}

int main(int argc, char **argv) {
    int max_frames = 0; const char *shot = NULL; int skip_title = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-frames") && i + 1 < argc) max_frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-shot") && i + 1 < argc) shot = argv[++i];
        else if (!strcmp(argv[i], "-jugar")) skip_title = 1;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    int audio_ok = 0;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0 && Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) == 0) audio_ok = 1;
    else fprintf(stderr, "Audio no disponible: %s\n", SDL_GetError());
    char *base = SDL_GetBasePath();
    char path[1024];
    Mix_Chunk *s_jump = NULL, *s_gem = NULL, *s_dead = NULL, *s_win = NULL; Mix_Music *bgm = NULL;
    if (audio_ok) {
        s_jump = make_tone(300, 600, 0.18f); s_gem = make_tone(900, 1500, 0.2f);
        s_dead = make_tone(300, 60, 0.5f); s_win = make_tone(500, 1300, 0.8f);
        snprintf(path, sizeof path, "%sbgm.mp3", base ? base : "");
        bgm = Mix_LoadMUS(path);
        if (!bgm) fprintf(stderr, "Sin musica (%s): %s\n", path, Mix_GetError());
    }
    SDL_Window *win = SDL_CreateWindow("Guillem the Frutem Adventure", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720, SDL_WINDOW_RESIZABLE);
    if (!win) { fprintf(stderr, "ventana: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(ren, LW, LH);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    if (!tex) { fprintf(stderr, "textura: %s\n", SDL_GetError()); return 1; }
    SDL_Texture *title_tex = NULL; int title_w = 0, title_h = 0;
    snprintf(path, sizeof path, "%stitle.bmp", base ? base : "");
    SDL_Surface *ts = SDL_LoadBMP(path);
    if (ts) { title_w = ts->w; title_h = ts->h; title_tex = SDL_CreateTextureFromSurface(ren, ts); SDL_FreeSurface(ts); }

    SDL_GameController *gc = NULL;
    for (int i = 0; i < SDL_NumJoysticks() && !gc; i++) if (SDL_IsGameController(i)) gc = SDL_GameControllerOpen(i);

    NAT(init)(ENV, NULL);
    static int out[W * H];
    int title = !skip_title, running = 1, mouse_rel = 0;
    int last_gems = 0, last_deaths = 0, last_won = 0; float last_vy = 0;
    int prev_jump = 0, prev_start = 0;
    float dyaw_acc = 0, dpitch_acc = 0;
    Uint64 last = SDL_GetPerformanceCounter(); long frames = 0;
    if (skip_title) { NAT(restart)(ENV, NULL); if (bgm) Mix_PlayMusic(bgm, -1); }

    while (running) {
        SDL_Event e; int start_ev = 0;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_ESCAPE) running = 0;
                else if (e.key.keysym.sym == SDLK_RETURN) start_ev = 1;
            } else if (e.type == SDL_MOUSEMOTION && mouse_rel) { dyaw_acc += e.motion.xrel * 0.0035f; dpitch_acc += e.motion.yrel * 0.0025f; }
            else if (e.type == SDL_MOUSEBUTTONDOWN && title) start_ev = 1;
            else if (e.type == SDL_CONTROLLERDEVICEADDED && !gc) gc = SDL_GameControllerOpen(e.cdevice.which);
            else if (e.type == SDL_CONTROLLERDEVICEREMOVED && gc && !SDL_GameControllerGetAttached(gc)) { SDL_GameControllerClose(gc); gc = NULL; }
            else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_START || e.cbutton.button == SDL_CONTROLLER_BUTTON_A) start_ev = 1;
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_BACK) running = 0;
            }
        }
        const Uint8 *ks = SDL_GetKeyboardState(NULL);
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)((double)(now - last) / SDL_GetPerformanceFrequency()); last = now;
        if (dt > 0.1f) dt = 0.1f;

        float mx = 0, mz = 0;
        if (ks[SDL_SCANCODE_A] || ks[SDL_SCANCODE_LEFT]) mx -= 1;
        if (ks[SDL_SCANCODE_D] || ks[SDL_SCANCODE_RIGHT]) mx += 1;
        if (ks[SDL_SCANCODE_W] || ks[SDL_SCANCODE_UP]) mz += 1;
        if (ks[SDL_SCANCODE_S] || ks[SDL_SCANCODE_DOWN]) mz -= 1;
        float lx = axis(gc, SDL_CONTROLLER_AXIS_LEFTX), ly = axis(gc, SDL_CONTROLLER_AXIS_LEFTY);
        if (lx || ly) { mx = lx; mz = -ly; }
        float rx = axis(gc, SDL_CONTROLLER_AXIS_RIGHTX), ry = axis(gc, SDL_CONTROLLER_AXIS_RIGHTY);
        dyaw_acc += rx * 2.6f * dt; dpitch_acc += ry * 1.6f * dt;
        int jump = ks[SDL_SCANCODE_SPACE] || (gc && SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_A));
        int run = ks[SDL_SCANCODE_LSHIFT] || ks[SDL_SCANCODE_RSHIFT]
            || (gc && (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_X) || SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_B)
                       || SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 8000))
            || hypotf(mx, mz) > 0.95f;
        if (ks[SDL_SCANCODE_SPACE]) start_ev |= title;
        int jump_press = jump && !prev_jump; prev_jump = jump;
        int start_press = start_ev && !prev_start; prev_start = start_ev;
        (void)start_press;

        int won = NAT(won)(ENV, NULL);
        if (title) {
            if (start_ev) { title = 0; NAT(restart)(ENV, NULL); if (bgm) Mix_PlayMusic(bgm, -1); last_gems = last_deaths = last_won = 0; }
        } else if (won && start_ev) { NAT(restart)(ENV, NULL); last_gems = last_deaths = last_won = 0; }

        if (!title && !mouse_rel) { SDL_SetRelativeMouseMode(SDL_TRUE); mouse_rel = 1; }
        if (title && mouse_rel) { SDL_SetRelativeMouseMode(SDL_FALSE); mouse_rel = 0; }

        NAT(frame)(ENV, NULL, dt, mx, mz, jump_press, jump, run, dyaw_acc, dpitch_acc, title, out);
        dyaw_acc = 0; dpitch_acc = 0;

        if (!title && audio_ok) {
            int g = NAT(gems)(ENV, NULL), d = NAT(deaths)(ENV, NULL), w = NAT(won)(ENV, NULL); float vy = NAT(vy)(ENV, NULL);
            if (g > last_gems && s_gem) Mix_PlayChannel(-1, s_gem, 0);
            if (d > last_deaths && s_dead) Mix_PlayChannel(-1, s_dead, 0);
            if (w && !last_won && s_win) Mix_PlayChannel(-1, s_win, 0);
            if (vy > 5.f && last_vy < 2.f && s_jump) Mix_PlayChannel(-1, s_jump, 0);
            last_gems = g; last_deaths = d; last_won = w; last_vy = vy;
        }

        SDL_UpdateTexture(tex, NULL, out, W * 4);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        if (title) {
            if (title_tex) { int dh = 330, dw = title_w * dh / title_h; SDL_Rect dr = { (LW - dw) / 2, 12, dw, dh }; SDL_RenderCopy(ren, title_tex, NULL, &dr); }
            if ((SDL_GetTicks() / 500) % 2 == 0) draw_center(ren, 400, 4, "PULSA ENTER O A");
        } else {
            char hud[96];
            snprintf(hud, sizeof hud, "GEMAS %d/%d   ALTURA %dM", NAT(gems)(ENV, NULL), NAT(total)(ENV, NULL), NAT(height)(ENV, NULL));
            draw_text(ren, 14, 12, 3, hud, 255, 255, 255);
            if (NAT(won)(ENV, NULL)) { draw_center(ren, 190, 6, "LO CONSEGUISTE!"); draw_center(ren, 250, 3, "PULSA ENTER O A PARA REINICIAR"); }
        }
        SDL_RenderPresent(ren);
        frames++;
        if (max_frames && frames >= max_frames) break;
        SDL_Delay(2);
    }
    if (shot) {
        SDL_Surface *s = SDL_CreateRGBSurfaceFrom(out, W, H, 32, W * 4, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (s) { SDL_SaveBMP(s, shot); SDL_FreeSurface(s); }
    }
    printf("Guillem: %ld fotogramas, gemas %d/%d\n", frames, NAT(gems)(ENV, NULL), NAT(total)(ENV, NULL));
    if (audio_ok) Mix_CloseAudio();
    SDL_Quit();
    return 0;
}
