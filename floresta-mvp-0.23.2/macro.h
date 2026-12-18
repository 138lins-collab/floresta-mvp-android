// v0.22.3 - Mundo macro pre-gerado (Hierarchical Procedural Generation).
// Camada 1 (fixa, gerada por tools/gen_macro.py a partir dos mapas): continentes, biomas, relevo, vegetacao, rios, vulcoes,
// cavernas, cidades e reinos (so os nomes). Camada 2 (aqui, em tempo de execucao): o relevo e a vegetacao locais sao funcoes
// PURAS das coordenadas globais (macro + ruido posicional), entao o mundo e identico de qualquer janela que se olhe.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "macro_data.h"
#include "roads_data.h"   // v0.22.5: estradas entre as cidades (tools/gen_roads.cpp)

namespace macro {

constexpr int kW = macrodata::kW, kH = macrodata::kH;
constexpr double kWorldW = macrodata::kWorldW;
constexpr double kCell = kWorldW / double(kW);
constexpr double kWorldH = kCell * double(kH);

// ---------------------------------------------------------------- tabela de biomas
enum { kOcean = 0, kIce, kTundra, kTaiga, kConifer, kBroad, kTempRain, kTropSeas, kTropRain, kSteppe, kSavanna, kMedit, kCaatinga,
       kColdDesert, kHotDesert, kWetland, kBiomes };
struct BiomeP {
    const char* name;
    uint32_t rgb;                 // cor no mapa (tabela do usuario)
    float tree, conif, grass, shrub, snow, dry, hscale;   // arvores por 64 m2 (modo medio), fracao de coniferas, grama, arbustos, neve, aridez, altura das arvores
    float ground[3];              // cor media do chao
};
static const BiomeP kBiome[kBiomes] = {
    {"Oceano",                        0x1D4ED8, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, {0.10f, 0.20f, 0.16f}},
    {"Calota de gelo / Geleira",      0xE0F2FE, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, {0.66f, 0.66f, 0.64f}},
    {"Tundra",                        0xCBD5E1, 0.04f, 1.0f, 0.30f, 0.30f, 0.72f, 0.80f, 0.6f, {0.30f, 0.30f, 0.21f}},
    {"Floresta boreal / Taiga",       0x2D5A4C, 0.85f, 0.95f, 0.50f, 0.40f, 0.30f, 0.10f, 0.9f, {0.17f, 0.23f, 0.12f}},
    {"Floresta temperada de coniferas", 0x2E6F40, 1.00f, 0.92f, 0.60f, 0.50f, 0.0f, 0.0f, 1.1f, {0.15f, 0.24f, 0.10f}},
    {"Floresta temperada folhosa/mista", 0x55A630, 0.90f, 0.20f, 0.80f, 0.50f, 0.0f, 0.0f, 1.0f, {0.2366f, 0.2729f, 0.1059f}},
    {"Floresta chuvosa temperada",    0x1B7A43, 1.20f, 0.50f, 0.70f, 0.60f, 0.0f, 0.0f, 1.2f, {0.13f, 0.24f, 0.10f}},
    {"Floresta tropical sazonal",     0x7CB518, 0.80f, 0.0f, 0.70f, 0.60f, 0.0f, 0.15f, 1.1f, {0.22f, 0.28f, 0.10f}},
    {"Floresta tropical chuvosa",     0x138A36, 1.30f, 0.0f, 0.50f, 0.80f, 0.0f, 0.0f, 1.3f, {0.11f, 0.24f, 0.08f}},
    {"Campo / Estepe temperada",      0xC5D86D, 0.04f, 0.0f, 1.00f, 0.15f, 0.0f, 0.55f, 0.9f, {0.38f, 0.36f, 0.16f}},
    {"Savana",                        0xE3D26F, 0.10f, 0.0f, 0.90f, 0.20f, 0.0f, 0.60f, 0.9f, {0.45f, 0.38f, 0.16f}},
    {"Arbustal mediterraneo",         0x9E9D58, 0.12f, 0.30f, 0.40f, 1.00f, 0.0f, 0.50f, 0.7f, {0.33f, 0.30f, 0.15f}},
    {"Arbustal semiarido / Caatinga", 0xD9B46F, 0.05f, 0.0f, 0.25f, 0.80f, 0.0f, 0.85f, 0.7f, {0.42f, 0.31f, 0.17f}},
    {"Deserto frio / Terreno rochoso", 0xC2B280, 0.0f, 0.0f, 0.02f, 0.08f, 0.0f, 1.0f, 1.0f, {0.40f, 0.37f, 0.33f}},
    {"Deserto quente",                0xEDC967, 0.0f, 0.0f, 0.004f, 0.025f, 0.0f, 1.0f, 1.0f, {0.62f, 0.50f, 0.30f}},
    {"Pantano / Brejo",               0x40918C, 0.35f, 0.0f, 0.90f, 0.40f, 0.0f, 0.0f, 0.9f, {0.14f, 0.23f, 0.14f}},
};

// ---------------------------------------------------------------- dados decodificados
struct Data {
    std::vector<int16_t> h4;                 // altura x4 (m)
    std::vector<uint8_t> a, b, c, k;         // bioma|rio|vulcao ; arvore|arbusto ; grama|rugosidade ; reino
    bool ok = false;
} gD;

inline int unb64(char ch) {
    if (ch >= 'A' && ch <= 'Z') return ch - 'A';
    if (ch >= 'a' && ch <= 'z') return ch - 'a' + 26;
    if (ch >= '0' && ch <= '9') return ch - '0' + 52;
    return ch == '+' ? 62 : (ch == '/' ? 63 : -1);
}
inline bool unpackBits(const uint8_t* s, size_t n, std::vector<uint8_t>& out, size_t want) {
    out.clear(); out.reserve(want);
    for (size_t i = 0; i < n && out.size() < want;) {
        const int c = s[i++];
        if (c < 128) { const size_t m = size_t(c) + 1; if (i + m > n) return false; out.insert(out.end(), s + i, s + i + m); i += m; }
        else if (c > 128) { if (i >= n) return false; out.insert(out.end(), size_t(257 - c), s[i++]); }
    }
    return out.size() == want;
}
inline void buildInfra();
inline void buildWater();
inline bool load() {
    if (gD.ok) return true;
    std::vector<uint8_t> blob;
    blob.reserve(macrodata::kBlobLen);
    int acc = 0, bits = 0;
    for (const char* p = macrodata::kB64; *p; ++p) {
        const int v = unb64(*p);
        if (v < 0) continue;
        acc = (acc << 6) | v; bits += 6;
        if (bits >= 8) { bits -= 8; blob.push_back(uint8_t((acc >> bits) & 0xFF)); }
    }
    const size_t N = size_t(kW) * size_t(kH);
    std::vector<uint8_t> pl[6];
    size_t off = 0;
    for (int i = 0; i < 6; ++i) {
        const size_t sz = macrodata::kPlaneSize[i];
        if (off + sz > blob.size() || !unpackBits(blob.data() + off, sz, pl[i], N)) return false;
        off += sz;
    }
    gD.h4.assign(N, 0);
    for (int j = 0; j < kH; ++j) {
        int v = 0;
        for (int i = 0; i < kW; ++i) {
            const size_t q = size_t(j) * size_t(kW) + size_t(i);
            v += int16_t(uint16_t(pl[0][q]) | uint16_t(pl[1][q]) << 8);
            gD.h4[q] = int16_t(v);
        }
    }
    gD.a = pl[2]; gD.b = pl[3]; gD.c = pl[4]; gD.k = pl[5];
    gD.ok = true;
    buildInfra();
    buildWater();   // v0.22.6: rios e lagos
    return true;
}

// ---------------------------------------------------------------- amostragem (coordenadas globais em metros: x leste, z sul; x envolve o globo)
inline double wrapX(double x) { x = std::fmod(x, kWorldW); return x < 0 ? x + kWorldW : x; }
inline int ci(int i) { return ((i % kW) + kW) % kW; }
inline int cj(int j) { return j < 0 ? 0 : (j >= kH ? kH - 1 : j); }
inline size_t at(int i, int j) { return size_t(cj(j)) * size_t(kW) + size_t(ci(i)); }
inline float cellH(int i, int j) { return 0.25f * float(gD.h4[at(i, j)]); }

inline float cubic(float p0, float p1, float p2, float p3, float t) {   // Catmull-Rom
    return p1 + 0.5f * t * (p2 - p0 + t * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3 + t * (3.0f * (p1 - p2) + p3 - p0)));
}
// altura macro (m), bicubica: relevo suave de ~3,3 km
inline float height(double gx, double gz) {
    const double u = wrapX(gx) / kCell - 0.5, v = gz / kCell - 0.5;
    const int i0 = int(std::floor(u)), j0 = int(std::floor(v));
    const float tx = float(u - i0), tz = float(v - j0);
    float r[4];
    for (int dj = -1; dj <= 2; ++dj)
        r[dj + 1] = cubic(cellH(i0 - 1, j0 + dj), cellH(i0, j0 + dj), cellH(i0 + 1, j0 + dj), cellH(i0 + 2, j0 + dj), tx);
    return cubic(r[0], r[1], r[2], r[3], tz);
}

