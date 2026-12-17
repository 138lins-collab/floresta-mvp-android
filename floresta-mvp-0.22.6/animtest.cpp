// SPDX-License-Identifier: MIT
// animtest.cpp - IK de 2 ossos e andar procedural: alcance, pes plantados sem escorregar, cadencia pela velocidade, terreno inclinado.
#include "anim.h"
#include <cstdio>
using namespace anim;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++fails; } } while (0)

static float flat(float, float) { return 0.0f; }
static float bumpy(float x, float z) { return 0.12f * std::sin(x * 3.0f + z * 2.0f); }
static float slope(float x, float z) { return 0.25f * z + 0.1f * std::sin(x * 0.8f); }   // ladeira suave

int main() {
    // IK: o tornozelo calculado cai no alvo (quando alcancavel) e o joelho dobra para frente
    for (float dz = -0.4f; dz <= 0.4f; dz += 0.1f)
        for (float dy = -0.85f; dy <= -0.45f; dy += 0.05f) {
            if (std::hypot(dz, dy) > (kL1 + kL2) * 0.99f) continue;   // fora do alcance
            const IK k = solve(dz, dy);
            float z, y; forward(k, &z, &y);
            CHECK(std::fabs(z - dz) < 1e-3f && std::fabs(y - dy) < 1e-3f);
            CHECK(k.flex >= 0.0f && k.flex < 140.0f);
        }
    { const IK k = solve(0.0f, -(kL1 + kL2)); CHECK(k.flex < 8.0f && std::fabs(k.thigh) < 8.0f); }   // perna esticada
    { const IK k = solve(0.0f, -5.0f); float z, y; forward(k, &z, &y); CHECK(std::hypot(z, y) <= kL1 + kL2 + 1e-3f); }   // alvo longe: nao passa do alcance

    for (int terrain = 0; terrain < 2; ++terrain) {
        GroundFn gf = terrain ? slope : flat;
        for (float speed : {1.2f, 2.5f, 5.0f}) {
            Gait g;
            float x = 0, z = 0;
            const float dt = 1.0f / 60.0f, kxz = 1.0f, ky = 1.0f;
            float slide = 0, maxLean = 0, minPel = 1, maxPel = -1;
            float lastX[2] = {0, 0}, lastZ[2] = {0, 0};
            bool had[2] = {false, false};
            for (int i = 0; i < 60 * 10; ++i) {
                z -= speed * dt;   // andando para -z (yaw 0 = frente -z)
                update(g, dt, x, gf(x, z), z, 0.0f, kxz, ky, gf);
                for (int f = 0; f < 2; ++f) {
                    if (!g.foot[f].swing && had[f]) slide = std::fmax(slide, std::hypot(g.foot[f].x - lastX[f], g.foot[f].z - lastZ[f]));
                    lastX[f] = g.foot[f].x; lastZ[f] = g.foot[f].z; had[f] = !g.foot[f].swing;
                    // pe sempre dentro do alcance da perna (a IK nao precisa esticar alem)
                    float hx = x + (f == 0 ? -kHipX : kHipX), hz = z;
                    CHECK(std::hypot(g.foot[f].x - hx, g.foot[f].z - hz) < (kL1 + kL2) * 1.02f);
                }
                if (i > 60) { maxLean = std::fmax(maxLean, g.lean); minPel = std::fmin(minPel, g.pelvis); maxPel = std::fmax(maxPel, g.pelvis); }
                CHECK(g.leg[0].flex >= 0 && g.leg[1].flex >= 0);
            }
            const float stepsPerSec = float(g.steps) / 10.0f;
            std::printf("terreno %d vel %.1f: passos/s %.2f  escorrega max %.4f  lean %.1f  pelvis [%.3f,%.3f]\n", terrain, double(speed), double(stepsPerSec), double(slide), double(maxLean), double(minPel), double(maxPel));
            CHECK(slide < 1e-4f);                         // pe plantado nunca escorrega
            CHECK(stepsPerSec > 0.5f * speed / 1.6f && stepsPerSec < 6.5f);   // cadencia acompanha a velocidade
            CHECK(maxLean > 1.0f && maxLean <= 9.01f);
            CHECK(maxPel - minPel < 0.4f);                // sem solavancos no quadril
        }
    }
    // sem "pulinho": nunca os dois pes no ar juntos e os passos alternam, mesmo com curvas, paradas, mudancas de velocidade e degraus
    for (int scen = 0; scen < 4; ++scen) {
        Gait g; float x = 0, z = 0, yaw = 0, y = 0;
        unsigned rs = 12345u + unsigned(scen) * 777u;
        auto rnd = [&]() { rs = rs * 1664525u + 1013904223u; return float((rs >> 8) & 0xffff) / 65535.0f; };
        int both = 0, frames = 0, lastFoot = -1, repeat = 0, stepsSeen = 0;
        float speed = 2.0f, dirOff = 0.0f;
        bool wasSwing[2] = {false, false};
        for (int i = 0; i < 60 * 60; ++i) {
            if (i % 90 == 0) { speed = (rnd() < 0.15f) ? 0.0f : (0.8f + rnd() * 4.2f); dirOff = (rnd() < 0.3f) ? (rnd() - 0.5f) * 3.0f : 0.0f; }   // 0..5 m/s, as vezes de lado/de re
            yaw += (rnd() - 0.5f) * (scen >= 2 ? 14.0f : 3.0f);   // mouse girando
            const float yr = (yaw + dirOff * 57.3f) * kDeg2Rad;
            x += -std::sin(yr) * speed / 60.0f; z += -std::cos(yr) * speed / 60.0f;
            GroundFn gnd = (scen & 1) ? bumpy : flat;
            y = gnd(x, z) + ((scen & 1) && (i % 40 < 3) ? 0.15f : 0.0f);   // quicadas curtas acima do chao (fisica) nao podem encolher as duas pernas
            update(g, 1.0f / 60.0f, x, y, z, yaw, 0.9f, 0.78f, gnd);
            if (i > 30) { ++frames; if (g.foot[0].swing && g.foot[1].swing) { ++both; } }
            for (int f = 0; f < 2; ++f) {
                if (g.foot[f].swing && !wasSwing[f]) { ++stepsSeen; if (speed > 0.8f && lastFoot == f) ++repeat; lastFoot = f; }
                wasSwing[f] = g.foot[f].swing;
            }
            CHECK(g.air < 0.02f);
        }
        std::printf("cenario %d: passos %d, dois pes no ar: %d quadros, mesmo pe 2x: %d\n", scen, stepsSeen, both, repeat);
        CHECK(both < frames / 2);   // dois pes no ar so na fase de voo da corrida
        CHECK(repeat <= stepsSeen / 12);   // alternancia (so pode repetir ao recolocar o pe depois de parar/virar)
    }
    // arranque rapido nao pode "agachar": do primeiro quadro, o quadril fica perto do normal (varios tamanhos de corpo e velocidades)
    for (float sc : {0.78f, 1.0f, 1.3f})
        for (float v : {1.0f, 2.5f, 4.5f, 6.0f}) {
            Gait g; float z = 0, minP = 1;
            for (int i = 0; i < 120; ++i) { if (i > 20) z -= v / 60.0f; update(g, 1.0f / 60.0f, 0, 0, z, 0, 0.9f * sc, sc, flat); minP = std::fmin(minP, g.pelvis); }
            std::printf("arranque escala %.2f vel %.1f: pelvis min %.3f\n", double(sc), double(v), double(minP));
            CHECK(minP > -0.115f);
        }
    // agachar: quadril desce, joelhos dobram, volta ao levantar; pegar do chao inclina o tronco
    { Gait g; g.crouchWant = 1.0f; for (int i = 0; i < 90; ++i) update(g, 1.0f / 60.0f, 0, 0, 0, 0, 0.9f, 0.78f, flat);
      CHECK(g.pelvis < -0.2f && g.pelvis > -0.30f && g.leg[0].flex > 40.0f && g.lean > 10.0f);
      g.crouchWant = 0; for (int i = 0; i < 120; ++i) update(g, 1.0f / 60.0f, 0, 0, 0, 0, 0.9f, 0.78f, flat);
      CHECK(std::fabs(g.pelvis) < 0.03f && g.leg[0].flex < 25.0f);
      g.reachW = 1.0f; for (int i = 0; i < 90; ++i) update(g, 1.0f / 60.0f, 0, 0, 0, 0, 0.9f, 0.78f, flat);
      CHECK(g.lean > 30.0f && g.pelvis < -0.1f); }
    // agachado andando: continua alternando, quadril baixo, sem escorregar
    { Gait g; g.crouchWant = 1.0f; float z = 0; int both = 0; float minP = 1, maxP = -1;
      for (int i = 0; i < 600; ++i) { z -= 2.2f / 60.0f; update(g, 1.0f / 60.0f, 0, 0, z, 0, 0.9f, 0.78f, flat); if (i > 120) { if (g.foot[0].swing && g.foot[1].swing) ++both; minP = std::fmin(minP, g.pelvis); maxP = std::fmax(maxP, g.pelvis); } }
      std::printf("agachado andando: pelvis [%.3f,%.3f] dois pes no ar %d\n", double(minP), double(maxP), both);
      CHECK(maxP < -0.1f && minP > -0.42f); }
    // parado: os pes terminam juntos e perto do ponto ideal; teleporte reinicia sem passos absurdos
    { Gait g; for (int i = 0; i < 120; ++i) update(g, 1.0f / 60.0f, 0, 0, 0, 30.0f, 1, 1, flat); CHECK(g.steps == 0);
      update(g, 1.0f / 60.0f, 50.0f, 0, 50.0f, 30.0f, 1, 1, flat); CHECK(!g.foot[0].swing && std::fabs(g.foot[0].x - 50.0f) < 1.0f); }
    // corpo grande e pequeno (escala): sem falhas de alcance
    { Gait g; float z = 0; for (int i = 0; i < 300; ++i) { z -= 0.03f; update(g, 1.0f / 60.0f, 0, 0, z, 0, 1.3f, 1.5f, flat); } CHECK(g.steps > 3); }
    { Gait g; float z = 0; for (int i = 0; i < 300; ++i) { z -= 0.02f; update(g, 1.0f / 60.0f, 0, 0, z, 0, 0.5f, 0.3f, flat); } CHECK(g.steps > 3); }
    // v0.21.7: corrida alonga o passo; curva inclina (banking) para dentro; arrasto assenta a velocidade constante e reage ao acelerar
    { float lz[2] = {0, 0};
      for (int r = 0; r < 2; ++r) {
          Gait g; g.runW = float(r); float z = 0, mx = 0;
          for (int i = 0; i < 600; ++i) { z -= (r ? 7.4f : 4.5f) / 60.0f; update(g, 1.0f / 60.0f, 0, 0, z, 0, 0.9f, 0.78f, flat); if (i > 200) mx = std::fmax(mx, std::fabs(g.legZ[0])); }
          lz[r] = mx; }
      std::printf("passo (avanco max do pe): andando %.3f correndo %.3f\n", double(lz[0]), double(lz[1]));
      CHECK(lz[1] > lz[0] * 1.15f); }
    { Gait g; g.runW = 1; float z = 0, yaw = 0, x = 0; float bmax = 0;
      for (int i = 0; i < 400; ++i) { yaw += 120.0f / 60.0f; const float yr = yaw * kDeg2Rad; x += -std::sin(yr) * 7.0f / 60.0f; z += -std::cos(yr) * 7.0f / 60.0f;
          update(g, 1.0f / 60.0f, x, 0, z, yaw, 0.9f, 0.78f, flat); if (i > 100) bmax = std::fmax(bmax, g.bank); }
      std::printf("banking em curva a esquerda correndo: %.1f graus\n", double(bmax));
      CHECK(bmax > 3.0f && bmax <= 9.01f); }
    { Gait g; g.runW = 1; float z = 0; for (int i = 0; i < 300; ++i) { z -= 7.0f / 60.0f; update(g, 1.0f / 60.0f, 0, 0, z, 0, 0.9f, 0.78f, flat); }
      CHECK(std::fabs(g.dF) < 0.02f && std::fabs(g.dH) < 1.0f && std::fabs(g.bank) < 1.0f);   // velocidade constante em linha reta: sem arrasto nem banking
      float dmin = 0; for (int i = 0; i < 60; ++i) { z -= (7.0f + 0.08f * float(i)) / 60.0f; update(g, 1.0f / 60.0f, 0, 0, z, 0, 0.9f, 0.78f, flat); dmin = std::fmin(dmin, g.dF); }
      CHECK(dmin < -0.005f); }   // acelerando: as maos ficam para tras
    std::printf(fails ? "ANIMTEST: %d FALHAS\n" : "ANIMTEST: OK\n", fails);
    return fails ? 1 : 0;
}
