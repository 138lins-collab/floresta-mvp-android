// SPDX-License-Identifier: MIT (veja LICENSE)
// touch.h - v0.22.5-android: controles de toque (joystick virtual + botoes) para celular e tablet.
// Ideia: o jogo continua falando so teclado e mouse. Este arquivo transforma os dedos em eventos SDL de tecla e de mouse
// (SDL_PushEvent), entao a logica do jogo nao muda:
//   * jogo:  metade esquerda = joystick (WASD analogico; empurrar alem do anel = correr), metade direita = olhar (vira MOUSEMOTION),
//            botoes = teclas (ESPACO, E, F, V, T, I, M, Q, ESC, 1/2) e SOCO = clique esquerdo. AGACHAR liga/desliga o CTRL.
//   * menus: o dedo vira o mouse (mover + clique esquerdo), com botoes extras onde o jogo pedia teclado (VOLTAR, GIRAR, + / -, < / >).
// Os eventos de mouse gerados aqui levam which = SDL_TOUCH_MOUSEID (o mapa usa isso para arrastar com um dedo).
// Desenho: circulos translucidos + rotulo com a fonte da interface, por cima de tudo (chamar antes do SwapWindow).
#pragma once
#include <cmath>
#include <cstdio>
#include <cstring>

namespace tch {

enum Ctx : int { kCPlay = 1, kCPause = 2, kCInv = 4, kCMap = 8, kCWorld = 16, kCChar = 32, kCTitle = 64 };
enum Kind : int { kTap = 0, kToggle = 1, kClick = 2 };

struct Btn {
    const char* label;
    int ctx;               // em quais telas aparece (mascara de Ctx)
    int kind;
    SDL_Keycode key; SDL_Scancode sc;
    // posicao: (ax, ay) em unidades de u = min(largura, altura); ax < 0 conta da direita, ay < 0 conta de baixo
    float ax, ay, r;
    SDL_FingerID finger = 0; bool down = false, on = false;
};

struct State {
    bool enabled = false;
    int ctx = kCTitle, lastCtx = -1;
    bool hasTorch = false; int slot = 0;
    // joystick
    bool joy = false; SDL_FingerID joyF = 0; float jx0 = 0, jy0 = 0, jx = 0, jy = 0;
    // olhar
    bool look = false; SDL_FingerID lookF = 0; float lx = 0, ly = 0, remX = 0, remY = 0;
    // mouse dos menus
    bool mouse = false; SDL_FingerID mouseF = 0; float mx = 0, my = 0;
    Uint8 keys[SDL_NUM_SCANCODES];
    char info[64] = "";   // linha pequena no alto (FPS, qualidade, resolucao)
    std::vector<Btn> btns;
};
inline State& S() { static State s; return s; }

constexpr float kDead = 0.18f;      // zona morta do joystick (fracao do raio)
constexpr float kJoyR = 0.13f;      // raio do joystick em u
constexpr float kRun  = 1.30f;      // dedo alem de 1,3 raio = correr

inline void init(bool enable) {
    State& s = S();
    s.enabled = enable;
    const int P = kCPlay, M = kCPause | kCInv | kCMap;
    s.btns = {
        // --- acao (canto de baixo, direita) ---
        {"PULAR",   P, kTap,    SDLK_SPACE, SDL_SCANCODE_SPACE, -0.15f, -0.17f, 0.090f},
        {"SOCO",    P, kClick,  0, SDL_SCANCODE_UNKNOWN,        -0.37f, -0.11f, 0.065f},
        {"USAR",    P, kTap,    SDLK_e, SDL_SCANCODE_E,         -0.15f, -0.40f, 0.065f},
        {"FALAR",   P, kTap,    SDLK_f, SDL_SCANCODE_F,         -0.34f, -0.31f, 0.060f},
        {"AGACHAR", P, kToggle, 0, SDL_SCANCODE_LCTRL,          -0.55f, -0.09f, 0.058f},
        {"TOCHA",   P, kTap,    SDLK_2, SDL_SCANCODE_2,         -0.13f, -0.61f, 0.058f},   // vira MAO quando a tocha esta na mao
        // --- sistema (linha de cima, esquerda) ---
        {"MENU",    P, kTap,    SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, 0.07f, 0.13f, 0.045f},
        {"MAPA",    P, kTap,    SDLK_m, SDL_SCANCODE_M,           0.17f, 0.13f, 0.045f},
        {"INV",     P, kTap,    SDLK_i, SDL_SCANCODE_I,           0.27f, 0.13f, 0.045f},
        {"CAM",     P, kTap,    SDLK_v, SDL_SCANCODE_V,           0.37f, 0.13f, 0.045f},
        {"HORA",    P, kTap,    SDLK_t, SDL_SCANCODE_T,           0.47f, 0.13f, 0.045f},
        {"QUAL",    P, kTap,    SDLK_q, SDL_SCANCODE_Q,           0.57f, 0.13f, 0.045f},
        {"RES",     P, kTap,    SDLK_F2, SDL_SCANCODE_F2,         0.67f, 0.13f, 0.045f},   // resolucao da cena 3D
        // --- menus ---
        {"VOLTAR",  M | kCWorld | kCChar, kTap, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, -0.09f, 0.09f, 0.060f},
        {"GIRAR",   kCInv, kTap, SDLK_r, SDL_SCANCODE_R,       -0.09f, 0.25f, 0.055f},
        {"+",       kCMap, kTap, SDLK_PLUS, SDL_SCANCODE_EQUALS,  -0.09f, 0.25f, 0.055f},
        {"-",       kCMap, kTap, SDLK_MINUS, SDL_SCANCODE_MINUS,  -0.09f, 0.39f, 0.055f},
        {"<",       kCWorld, kTap, SDLK_LEFT, SDL_SCANCODE_LEFT,   0.09f, -0.12f, 0.060f},
        {">",       kCWorld, kTap, SDLK_RIGHT, SDL_SCANCODE_RIGHT, 0.25f, -0.12f, 0.060f},
    };
}
inline bool enabled() { return S().enabled; }
inline void setInfo(const char* t) { std::snprintf(S().info, sizeof S().info, "%s", t ? t : ""); }

inline void bpos(const Btn& b, float W, float H, float& x, float& y, float& r) {
    const float u = std::fmin(W, H);
    x = b.ax < 0.0f ? W + b.ax * u : b.ax * u;
    y = b.ay < 0.0f ? H + b.ay * u : b.ay * u;
    r = b.r * u;
}
inline bool visible(const Btn& b) {
    const State& s = S();
    if (!(b.ctx & s.ctx)) return false;
    if (!std::strcmp(b.label, "TOCHA") && !s.hasTorch) return false;
    return true;
}
inline const char* labelOf(const Btn& b) {
    if (!std::strcmp(b.label, "TOCHA") && S().slot == 1) return "MAO";
    return b.label;
}

inline void pushKey(Uint32 type, SDL_Keycode k, SDL_Scancode sc) {
    SDL_Event ev; std::memset(&ev, 0, sizeof ev);
    ev.type = type;
    ev.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    ev.key.repeat = 0;
    ev.key.keysym.sym = k; ev.key.keysym.scancode = sc;
    SDL_PushEvent(&ev);
}
inline void pushMotion(SDL_Window* win, float x, float y, float xr, float yr, Uint32 state) {
    SDL_Event ev; std::memset(&ev, 0, sizeof ev);
    ev.type = SDL_MOUSEMOTION;
    ev.motion.windowID = SDL_GetWindowID(win);
    ev.motion.which = SDL_TOUCH_MOUSEID;
    ev.motion.state = state;
    ev.motion.x = int(x); ev.motion.y = int(y);
    ev.motion.xrel = int(xr); ev.motion.yrel = int(yr);
    SDL_PushEvent(&ev);
}
inline void pushButton(SDL_Window* win, bool down, float x, float y) {
    SDL_Event ev; std::memset(&ev, 0, sizeof ev);
    ev.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    ev.button.windowID = SDL_GetWindowID(win);
    ev.button.which = SDL_TOUCH_MOUSEID;
    ev.button.button = SDL_BUTTON_LEFT;
    ev.button.state = down ? SDL_PRESSED : SDL_RELEASED;
    ev.button.clicks = 1;
    ev.button.x = int(x); ev.button.y = int(y);
    SDL_PushEvent(&ev);
}

// Solta tudo (troca de tela, app em segundo plano): evita joystick "preso" ou mouse com o botao apertado.
inline void releaseAll(SDL_Window* win) {
    State& s = S();
    if (s.mouse) pushButton(win, false, s.mx, s.my);
    s.joy = s.look = s.mouse = false;
    for (Btn& b : s.btns) if (b.kind != kToggle) b.down = false; else b.finger = 0;
}

// Chamar uma vez por quadro, antes do SDL_PollEvent.
inline void setContext(SDL_Window* win, int screenCtx, bool hasTorch, int slot) {
    State& s = S();
    s.ctx = screenCtx; s.hasTorch = hasTorch; s.slot = slot;
    if (s.ctx != s.lastCtx) {
        releaseAll(win);
        if (s.ctx != kCPlay) for (Btn& b : s.btns) if (b.kind == kToggle) b.on = false;   // agachar desliga ao abrir um menu
        s.lastCtx = s.ctx;
    }
}

// Trata eventos de dedo. Retorna true se o evento foi consumido (o jogo deve ignora-lo).
inline bool handle(const SDL_Event& e, SDL_Window* win) {
    State& s = S();
    if (!s.enabled) return false;
    if (e.type == SDL_APP_WILLENTERBACKGROUND) { releaseAll(win); return false; }
    if (e.type != SDL_FINGERDOWN && e.type != SDL_FINGERMOTION && e.type != SDL_FINGERUP) return false;
    int ww = 1, wh = 1;
    SDL_GetWindowSize(win, &ww, &wh);
    const float W = float(ww), H = float(wh);
    const float x = e.tfinger.x * W, y = e.tfinger.y * H;
    const SDL_FingerID f = e.tfinger.fingerId;

    if (e.type == SDL_FINGERDOWN) {
        for (Btn& b : s.btns) {
            if (!visible(b)) continue;
            float bx, by, br; bpos(b, W, H, bx, by, br);
            const float dx = x - bx, dy = y - by;
            if (dx * dx + dy * dy > br * br * 1.35f) continue;
            if (b.kind == kToggle) { b.on = !b.on; b.finger = f; return true; }
            b.down = true; b.finger = f;
            if (b.kind == kClick) pushButton(win, true, W * 0.5f, H * 0.5f);
            else {
                SDL_Keycode k = b.key; SDL_Scancode sc = b.sc;
                if (!std::strcmp(b.label, "TOCHA") && s.slot == 1) { k = SDLK_1; sc = SDL_SCANCODE_1; }
                pushKey(SDL_KEYDOWN, k, sc);
            }
            return true;
        }
        if (s.ctx == kCPlay) {
            if (x < W * 0.45f && !s.joy) { s.joy = true; s.joyF = f; s.jx0 = s.jx = x; s.jy0 = s.jy = y; }
            else if (x >= W * 0.45f && !s.look) { s.look = true; s.lookF = f; s.lx = x; s.ly = y; s.remX = s.remY = 0.0f; }
            return true;
        }
        if (!s.mouse) {
            s.mouse = true; s.mouseF = f; s.mx = x; s.my = y;
            pushMotion(win, x, y, 0.0f, 0.0f, 0);
            pushButton(win, true, x, y);
        }
        return true;
    }

    if (e.type == SDL_FINGERMOTION) {
        if (s.joy && f == s.joyF) { s.jx = x; s.jy = y; return true; }
        if (s.look && f == s.lookF) {
            // meia largura da tela = ~90 graus (o jogo aplica kMouseSens = 0,12 grau por pixel)
            const float gain = 1500.0f / std::fmax(W, 1.0f);
            float dx = (x - s.lx) * gain + s.remX, dy = (y - s.ly) * gain * 0.8f + s.remY;
            const float ix = std::trunc(dx), iy = std::trunc(dy);
            s.remX = dx - ix; s.remY = dy - iy;
            s.lx = x; s.ly = y;
            if (ix != 0.0f || iy != 0.0f) pushMotion(win, W * 0.5f, H * 0.5f, ix, iy, 0);
            return true;
        }
        if (s.mouse && f == s.mouseF) {
            pushMotion(win, x, y, x - s.mx, y - s.my, SDL_BUTTON_LMASK);
            s.mx = x; s.my = y;
            return true;
        }
        return true;
    }

    // SDL_FINGERUP
    if (s.joy && f == s.joyF) { s.joy = false; return true; }
    if (s.look && f == s.lookF) { s.look = false; return true; }
    if (s.mouse && f == s.mouseF) { s.mouse = false; pushButton(win, false, x, y); return true; }
    for (Btn& b : s.btns) if (b.down && b.finger == f) {
        b.down = false;
        if (b.kind == kClick) pushButton(win, false, W * 0.5f, H * 0.5f);
        else if (b.kind == kTap) pushKey(SDL_KEYUP, b.key, b.sc);
    }
    return true;
}

// Joystick: frente/lado em [-1, 1] (mesmo sinal de W-S e D-A).
inline bool moving() { return S().enabled && S().joy; }
inline void stick(float& fwd, float& side, bool& run, float W, float H) {
    const State& s = S();
    fwd = side = 0.0f; run = false;
    if (!s.joy) return;
    const float R = kJoyR * std::fmin(W, H);
    float dx = (s.jx - s.jx0) / R, dy = (s.jy - s.jy0) / R;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < kDead) return;
    run = len > kRun;
    const float k = (std::fmin(len, 1.0f) - kDead) / (1.0f - kDead) / len;
    side = dx * k; fwd = -dy * k;
}

