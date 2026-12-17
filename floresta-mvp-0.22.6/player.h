// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// player.h - fisica vertical (pulo + gravidade + ground check), posicoes de camera 1a/3a pessoa e maos. SEM GL, testavel.
// O corpo vem do personagem sorteado (character.h): altura define o olho e a distancia da 3a pessoa.
#pragma once
#include "character.h"
#include <algorithm>
#include <cmath>

namespace ply {

constexpr float kGravity = 20.0f;     // m/s^2
constexpr float kJumpSpeed = 6.3f;    // ~1 m de altura de pulo (v^2 / 2g)
constexpr float kSnapDown = 0.35f;    // desnivel que o jogador "cola" no chao ao descer (rampas); acima disso, cai
constexpr float kEyeFrac = 0.93f;     // olho a 93% da altura do corpo
constexpr float kDeg2Rad = 3.14159265f / 180.0f;

struct Player {
    float x = 0.0f, y = 0.0f, z = 0.0f;   // y = pes
    float vy = 0.0f;
    bool grounded = true;
};

inline float eyeHeight(const chr::Body& b) { return b.height * kEyeFrac; }

// Pulo so com os pes no chao: sem pulos infinitos no ar.
inline bool jump(Player& p) {
    if (!p.grounded) return false;
    p.vy = kJumpSpeed; p.grounded = false;
    return true;
}

// groundH = altura do terreno sob o jogador.
inline void stepVertical(Player& p, float groundH, float dt) {
    if (p.grounded) {
        if (p.y - groundH <= kSnapDown) { p.y = groundH; p.vy = 0.0f; return; }   // acompanha o relevo
        p.grounded = false;                                                       // saiu de um degrau alto: cai
    }
    p.vy -= kGravity * dt;
    p.y += p.vy * dt;
    if (p.y <= groundH && p.vy <= 0.0f) { p.y = groundH; p.vy = 0.0f; p.grounded = true; }
}

// 1a pessoa: a camera fica no olho; o corpo e recuado para tras do olho (raio + folga), entao o modelo nunca
// entra na frente da camera, mas aparece abaixo/atras dela quando se olha para baixo.
inline void firstPersonBody(const Player& p, const chr::Body& b, float yawDeg, float out[3]) {
    const float off = b.radius + 0.06f, yr = yawDeg * kDeg2Rad;
    out[0] = p.x + std::sin(yr) * off; out[1] = p.y; out[2] = p.z + std::cos(yr) * off;
}

// 3a pessoa: camera orbita atras da cabeca, na direcao oposta ao olhar (yaw/pitch).
inline void thirdPersonCam(const Player& p, const chr::Body& b, float yawDeg, float pitchDeg, float out[3]) {
    const float yr = yawDeg * kDeg2Rad, pr = pitchDeg * kDeg2Rad;
    const float dist = 1.6f + 1.2f * b.height, py = p.y + b.height * 0.85f;
    out[0] = p.x + std::sin(yr) * std::cos(pr) * dist;
    out[1] = py - std::sin(pr) * dist;
    out[2] = p.z + std::cos(yr) * std::cos(pr) * dist;
}

// Maos provisorias (2 esferas, [0] = esquerda, [1] = direita). Os deslocamentos sao relativos a ORIGEM DO CORPO
// desenhado (os pes; na 1a pessoa essa origem e recuada, ver firstPersonBody).
//
// Terceira pessoa (e bots): coladas nas laterais da parte baixa do corpo, giram com o yaw. O modelo nao tem bracos:
// as maos ficam logo fora das coxas/quadris (que chegam a ~1,5 x o raio do corpo; ver kModelDepth em character.h), onde bracos pendentes ficariam.
constexpr float kHandY3rd = 0.42f;      // altura da mao (fracao da altura do corpo)
constexpr float kHandSpread3rd = 1.6f;  // afastamento lateral da mao (multiplo do raio): fora do quadril feminino (0,38 / 0,25 = 1,52)
inline void handOffsets(const chr::Body& b, float yawDeg, float out[2][3]) {
    const float yr = yawDeg * kDeg2Rad;
    const float rx = std::cos(yr), rz = -std::sin(yr);   // direita do corpo
    const float lat = b.radius * kHandSpread3rd + chr::handRadius(b) * 0.8f;
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        out[i][0] = rx * lat * side;
        out[i][1] = b.height * kHandY3rd;
        out[i][2] = rz * lat * side;
    }
}

// Primeira pessoa: as maos ficam no REFERENCIAL DA CAMERA (direita/cima/frente incluem o pitch), como num "viewmodel":
// nos cantos de baixo da tela, estaveis ao girar e ao inclinar a cabeca. (Ancoradas so no yaw, elas "orbitavam" pela
// tela ao olhar para cima/baixo.) Visiveis olhando para a frente; origem = origem do corpo (firstPersonBody).
constexpr float kHandFwd1st = 0.55f;    // m a frente do olho (corpo de 1,78 m; escala com a altura)
constexpr float kHandDrop1st = 0.30f;   // m abaixo do eixo do olhar (idem)
inline void firstPersonHands(const chr::Body& b, const float eye[3], const float right[3], const float up[3],
                             const float fwd[3], const float origin[3], float out[2][3]) {
    const float s = b.height / 1.78f, lat = b.radius + chr::handRadius(b) * 0.8f;
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        for (int k = 0; k < 3; ++k)
            out[i][k] = eye[k] + right[k] * lat * side + fwd[k] * kHandFwd1st * s - up[k] * kHandDrop1st * s - origin[k];
    }
}

}  // namespace ply
