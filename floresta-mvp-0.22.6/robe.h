// SPDX-License-Identifier: MIT
// robe.h - roupao de ocultista (preto com roxo): geometria procedural (aneis lofteados), sem GL. Testavel (robetest.cpp).
// Tres pecas, no mesmo espaco do modelo do corpo (pes na origem, altura 2,32, frente = +z):
//   0 tronco: capa dos ombros + corpo + cinto roxo (segue o tronco: quadril/inclinacao)
//   1 capuz: gira com a cabeca; a "face" e um vazio escuro (setor do proprio capuz, sem furo na malha)
//   2 saia: pende do quadril ate o chao, balanca com as pernas; barra roxa
// Uma unica textura (ROBE, 64x64): linhas 0-47 tecido preto (robe_tex.h), 48-55 vazio, 56-63 roxo liso. Vertice: x y z nx ny nz u v.
#pragma once
#include <cmath>
#include <vector>

namespace chr {

namespace robe {
constexpr float kVCloth0 = 0.03f, kVCloth1 = 0.72f, kVVoid = 0.80f, kVPurple = 0.94f;   // faixas de v na textura (0..1)

struct Ring { float y, rx, rz, cz; };

// Faixa entre aneis consecutivos. ang0/ang1: setor (radianos, 0 = +z, + para +x); infl: infla o raio (decalque). band: 0 tecido, 1 vazio, 2 roxo.
inline void strip(std::vector<float>& out, const std::vector<Ring>& r, int N, int band, float a0 = 0.0f, float a1 = 6.2831853f, float infl = 0.0f, float uRep = 3.0f, float skipA = 0.0f, float skipY0 = 0.0f, float skipY1 = 0.0f, float fold = 0.0f, int foldN = 0, float hem = 0.0f) {
    for (size_t i = 0; i + 1 < r.size(); ++i) {
        const Ring &p = r[i], &q = r[i + 1];
        const float dy = q.y - p.y, dr = 0.5f * ((q.rx + q.rz) - (p.rx + p.rz));
        const float t0 = float(i) / float(r.size() - 1), t1 = float(i + 1) / float(r.size() - 1);
        auto vv = [&](float t) {
            if (band == 0) return kVCloth0 + (kVCloth1 - kVCloth0) * (1.0f - t);
            return band == 1 ? kVVoid : kVPurple;
        };
        for (int k = 0; k < N; ++k) {
            const float aa = a0 + (a1 - a0) * float(k) / float(N), ab = a0 + (a1 - a0) * float(k + 1) / float(N);
            if (skipA > 0.0f) {   // abertura (rosto): sem triangulos no setor frontal |angulo| < skipA entre skipY0 e skipY1
                float am = 0.5f * (aa + ab); am -= 6.2831853f * std::floor((am + 3.14159265f) / 6.2831853f);
                if (std::fabs(am) < skipA && 0.5f * (p.y + q.y) > skipY0 && 0.5f * (p.y + q.y) < skipY1) continue;
            }
            const float ang[4] = {aa, ab, ab, aa};
            const Ring* rr[4] = {&p, &p, &q, &q};
            const float tt[4] = {t0, t0, t1, t1};
            float v[4][8];
            for (int c = 0; c < 4; ++c) {
                const float sn = std::sin(ang[c]), cs = std::cos(ang[c]);
                const Ring& g = *rr[c];
                // pregas verticais (fold) que crescem para baixo + barra ondulada (hem) no ultimo anel
                const float fo = fold * tt[c] * std::sin(float(foldN) * ang[c]);
                const float fk = 1.0f + fo;
                v[c][0] = sn * (g.rx * fk + infl); v[c][1] = g.y - (rr[c] == &r.back() ? hem * (0.5f + 0.5f * std::sin(float(foldN) * ang[c] + 1.2f)) : 0.0f); v[c][2] = g.cz + cs * (g.rz * fk + infl);
                float nx = cs * g.rz, nz = sn * g.rx, ny = dy != 0.0f ? -dr / dy * 0.5f * (g.rx + g.rz) : 0.0f;   // elipse: normal ~ (rz cos, rx sin); ny pela inclinacao
                nx = sn * g.rz; nz = cs * g.rx;
                const float l = std::sqrt(nx * nx + ny * ny + nz * nz) + 1e-6f;
                float dn = fold * tt[c] * float(foldN) * std::cos(float(foldN) * ang[c]) * 0.55f;   // inclina a normal na direcao tangencial: as pregas pegam luz
                nx -= cs * dn * l; nz += sn * dn * l;
                const float l2 = std::sqrt(nx * nx + ny * ny + nz * nz) + 1e-6f;
                v[c][3] = nx / l2; v[c][4] = ny / l2; v[c][5] = nz / l2;
                v[c][6] = band == 0 ? uRep * (ang[c] - a0) / 6.2831853f * 1.0f : 0.5f;
                v[c][6] = band == 0 ? 0.02f + 0.96f * std::fabs(std::fmod(uRep * (ang[c] - a0) / 6.2831853f, 2.0f) - 1.0f) : 0.5f;   // espelhado: sem emenda
                v[c][7] = vv(tt[c]);
            }
            static const int tri[6] = {0, 2, 1, 0, 3, 2};   // sentido tal que a normal aponta para fora (aneis de baixo para cima)
            for (int t = 0; t < 6; ++t) out.insert(out.end(), v[tri[t]], v[tri[t]] + 8);
        }
    }
}

inline void buildTorso(std::vector<float>& o) {
    const int N = 36;
    // capa dos ombros (mozzetta) + corpo
    strip(o, {{1.64f, 0.27f, 0.24f, 0.02f}, {1.60f, 0.40f, 0.31f, 0.02f}, {1.52f, 0.54f, 0.35f, 0.02f}, {1.40f, 0.57f, 0.36f, 0.02f}}, N, 0, 0.0f, 6.2831853f, 0.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.035f, 9);
    strip(o, {{1.40f, 0.57f, 0.36f, 0.02f}, {1.33f, 0.575f, 0.365f, 0.02f}}, N, 2);   // barra roxa da capa
    strip(o, {{1.45f, 0.50f, 0.34f, 0.02f}, {1.15f, 0.46f, 0.32f, 0.02f}, {1.00f, 0.43f, 0.31f, 0.02f}}, N, 0);   // corpo sob a capa
    strip(o, {{1.07f, 0.445f, 0.318f, 0.02f}, {0.97f, 0.445f, 0.318f, 0.02f}}, N, 2);   // cinto
    strip(o, {{1.33f, 0.50f, 0.34f, 0.02f}, {1.15f, 0.46f, 0.32f, 0.02f}, {1.07f, 0.44f, 0.31f, 0.02f}}, 1, 2, -0.07f, 0.07f, 0.005f);   // fecho frontal roxo
}
inline void buildHood(std::vector<float>& o) {
    const int N = 28;
    const std::vector<Ring> h = {{1.62f, 0.27f, 0.25f, 0.02f}, {1.70f, 0.31f, 0.28f, 0.02f}, {1.82f, 0.36f, 0.33f, 0.02f}, {2.00f, 0.38f, 0.355f, 0.00f},
                                 {2.18f, 0.35f, 0.33f, -0.01f}, {2.32f, 0.25f, 0.25f, -0.03f}, {2.42f, 0.12f, 0.13f, -0.07f}, {2.46f, 0.02f, 0.02f, -0.10f}};
    strip(o, h, N, 0, 0.0f, 6.2831853f, 0.0f, 3.0f, 0.62f, 1.84f, 2.24f, 0.020f, 7);   // capuz com a frente aberta: o rosto aparece
    strip(o, {h[0], h[1]}, N, 2);   // gola roxa
}
inline void buildSkirt(std::vector<float>& o) {
    const int N = 56;   // 14 pregas x 4 segmentos
    strip(o, {{1.02f, 0.42f, 0.31f, 0.0f}, {0.70f, 0.50f, 0.44f, 0.04f}, {0.40f, 0.58f, 0.56f, 0.08f}, {0.17f, 0.63f, 0.62f, 0.10f}}, N, 0, 0.0f, 6.2831853f, 0.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.05f, 14, 0.0f);
    strip(o, {{0.17f, 0.63f, 0.62f, 0.10f}, {0.07f, 0.64f, 0.63f, 0.10f}}, N, 2, 0.0f, 6.2831853f, 0.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.05f, 14, 0.035f);
    // faixas roxas pendentes do cinto (laterais da frente)
    strip(o, {{1.00f, 0.425f, 0.315f, 0.0f}, {0.85f, 0.46f, 0.38f, 0.02f}, {0.70f, 0.50f, 0.44f, 0.04f}, {0.55f, 0.54f, 0.50f, 0.06f}}, 2, 2, 0.30f, 0.44f, 0.014f);
    strip(o, {{1.00f, 0.425f, 0.315f, 0.0f}, {0.85f, 0.46f, 0.38f, 0.02f}, {0.70f, 0.50f, 0.44f, 0.04f}, {0.55f, 0.54f, 0.50f, 0.06f}}, 2, 2, -0.44f, -0.30f, 0.014f);
    strip(o, {{0.97f, 0.42f, 0.31f, 0.0f}, {0.70f, 0.50f, 0.44f, 0.04f}, {0.40f, 0.58f, 0.56f, 0.08f}, {0.17f, 0.63f, 0.62f, 0.10f}}, 1, 2, -0.05f, 0.05f, 0.005f);   // fecho frontal roxo   // barra roxa
}
}  // namespace robe

}  // namespace chr