inline int biomeCell(int i, int j) { return gD.a[at(i, j)] & 15; }

struct Local {
    float tree, conif, grass, shrub, snow, dry, hscale;   // do bioma (misturado)
    float ground[3];
    float T, S, G, R;       // vegetacao do mapa (0..1) e rugosidade
    float river, volc, ocean;   // rio 0..1, vulcao 0..1, fracao de mar
    int biome;              // dominante
    int kingdom;
};

inline uint32_t hash2(int32_t x, int32_t z, uint32_t s) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
// Ruido de valor PERIODICO em x (o mundo e um globo: x e z=0..kWorldW envolvem). period = celulas da primeira oitava ao longo do mundo;
// cada oitava dobra a frequencia (e o periodo), entao a rede continua a casar na costura. Funcao pura das coordenadas globais.
inline float vnoiseP(double x, double z, int P, uint32_t seed) {
    const double fx0 = std::floor(x), fz0 = std::floor(z);
    long long xi = (long long)fx0; const int zi = int(fz0);
    float fx = float(x - fx0), fz = float(z - fz0);
    fx = fx * fx * (3.0f - 2.0f * fx); fz = fz * fz * (3.0f - 2.0f * fz);
    const int x0 = int(((xi % P) + P) % P), x1 = (x0 + 1) % P;
    auto h = [&](int a, int b) { return float(hash2(a, b, seed) & 0xFFFFFF) * (1.0f / 16777215.0f); };
    const float a = h(x0, zi), b = h(x1, zi), c = h(x0, zi + 1), d = h(x1, zi + 1);
    return (a + (b - a) * fx) * (1.0f - fz) + (c + (d - c) * fx) * fz;
}
inline float fbmP(double gx, double gz, int period, int oct, uint32_t seed) {
    const double sc = double(period) / kWorldW;
    double x = wrapX(gx) * sc, z = gz * sc;
    int P = period;
    float sum = 0.0f, amp = 0.5f, norm = 0.0f;
    for (int o = 0; o < oct; ++o) {
        sum += amp * vnoiseP(x, z, P, seed + uint32_t(o) * 101u);
        norm += amp; x *= 2.0; z *= 2.0; P *= 2; amp *= 0.5f;
    }
    return sum / norm;
}
// periodos (celulas por mundo) ~ frequencias de antes: 0.0011/m -> 3728, 0.035 -> 118615, 0.0065 -> 22028, 0.0028 -> 9489, 0.02 -> 67780, 0.013 -> 44057
constexpr int kPWarp = 3728, kPFine = 118615, kPMid = 22028, kPRidge = 9489, kPPatch = 67780, kPSnow = 44057;

