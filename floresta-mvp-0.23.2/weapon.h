// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// weapon.h - revolver em primeira pessoa (HUD 2D). Inclua depois de <SDL2/SDL_opengl.h> e "tex_gl.h".
//
//  * Sprites : weapon_art.h (pixel art como texto) -> texturas 8-bit recortadas no tex_core ("{GUN", "{REL0"...).
//              Desenhados com GLTextures (alpha test) em escala inteira: pixels nitidos, sem filtro.
//  * Tiro    : clique esquerdo. Sprite "{GUNFIRE" por 0,12 s + clarao aditivo (estrela na boca do cano +
//              lampejo leve na tela) + coice. Sem marca de bala e sem projeteis (so efeito visual).
//  * Recarga : R (ou clique com o tambor vazio): {REL0 -> {REL1 (cartucho gasto cai) -> {REL2 (cartucho entra) -> {REL0.
//  * Custo   : nenhum trabalho fora dos 2-3 quads por quadro; nenhuma alocacao no loop.
#pragma once
#include "tex_gl.h"
#include "weapon_art.h"
#include <algorithm>
#include <cmath>

namespace wpn {

constexpr int   kMag = 6;          // balas no tambor
constexpr float kFireCd = 0.40f;   // tempo ate poder atirar de novo
constexpr float kFireFrame = 0.12f;// quanto tempo o sprite "atirando" fica na tela
// fases da recarga (segundos desde o inicio)
constexpr float kRel0 = 0.22f, kRel1 = 0.80f, kRel2 = 1.20f, kRelEnd = 1.45f;
// posicao da boca do cano no sprite {GUNFIRE (em pixels do sprite)
constexpr float kMuzzleX = 7.0f, kMuzzleY = 6.0f;

enum class St { Idle, Fire, Reload };

struct Weapon {
    int   ammo = kMag;
    St    st = St::Idle;
    float t = 0.0f;       // tempo no estado atual
    float flash = 0.0f;   // 1 -> 0 em ~0,09 s
    float kick = 0.0f;    // coice, 1 -> 0
    float pop = 0.0f;     // "saca" a arma de volta apos recarregar
    float bobAmp = 0.0f, bobPh = 0.0f;
    unsigned seed = 1u;
    bool  filled = false;
    int idle = -1, fire = -1, rel[3] = {-1, -1, -1}, cart = -1, shell = -1;   // ids na TexLib

    bool ready() const { return idle >= 0; }