// Teclado do jogo + teclas seguradas pelos botoes (AGACHAR ligado, PULAR apertado no voo, correr pelo joystick).
inline const Uint8* keyState(float W, float H) {
    State& s = S();
    int n = 0;
    const Uint8* k = SDL_GetKeyboardState(&n);
    std::memcpy(s.keys, k, size_t(std::min(n, int(SDL_NUM_SCANCODES))));
    if (!s.enabled) return s.keys;
    for (const Btn& b : s.btns) {
        if (!visible(b) || b.sc == SDL_SCANCODE_UNKNOWN) continue;
        if ((b.kind == kToggle && b.on) || (b.kind == kTap && b.down)) s.keys[b.sc] = 1;
    }
    float f, sd; bool run;
    stick(f, sd, run, W, H);
    if (run) s.keys[SDL_SCANCODE_LSHIFT] = 1;
    return s.keys;
}

// ------------------------------------------------------------------ desenho
inline void circle(float cx, float cy, float r, float a0, float a1, float rr, float gg, float bb) {
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(rr, gg, bb, a0);
    glVertex2f(cx, cy);
    glColor4f(rr, gg, bb, a1);
    for (int i = 0; i <= 32; ++i) { const float t = float(i) * 6.2831853f / 32.0f; glVertex2f(cx + std::cos(t) * r, cy + std::sin(t) * r); }
    glEnd();
}
inline void ring(float cx, float cy, float r, float th, float a) {
    glBegin(GL_TRIANGLE_STRIP);
    glColor4f(1.0f, 1.0f, 1.0f, a);
    for (int i = 0; i <= 32; ++i) {
        const float t = float(i) * 6.2831853f / 32.0f, c = std::cos(t), sn = std::sin(t);
        glVertex2f(cx + c * r, cy + sn * r); glVertex2f(cx + c * (r - th), cy + sn * (r - th));
    }
    glEnd();
}

