// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// anim.h - animacao procedural de andar (SEM GL, testavel em animtest.cpp).
//
//  * Pose matching: o ciclo do passo NAO e um relogio; cada pe so da um passo quando fica para tras do ponto ideal, entao a cadencia e o
//    tamanho do passo acompanham a velocidade real (pes plantados no chao nao escorregam).
//  * IK de 2 ossos por perna: o pe e o alvo (no mundo, sobre o terreno); coxa e canela sao calculadas para alcanca-lo; o quadril se
//    ajusta ao terreno e balanca (sobe no apoio simples).
//  * Following: tronco inclina e maos balancam em oposicao as pernas, com suavizacao (acompanham o movimento com atraso).
//
// Geometria em unidades do MODELO (2,32 de altura, frente = +z, +x = esquerda do personagem); o mundo usa a escala toModelScale.
#pragma once
#include "body_joints.h"
#include <algorithm>
#include <cmath>

namespace anim {

constexpr float kHipX = chr::kHipX, kHipY = chr::kHipY, kKneeY = chr::kKneeY, kAnkleY = chr::kAnkleY;   // articulacoes dos modelos-padrao
constexpr float kL1 = kHipY - kKneeY, kL2 = kKneeY - kAnkleY;                       // coxa, canela
constexpr float kRad2Deg = 57.29577951f, kDeg2Rad = 0.017453292f;

struct IK { float thigh = 0, flex = 0; };   // graus: coxa para frente (+), flexao do joelho (>= 0)

// Alvo do tornozelo relativo ao quadril, no plano do passo: dz para frente, dy para cima (normalmente negativo).
inline IK solve(float dz, float dy) {
    float d = std::sqrt(dz * dz + dy * dy);
    const float dmax = (kL1 + kL2) * 0.999f, dmin = std::fabs(kL1 - kL2) + 0.01f;
    d = std::fmin(dmax, std::fmax(dmin, d));
    const float th = std::atan2(dz, -dy);
    const float ca = std::fmax(-1.0f, std::fmin(1.0f, (kL1 * kL1 + d * d - kL2 * kL2) / (2.0f * kL1 * d)));
    const float cg = std::fmax(-1.0f, std::fmin(1.0f, (kL1 * kL1 + kL2 * kL2 - d * d) / (2.0f * kL1 * kL2)));
    IK r;
    r.thigh = (th + std::acos(ca)) * kRad2Deg;
    r.flex = (3.14159265f - std::acos(cg)) * kRad2Deg;
    return r;
}
// Posicao do tornozelo (dz, dy relativos ao quadril) para uma coxa e flexao dados: serve para conferir a IK.
inline void forward(const IK& k, float* dz, float* dy) {
    const float a1 = k.thigh * kDeg2Rad, a2 = (k.thigh - k.flex) * kDeg2Rad;
    *dz = kL1 * std::sin(a1) + kL2 * std::sin(a2);
    *dy = -kL1 * std::cos(a1) - kL2 * std::cos(a2);
}

typedef float (*GroundFn)(float x, float z);

struct Foot {
    float x = 0, y = 0, z = 0;       // posicao no mundo (tornozelo = chao + altura do tornozelo)
    bool swing = false;
    float t = 0, dur = 0.3f, sx = 0, sy = 0, sz = 0;
};

struct Gait {
    Foot foot[2];                    // 0 = lado -x do modelo (direita do personagem), 1 = lado +x (esquerda)
    bool init = false;
    float px = 0, pz = 0;            // posicao anterior do corpo
    float vx = 0, vz = 0;            // velocidade suavizada (m/s)
    float pelvis = 0;                // deslocamento vertical do quadril (unidades do modelo)
    float lean = 0;                  // inclinacao do tronco para frente (graus)
    float legZ[2] = {0, 0};          // avanco de cada pe em relacao ao quadril (m, + = frente)
    float arm[2] = {0, 0};           // deslocamento frente-tras das maos (m): [0] esquerda, [1] direita (ordem de ply::handOffsets)
    IK leg[2];                       // saida: angulos por perna
    float speed = 0;
    int steps = 0;                   // passos dados (testes)
    int turn = 0;                    // proximo pe a dar o passo (alternancia estrita: nunca dois passos seguidos com o mesmo pe andando)
    // entradas (o jogo escreve) -------------------------------------------------
    float crouchWant = 0;            // 0..1: agachar (segurando) - baixa o quadril, dobra os joelhos
    float reachW = 0;                // 0..1: peso do gesto de pegar (tronco inclina, quadril desce)
    bool useExt = false;             // true: a velocidade vem de fora (1a pessoa: o corpo desenhado gira em volta do jogador e nao pode contar como andar)
    float evx = 0, evz = 0;          // velocidade externa (m/s)
    float crouch = 0;                // estado suavizado de crouchWant
    int early = 0;                   // arranque: o 2o passo sai na metade do tempo (o outro pe nao fica muito para tras)
    bool wasMoving = false;
    bool run = false;                // corrida: passos por tempo, em alternancia, com fase de voo
    float clock = 0;                 // tempo desde o ultimo passo (corrida)
    // v0.21.7: corrida, inclinacao (leaning/banking) e arrasto/inercia (springs amortecidas) ---------------------------------
    float runW = 0;                  // entrada 0..1: correndo (SHIFT); alonga o passo, inclina o tronco, balanca mais os bracos
    float touchW = 0;                // entrada 0..1: apoiado numa parede/obstaculo a frente (o tronco inclina um pouco para ele)
    float run01 = 0;                 // runW suavizado
    float bank = 0;                  // saida: rolagem (graus) para dentro da curva (+ = topo para a esquerda do personagem)
    float armDrag[2] = {0, 0};       // saida: atraso frente-tras das maos por aceleracao (m, soma-se a arm)
    float armSide = 0;               // saida: atraso lateral das maos (m, + = esquerda do personagem)
    float headLagPitch = 0, headLagYaw = 0;   // saida: atraso da cabeca (graus; + pitch = olhar para cima)
    float skirt = 0;                 // saida: balanco da saia/roupao (graus em torno do quadril; + = a barra vai para tras (rotacao +x))
    float yawPrev = 0, yawRate = 0;  // giro do corpo (graus/s, suavizado)
    float dF = 0, dFv = 0, dS = 0, dSv = 0, dH = 0, dHv = 0, dY = 0, dYv = 0, dK = 0, dKv = 0;   // estados das molas (posicao/velocidade)
    float accF = 0, accS = 0, pvf = 0, pvs = 0;
    float air = 0;                   // altura sustentada acima do chao (pulo de verdade; degraus e descidas curtas nao contam)
};

inline float smooth01(float t) { t = std::fmin(1.0f, std::fmax(0.0f, t)); return t * t * (3.0f - 2.0f * t); }

// Avanca a animacao. (bx,by,bz) = pes do personagem no mundo; yawDeg: convencao do jogo; kxz/ky: escala do corpo.
inline void update(Gait& g, float dt, float bx, float by, float bz, float yawDeg, float kxz, float ky, GroundFn ground) {
    dt = std::fmin(0.05f, std::fmax(1e-4f, dt));
    g.crouch += (g.crouchWant - g.crouch) * std::fmin(1.0f, dt * 8.0f);
    const float yr = yawDeg * kDeg2Rad, fx = -std::sin(yr), fz = -std::cos(yr), mx = -std::cos(yr), mz = std::sin(yr);   // frente, lateral (+x do modelo)
    const float legLen = (kL1 + kL2) * ky, hipW = kHipX * kxz, ankleW = kAnkleY * ky;
    // no ar (pulo): o "chao" dos pes acompanha o corpo. Suavizado e com folga: um degrau/descida curta NAO levanta as duas pernas de uma vez.
    const float airT = std::fmax(0.0f, by - ground(bx, bz) - 0.18f * ky);
    g.air += (airT - g.air) * std::fmin(1.0f, dt * (airT > g.air ? 9.0f : 14.0f));
    const float lift = g.air;
    auto G = [&](float x, float z) { return ground(x, z) + lift; };
    auto hipXZ = [&](int i, float* hx, float* hz) { const float s = i == 0 ? -hipW : hipW; *hx = bx + mx * s; *hz = bz + mz * s; };
    auto plant = [&](Foot& f, float x, float z) { f.x = x; f.z = z; f.y = G(x, z) + ankleW; f.swing = false; f.t = 0; };
    if (!g.init || std::hypot(bx - g.px, bz - g.pz) > 3.0f) {   // primeiro quadro ou teleporte
        g.init = true;
        for (int i = 0; i < 2; ++i) { float hx, hz; hipXZ(i, &hx, &hz); plant(g.foot[i], hx, hz); }
        g.px = bx; g.pz = bz; g.vx = g.vz = 0; g.pelvis = 0; g.lean = 0; g.air = 0; g.turn = 0;
    }
    const float ivx = g.useExt ? g.evx : (bx - g.px) / dt, ivz = g.useExt ? g.evz : (bz - g.pz) / dt;
    g.px = bx; g.pz = bz;
    const float kv = std::fmin(1.0f, dt * 12.0f);
    if (!g.wasMoving && std::hypot(ivx, ivz) > 0.5f) { g.vx = ivx; g.vz = ivz; }   // arranque: velocidade ja cheia (sem rampa que deixaria o 2o pe muito para tras)
    g.vx += (ivx - g.vx) * kv; g.vz += (ivz - g.vz) * kv;
    const float sp = std::hypot(g.vx, g.vz);
    g.speed = sp;
    const bool moving = sp > 0.18f;
    const float dirx = moving ? g.vx / sp : fx, dirz = moving ? g.vz / sp : fz;
    // Ritmo por TEMPO e sempre em alternancia (um pe, depois o outro): cadencia e tempo de apoio vem da velocidade relativa ao tamanho da perna.
    // Devagar o apoio dura mais que meio ciclo (dois pes no chao entre os passos); rapido, menos (corrida: fase de voo curta).
    const float vl = sp / legLen;
    const float fs = std::fmin(5.0f, 1.5f + 0.6f * vl), tstep = 1.0f / fs;
    const float duty = std::fmax(0.32f, std::fmin(0.64f, 0.64f - 0.13f * (vl - 2.0f)));
    const float tstance = duty * 2.0f * tstep;
    g.run = duty < 0.5f;
    g.run01 += (g.runW - g.run01) * std::fmin(1.0f, dt * 6.0f);
    const float stride = 1.0f + 0.55f * g.run01;   // v0.21.7: correndo o passo e mais longo (o pe pousa mais a frente)
    const float lead = std::fmin(0.5f * legLen * stride, std::fmax(0.0f, sp * tstance * 0.5f * stride));
    g.clock += dt;
    if (moving && !g.wasMoving) {
        g.clock = tstep; g.early = 2;   // arranque: primeiros passos mais curtos e seguidos (o pe parado nao fica longe demais do quadril)
    }   // arranque: o primeiro passo sai logo, o outro pe segue meio ciclo depois (fases opostas)
    g.wasMoving = moving;
    float homeX[2], homeZ[2], dist[2];
    for (int i = 0; i < 2; ++i) {
        float hx, hz; hipXZ(i, &hx, &hz);
        homeX[i] = hx + dirx * lead; homeZ[i] = hz + dirz * lead;
        dist[i] = std::hypot(g.foot[i].x - homeX[i], g.foot[i].z - homeZ[i]);
    }
    // quando dar o passo: pe longe do ponto ideal. Um pe por vez e em ALTERNANCIA (andando, so o pe da vez pode sair): nunca dois pes no ar juntos.
    const float thr = 0.07f * legLen;   // parado: o pe so se ajusta quando fica um pouco fora do ponto ideal
    const bool anySwing = g.foot[0].swing || g.foot[1].swing;
    for (int i = 0; i < 2; ++i)   // empurrao/queda: pe absurdamente longe -> recoloca direto (sem passo)
        if (!g.foot[i].swing && dist[i] > 1.6f * legLen) { plant(g.foot[i], homeX[i], homeZ[i]); dist[i] = 0; }
    int pick = -1;
    if (moving) {
        if (g.clock >= (g.early > 0 ? 0.3f * tstep : tstep) && !g.foot[g.turn].swing && (g.run || !anySwing)) pick = g.turn;
        else if (!anySwing) {   // curva brusca etc.: pe perto do limite do alcance sai antes da vez
            for (int i = 0; i < 2; ++i) if (dist[i] > 1.15f * legLen && (pick < 0 || dist[i] > dist[pick])) pick = i;
        }
    } else if (!anySwing) {
        for (int i = 0; i < 2; ++i) if (dist[i] > thr && (pick < 0 || dist[i] > dist[pick])) pick = i;
    }
    if (pick >= 0) {
        Foot& f = g.foot[pick];
        f.swing = true; f.t = 0; f.sx = f.x; f.sy = f.y; f.sz = f.z;
        f.dur = moving ? std::fmax(0.08f, 2.0f * tstep - tstance) : std::fmin(0.30f, std::fmax(0.14f, 1.1f * legLen / 3.0f + 0.08f));
        g.clock = 0.0f;
        if (g.early > 0 && g.steps > 1) --g.early;
        ++g.steps;
        g.turn = 1 - pick;
    }
    float bob = 0.0f;
    for (int i = 0; i < 2; ++i) {
        Foot& f = g.foot[i];
        if (f.swing) {   // o alvo acompanha o ponto ideal enquanto o pe esta no ar
            if (moving) f.dur = std::fmax(0.08f, 2.0f * tstep - tstance);   // acompanha a velocidade atual (arranque/frenagem)
            f.t += dt / f.dur;
            const float s = smooth01(f.t), ty = G(homeX[i], homeZ[i]) + ankleW;
            f.x = f.sx + (homeX[i] - f.sx) * s; f.z = f.sz + (homeZ[i] - f.sz) * s;
            f.y = f.sy + (ty - f.sy) * s + (0.17f + 0.11f * std::fmax(0.0f, std::fmin(1.0f, (0.64f - duty) / 0.22f))) * legLen * std::sin(3.14159265f * std::fmin(1.0f, f.t)) * (moving ? 1.0f : 0.5f);
            bob = std::fmax(bob, std::sin(3.14159265f * std::fmin(1.0f, f.t)));
            if (f.t >= 1.0f) plant(f, homeX[i], homeZ[i]);
        } else {
            f.y = G(f.x, f.z) + ankleW;
        }
    }
    // quadril: segue a media do terreno sob os pes, sobe no apoio simples e desce o quanto for preciso para os pes alcancarem
    const float hipBase = by + kHipY * ky;
    float wantY = hipBase + 0.7f * (0.5f * (g.foot[0].y + g.foot[1].y) - ankleW - by) + (0.035f + 0.025f * std::fmax(0.0f, std::fmin(1.0f, (0.64f - duty) / 0.22f))) * legLen * bob * std::fmin(1.0f, sp / 1.5f);
    for (int i = 0; i < 2; ++i) {
        float hx, hz; hipXZ(i, &hx, &hz);
        const float dh = std::hypot(g.foot[i].x - hx, g.foot[i].z - hz), reach = (kL1 + kL2) * ky * 0.985f;
        const float need = g.foot[i].y + std::sqrt(std::fmax(0.0f, reach * reach - dh * dh));
        wantY = std::fmin(wantY, need);
    }
    const float drop = g.crouch * 0.24f + g.reachW * 0.14f;   // agachar / abaixar para pegar: quadril desce, joelhos dobram pela IK
    wantY -= drop * ky;
    const float targetPelvis = std::fmax(-(0.10f + drop), (wantY - hipBase) / ky);   // alem do agachar, no maximo 0,12 a mais para alcancar os pes (sem "despencar")
    g.pelvis += (targetPelvis - g.pelvis) * std::fmin(1.0f, dt * 14.0f);
    const float hipY = hipBase + g.pelvis * ky;
    for (int i = 0; i < 2; ++i) {
        float hx, hz; hipXZ(i, &hx, &hz);
        const float fwd = (g.foot[i].x - hx) * fx + (g.foot[i].z - hz) * fz;
        g.legZ[i] = fwd;
        g.leg[i] = solve(fwd / kxz, (g.foot[i].y - hipY) / ky);
    }
    // tronco e bracos acompanham (com atraso)
    const float leanT = std::fmin(9.0f, sp * 2.4f) * (1.0f - 0.4f * g.crouch) + g.crouch * 16.0f + g.reachW * 34.0f
                      + g.run01 * std::fmin(1.0f, sp / 4.0f) * 4.0f + g.touchW * 5.0f;   // v0.21.8: corrida inclina menos (era 11)   // corrida: inclina mais para frente; parede: apoia-se nela
    g.lean += (leanT - g.lean) * std::fmin(1.0f, dt * 6.0f);
    const float armK = 0.85f + 0.45f * g.run01;
    const float armT[2] = {armK * g.legZ[0], armK * g.legZ[1]};   // mao esquerda com a perna direita (e vice-versa): oposicao
    const float aMax = 0.45f * legLen * (1.0f + 0.45f * g.run01);
    for (int i = 0; i < 2; ++i) {
        const float t = std::fmax(-aMax, std::fmin(aMax, armT[i]));
        g.arm[i] += (t - g.arm[i]) * std::fmin(1.0f, dt * 10.0f);
    }
    // ---- v0.21.7: giro, banking e arrasto ----
    float dyaw = yawDeg - g.yawPrev; dyaw -= 360.0f * std::floor((dyaw + 180.0f) / 360.0f);
    g.yawPrev = yawDeg;
    g.yawRate += (std::fmax(-400.0f, std::fmin(400.0f, dyaw / dt)) - g.yawRate) * std::fmin(1.0f, dt * 8.0f);
    const float vf = g.vx * fx + g.vz * fz, vs = g.vx * mx + g.vz * mz;   // velocidade frente / lateral (+ = esquerda)
    const float af = std::fmax(-14.0f, std::fmin(14.0f, (vf - g.pvf) / dt)), as = std::fmax(-14.0f, std::fmin(14.0f, (vs - g.pvs) / dt));
    g.pvf = vf; g.pvs = vs;
    g.accF += (af - g.accF) * std::fmin(1.0f, dt * 10.0f); g.accS += (as - g.accS) * std::fmin(1.0f, dt * 10.0f);
    // banking: gira para a esquerda (yawRate > 0) -> topo do corpo para a esquerda; mais forte correndo; tambem com passo lateral
    const float bankT = std::fmax(-9.0f, std::fmin(9.0f, 0.03f * g.yawRate * std::fmin(sp, 7.5f) * (0.35f + 0.65f * g.run01) + 0.6f * g.accS * g.run01));
    g.bank += (bankT * (1.0f - 0.7f * g.crouch) - g.bank) * std::fmin(1.0f, dt * 7.0f);
    // molas (k, c): massa que fica para tras ao acelerar e oscila ao parar. x'' = -k x - c x' - ganho * aceleracao
    auto spring = [&](float& x, float& v, float k, float c, float drive, float lim) {
        v += (-k * x - c * v + drive) * dt;
        x += v * dt;
        x = std::fmax(-lim, std::fmin(lim, x));
    };
    for (int i = 0; i < 2; ++i) g.armDrag[i] = 0.0f;
    spring(g.dF, g.dFv, 110.0f, 9.0f, -2.0f * g.accF, 0.22f * legLen);                 // maos: ficam para tras ao acelerar
    spring(g.dS, g.dSv, 110.0f, 9.0f, -1.6f * g.accS - 0.012f * g.yawRate * sp, 0.18f * legLen);   // maos: para fora nas curvas
    spring(g.dH, g.dHv, 70.0f, 8.0f, 100.0f * g.accF, 14.0f);                              // cabeca: inclina para tras ao acelerar (graus)
    spring(g.dY, g.dYv, 70.0f, 8.0f, -4.0f * g.yawRate, 20.0f);                         // cabeca: atrasa no giro
    spring(g.dK, g.dKv, 60.0f, 6.0f, 170.0f * g.accF, 25.0f);                              // saia/roupao: balanca
    g.armDrag[0] = g.dF; g.armDrag[1] = g.dF * 0.85f;
    g.armSide = g.dS;
    g.headLagPitch = g.dH; g.headLagYaw = g.dY;
    g.skirt = g.dK;
}

}  // namespace anim