    void reload() {
        if (st != St::Idle || ammo >= kMag) return;
        st = St::Reload; t = 0.0f; filled = false;
    }
    void shoot() {
        if (st != St::Idle) return;
        if (ammo <= 0) { reload(); return; }   // tambor vazio: clique recarrega
        --ammo; st = St::Fire; t = 0.0f; flash = 1.0f; kick = 1.0f;
        seed = seed * 1664525u + 1013904223u;
    }
    void update(float dt, bool moving) {
        t += dt;
        flash = std::max(0.0f, flash - dt * 11.0f);
        kick  = std::max(0.0f, kick - dt * 6.0f);
        pop   = std::max(0.0f, pop - dt * 5.0f);
        bobAmp += ((moving && st != St::Reload ? 1.0f : 0.0f) - bobAmp) * std::min(1.0f, dt * 8.0f);
        if (moving) bobPh += dt * 7.5f;
        if (st == St::Fire && t >= kFireCd) { st = St::Idle; t = 0.0f; }
        if (st == St::Reload) {
            if (!filled && t >= kRel2) { ammo = kMag; filled = true; }
            if (t >= kRelEnd) { st = St::Idle; t = 0.0f; pop = 1.0f; }
        }
    }
};

// Cria as texturas do revolver na biblioteca. Chame uma vez (depois de criar o contexto GL nao e necessario:
// o upload e preguicoso).
inline void load(tex::TexLib& L, Weapon& w) {
    std::vector<uint8_t> px;
    uint8_t pal[768] = {};
    for (int i = 0; i < wart::kPalN; ++i) for (int c = 0; c < 3; ++c) pal[i * 3 + c] = wart::kPal[i][c];
    for (const wart::Art& a : wart::kArt) {
        px.assign(size_t(a.w) * size_t(a.h), 0);
        for (int y = 0; y < a.h; ++y)
            for (int x = 0; x < a.w; ++x) {
                const char ch = a.rows[y][x];
                px[size_t(y) * size_t(a.w) + size_t(x)] = ch == '.' ? 0 : uint8_t(ch - 'a' + 1);
            }
        std::string err;
        if (L.add(a.name, a.w, a.h, px.data(), pal, wart::kPalN, tex::TexLib::Policy::Reject, &err) < 0)
            std::fprintf(stderr, "arma: %s\n", err.c_str());
    }
    w.idle = L.find("{GUN");     w.fire = L.find("{GUNFIRE");
    w.rel[0] = L.find("{REL0"); w.rel[1] = L.find("{REL1"); w.rel[2] = L.find("{REL2");
    w.cart = L.find("{CART");    w.shell = L.find("{SHELL");
}

namespace detail {
inline void quad(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(x, y);     glTexCoord2f(1, 0); glVertex2f(x + w, y);
    glTexCoord2f(1, 1); glVertex2f(x + w, y + h); glTexCoord2f(0, 1); glVertex2f(x, y + h);
    glEnd();
}
inline void rect(float x0, float y0, float x1, float y1) {
    glVertex2f(x0, y0); glVertex2f(x1, y0); glVertex2f(x1, y1); glVertex2f(x0, y1);
}
inline float rnd(unsigned& s) { s = s * 1664525u + 1013904223u; return float((s >> 8) & 0xFFFF) / 65535.0f; }
inline float ease(float a) { a = std::min(1.0f, std::max(0.0f, a)); return a * a * (3.0f - 2.0f * a); }

// sprite (textura de recorte) em escala inteira S; (x, y) = canto superior esquerdo na tela
inline void sprite(tex::TexLib& L, tex::GLTextures& gl, int id, float x, float y, float S, float shade) {
    if (id < 0) return;
    glEnable(GL_TEXTURE_2D);
    gl.bind(L, id);
    glColor3f(shade, shade, shade);
    quad(std::floor(x), std::floor(y), float(L.get(id).w) * S, float(L.get(id).h) * S);
}
}  // namespace detail

// Desenha arma + mira + municao. light: 0..1 (brilho do ambiente). Deixa o GL como os outros overlays.
inline void draw(tex::TexLib& L, tex::GLTextures& gl, const Weapon& g, int w, int h, float light, bool showGun = true) {
    using namespace detail;
    if (!g.ready()) return;
    const float fw = float(w), fh = float(h);
    const float S = float(std::max(2, h / 120));   // escala inteira: pixels do sprite nitidos
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG);
    glDisable(GL_BLEND);

    const float shade = std::min(1.0f, std::max(0.40f, 0.45f + light * 1.6f) + g.flash * 0.45f);
    const float bx = std::sin(g.bobPh) * g.bobAmp * 1.3f * S;
    const float by = (1.0f - std::cos(g.bobPh * 2.0f)) * 0.5f * g.bobAmp * 1.1f * S;

