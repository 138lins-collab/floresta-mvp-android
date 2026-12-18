// SPDX-License-Identifier: MIT
// grouptest.cpp - forca, BF e forca coletiva (group.h) + forca/nome do personagem.
#include "character.h"
#include "group.h"
#include <cmath>
#include <cstdio>
#include <cstring>
static int fails = 0;
static void near(const char* n, double a, double b) { if (std::fabs(a - b) > 0.01) { std::printf("FALHOU %s: %.4f != %.4f\n", n, a, b); ++fails; } }
int main() {
    near("BF 15", grp::bf(15.0f), 22.5);
    near("BF 10", grp::bf(10.0f), 10.0);
    const float f[3] = {10.0f, 15.0f, 20.0f};
    const grp::Totals t = grp::combine(f, 3);   // exemplo do enunciado
    near("BF_total", t.bfTotal, 72.5);
    near("Forca coletiva", t.force, 26.93);
    near("Levantamento coletivo", t.liftKg, 580.0);
    near("Levantamento individual 15", grp::liftKg(grp::bf(15.0f)), 180.0);
    const float one[1] = {17.0f};
    near("um so participante = Forca", grp::combine(one, 1).force, 17.0);
    // empurrao: BF vs peso
    if (grp::pushOutcome(10.0f, 68.0f) != grp::Push::Fail) ++fails;
    if (grp::pushOutcome(40.0f, 68.0f) != grp::Push::Away) ++fails;
    if (grp::pushOutcome(72.5f, 68.0f) != grp::Push::Knock) ++fails;
    if (grp::pushOutcome(34.0f, 68.0f) != grp::Push::Away || grp::pushOutcome(33.9f, 68.0f) != grp::Push::Fail) ++fails;   // limites 0,5 e 1,0
    // personagem: Forca >= 1, nome nao vazio, determinismo
    chr::Dice d(7), d2(7);
    long sum = 0;
    for (int i = 0; i < 20000; ++i) {
        const chr::Character c = chr::generate(d);
        if (c.force < 1 || c.force != std::max(1, c.baseForce + c.strength) || c.name[0] == 0 || strlen(c.name) < 4) ++fails;
        sum += c.force;
    }
    const chr::Character a = chr::generate(d2), b = chr::generate(*(new chr::Dice(7)));
    if (a.force != b.force || strcmp(a.name, b.name) != 0) ++fails;
    std::printf("Forca media %.2f\n", double(sum) / 20000.0);
    std::printf(fails ? "GROUPTEST: %d FALHAS\n" : "GROUPTEST: OK\n", fails);
    return fails ? 1 : 0;
}
