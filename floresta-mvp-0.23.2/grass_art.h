// SPDX-License-Identifier: MIT (veja LICENSE)
// grass_art.h - touceira de grama GERADA POR CODIGO (nenhum PNG): 64x64 indexada (8 bits), recorte alfa (indice 255).
// Usada nos planos cruzados de grama (Alpha Test). Sem GL: testavel em grasstest.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>

namespace grassart {

constexpr int kSize = 64;             // 64x64 (multiplo de 16, exigido pelo tex_core)
constexpr int kTones = 30;            // tons por variante de lamina (escuro na base -> claro na ponta)
constexpr int kVariants = 8;          // variantes de matiz: 8 * 30 = 240 indices (+ 255 = transparente)

struct Art {
    std::vector<uint8_t> px;          // kSize*kSize indices; linha 0 = topo
    uint8_t pal[768];
};

inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// snow = false: verde (varia de amarelado a azulado); snow = true: capim seco/palido de bioma de neve
inline Art make(bool snow, uint32_t seed = 12345u) {
    Art a;
    a.px.assign(size_t(kSize) * kSize, 255);
    std::memset(a.pal, 0, sizeof a.pal);
    // paleta: variante v, tom t
    for (int v = 0; v < kVariants; ++v) {
        const float k = float(v) / float(kVariants - 1);
        float dark[3], light[3];
        if (!snow) {
            dark[0] = lerpf(0.05f, 0.10f, k); dark[1] = lerpf(0.16f, 0.20f, k); dark[2] = lerpf(0.04f, 0.05f, k);
            light[0] = lerpf(0.38f, 0.62f, k); light[1] = lerpf(0.72f, 0.80f, k); light[2] = lerpf(0.20f, 0.25f, k);
        } else {
            dark[0] = lerpf(0.30f, 0.38f, k); dark[1] = lerpf(0.28f, 0.34f, k); dark[2] = lerpf(0.18f, 0.24f, k);
            light[0] = lerpf(0.74f, 0.88f, k); light[1] = lerpf(0.76f, 0.88f, k); light[2] = lerpf(0.64f, 0.82f, k);
        }
        for (int t = 0; t < kTones; ++t) {
            const float f = float(t) / float(kTones - 1);
            const int i = v * kTones + t;
            for (int c = 0; c < 3; ++c) a.pal[i * 3 + c] = uint8_t(std::lround(255.0f * lerpf(dark[c], light[c], f)));
        }
    }
    a.pal[255 * 3 + 0] = 0; a.pal[255 * 3 + 1] = 0; a.pal[255 * 3 + 2] = 255;   // chave de transparencia (azul puro)

    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0.0f, 1.0f);
    auto J = [&](float lo, float hi) { return lo + (hi - lo) * u(rng); };
    const int blades = 34;
    for (int b = 0; b < blades; ++b) {
        const float x0 = J(7.0f, 57.0f);                       // base da lamina
        const float cen = 1.0f - std::fabs(x0 - 32.0f) / 26.0f; // laminas do meio sao mais altas (silhueta de touceira)
        const float hb = J(0.50f, 1.00f) * float(kSize - 2) * (0.50f + 0.50f * std::max(0.0f, cen));
        const float lean = J(-11.0f, 11.0f) + (x0 - 32.0f) * 0.30f;   // abre para os lados
        const float w0 = J(0.9f, 1.5f);                        // meia-largura na base (px)
        const int variant = int(u(rng) * float(kVariants)) % kVariants;
        const float hh = std::min(hb, float(kSize - 1));
        for (int y = kSize - 1; y >= 0; --y) {
            const float t = float(kSize - 1 - y) / hh;           // 0 base .. 1 ponta
            if (t > 1.0f) break;
            const float cx = x0 + lean * t * t;                  // curva (mais inclinada na ponta)
            const float hw = std::max(0.30f, w0 * std::pow(1.0f - t, 0.9f));
            const int xa = int(std::floor(cx - hw)), xb = int(std::ceil(cx + hw));
            const int tone = std::min(kTones - 1, int(std::pow(t, 0.8f) * float(kTones - 1) + (u(rng) - 0.5f) * 2.0f));
            const int idx = variant * kTones + std::max(0, tone);
            for (int x = xa; x <= xb; ++x)
                if (x >= 0 && x < kSize) a.px[size_t(y) * kSize + size_t(x)] = uint8_t(idx);
        }
    }
    return a;
}

}  // namespace grassart
