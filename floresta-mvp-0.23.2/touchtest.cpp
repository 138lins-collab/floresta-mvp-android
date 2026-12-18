// SPDX-License-Identifier: MIT (veja LICENSE)
// touchtest.cpp - testa touch.h sem GPU (driver de video "dummy" do SDL): dedos -> teclas/mouse/joystick.
// g++ -std=c++17 touchtest.cpp $(sdl2-config --cflags --libs) && SDL_VIDEODRIVER=dummy ./a.out
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <algorithm>
#include <cstdio>
#include <vector>
struct ML { float px; };
static ML menuLayout(float, float) { return {2.0f}; }
static float textWidth(const char*, float px) { return px; }
static void emitText(float, float, const char*, float) {}
#include "touch.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++fails; } } while (0)

static void finger(SDL_Window* w, Uint32 type, SDL_FingerID id, float x, float y) {
    SDL_Event e; SDL_zero(e);
    e.type = type; e.tfinger.fingerId = id; e.tfinger.x = x; e.tfinger.y = y;
    CHECK(tch::handle(e, w));
}
static std::vector<SDL_Event> drain() {
    std::vector<SDL_Event> v; SDL_Event e;
    while (SDL_PollEvent(&e)) if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP || e.type == SDL_MOUSEMOTION || e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) v.push_back(e);
    return v;
}
// centro de um botao, normalizado
static void btnAt(const char* label, float W, float H, float& nx, float& ny) {
    for (const tch::Btn& b : tch::S().btns) if (!std::strcmp(b.label, label)) { float x, y, r; tch::bpos(b, W, H, x, y, r); nx = x / W; ny = y / H; return; }
    nx = ny = -1.0f;
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { std::printf("SDL_Init: %s\n", SDL_GetError()); return 1; }
    SDL_Window* w = SDL_CreateWindow("t", 0, 0, 1600, 720, 0);
    if (!w) { std::printf("janela: %s\n", SDL_GetError()); return 1; }
    const float W = 1600, H = 720;
    tch::init(true);
    tch::setContext(w, tch::kCPlay, true, 0);
    drain();

    // joystick: dedo na esquerda, arrasta 1 raio para a direita = andar de lado
    finger(w, SDL_FINGERDOWN, 1, 0.20f, 0.70f);
    const float R = tch::kJoyR * 720.0f;
    finger(w, SDL_FINGERMOTION, 1, (0.20f * W + R) / W, 0.70f);
    float f, s; bool run;
    CHECK(tch::moving());
    tch::stick(f, s, run, W, H);
    CHECK(s > 0.99f && std::fabs(f) < 0.01f && !run);
    // para cima = frente
    finger(w, SDL_FINGERMOTION, 1, 0.20f, (0.70f * H - 0.5f * R) / H);
    tch::stick(f, s, run, W, H);
    CHECK(f > 0.3f && f < 0.5f && std::fabs(s) < 0.01f);
    // alem do anel = correr (LSHIFT segurado)
    finger(w, SDL_FINGERMOTION, 1, 0.20f, (0.70f * H - 1.5f * R) / H);
    tch::stick(f, s, run, W, H);
    CHECK(run && f > 0.99f);
    CHECK(tch::keyState(W, H)[SDL_SCANCODE_LSHIFT] == 1);
    finger(w, SDL_FINGERUP, 1, 0.20f, 0.5f);
    CHECK(!tch::moving());
    CHECK(drain().empty());   // o joystick nao gera eventos (so estado)

    // PULAR = ESPACO (desce e sobe)
    float bx, by; btnAt("PULAR", W, H, bx, by);
    finger(w, SDL_FINGERDOWN, 2, bx, by);
    CHECK(tch::keyState(W, H)[SDL_SCANCODE_SPACE] == 1);   // segurado (voo livre sobe)
    finger(w, SDL_FINGERUP, 2, bx, by);
    auto ev = drain();
    CHECK(ev.size() == 2 && ev[0].type == SDL_KEYDOWN && ev[0].key.keysym.sym == SDLK_SPACE && ev[1].type == SDL_KEYUP);

    // olhar: metade direita, arrasta para a direita -> MOUSEMOTION com xrel > 0
    finger(w, SDL_FINGERDOWN, 3, 0.60f, 0.40f);
    finger(w, SDL_FINGERMOTION, 3, 0.65f, 0.40f);
    ev = drain();
    CHECK(ev.size() == 1 && ev[0].type == SDL_MOUSEMOTION && ev[0].motion.xrel > 0 && ev[0].motion.which == SDL_TOUCH_MOUSEID);
    // 80 px de 1600 => 75 "pixels" de mouse => 9 graus
    CHECK(ev.size() == 1 && ev[0].motion.xrel >= 74 && ev[0].motion.xrel <= 75);
    finger(w, SDL_FINGERUP, 3, 0.65f, 0.40f);

    // joystick e olhar ao mesmo tempo (dois dedos)
    finger(w, SDL_FINGERDOWN, 4, 0.10f, 0.80f);
    finger(w, SDL_FINGERDOWN, 5, 0.70f, 0.30f);
    finger(w, SDL_FINGERMOTION, 4, 0.10f, 0.60f);
    finger(w, SDL_FINGERMOTION, 5, 0.70f, 0.35f);
    tch::stick(f, s, run, W, H);
    CHECK(f > 0.9f);
    ev = drain();
    CHECK(ev.size() == 1 && ev[0].type == SDL_MOUSEMOTION && ev[0].motion.yrel > 0);
    finger(w, SDL_FINGERUP, 4, 0, 0); finger(w, SDL_FINGERUP, 5, 0, 0);

    // AGACHAR liga e desliga o CTRL
    btnAt("AGACHAR", W, H, bx, by);
    finger(w, SDL_FINGERDOWN, 6, bx, by); finger(w, SDL_FINGERUP, 6, bx, by);
    CHECK(tch::keyState(W, H)[SDL_SCANCODE_LCTRL] == 1);
    finger(w, SDL_FINGERDOWN, 6, bx, by); finger(w, SDL_FINGERUP, 6, bx, by);
    CHECK(tch::keyState(W, H)[SDL_SCANCODE_LCTRL] == 0);

    // SOCO = clique esquerdo
    btnAt("SOCO", W, H, bx, by);
    finger(w, SDL_FINGERDOWN, 7, bx, by); finger(w, SDL_FINGERUP, 7, bx, by);
    ev = drain();
    CHECK(ev.size() == 2 && ev[0].type == SDL_MOUSEBUTTONDOWN && ev[0].button.button == SDL_BUTTON_LEFT && ev[1].type == SDL_MOUSEBUTTONUP);

    // TOCHA: com a tocha na mao vira MAO (tecla 1)
    tch::setContext(w, tch::kCPlay, true, 1);
    btnAt("TOCHA", W, H, bx, by);
    finger(w, SDL_FINGERDOWN, 8, bx, by); finger(w, SDL_FINGERUP, 8, bx, by);
    ev = drain();
    CHECK(!ev.empty() && ev[0].key.keysym.sym == SDLK_1);
    // sem tocha o botao some (o toque vira olhar)
    tch::setContext(w, tch::kCPlay, false, 0);
    finger(w, SDL_FINGERDOWN, 9, bx, by); finger(w, SDL_FINGERUP, 9, bx, by);
    CHECK(drain().empty());

    // menu: o dedo vira mouse em coordenadas da janela
    tch::setContext(w, tch::kCTitle, false, 0);
    drain();
    finger(w, SDL_FINGERDOWN, 10, 0.5f, 0.5f);
    finger(w, SDL_FINGERMOTION, 10, 0.52f, 0.5f);
    finger(w, SDL_FINGERUP, 10, 0.52f, 0.5f);
    ev = drain();
    CHECK(ev.size() == 4);
    CHECK(ev.size() == 4 && ev[1].type == SDL_MOUSEBUTTONDOWN && ev[1].button.x == 800 && ev[1].button.y == 360);
    CHECK(ev.size() == 4 && ev[2].type == SDL_MOUSEMOTION && (ev[2].motion.state & SDL_BUTTON_LMASK) && ev[2].motion.xrel == 32);
    CHECK(ev.size() == 4 && ev[3].type == SDL_MOUSEBUTTONUP);

    // botoes de jogo nao aparecem no menu; VOLTAR aparece no mapa e manda ESC
    tch::setContext(w, tch::kCMap, false, 0);
    drain();
    btnAt("VOLTAR", W, H, bx, by);
    finger(w, SDL_FINGERDOWN, 11, bx, by); finger(w, SDL_FINGERUP, 11, bx, by);
    ev = drain();
    CHECK(!ev.empty() && ev[0].type == SDL_KEYDOWN && ev[0].key.keysym.sym == SDLK_ESCAPE);

    // trocar de tela com o dedo apertado no menu solta o botao do mouse
    tch::setContext(w, tch::kCTitle, false, 0);
    finger(w, SDL_FINGERDOWN, 12, 0.3f, 0.3f);
    drain();
    tch::setContext(w, tch::kCChar, false, 0);
    ev = drain();
    CHECK(ev.size() == 1 && ev[0].type == SDL_MOUSEBUTTONUP);

    std::printf(fails ? "touchtest: %d FALHA(S)\n" : "touchtest: ok\n", fails);
    SDL_DestroyWindow(w);
    SDL_Quit();
    return fails ? 1 : 0;
}
