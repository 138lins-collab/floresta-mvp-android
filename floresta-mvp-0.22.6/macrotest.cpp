// v0.22.3: testes do mundo macro (decodificacao, coerencia terra/mar, funcoes puras, costura do globo, cavernas e cidades em terra firme, inclinacao do relevo).
#include <cstdio>
#include <cstdlib>
#include <random>
#include "macro.h"
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FALHOU: " __VA_ARGS__); std::printf("\n"); } } while (0)
static double gCx = -1e18, gCz = 0;   // centro da caverna (relevo plano ao redor, como no jogo)
static float slope(double x, double z) {
    const float d = 1.0f;
    auto T = [&](double a, double b) {
        const float hk = gCx > -1e17 ? macro::smoothstepf(25.0f, 70.0f, float(std::hypot(a - gCx, b - gCz))) : 1.0f;
        const float bk = gCx > -1e17 ? macro::smoothstepf(40.0f, 900.0f, float(std::hypot(a - gCx, b - gCz))) : 1.0f;
        return macro::terrain(a, b, macro::sample(a, b), hk, bk); };
    const float dx = (T(x + d, z) - T(x - d, z)) / (2 * d), dz = (T(x, z + d) - T(x, z - d)) / (2 * d);
    return std::sqrt(dx * dx + dz * dz);
}
int main() {
    CHECK(macro::load(), "decodificacao");
    if (!macro::gD.ok) return 1;
    // terra/mar coerentes
    int bad = 0, land = 0;
    for (int j = 0; j < macro::kH; ++j) for (int i = 0; i < macro::kW; ++i) {
        const bool l = macro::biomeCell(i, j) != 0; land += l;
        if (l != (macro::cellH(i, j) > 0.0f)) ++bad;
    }
    CHECK(bad == 0, "celulas com bioma/altura incoerentes: %d", bad);
    CHECK(land > 100000 && land < 140000, "terra: %d celulas", land);
    // funcoes puras e costura em x
    std::mt19937 rng(7);
    std::uniform_real_distribution<double> ux(0, macro::kWorldW), uz(0, macro::kWorldH);
    for (int k = 0; k < 2000; ++k) {
        const double x = ux(rng), z = uz(rng);
        const float a = macro::terrain(x, z, macro::sample(x, z)), b = macro::terrain(x + macro::kWorldW, z, macro::sample(x + macro::kWorldW, z));
        const float c = macro::terrain(x - 3 * macro::kWorldW, z, macro::sample(x - 3 * macro::kWorldW, z));
        CHECK(std::fabs(a - b) < 0.02f && std::fabs(a - c) < 0.02f, "costura do globo: %.3f %.3f %.3f", double(a), double(b), double(c));
    }
    // continuidade: nenhuma quebra entre pontos a 1 m (relevo local e macro)
    float maxStep = 0;
    for (int k = 0; k < 4000; ++k) {
        const double x = ux(rng), z = uz(rng);
        const float a = macro::terrain(x, z, macro::sample(x, z)), b = macro::terrain(x + 1.0, z, macro::sample(x + 1.0, z));
        maxStep = std::fmax(maxStep, std::fabs(a - b));
    }
    CHECK(maxStep < 2.5f, "salto maximo em 1 m: %.2f", double(maxStep));
    // caminhabilidade: inclinacao em pontos de terra aleatorios (nao cobre picos extremos)
    int steep = 0, n = 0; float worst = 0;
    while (n < 6000) {
        const double x = ux(rng), z = uz(rng);
        if (macro::height(x, z) < 8.0f) continue;
        ++n;
        const float s = slope(x, z); worst = std::fmax(worst, s);
        if (s > 0.9f) ++steep;
    }
    std::printf("inclinacao: %.2f%% acima de 0,9 (pior %.2f)\n", 100.0 * steep / n, double(worst));
    CHECK(steep * 100 < n * 6, "muita encosta intransitavel: %d de %d", steep, n);
    // cavernas e cidades
    for (int i = 0; i < macrodata::kCaves; ++i) {
        const double x = macrodata::kCave[i].x, z = macrodata::kCave[i].z;
        const macro::Local L = macro::sample(x, z);
        const float h = macro::terrain(x, z, L);
        CHECK(h > 8.0f && macro::biomeAt(x, z) != macro::kOcean && macro::biomeAt(x, z) != macro::kIce, "caverna %d fora de terra firme (h=%.1f bioma %d)", i, double(h), macro::biomeAt(x, z));
        CHECK(macrodata::kCave[i].x % 2 == 0 && macrodata::kCave[i].z % 2 == 0, "caverna %d em posicao impar", i);
        gCx = x; gCz = z;
        float mx = 0; for (int k = 0; k < 40; ++k) { const double a = 6.2832 * k / 40; mx = std::fmax(mx, slope(x + 30 * std::cos(a), z + 30 * std::sin(a))); }
        CHECK(mx < 0.9f, "caverna %d cercada de encosta %.2f", i, double(mx));
    }
    gCx = -1e18;
    const int sb = macro::biomeAt(macrodata::kCave[0].x, macrodata::kCave[0].z);
    CHECK(sb == macro::kBroad, "largada nao e floresta temperada (bioma %d)", sb);
    for (int i = 0; i < macrodata::kCities; ++i) CHECK(macro::biomeAt(macrodata::kCity[i].x, macrodata::kCity[i].z) != macro::kOcean, "cidade %d no mar", i);
    for (int i = 0; i < macrodata::kCities; ++i) CHECK(macrodata::kCity[i].kingdom >= 1 && macrodata::kCity[i].kingdom <= macrodata::kKingdoms, "reino da cidade %d", i);
    // v0.22.5: cidades (blocos planos) e estradas (escavadas, caminhaveis)
    {
        for (int i = 0; i < macrodata::kCities; ++i) {
            const double cx = macrodata::kCity[i].x, cz = macrodata::kCity[i].z;
            const float h0 = macro::terrain(cx, cz, macro::sample(cx, cz));
            float dev = 0;
            for (int k = 0; k < 64; ++k) { const double dx = (k % 8 - 3.5) * 60.0, dz = (k / 8 - 3.5) * 60.0; dev = std::fmax(dev, std::fabs(macro::terrain(cx + dx, cz + dz, macro::sample(cx + dx, cz + dz)) - h0)); }
            CHECK(dev < 0.05f, "cidade %d nao esta plana (desvio %.2f m)", i, double(dev));
            CHECK(h0 >= 5.0f, "cidade %d baixa demais (%.1f m)", i, double(h0));
            CHECK(roaddata::kGates[i] != 0 && (roaddata::kGates[i] & (roaddata::kGates[i] - 1)) != 0, "cidade %d com menos de 2 portoes", i);
        }
        int pts = 0, steep = 0, wet = 0, notFlat = 0;
        float worst = 0;
        for (int r = 0; r < roaddata::kRoutes; ++r) {
            const int a0 = roaddata::kStart[r], a1 = roaddata::kStart[r + 1];
            for (int k = a0 + 2; k + 2 < a1; ++k) {
                const double x = roaddata::kXZ[k * 2], z = roaddata::kXZ[k * 2 + 1];
                const double dx = roaddata::kXZ[k * 2 + 2] - roaddata::kXZ[k * 2 - 2], dz = roaddata::kXZ[k * 2 + 3] - roaddata::kXZ[k * 2 - 1], L = std::hypot(dx, dz);
                if (L < 1) continue;
                const double ux = dx / L, uz = dz / L;
                ++pts;
                const macro::Infra I = macro::infra(x, z);
                if (I.flat < 0.99f && I.cflat < 0.5f) ++notFlat;
                auto T = [&](double a, double b) { return macro::terrain(a, b, macro::sample(a, b)); };
                const float sl = std::fabs(T(x + ux * 8, z + uz * 8) - T(x - ux * 8, z - uz * 8)) / 16.0f;   // inclinacao ao longo da estrada
                worst = std::fmax(worst, sl);
                if (sl > 0.45f) { ++steep; if (steep < 12) std::printf("  steep %.2f at %.1f,%.1f km flat=%.2f cflat=%.2f hRoad=%.1f t=%.1f\n", double(sl), x/1000, z/1000, double(I.flat), double(I.cflat), double(I.hRoad), double(T(x,z))); }
                if (T(x, z) <= 0.5f) ++wet;
            }
        }
        std::printf("estradas: %d rotas, %d pontos testados, pior inclinacao longitudinal %.2f\n", roaddata::kRoutes, pts, double(worst));
        CHECK(notFlat == 0, "pontos da estrada sem aplanamento: %d", notFlat);
        CHECK(steep * 100 < pts * 3, "estrada muito inclinada em %d de %d pontos", steep, pts);
        CHECK(wet * 200 < pts, "estrada na agua em %d de %d pontos", wet, pts);
        {   // tipo de piso: pedra so em estradas que tocam cidade grande; ha cidades grandes e pequenas; o anel viario segue o tipo da cidade
            int nb = 0, ns = 0;
            for (int c = 0; c < macrodata::kCities; ++c) nb += roaddata::kBig[c];
            for (int r = 0; r < roaddata::kRoutes; ++r) ns += roaddata::kStone[r];
            CHECK(nb >= 3 && nb < macrodata::kCities / 2, "cidades grandes: %d", nb);
            CHECK(ns > 0 && ns < roaddata::kRoutes, "estradas de pedra: %d", ns);
            int bad = 0;
            for (int r = 0; r < roaddata::kRoutes; ++r) {
                const int k = (roaddata::kStart[r] + roaddata::kStart[r + 1]) / 2;
                const macro::Infra I = macro::infra(double(roaddata::kXZ[k * 2]), double(roaddata::kXZ[k * 2 + 1]));
                if (I.road > 0.9f && int(I.stone + 0.5f) != int(roaddata::kStone[r]) && I.cflat <= 0.0f) ++bad;   // (cruzamentos de rotas de tipos diferentes podem divergir)
            }
            CHECK(bad * 10 <= roaddata::kRoutes, "tipo de piso diverge em %d rotas", bad);
        }
        // costura do globo: a estrada que cruza x = 0 tem o mesmo aplanamento dos dois lados
        const macro::Infra Ia = macro::infra(1000.0, 1000.0), Ib = macro::infra(1000.0 + macro::kWorldW, 1000.0);
        CHECK(std::fabs(Ia.flat - Ib.flat) < 1e-6f, "infra nao e periodica em x");
    }
    // v0.22.6: rios e lagos
    {
        CHECK(macro::gW.ok && macro::gW.vx.size() > 10000 && macro::gW.segA.size() > 10000, "rios nao decodificados");
        int noRiver = 0, wet = 0, steep = 0, tested = 0, perBad = 0, upstream = 0;
        std::mt19937 rg(77);
        for (size_t i = 0; i < macro::gW.vx.size(); i += 41) {
            const double x = macro::gW.vx[i], z = macro::gW.vz[i];
            const macro::Water w = macro::water(x, z);
            if (!w.anyR) { ++noRiver; continue; }
            const macro::Water w2 = macro::water(x + macro::kWorldW, z);
            if (std::fabs(w.rd - w2.rd) > 0.01f) ++perBad;
            if (macro::waterSurface(w) > -1e8f) ++wet;
            for (int k = 0; k < 6; ++k) {   // pontos perto do rio: inclinacao do relevo com o vale
                const double px = x + (int(rg() % 121) - 60), pz = z + (int(rg() % 121) - 60);
                ++tested; if (slope(px, pz) > 1.6f) ++steep;
            }
        }
        for (size_t p = 0; p + 1 < macro::gW.vx.size(); p += 53) if (macro::gW.vlev[p] < 0.2f) ++upstream;
        CHECK(macro::gW.worms > 1000, "minhocas de Perlin ausentes (%d)", macro::gW.worms);
        std::printf("minhocas: %d\n", macro::gW.worms);
        std::printf("rios: %zu vertices, %zu segmentos; consulta sem rio %d, molhados %d, declive >1,6 em %d de %d pontos\n", macro::gW.vx.size(), macro::gW.segA.size(), noRiver, wet, steep, tested);
        CHECK(noRiver * 20 < int(macro::gW.vx.size() / 41), "muitos vertices de rio sem consulta (%d)", noRiver);
        CHECK(perBad == 0, "rio nao e periodico em x");
        CHECK(steep * 25 < tested, "relevo ao redor dos rios muito ingreme (%d de %d)", steep, tested);
        (void)upstream;
        int lakes = 0, badLake = 0;
        for (int id = 1; id < 256; ++id) if (macro::gW.lakePx[id]) { ++lakes; if (macro::gW.lakeLevel[id] < 0.0f || macro::gW.lakeDepth[id] < 2.0f) ++badLake; }
        CHECK(lakes >= 100 && badLake == 0, "lagos invalidos (%d, ruins %d)", lakes, badLake);
        int dry = 0, n = 0;   // centro de lago grande: molhado
        for (int j = 0; j < waterdata::kH; j += 3) for (int i = 0; i < waterdata::kW; i += 3) { const int id = macro::gW.lake[size_t(j) * waterdata::kW + size_t(i)]; if (id && macro::gW.lakePx[id] > 400) { ++n; const double x = (i + 0.5) * macro::kWPix, z = (j + 0.5) * macro::kWPix; if (macro::waterSurface(macro::water(x, z)) < -1e8f) ++dry; } }
        std::printf("lagos: %d; pixels de lago grande testados %d, secos %d\n", lakes, n, dry);
        CHECK(n == 0 || dry * 4 < n, "lagos grandes sem agua (%d de %d)", dry, n);
    }
    // biomas presentes
    int cnt[macro::kBiomes] = {};
    for (int j = 0; j < macro::kH; ++j) for (int i = 0; i < macro::kW; ++i) ++cnt[macro::biomeCell(i, j)];
    for (int b = 0; b < macro::kBiomes; ++b) std::printf("  %-34s %7d celulas\n", macro::kBiome[b].name, cnt[b]);
    std::printf("mundo: %.0f x %.0f km, celula %.2f km; %d cavernas, %d cidades, %d reinos\n", macro::kWorldW / 1000, macro::kWorldH / 1000, macro::kCell / 1000, macrodata::kCaves, macrodata::kCities, macrodata::kKingdoms);
    {   // v0.22.6: campo de vento do mapa de ventos
        double sum = 0; float mx = 0; int n = 0;
        for (double gz = 50000; gz < macro::kWorldH; gz += 97000) for (double gx = 0; gx < macro::kWorldW; gx += 91000) { const macro::Wind2 w = macro::windAt(gx, gz); const float sp = std::sqrt(w.u * w.u + w.v * w.v); sum += sp; mx = std::fmax(mx, sp); ++n; }
        const macro::Wind2 a = macro::windAt(1000.0, 1.0e6), b = macro::windAt(1000.0 + macro::kWorldW, 1.0e6);
        std::printf("vento: media %.1f m/s, max %.1f; periodico x: %s\n", sum / n, mx, (std::fabs(a.u - b.u) < 1e-3f) ? "sim" : "NAO");
        if (!(sum / n > 1.5 && sum / n < 9.0 && mx <= 14.5f) || std::fabs(a.u - b.u) >= 1e-3f) { std::printf("FALHA: vento\n"); ++fails; }
    }
    std::printf(fails ? "MACROTEST: %d FALHAS\n" : "MACROTEST: ok\n", fails);
    return fails ? 1 : 0;
}