// Propriedades ecologicas na posicao: mistura bilinear entre as 4 celulas vizinhas, com a posicao deformada por ruido
// (as bordas dos biomas ficam organicas e as transicoes, graduais, sem quadrados de 3 km).
inline Local sample(double gx, double gz) {
    Local L{};
    const double wx = gx + 900.0 * (fbmP(gx, gz, kPWarp, 2, 9001u) - 0.5) * 2.0;
    const double wz = gz + 900.0 * (fbmP(gx, gz, kPWarp, 2, 9002u) - 0.5) * 2.0;
    const double u = wrapX(wx) / kCell - 0.5, v = wz / kCell - 0.5;
    const int i0 = int(std::floor(u)), j0 = int(std::floor(v));
    const float tx = float(u - i0), tz = float(v - j0);
    float best = -1.0f;
    for (int dj = 0; dj < 2; ++dj)
        for (int di = 0; di < 2; ++di) {
            const float w = (di ? tx : 1.0f - tx) * (dj ? tz : 1.0f - tz);
            if (w <= 0.0f) continue;
            const size_t q = at(i0 + di, j0 + dj);
            const uint8_t A = gD.a[q], B = gD.b[q], C = gD.c[q];
            const BiomeP& bp = kBiome[A & 15];
            const bool sea = (A & 15) == kOcean;
            if (sea) { L.ocean += w; continue; }      // o mar nao dilui o bioma da terra (a costa vem do relevo)
            L.tree += w * bp.tree; L.conif += w * bp.conif; L.grass += w * bp.grass; L.shrub += w * bp.shrub; L.snow += w * bp.snow;
            L.dry += w * bp.dry; L.hscale += w * bp.hscale;
            for (int c = 0; c < 3; ++c) L.ground[c] += w * bp.ground[c];
            L.T += w * float(B >> 4) / 15.0f; L.S += w * float(B & 15) / 15.0f; L.G += w * float(C >> 4) / 15.0f; L.R += w * float(C & 15) / 15.0f;
            L.river += w * float((A >> 4) & 3) / 3.0f; L.volc += w * float((A >> 6) & 1);
            if (w > best) { best = w; L.biome = A & 15; L.kingdom = gD.k[q]; }
        }
    const float land = 1.0f - L.ocean;
    if (land > 0.001f) {
        const float il = 1.0f / land;
        L.tree *= il; L.conif *= il; L.grass *= il; L.shrub *= il; L.snow *= il; L.dry *= il; L.hscale *= il;
        for (int c = 0; c < 3; ++c) L.ground[c] *= il;
        L.T *= il; L.S *= il; L.G *= il; L.R *= il; L.river *= il; L.volc *= il;
    } else {
        L.hscale = 1.0f; for (int c = 0; c < 3; ++c) L.ground[c] = kBiome[kBroad].ground[c];
    }
    return L;
}
// bioma dominante (sem mistura) - para a UI
inline int biomeAt(double gx, double gz) {
    const double u = wrapX(gx) / kCell, v = gz / kCell;
    return gD.ok ? biomeCell(int(u), int(v)) : 0;
}
inline int kingdomAt(double gx, double gz) {
    const double u = wrapX(gx) / kCell, v = gz / kCell;
    return gD.ok ? gD.k[at(int(u), int(v))] : 0;
}