// w, h = tamanho do framebuffer; ww, wh = tamanho da janela (os dedos vem em coordenadas da janela).
inline void draw(int w, int h, int ww, int wh) {
    const State& s = S();
    if (!s.enabled) return;
    const float W = float(w), H = float(h), u = std::fmin(W, H);
    const float sx = W / float(std::max(ww, 1)), sy = H / float(std::max(wh, 1));
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D); glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (s.ctx == kCPlay) {   // joystick
        const float R = kJoyR * u;
        float cx = 0.17f * W, cy = H - 0.30f * u, kx = cx, ky = cy;
        if (s.joy) {
            cx = s.jx0 * sx; cy = s.jy0 * sy;
            float dx = (s.jx - s.jx0) * sx, dy = (s.jy - s.jy0) * sy;
            const float l = std::sqrt(dx * dx + dy * dy);
            if (l > R) { dx *= R / l; dy *= R / l; }
            kx = cx + dx; ky = cy + dy;
        }
        circle(cx, cy, R, 0.10f, s.joy ? 0.22f : 0.12f, 0.0f, 0.0f, 0.0f);
        ring(cx, cy, R, std::fmax(2.0f, 0.006f * u), s.joy ? 0.55f : 0.30f);
        circle(kx, ky, R * 0.42f, s.joy ? 0.55f : 0.30f, s.joy ? 0.40f : 0.20f, 1.0f, 1.0f, 1.0f);
    }
    const float basePx = menuLayout(W, H).px * 0.55f;
    for (const Btn& b : s.btns) {
        if (!visible(b)) continue;
        float bx, by, br; bpos(b, W, H, bx, by, br);
        const bool act = b.down || (b.kind == kToggle && b.on);
        circle(bx, by, br, act ? 0.55f : 0.30f, act ? 0.45f : 0.18f, act ? 0.95f : 0.0f, act ? 0.80f : 0.0f, act ? 0.45f : 0.0f);
        ring(bx, by, br, std::fmax(2.0f, 0.005f * u), act ? 0.85f : 0.45f);
    }
    glBegin(GL_QUADS);   // rotulos (fonte da interface: desenhados no glEnd)
    for (const Btn& b : s.btns) {
        if (!visible(b)) continue;
        float bx, by, br; bpos(b, W, H, bx, by, br);
        const char* t = labelOf(b);
        const float tw1 = textWidth(t, 1.0f);
        const float px = std::fmin(basePx * (br / (0.06f * u)), 1.55f * br / std::fmax(tw1, 0.01f));
        glColor4f(1.0f, 1.0f, 1.0f, 0.92f);
        emitText(bx - textWidth(t, px) * 0.5f, by - 3.5f * px, t, px);
    }
    if (s.info[0]) {   // FPS etc., centralizado no alto
        const float px = basePx * 0.8f;
        glColor4f(1.0f, 1.0f, 1.0f, 0.75f);
        emitText(W * 0.5f - textWidth(s.info, px) * 0.5f, 0.012f * H, s.info, px);
    }
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

}  // namespace tch
