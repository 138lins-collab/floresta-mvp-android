// SPDX-License-Identifier: MIT
// captest.cpp - cada peca do corpo, com as tampas, e uma malha FECHADA: toda aresta aparece uma vez em cada sentido.
#include "body_caps.h"
#include "body_models.h"
#include <cstdio>
using namespace chr;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++fails; } } while (0)

static int openEdges(const std::vector<float>& v) {
    std::map<std::tuple<long, long, long>, int> ids; std::map<std::pair<int, int>, int> cnt;
    auto vid = [&](const float* p) { auto k = std::make_tuple(std::lround(p[0] * 1e4f), std::lround(p[1] * 1e4f), std::lround(p[2] * 1e4f)); auto it = ids.find(k); if (it != ids.end()) return it->second; int id = int(ids.size()); ids[k] = id; return id; };
    for (size_t t = 0; t < v.size() / 18; ++t) { int id[3]; for (int i = 0; i < 3; ++i) id[i] = vid(&v[t * 18 + 3 + size_t(i) * 5]); for (int i = 0; i < 3; ++i) ++cnt[{id[i], id[(i + 1) % 3]}]; }
    int open = 0;
    for (auto& e : cnt) if (!cnt.count({e.first.second, e.first.first})) ++open;
    return open;
}
int main() {
    for (int m = 0; m < 2; ++m) {
        const float* g = m ? kFemaleGeo : kMaleGeo;
        int total = 0;
        for (int p = 0; p < kBodyParts; ++p) {
            int caps = 0;
            const std::vector<float> v = buildPart(g, kBodyTris, p, &caps);
            const int plain = int(v.size() / 18) - caps;
            total += plain;
            const int open = openEdges(v);
            std::printf("modelo %d peca %d: %d triangulos + %d de tampa, arestas abertas depois: %d\n", m, p, plain, caps, open);
            CHECK(plain > 0 && caps > 0);
            CHECK(open == 0);
            // normais das tampas apontam para fora: afastando do centro da peca
            float cx = 0, cy = 0, cz = 0; int nv = 0;
            for (size_t t = 0; t < size_t(plain); ++t) for (int i = 0; i < 3; ++i) { cx += v[t * 18 + 3 + size_t(i) * 5]; cy += v[t * 18 + 4 + size_t(i) * 5]; cz += v[t * 18 + 5 + size_t(i) * 5]; ++nv; }
            cx /= float(nv); cy /= float(nv); cz /= float(nv);
            for (size_t t = size_t(plain); t < v.size() / 18; ++t) {
                const float* q = &v[t * 18];
                const float mx = (q[3] + q[8] + q[13]) / 3 - cx, my = (q[4] + q[9] + q[14]) / 3 - cy, mz = (q[5] + q[10] + q[15]) / 3 - cz;
                CHECK(q[0] * mx + q[1] * my + q[2] * mz > 0.0f);
            }
        }
        CHECK(total == kBodyTris);   // as 5 pecas cobrem todos os triangulos, sem repetir
        const std::vector<float> all = buildPart(g, kBodyTris, -1);
        std::printf("modelo %d inteiro: arestas abertas %d (mesmo apos tampar)\n", m, openEdges(all));
        CHECK(openEdges(all) == 0);
    }
    std::printf(fails ? "CAPTEST: %d FALHAS\n" : "CAPTEST: OK\n", fails);
    return fails ? 1 : 0;
}
