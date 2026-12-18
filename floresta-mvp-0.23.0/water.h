// v0.22.6 - Rios e lagos (dados: tools/gen_water.py -> water_data.h). Tudo e funcao PURA das coordenadas globais, como o resto do macro:
//   rios  = polilinhas suavizadas (grade 4096x2048, ~827 m/pixel) + vazao por vertice; indice espacial CSR em baldes de 2 pixels.
//           A posicao de consulta e deformada por ruido (meandros de ~40 m); o leito e o plano d'agua seguem o fundo do vale (min + media movel
//           ao longo do rio, sempre descendo rumo a foz); o terreno vira um vale: leito -> margem -> mistura com o relevo natural.
//   lagos = ids por pixel; cobertura 0..1 = media 3x3 interpolada (+ ruido na margem); o nivel do lago e um percentil baixo do relevo sob ele.
// Incluido ao fim de macro.h (usa height/microHeight/wrapD/smoothstepf).
#pragma once
#include "water_data.h"
#include "wind_data.h"   // v0.22.6: campo de vento (tools/gen_wind.py)
#include "soil_data.h"   // v0.22.6: profundidade de solo 0..1 (tools/gen_soil.py)
#include <algorithm>
#include <thread>

namespace macro {

constexpr int kRB = 2;                         // pixels por balde
constexpr int kRBX = waterdata::kW / kRB, kRBY = waterdata::kH / kRB;
constexpr double kWPix = kWorldW / double(waterdata::kW);   // metros por pixel (~827 m)
constexpr float kRiverWarp = 30.0f, kRiverWarp2 = 90.0f;   // meandros curtos (~350 m) e longos (~1,5 km), m

struct WaterData {
    std::vector<float> vx, vz, vlev, vhw;      // por vertice do rio (x global desenrolado em [0,kWorldW))
    std::vector<uint32_t> segA;                // vertice inicial de cada segmento (o final e +1)
    std::vector<uint32_t> start, list;         // CSR por balde
    std::vector<uint8_t> lake;                 // id do lago por pixel (0 = nenhum)
    std::vector<uint8_t> blockFlag;            // 16x16 pixels: ha lago ou margem (dilatado)
    uint32_t origPaths = 0;   // caminhos do mapa (os demais sao minhocas)
    float lakeLevel[256]; float lakeDepth[256]; int lakePx[256];
    std::vector<uint32_t> pstart;              // inicio de cada caminho (rios do mapa e minhocas)
    int worms = 0;
    std::vector<uint8_t> soil;                 // profundidade de solo (grade kSoilW x kSoilH)
    bool ok = false;
} gW;
inline void buildWater();

// vento (m/s) no ponto global: bilinear sobre a grade do mapa de ventos; x periodico. u = leste (+X), v = +Z.
struct Wind2 { float u, v; };
inline Wind2 windAt(double gx, double gz) {
    static const std::vector<int8_t> g = [] {
        std::vector<int8_t> r; r.reserve(size_t(kWindW) * kWindH * 2);
        int a = 0, b = 0;
        for (const char* p = kWindB64; *p; ++p) { const int v = unb64(*p); if (v < 0) continue; a = (a << 6) | v; b += 6; if (b >= 8) { b -= 8; r.push_back(int8_t(uint8_t((a >> b) & 0xFF))); } }
        if (r.size() != size_t(kWindW) * kWindH * 2) r.assign(size_t(kWindW) * kWindH * 2, 0);
        return r; }();
    const double fx = wrapX(gx) / kWorldW * kWindW - 0.5, fz = gz / kWorldH * kWindH - 0.5;
    const int i0 = int(std::floor(fx)), j0 = int(std::floor(fz));
    const float tx = float(fx - i0), tz = float(fz - j0);
    auto at = [&](int i, int j, int c) { j = j < 0 ? 0 : (j >= kWindH ? kWindH - 1 : j); i = ((i % kWindW) + kWindW) % kWindW; return float(g[(size_t(j) * kWindW + size_t(i)) * 2 + size_t(c)]) * 0.125f; };
    Wind2 w;
    float c[2];
    for (int k = 0; k < 2; ++k) c[k] = (at(i0, j0, k) * (1 - tx) + at(i0 + 1, j0, k) * tx) * (1 - tz) + (at(i0, j0 + 1, k) * (1 - tx) + at(i0 + 1, j0 + 1, k) * tx) * tz;
    w.u = c[0]; w.v = c[1];
    return w;
}

// profundidade de solo (0..1), bilinear sobre a grade do mapa-mundi; x periodico
inline float soilAt(double gx, double gz) {
    if (gW.soil.empty()) return 0.5f;
    const double fx = wrapX(gx) / kWorldW * kSoilW - 0.5, fz = gz / kWorldH * kSoilH - 0.5;
    const int i0 = int(std::floor(fx)), j0 = int(std::floor(fz));
    const float tx = float(fx - i0), tz = float(fz - j0);
    auto g = [&](int i, int j) { j = j < 0 ? 0 : (j >= kSoilH ? kSoilH - 1 : j); i = ((i % kSoilW) + kSoilW) % kSoilW; return float(gW.soil[size_t(j) * kSoilW + size_t(i)]) * (1.0f / 255.0f); };
    return (g(i0, j0) * (1 - tx) + g(i0 + 1, j0) * tx) * (1 - tz) + (g(i0, j0 + 1) * (1 - tx) + g(i0 + 1, j0 + 1) * tx) * tz;
}

struct Water {
    float fade = 1.0f;                         // 0 dentro de cidades (o bloco urbano e plano e seco)
    bool anyR = false, anyL = false;
    float rd = 1e9f, rhw = 0.0f, rW = 0.0f;    // rio: distancia ao eixo, meia-largura, nivel d'agua (m global)
    float lc = 0.0f, lL = 0.0f, lD = 0.0f;     // lago: cobertura 0..1, nivel, profundidade maxima
    float ford = 0.0f;                         // 0..1: trecho de vau (leito alto, atravessavel)
    float soil = 0.5f;                         // profundidade de solo local 0..1 (vale mais largo/fundo onde o solo e profundo)
    float fx = 0.0f, fz = 0.0f, sp = 0.0f;     // v0.23.0: rio: direcao da correnteza (unitaria, rio abaixo = sentido do leito) e velocidade (m/s)
};

// largura da margem (m) alem do leito: berma de lama; alcance maximo do vale a partir do eixo
inline float bankW(float hw) { return 2.5f + 0.5f * hw; }
inline float riverReach(float hw) { return hw + bankW(hw) + 520.0f; }
inline float warpN(double gx, double gz, uint32_t seed) { return fbmP(gx, gz, kPRidge, 2, seed) - 0.5f; }
// deslocamento da posicao de consulta (m): soma de dois meandros
inline void riverWarp(double gx, double gz, double& wx, double& wz) {
    wx = double(kRiverWarp) * 2.0 * double(warpN(gx, gz, 9601u)) + double(kRiverWarp2) * 2.0 * double(fbmP(gx, gz, 2259, 2, 9603u) - 0.5f);
    wz = double(kRiverWarp) * 2.0 * double(warpN(gx, gz, 9602u)) + double(kRiverWarp2) * 2.0 * double(fbmP(gx, gz, 2259, 2, 9604u) - 0.5f);
}

// posicao real do eixo do rio cuja imagem (apos a deformacao de consulta) e o vertice (vx,vz): ponto fixo de p = v - warp(p)
inline void riverUnwarp(double vx, double vz, double& px, double& pz) {
    px = vx; pz = vz;
    for (int k = 0; k < 4; ++k) { double wx, wz; riverWarp(px, pz, wx, wz); px = vx - wx; pz = vz - wz; }
}

inline float lakeBlur(int i, int j, int& id) {   // media 3x3 da mascara
    float s = 0.0f;
    for (int dj = -1; dj <= 1; ++dj)
        for (int di = -1; di <= 1; ++di) {
            const int jj = j + dj; if (jj < 0 || jj >= waterdata::kH) continue;
            const int ii = ((i + di) % waterdata::kW + waterdata::kW) % waterdata::kW;
            const uint8_t v = gW.lake[size_t(jj) * waterdata::kW + size_t(ii)];
            if (v) { s += 1.0f; if (!id) id = v; }
        }
    return s * (1.0f / 9.0f);
}

// 1 fora de cidades; cai a 0 perto do bloco urbano (mesma curva do aplanamento da cidade)
inline float cityFade(double gx, double gz) {
    if (!gI.ok || gz < 0.0 || gz >= kWorldH) return 1.0f;
    const double u = wrapX(gx);
    const int city = gI.cityCell[size_t(int(gz / kCell)) * kW + size_t(int(u / kCell))];
    if (city < 0) return 1.0f;
    const double dx = wrapD(gx - macrodata::kCity[city].x), dz = gz - macrodata::kCity[city].z;
    const float d = float(std::fmax(std::fabs(dx), std::fabs(dz)));
    return smoothstepf(kCitySide * 0.5f + 10.0f, kCitySide * 0.5f + 130.0f, d);
}

// cidades e entradas de caverna ficam secas
inline float dryFade(double gx, double gz) {
    float f = cityFade(gx, gz);
    for (int c = 0; c < macrodata::kCaves && f > 0.0f; ++c) {
        const double dx = wrapD(gx - double(macrodata::kCave[c].x)), dz = gz - double(macrodata::kCave[c].z);
        if (std::fabs(dx) < 420.0 && std::fabs(dz) < 420.0) f = std::fmin(f, smoothstepf(150.0f, 400.0f, float(std::sqrt(dx * dx + dz * dz))));
    }
    return f;
}

inline Water water(double gx, double gz) {
    Water w;
    if (!gW.ok || gz < 0.0 || gz >= kWorldH) return w;
    const double ux = wrapX(gx), px = ux / kWPix, pz = gz / kWPix;
    // ---- rio
    {
        const size_t b = size_t(int(pz / double(kRB))) * kRBX + size_t(int(px / double(kRB)));
        const uint32_t a = gW.start[b], e = gW.start[b + 1];
        if (a != e) {
            double wwx, wwz; riverWarp(gx, gz, wwx, wwz);
            const double qx = ux + wwx, qz = gz + wwz;
            float best = 1e18f; uint32_t bs = 0; float bt = 0.0f;
            for (uint32_t k = a; k < e; ++k) {
                const uint32_t s = gW.segA[gW.list[k]];
                const float x0 = gW.vx[s], z0 = gW.vz[s];
                const float dx = float(wrapD(double(gW.vx[s + 1]) - double(x0))), dz = gW.vz[s + 1] - z0;
                const float wx = float(wrapD(qx - double(x0))), wz = float(qz - double(z0));
                const float L2 = dx * dx + dz * dz;
                float t = L2 > 0.0f ? (wx * dx + wz * dz) / L2 : 0.0f;
                t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
                const float ex = wx - t * dx, ez = wz - t * dz, d2 = ex * ex + ez * ez;
                if (d2 < best) { best = d2; bs = s; bt = t; }
            }
            const float d = std::sqrt(best);
            const float hwq = gW.vhw[bs] + (gW.vhw[bs + 1] - gW.vhw[bs]) * bt;
            if (d < riverReach(hwq) + 40.0f) {
                w.anyR = true; w.rd = d; w.ford = smoothstepf(0.60f, 0.72f, fbmP(gx, gz, 1800, 2, 9620u));
                w.rhw = gW.vhw[bs] + (gW.vhw[bs + 1] - gW.vhw[bs]) * bt;
                w.rW = gW.vlev[bs] + (gW.vlev[bs + 1] - gW.vlev[bs]) * bt;
                w.soil = soilAt(gx, gz);
                {   // correnteza: segue o leito (segmento mais proximo, sentido nascente -> foz); mais rapida em trechos estreitos
                    const float sdx = float(wrapD(double(gW.vx[bs + 1]) - double(gW.vx[bs]))), sdz = gW.vz[bs + 1] - gW.vz[bs];
                    const float sl = std::sqrt(sdx * sdx + sdz * sdz);
                    if (sl > 1e-3f) { w.fx = sdx / sl; w.fz = sdz / sl; }
                    w.sp = std::fmin(5.0f, std::fmax(0.8f, 0.7f + 9.0f / std::sqrt(std::fmax(w.rhw, 4.0f))));
                }
            }
        }
    }
    // ---- lago
    {
        const int bi = int(px) >> 4, bj = int(pz) >> 4;
        if (gW.blockFlag[size_t(bj) * (waterdata::kW >> 4) + size_t(bi)]) {
            const double fx = px - 0.5, fz = pz - 0.5;
            const int i0 = int(std::floor(fx)), j0 = int(std::floor(fz));
            const float tx = float(fx - i0), tz = float(fz - j0);
            int id = 0;
            const float c00 = lakeBlur(i0, j0, id), c10 = lakeBlur(i0 + 1, j0, id), c01 = lakeBlur(i0, j0 + 1, id), c11 = lakeBlur(i0 + 1, j0 + 1, id);
            float c = (c00 * (1 - tx) + c10 * tx) * (1 - tz) + (c01 * (1 - tx) + c11 * tx) * tz;
            if (c > 0.0f && id) {
                c += 0.5f * warpN(gx, gz, 9611u);   // margem irregular (~200 m)
                c = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
                if (c > 0.0f) { w.anyL = true; w.lc = c; w.lL = gW.lakeLevel[id]; w.lD = gW.lakeDepth[id]; w.soil = soilAt(gx, gz); }
            }
        }
    }
    if (w.anyR || w.anyL) { w.fade = dryFade(gx, gz); if (w.fade <= 0.0f) { w.anyR = false; w.anyL = false; } }
    return w;
}

// nivel d'agua (m global) neste ponto, ou -1e9 se seco
inline float waterSurface(const Water& w) {
    if (w.fade < 0.5f) return -1e9f;
    if (w.anyR && w.rd < w.rhw + 0.8f) return w.rW;
    if (w.anyL && w.lc > 0.5f) return w.lL;
    return -1e9f;
}
// nivel d'agua "de influencia": vale em torno do leito, para a malha d'agua da janela (o relevo esculpido decide onde a agua aparece)
inline float waterInfluence(const Water& w) {
    if (w.fade < 0.5f) return -1e9f;
    if (w.anyR && w.rd < w.rhw + bankW(w.rhw) + 5.0f) return w.rW;
    if (w.anyL && w.lc > 0.3f && w.lL > 0.5f) return w.lL;
    return -1e9f;
}
// agua + margem (sem vegetacao, sem pintura de estrada)
inline bool wetBank(const Water& w) { return w.fade >= 0.5f && ((w.anyR && w.rd < w.rhw + bankW(w.rhw) * 0.8f + 4.0f) || (w.anyL && w.lc > 0.42f)); }
// seco/molhado considerando o relevo: abaixo do nivel d'agua local (+1 m) tambem conta (h = altura global)
inline bool wetBelow(double gx, double gz, float h) {
    const Water w = water(gx, gz);
    if (!(w.anyR || w.anyL)) return false;
    if (wetBank(w)) return true;
    if (w.fade < 0.5f) return false;
    if (w.anyR && w.rd < w.rhw + bankW(w.rhw) + 6.0f && h < w.rW + 1.0f) return true;
    return w.anyL && w.lc > 0.3f && h < w.lL + 1.0f;
}
inline bool wetAt(double gx, double gz) { const Water w = water(gx, gz); return w.anyR || w.anyL ? wetBank(w) : false; }
// peso 0..1 de lama/areia da margem (pintura)
inline float bankK(const Water& w) {
    float k = 0.0f;
    if (w.fade <= 0.0f) return 0.0f;
    if (w.anyR) k = 1.0f - smoothstepf(w.rhw + 0.3f, w.rhw + bankW(w.rhw) + 1.5f, w.rd);
    if (w.anyL) k = std::fmax(k, smoothstepf(0.28f, 0.5f, w.lc));
    return k;
}

// aplica o vale do rio e a bacia do lago a altura h (m global, relevo natural completo). fade < 1: afasta o efeito (malha distante)
inline float applyWater(float h, const Water& w, float fadeR = 1.0f, float fadeL = 1.0f) {
    if (w.anyR && fadeR > 0.0f) {
        // secao transversal: leito parabolico (fundo no eixo, margem exatamente em rd = hw), berma firme (+0.9 m) e vale largo (encosta erodida).
        // Fora da berma o relevo nunca fica abaixo do nivel do rio (sem poças soltas): piso com 4% de subida.
        const float hw = w.rhw, d = w.rd, W = w.rW;
        const float bw = bankW(hw), dep = (0.5f + 0.55f * std::sqrt(hw)) * (1.0f - 0.8f * w.ford) * (0.8f + 0.5f * w.soil);   // solo fundo: leito mais fundo
        const float diff = h - W;
        const float Rb = std::fmin(500.0f, (55.0f + 3.5f * std::fmax(0.0f, std::fmin(120.0f, diff - 6.0f)) + 2.5f * hw) * (0.75f + 0.7f * w.soil));   // mistura natural (so vale a primeira parte)
        const float kk = fadeR * w.fade;
        if (d <= hw + bw) {
            const float plane = d <= hw ? W - dep * (1.0f - (d / hw) * (d / hw)) : W + 0.9f * smoothstepf(hw, hw + bw, d);
            h += (plane - h) * kk;
        } else {
            // v0.22.6: encosta com declive maximo (~0,25..0,42 conforme o solo: solo fundo = vale mais manso). O terreno so e rebaixado ate
            // o "teto" W+0,9+g(s), entao nunca ha parede/canyon; o vale alarga o quanto precisar. Rampa final suave no limite do indice.
            const float s = d - hw - bw, sl = 0.42f - 0.17f * w.soil;
            const float bound = W + 0.9f + 0.04f * s + (sl - 0.04f) * s * s / (s + 40.0f);
            const float edge = 1.0f - smoothstepf(hw + bw + 300.0f, hw + bw + 470.0f, d);
            if (h > bound) {
                const float t = h - bound, soft = t < 6.0f ? 0.5f * t * t / 6.0f : t - 3.0f;   // quina suave (6 m)
                h = h - soft * edge * kk;
            }
            // piso: o relevo nao fica abaixo do nivel do rio perto da margem (sem pocas soltas)
            const float fl = W + 0.9f + 0.04f * s, k2 = (1.0f - smoothstepf(0.0f, Rb * 0.6f, s)) * kk;
            if (h < fl) h += (fl - h) * k2;
        }
    }
    if (w.anyL && fadeL > 0.0f) {
        const float c = w.lc, L = w.lL;
        const float shore = c < 0.5f ? L + (0.5f - c) * 8.0f : L - w.lD * (0.7f + 0.7f * w.soil) * smoothstepf(0.5f, 0.95f, c);
        const float t = smoothstepf(0.0f, 0.42f, c) * fadeL * w.fade;
        h += ((c < 0.5f ? std::fmin(h, shore) : shore) - h) * t;   // fora do espelho d'agua so se escava (nao ergue diques sobre o mar/baixios)
    }
    return h;
}

inline float terrain(double gx, double gz, const Local& L, float hillK, float bigK) {
    const float hm = height(gx, gz);
    const float h = applyInfra(hm + microHeight(gx, gz, hm, L.R, hillK, 0.0f, bigK), infra(gx, gz));
    return gW.ok ? applyWater(h, water(gx, gz)) : h;
}

// nivel d'agua ao longo de um caminho: fundo do vale (minimo local + media movel), depois so descendo rumo a foz
inline void pathLevels(const float* tv, uint32_t n, float* out, const float* hwv = nullptr) {
    std::vector<float> m(n), s(n);
    for (uint32_t k = 0; k < n; ++k) { float mn = 1e9f; for (int d = -2; d <= 2; ++d) { const int q = int(k) + d; if (q >= 0 && q < int(n)) mn = std::fmin(mn, tv[q]); } m[k] = mn; }
    for (uint32_t k = 0; k < n; ++k) { float sum = 0.0f; int c = 0; for (int d = -3; d <= 3; ++d) { const int q = int(k) + d; if (q >= 0 && q < int(n)) { sum += m[uint32_t(q)]; ++c; } } s[k] = sum / float(c); }
    const bool rev = s[0] < s[n - 1];   // s[0] = montante (alto)
    if (rev) std::reverse(s.begin(), s.end());
    for (uint32_t k = 1; k < n; ++k) s[k] = std::fmin(s[k], s[k - 1]);
    if (rev) std::reverse(s.begin(), s.end());
    // v0.22.6: sem canyons absurdos. O nivel nunca fica mais que dmax(hw) abaixo da crista local (maximo +-1 vertice, ~2,6 km):
    // onde o caminho original do mapa cruza um espigao o rio sobe suavemente sobre ele (vale largo, passagem) em vez de entrar na montanha.
    std::vector<float> lo(n), q(n);
    for (uint32_t k = 0; k < n; ++k) {
        float mx = -1e9f;
        for (int d = -1; d <= 1; ++d) { const int j = int(k) + d; if (j >= 0 && j < int(n)) mx = std::fmax(mx, tv[j]); }
        const float hw = hwv ? hwv[k] : 8.0f;
        lo[k] = mx - (36.0f + 0.5f * hw);
    }
    for (uint32_t k = 0; k < n; ++k) q[k] = std::fmax(s[k], lo[k]);
    {   // uma suavizacao +-1 do nivel (o piso lo-8 garante que a suavizacao nao reabra o canyon)
        std::vector<float> r(q);
        for (uint32_t k = 0; k < n; ++k) { float sum = 0.0f; int c = 0; for (int d = -1; d <= 1; ++d) { const int j = int(k) + d; if (j >= 0 && j < int(n)) { sum += q[j]; ++c; } } r[k] = std::fmax(sum / float(c), lo[k] - 8.0f); }
        q = r;
    }
    for (uint32_t k = 0; k < n; ++k) out[k] = std::fmax(std::fmin(q[k], tv[k] + 2.0f), 0.3f);
}

// indice espacial (CSR por baldes) dos segmentos atuais
inline void buildWaterIndex() {
    gW.segA.clear();
    for (size_t p = 0; p + 1 < gW.pstart.size(); ++p) for (uint32_t k = gW.pstart[p]; k + 1 < gW.pstart[p + 1]; ++k) gW.segA.push_back(k);
    const size_t NB = size_t(kRBX) * size_t(kRBY);
    std::vector<uint32_t> cnt(NB + 1, 0);
    const double BS = kWPix * double(kRB);
    auto forB = [&](uint32_t s, auto&& fn) {
        const double M = double(riverReach(std::fmax(gW.vhw[s], gW.vhw[s + 1]))) + 60.0;
        const double x0 = gW.vx[s], x1 = x0 + wrapD(double(gW.vx[s + 1]) - x0), z0 = gW.vz[s], z1 = gW.vz[s + 1];
        const int i0 = int(std::floor((std::fmin(x0, x1) - M) / BS)), i1 = int(std::floor((std::fmax(x0, x1) + M) / BS));
        const int j0 = std::max(0, int(std::floor((std::fmin(z0, z1) - M) / BS))), j1 = std::min(kRBY - 1, int(std::floor((std::fmax(z0, z1) + M) / BS)));
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) fn(size_t(j) * kRBX + size_t(((i % kRBX) + kRBX) % kRBX));
    };
    for (int pass = 0; pass < 2; ++pass) {
        if (pass == 1) { for (size_t q = 0; q < NB; ++q) cnt[q + 1] += cnt[q]; gW.start = cnt; gW.list.assign(cnt[NB], 0); std::vector<uint32_t> fill(cnt.begin(), cnt.end() - 1); cnt = fill; }
        for (uint32_t si = 0; si < gW.segA.size(); ++si)
            forB(gW.segA[si], [&](size_t b) { if (pass == 0) ++cnt[b + 1]; else gW.list[cnt[b]++] = si; });
    }
}

