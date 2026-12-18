// SPDX-License-Identifier: MIT (veja LICENSE)
// Teste sem GL da touceira procedural (grass_art.h): dimensoes, cobertura, indices validos, determinismo.
#include "grass_art.h"
#include <cstdio>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU: %s (linha %d)\n", #c, __LINE__); ++fails; } } while (0)
int main() {
    for (int snow = 0; snow < 2; ++snow) {
        const grassart::Art a = grassart::make(snow != 0);
        CHECK(a.px.size() == size_t(grassart::kSize) * grassart::kSize);
        size_t opaque = 0, bottomOpaque = 0, topOpaque = 0;
        for (int y = 0; y < grassart::kSize; ++y)
            for (int x = 0; x < grassart::kSize; ++x) {
                const uint8_t i = a.px[size_t(y) * grassart::kSize + size_t(x)];
                if (i == 255) continue;
                CHECK(i < grassart::kVariants * grassart::kTones);
                ++opaque;
                if (y >= grassart::kSize - 4) ++bottomOpaque;
                if (y < 6) ++topOpaque;
            }
        const double cov = double(opaque) / double(a.px.size());
        std::printf("snow=%d: cobertura %.1f%%, base %zu px, topo %zu px\n", snow, 100.0 * cov, bottomOpaque, topOpaque);
        CHECK(cov > 0.12 && cov < 0.60);          // recorte de verdade (nem vazio nem quadrado cheio)
        CHECK(bottomOpaque > 30);                 // base cheia: a touceira "nasce" do chao
        CHECK(topOpaque < bottomOpaque);          // afunila para cima
        CHECK(a.pal[255 * 3 + 2] == 255 && a.pal[255 * 3] == 0 && a.pal[255 * 3 + 1] == 0);
        const grassart::Art b = grassart::make(snow != 0);
        CHECK(a.px == b.px);                      // deterministico
    }
    std::printf(fails ? "grasstest: %d falha(s)\n" : "grasstest: OK\n", fails);
    return fails ? 1 : 0;
}
