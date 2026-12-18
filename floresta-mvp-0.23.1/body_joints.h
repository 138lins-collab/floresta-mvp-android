// SPDX-License-Identifier: MIT
// body_joints.h - articulacoes dos modelos-padrao (unidades do modelo: 2,32 de altura, frente = +z, +x = esquerda do personagem).
#pragma once
namespace chr {
constexpr float kHipX = 0.16f;     // meio de cada perna
constexpr float kHipY = 0.95f;     // quadril
constexpr float kKneeY = 0.42f;    // joelho
constexpr float kAnkleY = 0.06f;   // tornozelo
constexpr float kNeckY = 1.64f;    // pescoco (a cabeca gira em torno deste ponto)
}  // namespace chr