// Catmull-Rom (centripeta nao: uniforme basta, os pontos ja sao quase equidistantes) entre os vertices k e k+1 do caminho, t em [0,1]
inline void catmull(const double* p0, const double* p1, const double* p2, const double* p3, double t, double* o) {
    const double t2 = t * t, t3 = t2 * t;
    for (int c = 0; c < 2; ++c)
        o[c] = 0.5 * ((2.0 * p1[c]) + (-p0[c] + p2[c]) * t + (2.0 * p0[c] - 5.0 * p1[c] + 4.0 * p2[c] - p3[c]) * t2 + (-p0[c] + 3.0 * p1[c] - 3.0 * p2[c] + p3[c]) * t3);
}

// Minhoca de Perlin: de uma nascente desce o relevo (gradiente) perturbada por ruido (ruido de Perlin no angulo) ate o mar, um rio ou um lago.
// Devolve os pontos (x,z) em metros globais; vazio se curta demais.
inline bool wormPath(double sx, double sz, uint32_t seed, std::vector<double>& pts, int& endKind) {
    pts.clear(); endKind = 0;
    double x = sx, z = sz, dx = 0.0, dz = 0.0;
    auto grad = [&](double px, double pz, double& gx, double& gz) {
        const double e = 120.0;
        gx = (double(height(px + e, pz)) - double(height(px - e, pz))) / (2.0 * e);
        gz = (double(height(px, pz + e)) - double(height(px, pz - e))) / (2.0 * e);
    };
    for (int k = 0; k < 110; ++k) {
        pts.push_back(x); pts.push_back(z);
        double gx, gz; grad(x, z, gx, gz);
        double gl = std::sqrt(gx * gx + gz * gz);
        double ax = gl > 1e-6 ? -gx / gl : dx, az = gl > 1e-6 ? -gz / gl : dz;
        if (k == 0) { dx = ax; dz = az; }
        const double ang = double(fbmP(x, z, 21000, 2, seed) - 0.5f) * 2.4;   // +-1,2 rad no pior caso
        const double px = -dz, pz = dx;
        double nx = dx * 0.55 + ax * 0.80 + px * std::sin(ang) * 0.55, nz = dz * 0.55 + az * 0.80 + pz * std::sin(ang) * 0.55;
        const double nl = std::sqrt(nx * nx + nz * nz);
        if (nl < 1e-9) break;
        dx = nx / nl; dz = nz / nl;
        x += dx * 150.0; z += dz * 150.0;
        if (z < 2000.0 || z > kWorldH - 2000.0) break;
        if (height(x, z) < 2.0f) { pts.push_back(x); pts.push_back(z); endKind = 1; break; }
        const Water w = water(x, z);   // rio/lago ja existente: confluencia
        if ((w.anyR && w.rd < 70.0f) || (w.anyL && w.lc > 0.3f)) { pts.push_back(x); pts.push_back(z); endKind = 2; break; }
    }
    return pts.size() >= 14;   // >= 7 pontos (~1 km)
}

