// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// character.h - gerador aleatorio do personagem (SEM GL, testavel). Segue a "Tabela de Personagens":
//   fenotipo (d100) -> sexo -> idade -> altura -> peso (com ajuste por altura) -> IMC -> porte.
// Para o corpo 3D: toBody() converte altura/peso em altura e raio; toModelScale() escala o modelo-padrao do sexo
// (models/*.obj) para essas medidas: as racas sao so variacoes de altura e grossura do MESMO modelo (ver body_model.h).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>

namespace chr {

enum class Race { Neanderthal, Boreano, PeleDeSuino, Humano };
enum class Sex { Male, Female };
enum class Build { Thin, Normal, Heavy };

// 1 = o peso sorteado tambem muda com a altura (coluna "Modificadores de Altura" da tabela, so a parte de peso).
// Troque para 0 se quiser apenas a formula de peso pura.
constexpr int kHeightAffectsWeight = 1;

struct Dice {
    std::mt19937 g;
    explicit Dice(uint32_t seed) : g(seed) {}
    int roll(int n, int sides) {   // NdS
        std::uniform_int_distribution<int> d(1, sides);
        int s = 0;
        for (int i = 0; i < n; ++i) s += d(g);
        return s;
    }
};

struct Pair { int n, sides, base; };   // base e somada ao resultado (cm ou, no peso, antes de x0,45)

struct RaceData {
    const char* name;
    int ageDiv, ageSub;                       // idade = (4d100 / ageDiv) - ageSub
    int stageMax[7];                          // limite superior de cada fase da tabela: neonato, crianca, puberdade, jovem, adulto, meia idade, velhice
    Pair hM, hF;                              // altura (x2,54 cm)  + base
    int avgHM, avgHF;                         // altura media da tabela (cm)
    Pair wM, wF;                              // peso: (NdS + base) x 0,45 kg
    float kgTallM, kgShortM, kgTallF, kgShortF;   // kg por 2,5 cm acima / abaixo da media
    float bmiLoM, bmiHiM, bmiLoF, bmiHiF;     // IMC: abaixo disso = magro, acima = gordo
};

// v0.19.1: 9 faixas etarias. As medidas sorteadas pela tabela sao as do JOVEM ADULTO; cada faixa as multiplica (kStageHeight /
// kStageWeight) e define o cabelo: 0 = sem alteracao, 1 = alguns fios grisalhos, 2 = grisalho, 3 = branco.
constexpr int kStageCount = 9;
inline const char* const kStage[kStageCount] = {"IDADE 0", "BEBE", "CRIANCA", "PUBERDADE", "JOVEM", "ADULTO", "MEIA IDADE", "VELHICE", "VENERAVEL"};
constexpr float kStageHeight[kStageCount] = {0.20f, 0.40f, 0.80f, 0.90f, 1.00f, 1.00f, 0.99f, 0.98f, 0.97f};
constexpr float kStageWeight[kStageCount] = {0.05f, 0.40f, 0.60f, 0.80f, 1.00f, 1.00f, 1.10f, 1.10f, 1.10f};
constexpr int kStageHair[kStageCount] = {0, 0, 0, 0, 0, 0, 1, 2, 3};

// v0.20.0: cor de cabelo e de pele (tabelas de d100). Cabelo: Humano / Pele de suino / Neanderthals usam a tabela geral (Neanderthals pintam de
// loiro); Boreanos tem tabela propria. Pele: Humano rola 1d100 + modificador racial (+0) -> 5 faixas; Pele de suino: branco-prateado ou
// branco-avermelhado; Neanderthals: marrom-escuro; Boreanos: pelagem (cor do cabelo).
constexpr int kHairCount = 8;
inline const char* const kHairName[kHairCount] = {"LOIRO ALBINO", "LOIRO", "LOIRO ESCURO", "RUIVO", "CASTANHO-AVERMELHADO", "CASTANHO CLARO", "CASTANHO", "PRETO"};
constexpr float kHairRGB[kHairCount][3] = {{0.96f, 0.94f, 0.84f}, {0.89f, 0.76f, 0.42f}, {0.66f, 0.52f, 0.30f}, {0.72f, 0.29f, 0.12f},
                                           {0.46f, 0.22f, 0.12f}, {0.52f, 0.38f, 0.23f}, {0.30f, 0.19f, 0.11f}, {0.08f, 0.07f, 0.07f}};
constexpr int kSkinCount = 9;   // 0-4: faixas do humano; 5-6: Pele de suino; 7: Neanderthal; 8: pelagem (Boreano)
inline const char* const kSkinName[kSkinCount] = {"MORTALMENTE PALIDA", "PALIDA", "CLARA", "MEDIA", "BRONZEADA", "BRANCO-PRATEADO", "BRANCO-AVERMELHADO", "MARROM-ESCURO", "PELAGEM"};
constexpr float kSkinRGB[kSkinCount][3] = {{0.91f, 0.89f, 0.89f}, {0.96f, 0.85f, 0.78f}, {0.96f, 0.82f, 0.69f}, {0.85f, 0.66f, 0.49f}, {0.68f, 0.46f, 0.30f},
                                           {0.90f, 0.91f, 0.95f}, {0.96f, 0.86f, 0.84f}, {0.37f, 0.24f, 0.16f}, {0.0f, 0.0f, 0.0f}};
// v0.20.1: cor dos olhos (1d100, tabela por raca).
constexpr int kEyeCount = 8;
inline const char* const kEyeName[kEyeCount] = {"PRETO", "CASTANHO-ESCURO", "CASTANHO", "CINZA-ESCURO", "CINZA", "AZUL-ACINZENTADO", "AZUL", "VERDE"};
constexpr float kEyeRGB[kEyeCount][3] = {{0.06f, 0.05f, 0.05f}, {0.22f, 0.13f, 0.08f}, {0.43f, 0.27f, 0.13f}, {0.30f, 0.31f, 0.34f},
                                         {0.58f, 0.60f, 0.63f}, {0.46f, 0.56f, 0.66f}, {0.18f, 0.40f, 0.82f}, {0.24f, 0.56f, 0.30f}};
inline int rollEye(int race, int r) {   // race: Race como int
    switch (race) {
        case 1: return r <= 70 ? 2 : r <= 99 ? 1 : 0;                                         // Boreanos
        case 3: return r <= 5 ? 0 : r <= 70 ? 2 : r <= 80 ? 5 : r <= 99 ? 6 : 7;               // Humano
        case 2: return r <= 70 ? 2 : r <= 80 ? 4 : r <= 99 ? 5 : 6;                            // Pele de suino
        default: return r <= 5 ? 1 : r <= 70 ? 2 : r <= 80 ? 3 : r <= 99 ? 4 : 0;              // Neanderthals
    }
}
// v0.21.0: Forca = 3d6 + bonus da raca + modificador de peso (minimo 1). Bonus: Neanderthal, Boreano, Pele de suino, Humano.
constexpr int kForceRaceBonus[4] = {3, 1, 0, 0};
constexpr int kSkinRacialMod[4] = {0, 0, 0, 0};   // modificador racial somado ao d100 da pele humana (so o Humano rola; tabela: +0)

inline const RaceData& data(Race r) {
    static const RaceData d[4] = {
        {"NEANDERTHALS", 2, 50, {5, 20, 40, 70, 100, 130, 150}, {6, 8, 206}, {8, 6, 173}, 274, 244,
         {3, 100, 499}, {2, 100, 399}, 9.1f, 3.2f, 6.8f, 5.4f, 36, 43, 35, 41},
        {"BOREANOS", 3, 40, {4, 13, 20, 35, 50, 71, 120}, {6, 8, 145}, {8, 6, 127}, 213, 198,
         {6, 20, 187}, {6, 12, 211}, 5.4f, 2.3f, 3.2f, 2.3f, 28, 32, 27, 30},
        {"PELE DE SUINO", 5, 20, {2, 7, 12, 20, 30, 40, 80}, {6, 6, 84}, {6, 4, 91}, 137, 130,
         {3, 6, 70}, {2, 6, 63}, 3.2f, 0.9f, 1.3f, 0.45f, 18, 21, 17, 20},
        {"HUMANO", 4, 25, {3, 11, 15, 30, 40, 50, 110}, {6, 6, 124}, {8, 4, 112}, 178, 163,
         {6, 20, 87}, {6, 12, 76}, 4.5f, 1.8f, 2.3f, 0.45f, 20, 25, 18, 22},
    };
    return d[int(r)];
}

// v0.21.9: Comprimento do Cabelo (1d100; Humanos, Pele de Suino e Neanderthals). Categorias 0..6.
inline int hairLenCat(int r) { return r <= 10 ? 0 : r <= 29 ? 1 : r <= 50 ? 2 : r <= 80 ? 3 : r <= 97 ? 4 : r <= 99 ? 5 : 6; }
static const char* const kHairLenName[7] = {"PESCOCO", "OMBROS", "COSTAS ALTAS", "MEIO DAS COSTAS", "COSTAS BAIXAS", "QUADRIS", "COXAS"};
static const float kHairLenCm[7] = {8.0f, 15.0f, 32.0f, 50.0f, 67.0f, 88.0f, 113.0f};   // pontos medios das faixas da tabela (cm)

// v0.21.9: Espessura e Tipo de Cabelo (1d100 + modificadores) e Modificador de Carisma Facial.
// Modificadores: Feminino +6; Boreano/Pele de suino/Neanderthal +8 (Humano +0); Bebe/Infante (estagio <= CRIANCA) -45. Resultado limitado a 1..100.
enum HairThick { kFino = 0, kMedio = 1, kGrosso = 2 };
enum HairCurl { kLiso = 0, kOndulado = 1, kCacheado = 2, kCrespo = 3, kMuitoCrespo = 4 };
struct HairTypeRow { int hi; int thick, curl; bool bald, oily; int dn, ds, sign; };   // dn d ds com sinal
inline const HairTypeRow kHairTypeTab[23] = {
    {2, kFino, kCrespo, true, false, 1, 20, -1},
    {4, kFino, kCacheado, true, false, 1, 12, -1},
    {6, kFino, kOndulado, true, false, 1, 10, -1},
    {8, kFino, kLiso, true, false, 1, 10, -1},
    {12, kFino, kCrespo, false, false, 1, 8, -1},
    {18, kFino, kCacheado, false, false, 1, 6, -1},
    {24, kFino, kOndulado, false, false, 1, 6, -1},
    {30, kFino, kLiso, false, false, 1, 6, -1},
    {35, kGrosso, kMuitoCrespo, false, true, 1, 6, -1},
    {40, kGrosso, kCacheado, false, true, 1, 4, -1},
    {45, kGrosso, kOndulado, false, true, 1, 4, -1},
    {50, kGrosso, kLiso, false, true, 1, 4, -1},
    {53, kGrosso, kMuitoCrespo, false, false, 0, 1, 0},
    {58, kMedio, kCacheado, false, true, 1, 4, 1},
    {63, kMedio, kOndulado, false, true, 1, 4, 1},
    {68, kMedio, kLiso, false, true, 1, 4, 1},
    {71, kMedio, kCrespo, false, false, 1, 6, 1},
    {76, kGrosso, kCacheado, false, false, 1, 6, 1},
    {81, kGrosso, kOndulado, false, false, 1, 8, 1},
    {86, kGrosso, kLiso, false, false, 1, 8, 1},
    {91, kMedio, kCacheado, false, false, 1, 10, 1},
    {96, kMedio, kOndulado, false, false, 1, 12, 1},
    {100, kMedio, kLiso, false, false, 1, 20, 1},
};
inline int hairTypeRow(int r) { int i = 0; while (i < 22 && r > kHairTypeTab[i].hi) ++i; return i; }
static const char* const kHairThickName[3] = {"FINO", "MEDIO", "GROSSO"};
static const char* const kHairCurlName[5] = {"LISO", "ONDULADO", "CACHEADO", "CRESPO", "MUITO CRESPO"};

struct Character {
    Race race = Race::Humano;
    Sex sex = Sex::Male;
    int ageYears = 0, stage = 0;   // stage: indice em kStage
    int hair = 0;                  // ver kStageHair (0 = cor sorteada, 1 = fios grisalhos, 2 = grisalho, 3 = branco)
    int hairColor = 6;             // indice em kHairName
    bool hairDyed = false;         // Neanderthals pintam o cabelo de loiro
    int hairLen = 0;               // v0.21.9: categoria do comprimento (kHairLenName); Boreanos (pelagem) = 0
    int hairRoll = 0;              // v0.21.9: o 1d100 sorteado
    int hairTypeRoll = 0, hairThick = kMedio, hairCurl = kLiso, faceCharm = 0;   // v0.21.9: espessura/tipo (tabela acima) e modificador de carisma facial
    bool hairBald = false, hairOily = false;
    int eye = 2;                   // indice em kEyeName
    int skin = 3;                  // indice em kSkinName
    float skinRGB[3] = {0.85f, 0.66f, 0.49f};   // cor da pele (Boreanos: da pelagem)
    int strength = 0;              // v0.19.2: modificador de Forca pelo peso (strengthMod)
    int baseForce = 10;            // v0.21.0: Forca sorteada (3d6 + bonus racial), antes do modificador de peso
    int force = 10;                // Forca final = max(1, baseForce + strength); Vida maxima = Forca; BF = Forca^2 / 10 (group.h)
    char name[24] = "SEM NOME";
    float heightCm = 178.0f, weightKg = 68.0f, bmi = 21.0f;
    Build build = Build::Normal;
};

// v0.19.2: Modificador de Peso para Forca. Peso medio = o da tabela (adulto, por sexo); +1 de Forca a cada `up` kg acima da media e
// -1 a cada `down` kg abaixo (so passos inteiros completos; arredonda para zero).
inline int strengthMod(Race r, Sex s, float weightKg) {
    static const float avg[4][2] = {{294, 226}, {113, 113}, {36, 31}, {68, 52}};          // M, F (kg)
    static const float up[4] = {2.27f, 1.36f, 0.45f, 0.91f}, dn[4] = {4.54f, 3.18f, 1.36f, 2.27f};   // Neanderthal, Boreano, Pele de Suino, Humano
    const int i = int(r);
    const float diff = weightKg - avg[i][s == Sex::Male ? 0 : 1];
    return diff >= 0.0f ? int(std::floor(diff / up[i] + 1e-4f)) : -int(std::floor(-diff / dn[i] + 1e-4f));
}

inline Character generate(Dice& d) {
    Character c;
    const int r = d.roll(1, 100);                                   // 1-25 / 26-50 / 51-75 / 76-100
    c.race = r <= 25 ? Race::Neanderthal : r <= 50 ? Race::Boreano : r <= 75 ? Race::PeleDeSuino : Race::Humano;
    c.sex = d.roll(1, 2) == 1 ? Sex::Male : Sex::Female;
    const RaceData& R = data(c.race);
    const bool m = c.sex == Sex::Male;

    c.ageYears = std::max(0, d.roll(4, 100) / R.ageDiv - R.ageSub);  // idades negativas viram 0 (neonato)
    int old = 6;   // fase da tabela original (7 faixas) -> 9 faixas
    for (int i = 0; i < 7; ++i) if (c.ageYears <= R.stageMax[i]) { old = i; break; }
    if (old == 0) c.stage = c.ageYears == 0 ? 0 : 1;
    else if (old < 6) c.stage = old + 1;
    else c.stage = c.ageYears > R.stageMax[5] + (R.stageMax[6] - R.stageMax[5]) * 35 / 100 ? 8 : 7;   // velhice / veneravel (a parte final da faixa)
    c.hair = kStageHair[c.stage];

    const Pair& h = m ? R.hM : R.hF;
    c.heightCm = float(d.roll(h.n, h.sides)) * 2.54f + float(h.base);

    const Pair& w = m ? R.wM : R.wF;
    c.weightKg = float(d.roll(w.n, w.sides) + w.base) * 0.45f;
    if (kHeightAffectsWeight) {
        const int steps = int((c.heightCm - float(m ? R.avgHM : R.avgHF)) / 2.5f);   // passos de 2,5 cm
        const float kg = steps >= 0 ? (m ? R.kgTallM : R.kgTallF) : (m ? R.kgShortM : R.kgShortF);
        c.weightKg += float(steps) * kg;
    }
    c.heightCm *= kStageHeight[c.stage];   // modificadores da faixa etaria sobre o jovem adulto
    c.weightKg *= kStageWeight[c.stage];
    c.weightKg = std::max(c.weightKg, 1.0f);

    const float hm = c.heightCm / 100.0f;
    c.bmi = c.weightKg / (hm * hm);
    const float lo = m ? R.bmiLoM : R.bmiLoF, hi = m ? R.bmiHiM : R.bmiHiF;
    c.strength = strengthMod(c.race, c.sex, c.weightKg);
    {   // cabelo
        const int r2 = d.roll(1, 100);
        if (c.race == Race::Boreano) c.hairColor = r2 <= 5 ? 3 : r2 <= 15 ? 4 : r2 <= 40 ? 5 : r2 <= 85 ? 6 : 7;
        else c.hairColor = r2 <= 5 ? 0 : r2 <= 15 ? 1 : r2 <= 25 ? 2 : r2 <= 30 ? 3 : r2 <= 40 ? 4 : r2 <= 65 ? 5 : r2 <= 85 ? 6 : 7;
        if (c.race == Race::Neanderthal) { c.hairColor = 1; c.hairDyed = true; }
        // pele
        const int r3 = d.roll(1, 100) + kSkinRacialMod[int(c.race)], r4 = d.roll(1, 2);
        switch (c.race) {
            case Race::Humano: c.skin = r3 < 6 ? 0 : r3 <= 15 ? 1 : r3 <= 35 ? 2 : r3 <= 60 ? 3 : 4; break;
            case Race::PeleDeSuino: c.skin = r4 == 1 ? 5 : 6; break;
            case Race::Neanderthal: c.skin = 7; break;
            case Race::Boreano: c.skin = 8; break;
        }
        c.eye = rollEye(int(c.race), d.roll(1, 100));
        for (int i = 0; i < 3; ++i) c.skinRGB[i] = c.skin == 8 ? kHairRGB[c.hairColor][i] : kSkinRGB[c.skin][i];
    }
    c.baseForce = d.roll(3, 6) + kForceRaceBonus[int(c.race)];
    c.strength = std::max(-3, std::min(6, c.strength));   // v0.21.1: o modificador de peso so conta de -3 a +6 (antes chegava a +100)
    c.force = std::max(1, c.baseForce + c.strength);
    {   // nome (silabas)
        static const char* const A[16] = {"KA", "LO", "MI", "TA", "RU", "EL", "BO", "SA", "NE", "VI", "GO", "ZA", "IR", "UL", "FE", "DO"};
        static const char* const B[8] = {"RA", "LI", "NO", "TE", "MA", "DO", "VA", "SI"};
        static const char* const EM[8] = {"N", "R", "S", "K", "TH", "M", "L", "D"}, *const EF[8] = {"A", "IA", "NA", "LE", "RA", "SA", "IS", "EL"};
        const int a = d.roll(1, 16) - 1, b = d.roll(1, 8) - 1, e = d.roll(1, 8) - 1;
        std::snprintf(c.name, sizeof c.name, "%s%s%s", A[a], B[b], c.sex == Sex::Male ? EM[e] : EF[e]);
    }
    c.hairRoll = d.roll(1, 100);   // v0.21.9 (ultimo sorteio: nao altera os personagens ja gerados por semente)
    c.hairLen = c.race == Race::Boreano ? 0 : hairLenCat(c.hairRoll);
    {   // v0.21.9: espessura e tipo de cabelo (ultimo sorteio: nao altera os personagens ja gerados por semente)
        int m = (c.sex == Sex::Female ? 6 : 0) + (c.race == Race::Humano ? 0 : 8) - (c.stage <= 2 ? 45 : 0);
        c.hairTypeRoll = std::min(100, std::max(1, d.roll(1, 100) + m));
        const HairTypeRow& row = kHairTypeTab[hairTypeRow(c.hairTypeRoll)];
        c.hairThick = row.thick; c.hairCurl = row.curl; c.hairBald = row.bald; c.hairOily = row.oily;
        c.faceCharm = row.dn ? row.sign * d.roll(row.dn, row.ds) : 0;
        if (c.hairBald) c.hairLen = 0;
    }
    c.build = c.bmi < lo ? Build::Thin : (c.bmi > hi ? Build::Heavy : Build::Normal);
    return c;
}

// Dimensoes do corpo em metros. Altura -> eixo Y; peso -> raio (eixos X e Z; tambem e a base da colisao e da camera).
// Raio ~ sqrt(peso / altura): um cilindro de densidade constante com a mesma massa; referencia = humano medio.
// kBaseRadius e o multiplicador base da espessura (0,17 -> 0,21: corpo um pouco mais grosso).
constexpr float kBaseRadius = 0.21f;
struct Body { float height, radius; };
inline Body toBody(const Character& c) {
    const float hm = c.heightCm / 100.0f;
    const float k = std::min(2.2f, std::max(0.5f, std::sqrt((c.weightKg / hm) / 38.2f)));
    return {hm, std::min(kBaseRadius * k, hm * 0.5f)};
}

// Modelo-padrao (models/masculino.obj e feminino.obj): 2,32 m de altura e 0,25 m de meia-profundidade (eixo Z).
// Altura -> escala Y = altura / 2,32. Grossura -> escala X e Z = raio / 0,25: a meia-profundidade do modelo vira o raio
// do corpo. A colisao e um circulo de raio + 0,12 m: cobre a profundidade (peito/costas) e, num humano medio, tambem
// ombros e quadris (~1,5 x o raio); em corpos muito grossos eles podem encostar um pouco nas arvores.
constexpr float kModelHeight = 2.32f, kModelDepth = 0.25f;
struct ModelScale { float xz, y; };
inline ModelScale toModelScale(const Body& b) { return {b.radius / kModelDepth, b.height / kModelHeight}; }

// Mao provisoria = esfera pequena, proporcional a espessura do corpo (as armas voltam depois).
inline float handRadius(const Body& b) { return std::max(0.03f, b.radius * 0.30f); }

}  // namespace chr