// rugosidade (0..1) bilinear, barata: para o relevo distante
inline float rugAt(double gx, double gz) {
    const double u = wrapX(gx) / kCell - 0.5, v = gz / kCell - 0.5;
    const int i0 = int(std::floor(u)), j0 = int(std::floor(v));
    const float tx = float(u - i0), tz = float(v - j0);
    auto r = [&](int i, int j) { return float(gD.c[at(i, j)] & 15) / 15.0f; };
    return (r(i0, j0) * (1 - tx) + r(i0 + 1, j0) * tx) * (1 - tz) + (r(i0, j0 + 1) * (1 - tx) + r(i0 + 1, j0 + 1) * tx) * tz;
}

// ---------------------------------------------------------------- v0.22.5: cidades (areas reservadas) e estradas
// Cidade = bloco quadrado rigido de kCitySide m (muralha futura), portoes em lados variados (mascara em roaddata::kGates), anel viario perimetral
// a kCitySide/2 + 24 m. Estrada = polilinha (Delaunay + MST + A*), consultada por indice espacial (um balde por celula macro, CSR).
// Terreno: aplanamento da cidade e "escavacao" da estrada com queda suave (sem degraus); pintura = pesos por vertice (splat).
constexpr float kCitySide = 480.0f, kRingOff = kCitySide * 0.5f + 24.0f;
constexpr float kRoadCore = 2.2f, kRoadEdge = 7.5f, kRoadFlat0 = 8.0f, kRoadFlat1 = 34.0f;   // degrade largo na pintura (2,2 -> 7,5 m)
struct Seg { float x0, z0, dx, dz, hfix; float stone; float h0, h1; };   // stone: 1 = estrada de pedra (cidade grande), 0 = terra   // hfix > -1e8: altura fixa (anel viario); senao altura do macro sob o ponto
struct InfraData {
    std::vector<Seg> seg;
    std::vector<uint32_t> start, list;   // CSR por celula macro
    std::vector<int16_t> cityCell;       // celula -> cidade (ou -1)
    float cityH[macrodata::kCities];
    bool ok = false;
} gI;
inline float smoothstepf(float a, float b, float x);
inline double wrapD(double d) { return d - kWorldW * std::floor(d / kWorldW + 0.5); }
inline float microHeight(double gx, double gz, float hMacro, float rug, float hillK = 1.0f, float dist = 0.0f, float bigK = 1.0f);
inline void buildInfra() {
    if (gI.ok) return;
    const int nc = macrodata::kCities;
    // v0.22.5: alturas-alvo = terreno completo (macro + montanhas, bandas finas desligadas por dist grande), nao so o macro: senao a estrada/cidade
    // viram vala ou paredao onde ha montanha. Estrada: media movel ao longo da rota (declive suave).
    auto smoothH = [](double x, double z) { const float hm = height(x, z); const Local L = sample(x, z); return hm + microHeight(x, z, hm, L.R, 1.0f, 3000.0f, 1.0f); };
    for (int c = 0; c < nc; ++c) { gI.cityH[c] = std::fmax(smoothH(macrodata::kCity[c].x, macrodata::kCity[c].z), 5.0f); }
    std::vector<float> rh(static_cast<size_t>(roaddata::kStart[roaddata::kRoutes]));   // v0.22.5-android: o clang do NDK lia a linha antiga como declaracao de funcao
    for (int r = 0; r < roaddata::kRoutes; ++r) {
        const int a = roaddata::kStart[r], b = roaddata::kStart[r + 1];
        for (int k = a; k < b; ++k) rh[k] = smoothH(roaddata::kXZ[k * 2], roaddata::kXZ[k * 2 + 1]);
        std::vector<float> tmp(rh.begin() + a, rh.begin() + b);
        for (int it = 0; it < 24; ++it) {
            for (int k = 1; k + 1 < b - a; ++k) tmp[k] = 0.25f * rh[a + k - 1] + 0.5f * rh[a + k] + 0.25f * rh[a + k + 1];
            for (int k = 1; k + 1 < b - a; ++k) rh[a + k] = tmp[k];
        }
    }
    for (int r = 0; r < roaddata::kRoutes; ++r)
        for (int k = roaddata::kStart[r]; k + 1 < roaddata::kStart[r + 1]; ++k) {
            const double x0 = roaddata::kXZ[k * 2], z0 = roaddata::kXZ[k * 2 + 1], x1 = roaddata::kXZ[k * 2 + 2], z1 = roaddata::kXZ[k * 2 + 3];
            gI.seg.push_back({float(wrapX(x0)), float(z0), float(x1 - x0), float(z1 - z0), -1e9f, float(roaddata::kStone[r]), rh[k], rh[k + 1]});
        }
    for (int c = 0; c < nc; ++c) {   // anel viario
        const double cx = macrodata::kCity[c].x, cz = macrodata::kCity[c].z, R = kRingOff;
        const double P[5][2] = {{-R, -R}, {R, -R}, {R, R}, {-R, R}, {-R, -R}};
        for (int k = 0; k < 4; ++k)
            gI.seg.push_back({float(wrapX(cx + P[k][0])), float(cz + P[k][1]), float(P[k + 1][0] - P[k][0]), float(P[k + 1][1] - P[k][1]), gI.cityH[c], float(roaddata::kBig[c]), 0.0f, 0.0f});
    }
    const size_t NB = size_t(kW) * size_t(kH);
    std::vector<uint32_t> cnt(NB + 1, 0);
    auto forCells = [&](double x0, double z0, double x1, double z1, auto&& fn) {   // caixa [x0,x1] (x desenrolado) -> celulas
        const double lo = std::fmin(x0, x1) - 24.0, hi = std::fmax(x0, x1) + 24.0, zl = std::fmin(z0, z1) - 24.0, zh = std::fmax(z0, z1) + 24.0;
        const int i0 = int(std::floor(lo / kCell)), i1 = int(std::floor(hi / kCell)), j0 = std::max(0, int(std::floor(zl / kCell))), j1 = std::min(kH - 1, int(std::floor(zh / kCell)));
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) fn(ci(i), j);
    };
    for (int pass = 0; pass < 2; ++pass) {
        if (pass == 1) { for (size_t q = 0; q < NB; ++q) cnt[q + 1] += cnt[q]; gI.start = cnt; gI.list.assign(cnt[NB], 0); std::vector<uint32_t> fill(cnt.begin(), cnt.end() - 1); cnt = fill; }
        for (size_t s = 0; s < gI.seg.size(); ++s) {
            const Seg& g = gI.seg[s];
            forCells(g.x0, g.z0, g.x0 + g.dx, g.z0 + g.dz, [&](int i, int j) {
                const size_t b = size_t(j) * kW + size_t(i);
                if (pass == 0) ++cnt[b + 1]; else gI.list[cnt[b]++] = uint32_t(s);
            });
        }
    }
    gI.cityCell.assign(NB, -1);
    for (int c = 0; c < nc; ++c) {
        const double cx = macrodata::kCity[c].x, cz = macrodata::kCity[c].z, R = kCitySide * 0.5 + 400.0;
        forCells(cx - R + 24.0, cz - R + 24.0, cx + R - 24.0, cz + R - 24.0, [&](int i, int j) { gI.cityCell[size_t(j) * kW + size_t(i)] = int16_t(c); });
    }
    gI.ok = true;
}
struct Infra {
    float road = 0.0f;    // pintura da estrada 0..1
    float plaza = 0.0f;   // pavimento da cidade (interior do bloco) 0..1
    float flat = 0.0f;    // peso de aplanamento da estrada
    float hRoad = 0.0f;   // altura alvo (estrada)
    float cflat = 0.0f;   // peso de aplanamento da cidade
    float hCity = 0.0f;
    float clear = 0.0f;   // 1 = sem vegetacao
    float stone = 0.0f;   // 1 = o piso da estrada mais proxima e de pedra (0 = terra)
    float dRoad = 1e9f;   // distancia (m) ate o eixo da estrada mais proxima (so ate ~24 m alem do balde)
    bool any = false;
};
inline Infra infra(double gx, double gz) {
    Infra I;
    if (!gI.ok || gz < 0 || gz >= kWorldH) return I;
    const double u = wrapX(gx);
    const int ic = int(u / kCell), jc = int(gz / kCell);
    const size_t b = size_t(jc) * kW + size_t(ic);
    const int city = gI.cityCell[b];
    if (city >= 0) {
        const double dx = wrapD(gx - macrodata::kCity[city].x), dz = gz - macrodata::kCity[city].z;
        const float d = float(std::fmax(std::fabs(dx), std::fabs(dz)));
        I.cflat = 1.0f - smoothstepf(kCitySide * 0.5f + 10.0f, kCitySide * 0.5f + 130.0f, d);
        I.hCity = gI.cityH[city];
        I.plaza = 1.0f - smoothstepf(kCitySide * 0.5f - 6.0f, kCitySide * 0.5f + 2.0f, d);
        I.clear = std::fmax(I.clear, 1.0f - smoothstepf(kCitySide * 0.5f + 14.0f, kCitySide * 0.5f + 60.0f, d));
        if (I.cflat > 0.0f) I.any = true;
    }
    const uint32_t a = gI.start[b], e = gI.start[b + 1];
    if (a != e) {
        float best = 1e9f; uint32_t bs = 0; float bt = 0.0f;
        for (uint32_t k = a; k < e; ++k) {
            const Seg& g = gI.seg[gI.list[k]];
            const float wx = float(wrapD(gx - g.x0)), wz = float(gz - g.z0);
            const float L2 = g.dx * g.dx + g.dz * g.dz;
            float t = L2 > 0.0f ? (wx * g.dx + wz * g.dz) / L2 : 0.0f;
            t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
            const float ex = wx - t * g.dx, ez = wz - t * g.dz, d2 = ex * ex + ez * ez;
            if (d2 < best) { best = d2; bs = gI.list[k]; bt = t; }
        }
        const float d = std::sqrt(best);
        I.dRoad = d;
        if (d < kRoadFlat1) {
            const Seg& g = gI.seg[bs];
            I.road = 1.0f - smoothstepf(kRoadCore, kRoadEdge, d);
            I.flat = 1.0f - smoothstepf(kRoadFlat0, kRoadFlat1, d);
            I.stone = g.stone;
            I.hRoad = g.hfix > -1e8f ? g.hfix : g.h0 + (g.h1 - g.h0) * bt;
            I.clear = std::fmax(I.clear, 1.0f - smoothstepf(6.0f, 10.0f, d));
            I.any = true;
        }
    }
    return I;
}
inline float applyInfra(float h, const Infra& I) {   // aplana cidade e escava/aterra estrada
    // v0.22.5: o corte/aterro tem limite (cidade +-150 m, estrada +-7 m): em relevo forte a estrada acompanha a encosta em vez de abrir um canyon
    if (I.cflat > 0.0f) h += std::fmax(-150.0f, std::fmin(150.0f, I.hCity - h)) * I.cflat;
    if (I.flat > 0.0f) h += std::fmax(-7.0f, std::fmin(7.0f, I.hRoad - h)) * I.flat;
    return h;
}

