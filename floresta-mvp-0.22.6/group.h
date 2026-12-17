// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// group.h - forca, vida, Base de Forca (BF) e forca coletiva (SEM GL, testavel em grouptest.cpp). Tudo em kg onde for massa:
//   VidaMaxima = Forca          BF = Forca^2 / 10 (kg)          LevantamentoMaximoKg = BF * 8
//   BF_total = soma das BF      Forca_coletiva = sqrt(BF_total * 10)      LevantamentoColetivoKg = BF_total * 8
// A forca coletiva NAO e a soma das forcas: soma-se a BF de cada um e converte-se de volta. Com um so participante, Forca_coletiva == Forca.
#pragma once
#include <cmath>

namespace grp {

constexpr int kMaxGroup = 6;          // integrantes alem do jogador
constexpr float kReach = 4.0f;        // alcance (m) para atacar/empurrar/interagir
constexpr float kRange = 15.0f;       // distancia (m) maxima de um integrante para participar da acao coletiva
constexpr float kPushAway = 0.5f;     // BF / peso do alvo: abaixo = falha; ate kPushKnock = afasta; a partir dai = derruba
constexpr float kPushKnock = 1.0f;

inline float bf(float force) { return force * force / 10.0f; }
inline float forceFromBf(float bfKg) { return std::sqrt(bfKg * 10.0f); }
inline float liftKg(float bfKg) { return bfKg * 8.0f; }   // levantamento momentaneo (nao e a capacidade de empurrar/carregar)

struct Totals {
    int n = 0;                // participantes
    float bfTotal = 0.0f;     // kg
    float force = 0.0f;       // Forca coletiva
    float liftKg = 0.0f;      // levantamento coletivo (kg)
};

// forcas individuais dos participantes (ja filtrados: vivos, proximos, o jogador incluso)
inline Totals combine(const float* forces, int n) {
    Totals t;
    for (int i = 0; i < n; ++i) { t.bfTotal += bf(forces[i]); ++t.n; }
    t.force = forceFromBf(t.bfTotal);
    t.liftKg = liftKg(t.bfTotal);
    return t;
}

enum class Push { Fail, Away, Knock };
// Empurrao: compara a BF (individual ou coletiva, em kg) com o peso corporal do alvo (kg).
inline Push pushOutcome(float bfKg, float targetKg) {
    const float r = bfKg / (targetKg > 0.1f ? targetKg : 0.1f);
    return r >= kPushKnock ? Push::Knock : (r >= kPushAway ? Push::Away : Push::Fail);
}

}  // namespace grp
