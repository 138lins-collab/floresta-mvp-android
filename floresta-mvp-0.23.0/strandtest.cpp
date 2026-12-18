// strandtest.cpp - testes dos fios de Verlet (strands.h)
#include "strands.h"
#include <cstdio>
int main() {
    int fails = 0;
    const float back[2] = {0.0f, 1.0f}, fig[2] = {0.0f, 0.0f};
    float root[3] = {0.0f, 1.5f, 0.2f};
    strand::Chain c; strand::reset(c, root, 6, 0.15f);
    // 1) parado: continua pendurado e com comprimento 5*0.15
    for (int i = 0; i < 120; ++i) strand::step(c, root, back, fig, 0.19f, 0.0f, 0.016f);
    if (std::fabs(strand::length(c) - 0.75f) > 1e-3f) { std::puts("comprimento mudou"); ++fails; }
    if (std::fabs(c.p[5][0]) > 0.01f || c.p[5][1] > root[1] - 0.70f) { std::puts("nao pendurou"); ++fails; }
    // 2) raiz andando em -z (para frente): a ponta fica para tras (z maior) e depois volta
    float maxLag = 0.0f;
    for (int i = 0; i < 90; ++i) { root[2] -= 0.05f; strand::step(c, root, back, fig, -9.0f, 0.0f, 0.016f); maxLag = std::fmax(maxLag, c.p[5][2] - root[2]); }
    if (maxLag < 0.15f) { std::puts("sem atraso (inercia)"); ++fails; }
    for (int i = 0; i < 400; ++i) strand::step(c, root, back, fig, -9.0f, 0.0f, 0.016f);
    if (std::fabs(c.p[5][2] - root[2]) > 0.05f) { std::printf("nao assentou %f %f\n", c.p[5][2]-root[2], c.p[5][1]); ++fails; }
    if (std::fabs(strand::length(c) - 0.75f) > 1e-3f) { std::puts("comprimento mudou (2)"); ++fails; }
    // 3) plano atras do corpo: raiz recuada, pontos nunca ficam a menos de backMin (exceto o ponto preso)
    { strand::Chain d; float r[3] = {0.0f, 1.5f, 0.3f}; strand::reset(d, r, 6, 0.15f);
      for (int i = 0; i < 200; ++i) { r[2] += (i % 40 < 20 ? -0.002f : 0.002f); strand::step(d, r, back, fig, 0.25f, 0.0f, 0.016f);
          for (int k = 2; k < d.n; ++k) if (d.p[k][2] < 0.25f - 1e-3f) { ++fails; i = 1000; break; } }
    }
    // 4) chao: raiz perto do chao, nenhum ponto abaixo
    { strand::Chain d; float r[3] = {0.0f, 0.3f, 0.0f}; strand::reset(d, r, 6, 0.15f);
      for (int i = 0; i < 100; ++i) { strand::step(d, r, back, fig, -9.0f, 0.0f, 0.016f); for (int k = 0; k < d.n; ++k) if (d.p[k][1] < 0.0f) { ++fails; i = 1000; break; } } }
    // 5) dt enorme / zero nao gera NaN
    { strand::Chain d; float r[3] = {0.0f, 1.0f, 0.0f}; strand::reset(d, r, 6, 0.1f);
      strand::step(d, r, back, fig, 0.0f, 0.0f, 5.0f); strand::step(d, r, back, fig, 0.0f, 0.0f, 0.0f);
      for (int k = 0; k < d.n; ++k) for (int q = 0; q < 3; ++q) if (!(d.p[k][q] == d.p[k][q])) ++fails; }
    // 6) passo com forma: assenta no repouso; salto da raiz volta sem oscilar sem parar; comprimento e velocidade limitados
    { strand::Chain d; float r[3] = {0.0f, 1.5f, 0.0f}; strand::reset(d, r, 6, 0.1f); float rest[6][3];
      auto setRest = [&]() { for (int i = 0; i < 6; ++i) { rest[i][0] = r[0]; rest[i][1] = r[1] - 0.1f * float(i); rest[i][2] = r[2] - 0.02f * float(i); } };
      setRest(); for (int i = 0; i < 120; ++i) strand::stepShaped(d, r, rest, 1.0f / 60.0f, 30.0f, 5.0f, 5.0f, 3.0f);
      for (int i = 0; i < 6; ++i) if (std::fabs(d.p[i][2] - rest[i][2]) > 0.02f) { std::puts("forma: nao assentou"); ++fails; break; }
      r[2] += 0.4f; setRest(); float worst = 0.0f, maxStep = 0.0f;   // raiz salta 40 cm
      for (int i = 0; i < 180; ++i) { float before = d.p[5][2]; strand::stepShaped(d, r, rest, 1.0f / 60.0f, 30.0f, 5.0f, 5.0f, 3.0f); maxStep = std::fmax(maxStep, std::fabs(d.p[5][2] - before)); if (i > 90) worst = std::fmax(worst, std::fabs(d.p[5][2] - rest[5][2])); }
      if (worst > 0.03f) { std::puts("forma: oscila"); ++fails; }
      if (maxStep > 0.4f) { std::puts("forma: passo grande"); ++fails; }
      if (std::fabs(strand::length(d) - 0.5f) > 1e-3f) { std::puts("forma: comprimento"); ++fails; } }
    { strand::Joints j; strand::jointsReset(j); float d[2] = {0.5f, 0.0f}; int pr = -1, pt = -1; float mr = 0, mt = 0, mx = 0;
      for (int i = 0; i < 240; ++i) { if (i == 20) d[0] = 0.0f; strand::jointsStep(j, d, 1.0f / 60.0f, 90.0f, 10.5f, 20.0f, 0.9f);
        const float r = std::fabs(j.a[0][0]), tp = std::fabs(j.a[6][0]); mx = std::fmax(mx, tp); if (r > mr) { mr = r; pr = i; } if (tp > mt) { mt = tp; pt = i; } }
      if (pt <= pr) { std::puts("juntas: sem atraso"); ++fails; }
      if (mx > 0.9f + 1e-4f) { std::puts("juntas: limite"); ++fails; }
      if (std::fabs(j.a[6][0]) > 0.01f) { std::puts("juntas: nao volta ao repouso"); ++fails; } }
    std::puts(fails ? "FALHOU" : "testes dos fios OK");
    return fails != 0;
}