// ---------------------------------------------------------------- micro-relevo (funcao pura das coordenadas globais)
// Planicie suave + colinas/cristas que crescem com a rugosidade do macro. Nao mexe no mar.
inline float smoothstepf(float a, float b, float x) { float t = (x - a) / (b - a); t = t < 0 ? 0 : (t > 1 ? 1 : t); return t * t * (3.0f - 2.0f * t); }
// v0.22.5: MONTANHAS e planaltos. O macro (celulas de 3,3 km, ate ~480 m) e suave demais: por cima dele entram bandas de cristas
// multifractais (ruido de valor "ridged": 1-|2n-1| ao quadrado; cada banda e modulada pela anterior, entao os picos ficam agudos e os vales
// largos e calmos), com o dominio deformado por ruido (cristas curvas, nao grade). Bandas: 5 km, 1,8 km, 700 m (+ as antigas de 350 m e menos).
// A mascara de montanha M cresce com a altura macro e a rugosidade; so afeta o interior (hMacro alto), nunca a costa. Planaltos: patamares suaves
// (degraus de ~20 m com costuras de ~60 m) onde a altura macro e media e a rugosidade baixa.
// dist = distancia ao jogador (m) para a malha distante: cada banda some quando a malha deixa de amostra-la (sem ruido alias); as bandas
// largas (km) ficam ate o horizonte, assim as montanhas distantes tem a mesma forma de perto. Constantes de media mantem a linha da costa.
inline float ridgedP(double gx, double gz, int P, uint32_t seed) { const float n = fbmP(gx, gz, P, 1, seed); const float r = 1.0f - std::fabs(2.0f * n - 1.0f); return r * r; }
inline float bandFade(float lambda, float dist) { return 1.0f - smoothstepf(lambda * 1.5f, lambda * 10.0f, dist); }
inline float microHeight(double gx, double gz, float hMacro, float rug, float hillK, float dist, float bigK) {   // bigK: montanhas/planaltos (transicao larga em volta das cavernas)
    const float lw = smoothstepf(0.0f, 5.0f, hMacro);
    if (lw <= 0.0f) return 0.0f;
    const float fFine = bandFade(28.0f, dist), fMid = bandFade(150.0f, dist), fRidge = bandFade(350.0f, dist), fPatch = bandFade(50.0f, dist);
    const float plains = 1.5f * (fFine * fbmP(gx, gz, kPFine, 3, 3u) + (1.0f - fFine) * 0.5f) + 4.0f * (fMid * fbmP(gx, gz, kPMid, 2, 5u) + (1.0f - fMid) * 0.5f - 0.5f);
    float hills = 0.0f;
    if (fRidge > 0.0f) {
        float ridge = 1.0f - std::fabs(2.0f * fbmP(gx, gz, kPRidge, 4, 11u) - 1.0f);
        ridge *= ridge;
        const float amp = 6.0f + 60.0f * rug * rug;                 // montanha rugosa: cristas de ate ~65 m
        hills = fRidge * (amp * (ridge - 0.35f)) + fPatch * (2.0f + 10.0f * rug) * (fbmP(gx, gz, kPPatch, 2, 13u) - 0.5f);
        hills *= smoothstepf(0.04f, 0.3f, rug + 0.08f);
    }
    float out = lw * (plains + hills * hillK);
    // montanhas (bandas largas)
    const float M = smoothstepf(110.0f, 430.0f, hMacro) * (0.30f + 0.70f * rug) * bigK;
    if (M > 0.002f) {
        const double wx = gx + 420.0 * (fbmP(gx, gz, kPWarp, 2, 9101u) - 0.5) * 2.0, wz = gz + 420.0 * (fbmP(gx, gz, kPWarp, 2, 9102u) - 0.5) * 2.0;
        const float f1 = bandFade(5000.0f, dist), f2 = bandFade(1800.0f, dist), f3 = bandFade(700.0f, dist);
        const float t1 = ridgedP(wx, wz, 678, 9201u);
        const float t2 = f2 > 0.0f ? ridgedP(wx, wz, 1883, 9202u) * (0.35f + 0.65f * t1) : 0.19f;
        const float t3 = f3 > 0.0f ? ridgedP(wx, wz, 4841, 9203u) * (0.30f + 0.70f * t2) : 0.14f;
        const float sig = 700.0f * (f1 * t1 + (1.0f - f1) * 0.33f) + 260.0f * (f2 * t2 + (1.0f - f2) * 0.19f) + 90.0f * (f3 * t3 + (1.0f - f3) * 0.14f);
        out += M * (sig - 293.0f);
    }
    // planaltos: patamares onde a altura macro e media e o relevo calmo
    const float Pm = smoothstepf(70.0f, 220.0f, hMacro) * (1.0f - smoothstepf(300.0f, 420.0f, hMacro)) * (1.0f - rug) * bigK;
    if (Pm > 0.01f) {
        const float fT = bandFade(1500.0f, dist);
        const float n = fbmP(gx, gz, 2259, 2, 9301u) * 4.0f;   // ~1,5 km
        const float fl = std::floor(n), fr = n - fl;
        const float terr = (fl + smoothstepf(0.62f, 1.0f, fr)) * 20.0f;   // degraus de 20 m, ~38% da largura de cada degrau e costura
        out += Pm * (fT * terr + (1.0f - fT) * 36.0f - 36.0f) * lw;
    }
    return out;
}
// Altura final (m, global): macro + micro
inline float terrain(double gx, double gz, const Local& L, float hillK = 1.0f, float bigK = 1.0f);   // definida apos water.h (v0.22.6)

// Neve: bioma + altitude (linha de neve sobe nos tropicos) + manchas
inline float snowOf(const Local& L, float altGlobal, double gx, double gz) {
    const float patch = fbmP(gx, gz, kPSnow, 3, 101u);
    float s = L.snow * (0.55f + 0.9f * smoothstepf(0.2f, 0.8f, patch));
    const float line = 330.0f + 480.0f * (1.0f - L.snow) * (1.0f - L.snow);   // v0.22.5: nas montanhas altas de deserto/savana a linha de neve sobe (antes ~390 m em todo lugar)
    s = std::fmax(s, smoothstepf(line, line + 80.0f, altGlobal + 30.0f * (patch - 0.5f)));
    return s > 1.0f ? 1.0f : s;
}

}  // namespace macro
#include "water.h"   // v0.22.6
