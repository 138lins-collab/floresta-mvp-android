// robetest.cpp - a geometria do roupao e finita, tem normais unitarias, uv dentro de [0,1] e tamanhos plausiveis.
#include "robe.h"
#include <cstdio>
using namespace chr::robe;
int main() {
    int bad = 0;
    for (int part = 0; part < 3; ++part) {
        std::vector<float> v;
        if (part == 0) buildTorso(v); else if (part == 1) buildHood(v); else buildSkirt(v);
        if (v.empty() || v.size() % 24) { std::printf("peca %d vazia/irregular\n", part); ++bad; continue; }
        float lo = 9, hi = -9;
        for (size_t i = 0; i < v.size(); i += 8) {
            for (int k = 0; k < 8; ++k) if (!std::isfinite(v[i + k])) ++bad;
            const float l = std::sqrt(v[i + 3] * v[i + 3] + v[i + 4] * v[i + 4] + v[i + 5] * v[i + 5]);
            if (std::fabs(l - 1.0f) > 1e-3f) ++bad;
            if (v[i + 6] < 0 || v[i + 6] > 1 || v[i + 7] < 0 || v[i + 7] > 1) ++bad;
            lo = std::fmin(lo, v[i + 1]); hi = std::fmax(hi, v[i + 1]);
        }
        std::printf("peca %d: %zu triangulos, y %.2f..%.2f\n", part, v.size() / 24, lo, hi);
    }
    std::printf(bad ? "ROBETEST: FALHOU (%d)\n" : "ROBETEST: OK\n", bad);
    return bad != 0;
}