inline void buildWater() {
    if (gW.ok) return;
    std::vector<uint8_t> blob;
    blob.reserve(waterdata::kBlobLen);
    int acc = 0, bits = 0;
    for (const char* p = waterdata::kB64; *p; ++p) {
        const int v = unb64(*p);
        if (v < 0) continue;
        acc = (acc << 6) | v; bits += 6;
        if (bits >= 8) { bits -= 8; blob.push_back(uint8_t((acc >> bits) & 0xFF)); }
    }
    if (blob.size() < 6) return;
    {   // grade de solo
        gW.soil.clear(); gW.soil.reserve(size_t(kSoilW) * kSoilH);
        int a2 = 0, b2 = 0;
        for (const char* p = kSoilB64; *p; ++p) {
            const int v = unb64(*p);
            if (v < 0) continue;
            a2 = (a2 << 6) | v; b2 += 6;
            if (b2 >= 8) { b2 -= 8; gW.soil.push_back(uint8_t((a2 >> b2) & 0xFF)); }
        }
        if (gW.soil.size() != size_t(kSoilW) * kSoilH) gW.soil.assign(size_t(kSoilW) * kSoilH, 128);
    }
    size_t o = 0;
    auto u16 = [&]() { const uint32_t v = blob[o] | (uint32_t(blob[o + 1]) << 8); o += 2; return v; };
    auto u32 = [&]() { const uint32_t v = blob[o] | (uint32_t(blob[o + 1]) << 8) | (uint32_t(blob[o + 2]) << 16) | (uint32_t(blob[o + 3]) << 24); o += 4; return v; };
    const uint32_t P = u16(), V = u32();
    std::vector<uint32_t> plen(P);
    for (uint32_t i = 0; i < P; ++i) plen[i] = u16();
    std::vector<float> ox(V), oz(V), of(V);
    for (uint32_t i = 0; i < V; ++i) {
        const uint32_t x = u16(), z = u16(); of[i] = float(blob[o++]) / 255.0f;
        ox[i] = float(double(x) / 16.0 * kWPix); oz[i] = float(double(z) / 16.0 * kWPix);
    }
    // fundo do vale: terreno "grande escala" (macro + bandas largas)
    auto terr = [](double x, double z) { const float hm = height(x, z); return hm + microHeight(x, z, hm, rugAt(x, z), 1.0f, 3000.0f, 1.0f); };
    std::vector<float> tv(V), olev(V), ohw(V);
    for (uint32_t i = 0; i < V; ++i) tv[i] = terr(ox[i], oz[i]);
    std::vector<uint32_t> pstart(P + 1, 0);
    for (uint32_t i = 0; i < P; ++i) pstart[i + 1] = pstart[i] + plen[i];
    for (uint32_t i = 0; i < V; ++i) { const float t = std::fmax(0.0f, std::fmin(1.0f, (of[i] - 0.51f) / 0.49f)); ohw[i] = 8.0f + 400.0f * std::pow(t, 2.2f); }   // largura pela vazao (escala log do mapa)
    for (uint32_t p = 0; p < P; ++p) pathLevels(&tv[pstart[p]], plen[p], &olev[pstart[p]], &ohw[pstart[p]]);
    {   // nos compartilhados: nivel = minimo, largura = maxima (sem degrau na confluencia)
        std::vector<std::pair<uint64_t, uint32_t>> ends;
        for (uint32_t p = 0; p < P; ++p) for (uint32_t e : {pstart[p], pstart[p + 1] - 1}) ends.push_back({(uint64_t(uint32_t(ox[e] * 4.0f)) << 32) | uint32_t(oz[e] * 4.0f), e});
        std::sort(ends.begin(), ends.end());
        for (size_t i = 0; i < ends.size();) {
            size_t j = i; float mn = 1e9f, mw = 0.0f;
            while (j < ends.size() && ends[j].first == ends[i].first) { mn = std::fmin(mn, olev[ends[j].second]); mw = std::fmax(mw, ohw[ends[j].second]); ++j; }
            for (size_t k = i; k < j; ++k) { olev[ends[k].second] = mn; ohw[ends[k].second] = mw; }
            i = j;
        }
    }
    // splines Catmull-Rom: cada segmento original (~1,3 km) vira kSub trechos curvos; nivel e largura interpolados
    constexpr int kSub = 6;
    gW.pstart.assign(1, 0);
    auto emit = [&](double x, double z, float lev, float hw) { gW.vx.push_back(float(x)); gW.vz.push_back(float(z)); gW.vlev.push_back(lev); gW.vhw.push_back(hw); };
    for (uint32_t p = 0; p < P; ++p) {
        const uint32_t a = pstart[p], n = plen[p];
        for (uint32_t k = 0; k + 1 < n; ++k) {
            const uint32_t i0 = k > 0 ? k - 1 : k, i3 = k + 2 < n ? k + 2 : k + 1;
            // x desenrolado em relacao a k (o mundo e periodico em x)
            double P0[2] = {ox[a + i0], oz[a + i0]}, P1[2] = {ox[a + k], oz[a + k]}, P2[2] = {ox[a + k + 1], oz[a + k + 1]}, P3[2] = {ox[a + i3], oz[a + i3]};
            P0[0] = P1[0] + wrapD(P0[0] - P1[0]); P2[0] = P1[0] + wrapD(P2[0] - P1[0]); P3[0] = P1[0] + wrapD(P3[0] - P1[0]);
            for (int q = 0; q < kSub; ++q) {
                const double t = double(q) / kSub; double r[2]; catmull(P0, P1, P2, P3, t, r);
                emit(wrapX(r[0]), r[1], olev[a + k] + (olev[a + k + 1] - olev[a + k]) * float(t), ohw[a + k] + (ohw[a + k + 1] - ohw[a + k]) * float(t));
            }
        }
        emit(ox[a + n - 1], oz[a + n - 1], olev[a + n - 1], ohw[a + n - 1]);
        gW.pstart.push_back(uint32_t(gW.vx.size()));
    }
    buildWaterIndex();
    gW.ok = true;   // (a consulta de rios ja funciona: as minhocas e a confluencia usam water())
    // lagos
    gW.lake.assign(size_t(waterdata::kW) * size_t(waterdata::kH), 0);
    const uint32_t R = u32();
    std::vector<std::vector<float>> lv(256);
    for (uint32_t r = 0; r < R; ++r) {
        const uint32_t y = u16(), x = u16(), l = u16(); const uint8_t id = blob[o++];
        for (uint32_t k = 0; k < l; ++k) {
            gW.lake[size_t(y) * waterdata::kW + x + k] = id;
            if ((k & 1) == 0) lv[id].push_back(terr((double(x + k) + 0.5) * kWPix, (double(y) + 0.5) * kWPix));
        }
        gW.lakePx[id] += int(l);
    }
    for (int id = 1; id < 256; ++id) {
        if (lv[id].empty()) { gW.lakeLevel[id] = 0.0f; gW.lakeDepth[id] = 2.0f; continue; }
        std::sort(lv[id].begin(), lv[id].end());
        { const float p = lv[id][lv[id].size() * 15 / 100]; gW.lakeLevel[id] = p < 4.0f ? 0.0f : p; }   // lagos quase ao nivel do mar: viram mar (o plano do mar enche a bacia)
          // percentil baixo: o lago enche a parte baixa da bacia
        gW.lakeDepth[id] = std::fmin(20.0f, 2.0f + 1.0f * std::sqrt(float(gW.lakePx[id])));
    }
    const int BW = waterdata::kW >> 4, BH = waterdata::kH >> 4;
    gW.blockFlag.assign(size_t(BW) * size_t(BH), 0);
    for (int j = 0; j < waterdata::kH; ++j)
        for (int i = 0; i < waterdata::kW; ++i)
            if (gW.lake[size_t(j) * waterdata::kW + size_t(i)])
                for (int dj = -1; dj <= 1; ++dj) for (int di = -1; di <= 1; ++di) {
                    const int bj = (j >> 4) + dj, bi = (((i >> 4) + di) % BW + BW) % BW;
                    if (bj >= 0 && bj < BH) gW.blockFlag[size_t(bj) * size_t(BW) + size_t(bi)] = 1;
                }
    // minhocas de Perlin: afluentes procedurais (um por bloco de 2x2 celulas do mapa que tenha mata/grama e nao seja deserto), puros e deterministicos.
    // Geradas em paralelo (consultas somente-leitura) e juntadas em ordem fixa.
    gW.origPaths = uint32_t(gW.pstart.size() - 1);
    {
        struct Worm { std::vector<float> x, z, lev; bool ok = false; };
        const int bw = kW / 2, bh = (kH - 2) / 2;
        std::vector<Worm> res(size_t(bw) * size_t(bh));
        auto work = [&](int tid, int nt) {
            std::vector<double> pts;
            for (int idx = tid; idx < bw * bh; idx += nt) {
                const int ci = (idx % bw) * 2, cj = 1 + (idx / bw) * 2;
                const uint32_t hs = hash2(ci, cj, 0x30A3u);
                if ((hs & 0xFFu) > 235u) continue;   // ~92% dos blocos
                const double sx = (double(ci) + 0.5 + 0.9 * (double((hs >> 8) & 0xFFu) / 255.0 - 0.5) * 2.0) * kCell, sz = (double(cj) + 0.5 + 0.9 * (double((hs >> 16) & 0xFFu) / 255.0 - 0.5) * 2.0) * kCell;
                const float h0 = height(sx, sz);
                if (h0 < 25.0f || h0 > 1400.0f) continue;
                const Local L = sample(sx, sz);
                if (L.ocean > 0.05f || L.dry > 0.55f || L.tree + 0.5f * L.grass < 0.3f) continue;
                { const Water w0 = water(sx, sz); if (w0.anyR || w0.anyL) continue; }
                int kind;
                if (!wormPath(sx, sz, 9700u + uint32_t(hs & 0xFFFFu), pts, kind) || kind == 0) continue;   // so vale se chegar ao mar, a um rio ou a um lago
                const uint32_t n = uint32_t(pts.size() / 2);
                std::vector<float> t2(n), lv2(n);
                for (uint32_t k = 0; k < n; ++k) t2[k] = terr(pts[2 * k], pts[2 * k + 1]);
                pathLevels(t2.data(), n, lv2.data());
                if (kind == 2) { const Water we = water(pts[2 * n - 2], pts[2 * n - 1]); if (we.anyR) lv2[n - 1] = std::fmin(lv2[n - 1], we.rW); }
                Worm& W = res[size_t(idx)];
                for (uint32_t k = 0; k < n; ++k) { W.x.push_back(float(wrapX(pts[2 * k]))); W.z.push_back(float(pts[2 * k + 1])); }
                W.lev = lv2; W.ok = true;
            }
        };
        const int nt = int(std::max(1u, std::min(4u, std::thread::hardware_concurrency())));
        std::vector<std::thread> th;
        for (int t = 1; t < nt; ++t) th.emplace_back(work, t, nt);
        work(0, nt);
        for (auto& t : th) t.join();
        int worms = 0;
        for (const Worm& W : res) {
            if (!W.ok) continue;
            const uint32_t n = uint32_t(W.x.size());
            for (uint32_t k = 0; k < n; ++k) emit(W.x[k], W.z[k], W.lev[k], 5.0f + 4.0f * float(k) / float(n - 1));
            gW.pstart.push_back(uint32_t(gW.vx.size())); ++worms;
        }
        gW.worms = worms;
    }
    buildWaterIndex();
}

}  // namespace macro