    if (!showGun) {
        // 3a pessoa: sem sprite da arma (so mira e municao)
    } else if (g.st == St::Reload) {
        // quadros {REL*}: 96x48, centrados; sobem ao iniciar e descem ao terminar
        const float x0 = fw * 0.60f - 48.0f * S;
        const float lift = (1.0f - ease(g.t / kRel0)) * 22.0f * S + ease((g.t - (kRel2 + 0.05f)) / (kRelEnd - kRel2 - 0.05f)) * 26.0f * S;
        const float y0 = fh - 48.0f * S + lift;
        const int id = g.t < kRel0 ? g.rel[0] : (g.t < kRel1 ? g.rel[1] : (g.t < kRel2 ? g.rel[2] : g.rel[0]));
        sprite(L, gl, id, x0, y0, S, shade);
        if (g.t >= kRel0 && g.t < kRel1) {            // cartucho gasto cai do tambor
            const float a = (g.t - kRel0);
            sprite(L, gl, g.shell, x0 + (45.0f - 8.0f - a * 14.0f) * S, y0 + (22.0f - 8.0f) * S + 70.0f * a * a * S * 3.0f, S, shade);
        } else if (g.t >= kRel1 && g.t < kRel2 - 0.08f) {   // cartucho novo entra pela direita
            const float a = ease((g.t - kRel1) / (kRel2 - 0.08f - kRel1));
            sprite(L, gl, g.cart, x0 + (82.0f - 8.0f - a * 36.0f) * S, y0 + (52.0f - 8.0f - a * 26.0f) * S, S, shade);
        }
    } else {
        const bool firing = g.st == St::Fire && g.t < kFireFrame;
        const float x0 = fw * 0.76f - 32.0f * S + bx + g.kick * 1.0f * S;
        const float y0 = fh - 32.0f * S + by - g.kick * 3.0f * S + g.pop * g.pop * 24.0f * S;
        sprite(L, gl, firing ? g.fire : g.idle, x0, y0, S, shade);
        gl.end();
        glDisable(GL_TEXTURE_2D);

        if (g.flash > 0.0f) {   // clarao aditivo: estrela de 8 pontas na boca do cano (formato varia por tiro)
            unsigned sd = g.seed;
            const float cx = std::floor(x0) + kMuzzleX * S, cy = std::floor(y0) + kMuzzleY * S;
            const float k = g.flash, R = (9.0f + 5.0f * rnd(sd)) * S * (0.55f + 0.45f * k);
            const float rot = rnd(sd) * 6.2831853f;
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(1.0f, 0.95f, 0.65f, k); glVertex2f(cx, cy);
            glColor4f(1.0f, 0.45f, 0.08f, 0.0f);
            for (int i = 0; i <= 16; ++i) {
                const float a = rot + 6.2831853f * float(i) / 16.0f;
                const float r = (i & 1) ? R * 0.34f : R * (0.75f + 0.5f * rnd(sd));
                glVertex2f(cx + std::cos(a) * r, cy + std::sin(a) * r);
            }
            glEnd();
            glBegin(GL_TRIANGLE_FAN);   // nucleo branco
            glColor4f(1.0f, 1.0f, 0.9f, k); glVertex2f(cx, cy);
            glColor4f(1.0f, 0.9f, 0.5f, 0.0f);
            for (int i = 0; i <= 12; ++i) {
                const float a = 6.2831853f * float(i) / 12.0f;
                glVertex2f(cx + std::cos(a) * 3.2f * S, cy + std::sin(a) * 3.2f * S);
            }
            glEnd();
            glBegin(GL_QUADS);          // lampejo leve em toda a tela
            glColor4f(1.0f, 0.78f, 0.40f, 0.10f * k);
            rect(0.0f, 0.0f, fw, fh);
            glEnd();
        }
    }
    gl.end();
    glDisable(GL_TEXTURE_2D);

    // mira e pinos de municao
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const float p = std::max(1.0f, std::floor(S * 0.5f)), cx = std::floor(fw * 0.5f), cy = std::floor(fh * 0.5f);
    glBegin(GL_QUADS);
    glColor4f(1.0f, 1.0f, 1.0f, 0.65f);
    rect(cx - 5 * p, cy - p * 0.5f, cx - 2 * p, cy + p * 0.5f + 0.5f);
    rect(cx + 2 * p, cy - p * 0.5f, cx + 5 * p, cy + p * 0.5f + 0.5f);
    rect(cx - p * 0.5f, cy - 5 * p, cx + p * 0.5f + 0.5f, cy - 2 * p);
    rect(cx - p * 0.5f, cy + 2 * p, cx + p * 0.5f + 0.5f, cy + 5 * p);
    for (int i = 0; i < kMag; ++i) {
        const float x = fw - (kMag - i) * 3.5f * S - 2.0f * S, y = fh - 7.0f * S;
        if (i < g.ammo) glColor4f(0.92f, 0.86f, 0.45f, 0.95f); else glColor4f(0.25f, 0.18f, 0.14f, 0.7f);
        rect(x, y, x + 2.0f * S, y + 4.0f * S);
    }
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

}  // namespace wpn
