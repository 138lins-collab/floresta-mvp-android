#include <cmath>
#include "character.h"
#include <cstdio>
using namespace chr;
int main() {
    Dice d(12345);
    const int N = 200000; int fails = 0;
    double hy[4][2] = {}; long ny[4][2] = {}; double h[4][2] = {}, w[4][2] = {}, a[4] = {}; long n[4][2] = {}; long cnt[4] = {}, build[3] = {}, stage[kStageCount] = {};
    for (int i = 0; i < N; ++i) {
        Character c = generate(d); int r = int(c.race), s = int(c.sex);
        ++cnt[r]; ++n[r][s]; h[r][s] += c.heightCm; w[r][s] += c.weightKg; a[r] += c.ageYears; ++build[int(c.build)]; ++stage[c.stage];
        if (c.stage >= 4 && c.stage <= 5) { hy[r][s] += c.heightCm; ++ny[r][s]; }
        if (c.ageYears < 0 || c.heightCm < 15 || c.weightKg < 1 || c.stage < 0 || c.stage >= kStageCount || c.hair != kStageHair[c.stage]) { ++fails; }
        Body b = toBody(c); if (!(b.height > 0.2f && b.radius > 0.03f && b.radius * 2 <= b.height + 1e-4f)) ++fails;
        // modelo-padrao: a escala vem so da altura (Y) e da grossura (X = Z), sempre positiva e finita
        const ModelScale k = toModelScale(b);
        if (!(k.y > 0.0f && k.xz > 0.0f && std::isfinite(k.y) && std::isfinite(k.xz))) ++fails;
        if (std::fabs(k.y * kModelHeight - b.height) > 1e-4f || std::fabs(k.xz * kModelDepth - b.radius) > 1e-4f) ++fails;
    }
    const char* nm[4] = {"Neanderthals", "Boreanos", "Pele de suino", "Humano"};
    const int tabH[4][2] = {{274, 244}, {213, 198}, {137, 130}, {178, 163}};
    const int tabW[4][2] = {{294, 226}, {113, 113}, {36, 31}, {68, 52}};
    for (int r = 0; r < 4; ++r) {
        std::printf("%-14s %5.1f%% | idade media %.1f | altura M %.0f (tabela %d) F %.0f (%d) | peso M %.0f (tabela %d) F %.0f (%d)\n", nm[r],
            100.0 * cnt[r] / N, a[r] / cnt[r], h[r][0] / n[r][0], tabH[r][0], h[r][1] / n[r][1], tabH[r][1],
            w[r][0] / n[r][0], tabW[r][0], w[r][1] / n[r][1], tabW[r][1]);
        for (int s = 0; s < 2; ++s) { double dh = hy[r][s] / std::max(1L, ny[r][s]) - tabH[r][s]; std::printf("  adulto jovem %s %c: %.1f (tabela %d)\n", nm[r], s ? 70 : 77, hy[r][s] / std::max(1L, ny[r][s]), tabH[r][s]); if (dh < -2 || dh > 2) ++fails; }
    }
    std::printf("porte: magro %.1f%% normal %.1f%% gordo %.1f%%\n", 100.0 * build[0] / N, 100.0 * build[1] / N, 100.0 * build[2] / N);
    std::printf("fases: "); for (int i = 0; i < kStageCount; ++i) std::printf("%s %.1f%% ", kStage[i], 100.0 * stage[i] / N); std::printf("\n");
    // humano medio (1,78 m): o modelo de 2,32 m encolhe para a altura certa e a profundidade vira o raio do corpo
    { const Body hb = toBody(Character{}); const ModelScale k = toModelScale(hb);
      if (std::fabs(k.y * kModelHeight - 1.78f) > 1e-4f || k.xz < 0.80f || k.xz > 0.88f) ++fails; }
    // modificadores: altura e peso de cada faixa = % da do jovem adulto (tabela do usuario)
    { const float eh[kStageCount] = {0.20f, 0.40f, 0.80f, 0.90f, 1.0f, 1.0f, 0.99f, 0.98f, 0.97f}, ew[kStageCount] = {0.05f, 0.40f, 0.60f, 0.80f, 1.0f, 1.0f, 1.1f, 1.1f, 1.1f};
      const int eh2[kStageCount] = {0, 0, 0, 0, 0, 0, 1, 2, 3};
      for (int i = 0; i < kStageCount; ++i) if (kStageHeight[i] != eh[i] || kStageWeight[i] != ew[i] || kStageHair[i] != eh2[i]) ++fails;
      for (int i = 0; i < kStageCount; ++i) if (stage[i] == 0 && i != 0) std::printf("(aviso: faixa %s nunca sorteada)\n", kStage[i]); }
    // forca: humano M (medio 68 kg): +1 a cada 0,91 kg acima, -1 a cada 2,27 kg abaixo
    { if (strengthMod(Race::Humano, Sex::Male, 68.0f) != 0 || strengthMod(Race::Humano, Sex::Male, 70.73f) != 3 || strengthMod(Race::Humano, Sex::Male, 63.46f) != -2
          || strengthMod(Race::Humano, Sex::Male, 66.0f) != 0 || strengthMod(Race::Boreano, Sex::Female, 117.08f) != 3 || strengthMod(Race::PeleDeSuino, Sex::Female, 29.64f) != -1
          || strengthMod(Race::Neanderthal, Sex::Male, 303.08f) != 4) ++fails; }
    // cabelo e pele: indices validos, Boreano so tem os 5 cabelos da tabela propria, pele por raca
    { Dice dd(99); long hc[8] = {}; for (int i = 0; i < 100000; ++i) { Character c = generate(dd);
        if (c.hairColor < 0 || c.hairColor >= kHairCount || c.skin < 0 || c.skin >= kSkinCount) ++fails; else ++hc[c.hairColor];
        if (c.race == Race::Boreano && (c.skin != 8 || c.hairColor < 3)) ++fails;
        if (c.race == Race::Neanderthal && (c.skin != 7 || c.hairColor != 1 || !c.hairDyed)) ++fails;
        if (c.race == Race::PeleDeSuino && c.skin != 5 && c.skin != 6) ++fails;
        if (c.race == Race::Humano && c.skin > 4) ++fails;
        if (c.eye < 0 || c.eye >= kEyeCount || (c.race == Race::Boreano && c.eye > 2) || (c.race == Race::PeleDeSuino && (c.eye == 0 || c.eye == 1 || c.eye == 3 || c.eye == 7)) || (c.race == Race::Humano && (c.eye == 1 || c.eye == 3 || c.eye == 4))) ++fails; }
      for (int i = 0; i < 8; ++i) if (hc[i] == 0) ++fails; }
    // v0.21.9: comprimento do cabelo (1d100): limites da tabela e distribuicao
    { const int lim[7] = {10, 29, 50, 80, 97, 99, 100}; int prev = 0;
      for (int k = 0; k < 7; ++k) { if (hairLenCat(prev + 1) != k || hairLenCat(lim[k]) != k) ++fails; prev = lim[k]; }
      Dice dd(5); long cnt[7] = {}, n = 0;
      for (int i = 0; i < 100000; ++i) { Character c = generate(dd); if (c.race == Race::Boreano) { if (c.hairLen != 0) ++fails; continue; } if (c.hairBald) continue; ++cnt[c.hairLen]; ++n; }
      const double exp[7] = {0.10, 0.19, 0.21, 0.30, 0.17, 0.02, 0.01};
      for (int k = 0; k < 7; ++k) if (std::fabs(double(cnt[k]) / double(n) - exp[k]) > 0.01) ++fails; }
    // v0.21.9: tipo de cabelo: limites da tabela, modificadores e carisma
    { int prev = 0; for (int i = 0; i < 23; ++i) { if (hairTypeRow(prev + 1) != i || hairTypeRow(kHairTypeTab[i].hi) != i) ++fails; prev = kHairTypeTab[i].hi; }
      Dice dd(9); long bald = 0, babyBald = 0, babies = 0, n = 0; long fem = 0, mal = 0;
      for (int i = 0; i < 40000; ++i) { Character c = generate(dd); ++n; if (c.hairBald) { ++bald; if (c.hairLen != 0) ++fails; }
          if (c.stage <= 2) { ++babies; if (c.hairBald) ++babyBald; }
          if (c.hairTypeRoll < 1 || c.hairTypeRoll > 100) ++fails;
          const HairTypeRow& r = kHairTypeTab[hairTypeRow(c.hairTypeRoll)];
          if (c.faceCharm * r.sign < 0 || std::abs(c.faceCharm) < r.dn || std::abs(c.faceCharm) > r.dn * r.ds) { ++fails; std::printf("charm %d row sign %d dn %d ds %d\n", c.faceCharm, r.sign, r.dn, r.ds); }
          (c.sex == Sex::Female ? fem : mal) += c.hairTypeRoll; }
      if (babies > 50 && double(babyBald) / double(babies) < 0.20) ++fails;   // bebes: -74 -> ~ metade das rolagens cai em 1..8 ou 9..26
      if (bald == 0) ++fails; }
    // determinismo: mesma semente, mesmo personagem
    Dice a1(7), a2(7); Character x = generate(a1), y = generate(a2);
    if (x.heightCm != y.heightCm || x.weightKg != y.weightKg || x.ageYears != y.ageYears) ++fails;
    std::puts(fails ? "FALHOU" : "testes do gerador OK"); return fails != 0;
}
