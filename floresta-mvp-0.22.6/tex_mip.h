// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
// tex_mip.h - cadeia de mipmaps feita na CPU (SEM OpenGL, testavel). C++17, header-only.
//
//  * Cadeia completa ate 1x1 (256 -> 128 -> 64 -> 32 -> 16 -> ... ): longe, o jogo amostra os niveis pequenos
//    (e com kLodBias* em tex_gl.h troca ainda mais cedo) => menos banda de memoria e sem cintilacao (aliasing).
//  * Opaca : media 2x2 simples.
//  * Cutout: cor ponderada pelo alfa (a cor "de sangria" do recorte nao suja as folhas) e COBERTURA preservada:
//            em cada nivel o alfa e reescalado para que a fracao de texels com alfa >= 0,5 (o limiar do Alpha Test)
//            continue igual a do nivel 0. Sem isso as copas distantes afinam ate sumir.
//  * RGB5  : ditherRGB5() reduz o RGB a 5 bits por canal (pontos ordenados 4x4) para a VRAM guardar 16 bits por
//            texel em texturas opacas, sem faixas visiveis (a pele dos modelos e clara e quase lisa).
#pragma once
#include "tex_core.h"
#include <cstdlib>
#include <utility>

namespace tex {

struct MipLevel {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;   // w*h*4
};
using MipChain = std::vector<MipLevel>;

inline int mipLevels(int w, int h) {
    int n = 1;
    while (w > 1 || h > 1) { w = std::max(1, w / 2); h = std::max(1, h / 2); ++n; }
    return n;
}

// Nivel 0 em RGBA. Cutout: texels transparentes ficam com alfa 0 e a cor MEDIA dos opacos (sem franja azul).
inline void expandRGBA(const Texture8& t, MipLevel& L) {
    const size_t n = size_t(t.w) * t.h;
    L.w = t.w; L.h = t.h;
    L.rgba.assign(n * 4, 255);
    const bool cut = t.info.kind == Kind::Cutout;
    uint32_t sum[3] = {0, 0, 0}, cnt = 0;
    if (cut) for (size_t i = 0; i < n; ++i) {
        const uint8_t k = t.at(i);
        if (!t.transparent(k)) { for (int c = 0; c < 3; ++c) sum[c] += t.pal[k * 3 + c]; ++cnt; }
    }
    uint8_t bleed[3];
    for (int c = 0; c < 3; ++c) bleed[c] = uint8_t(cnt ? sum[c] / cnt : 0);
    for (size_t i = 0; i < n; ++i) {
        const uint8_t k = t.at(i);
        uint8_t* o = &L.rgba[i * 4];
        if (cut && t.transparent(k)) { o[0] = bleed[0]; o[1] = bleed[1]; o[2] = bleed[2]; o[3] = 0; }
        else { o[0] = t.pal[k * 3]; o[1] = t.pal[k * 3 + 1]; o[2] = t.pal[k * 3 + 2]; o[3] = 255; }
    }
}

// Fracao de texels com alfa >= 128 (o que o Alpha Test 0,5 deixa passar).
inline float coverage(const MipLevel& L) {
    size_t on = 0;
    const size_t n = size_t(L.w) * L.h;
    for (size_t i = 0; i < n; ++i) on += L.rgba[i * 4 + 3] >= 128;
    return n ? float(on) / float(n) : 0.0f;
}

// Media 2x2 (lados impares: o ultimo texel e repetido, como se a borda fosse espelhada).
inline MipLevel downsample(const MipLevel& s, bool cutout) {
    MipLevel d;
    d.w = std::max(1, s.w / 2); d.h = std::max(1, s.h / 2);
    d.rgba.resize(size_t(d.w) * d.h * 4);
    for (int y = 0; y < d.h; ++y)
        for (int x = 0; x < d.w; ++x) {
            const int x0 = std::min(2 * x, s.w - 1), x1 = std::min(2 * x + 1, s.w - 1);
            const int y0 = std::min(2 * y, s.h - 1), y1 = std::min(2 * y + 1, s.h - 1);
            const uint8_t* p[4] = {&s.rgba[(size_t(y0) * s.w + x0) * 4], &s.rgba[(size_t(y0) * s.w + x1) * 4],
                                   &s.rgba[(size_t(y1) * s.w + x0) * 4], &s.rgba[(size_t(y1) * s.w + x1) * 4]};
            uint32_t a = 0, c[3] = {0, 0, 0}, cw[3] = {0, 0, 0};
            for (const uint8_t* q : p) {
                a += q[3];
                for (int k = 0; k < 3; ++k) { c[k] += q[k]; cw[k] += uint32_t(q[k]) * q[3]; }
            }
            uint8_t* o = &d.rgba[(size_t(y) * d.w + x) * 4];
            for (int k = 0; k < 3; ++k) o[k] = uint8_t(cutout && a ? (cw[k] + a / 2) / a : (c[k] + 2) / 4);
            o[3] = uint8_t((a + 2) / 4);
        }
    return d;
}

// Reescala o alfa do nivel (so para CIMA, ate 4x) para que a cobertura (alfa >= 0,5) volte a ficar o mais perto possivel
// de 'target'. Usa o histograma do alfa: escolhe o limiar v (32..127) cujo numero de texels com alfa >= v e o mais
// proximo do alvo, e entao multiplica o alfa por 128/v. (Uma busca por escala com ">= alvo" pulava degraus grandes
// quando o alfa tem poucos valores e engrossava a folhagem.) Cobertura ja suficiente => nao mexe.
inline void keepCoverage(MipLevel& L, float target) {
    const size_t n = size_t(L.w) * L.h;
    if (target <= 0.0f || n == 0 || coverage(L) >= target) return;
    uint32_t hist[256] = {};
    for (size_t i = 0; i < n; ++i) ++hist[L.rgba[i * 4 + 3]];
    const long want = std::lround(target * float(n));
    long acc = 0;
    for (int v = 255; v >= 128; --v) acc += hist[v];            // ja passam no Alpha Test
    int best = 128;
    long bestErr = std::labs(acc - want);
    for (int v = 127; v >= 32; --v) {
        acc += hist[v];
        const long e = std::labs(acc - want);
        if (e < bestErr) { bestErr = e; best = v; }
    }
    if (best >= 128) return;
    const float k = 128.0f / float(best);
    for (size_t i = 0; i < n; ++i) L.rgba[i * 4 + 3] = uint8_t(std::min(255.0f, float(L.rgba[i * 4 + 3]) * k + 0.5f));
}

// Cadeia completa (nivel 0 .. 1x1).
inline MipChain buildMips(const Texture8& t) {
    MipChain c;
    c.emplace_back();
    expandRGBA(t, c[0]);
    const bool cut = t.info.kind == Kind::Cutout;
    const float target = cut ? coverage(c[0]) : 0.0f;
    while (c.back().w > 1 || c.back().h > 1) {
        MipLevel n = downsample(c.back(), cut);
        if (cut) keepCoverage(n, target);
        c.push_back(std::move(n));
    }
    return c;
}

// RGB -> 5 bits por canal com pontos ordenados (Bayer 4x4); o valor volta expandido a 8 bits, de modo que o driver
// converte para 16 bits SEM erro adicional. O alfa nao e tocado.
inline void ditherRGB5(MipLevel& L) {
    static const uint8_t kBayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    for (int y = 0; y < L.h; ++y)
        for (int x = 0; x < L.w; ++x) {
            uint8_t* o = &L.rgba[(size_t(y) * L.w + x) * 4];
            const float th = (float(kBayer[(y & 3) * 4 + (x & 3)]) + 0.5f) / 16.0f;   // (0,1)
            for (int c = 0; c < 3; ++c) {
                const int v5 = std::min(31, int(float(o[c]) * (31.0f / 255.0f) + th));
                o[c] = uint8_t((v5 << 3) | (v5 >> 2));
            }
        }
}

// Bytes que a cadeia ocupa na VRAM (bytesPerTexel = 2 em RGB5, 4 em RGBA8).
inline size_t chainBytes(const MipChain& c, int bytesPerTexel) {
    size_t b = 0;
    for (const MipLevel& l : c) b += size_t(l.w) * l.h * size_t(bytesPerTexel);
    return b;
}

}  // namespace tex
