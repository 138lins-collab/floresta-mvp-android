// SPDX-License-Identifier: MIT
// body_caps.h - pecas rigidas do corpo + TAMPAS nos buracos abertos (Cap Open Holes / Close Geometry). Sem GL: testavel em captest.cpp.
//
// O modelo e cortado em 5 pecas (tronco+cabeca, coxa e canela de cada lado). Cada corte deixa um anel de arestas livres (o triangulo vizinho foi
// para outra peca): com o membro dobrado, aparecia o "oco" por dentro. Aqui cada anel de arestas livres e fechado com um leque de triangulos
// a partir do centro do anel, com a mesma orientacao da malha (normal para fora) e a cor media da textura do anel.
// Formato igual ao de body_models.h: por triangulo nx ny nz + 3 x (x y z u v) = 18 floats.
#pragma once
#include "body_joints.h"
#include <array>
#include <cmath>
#include <map>
#include <tuple>
#include <vector>

namespace chr {

constexpr int kBodyParts = 6;   // 0 tronco; 1/2 coxa/canela do lado -x; 3/4 coxa/canela do lado +x; 5 cabeca

inline int partOfTri(const float* g) {   // perna = triangulo com algum vertice abaixo do quadril; o resto e tronco
    float lx = 0, lo = 1e9f, hi = -1e9f;   // lx: x do vertice mais afastado do eixo (lado da perna; o meio do triangulo e o vertice mais baixo falham perto do joelho)
    for (int v = 0; v < 3; ++v) {
        const float x = g[3 + 5 * v], y = g[3 + 5 * v + 1];
        if (std::fabs(x) > std::fabs(lx)) lx = x;
        lo = std::fmin(lo, y); hi = std::fmax(hi, y);
    }
    if (lo >= 1.655f) return 5;   // cabeca: v0.21.6 inclui o alargamento do pescoco (antes ficava no tronco e a cabeca girava "solta" acima dele)
    if (lo >= 0.90f) return 0;
    return 1 + 2 * (lx < 0.0f ? 0 : 1) + (hi <= kKneeY + 0.01f ? 1 : 0);
}

// Triangulos da peca (part >= 0) ou do modelo todo (part < 0), seguidos das tampas dos aneis abertos.
inline std::vector<float> buildPart(const float* g, int tris, int part, int* capTris = nullptr) {
    std::vector<float> out;
    for (int t = 0; t < tris; ++t) {
        const float* q = g + 18 * t;
        if (part < 0 || partOfTri(q) == part) out.insert(out.end(), q, q + 18);
    }
    const int n = int(out.size() / 18);
    typedef std::tuple<long, long, long> Key;
    std::map<Key, int> ids;
    std::vector<std::array<float, 5>> pos;   // x y z u v
    auto vid = [&](const float* v) {
        const Key k(std::lround(v[0] * 1e4f), std::lround(v[1] * 1e4f), std::lround(v[2] * 1e4f));
        auto it = ids.find(k);
        if (it != ids.end()) return it->second;
        const int id = int(pos.size());
        ids[k] = id;
        pos.push_back({v[0], v[1], v[2], v[3], v[4]});
        return id;
    };
    std::map<std::pair<int, int>, int> count;   // aresta dirigida a->b
    for (int t = 0; t < n; ++t) {
        int id[3];
        for (int v = 0; v < 3; ++v) id[v] = vid(&out[size_t(t) * 18 + 3 + size_t(v) * 5]);
        for (int v = 0; v < 3; ++v) ++count[{id[v], id[(v + 1) % 3]}];
    }
    // aresta livre: a->b sem b->a
    std::multimap<int, int> next;
    for (const auto& e : count)
        if (count.find({e.first.second, e.first.first}) == count.end()) next.insert({e.first.first, e.first.second});
    int added = 0;
    std::map<std::pair<int, int>, bool> used;
    for (const auto& e0 : next) {
        if (used[{e0.first, e0.second}]) continue;
        std::vector<int> loop;
        int a = e0.first, b = e0.second;
        for (int guard = 0; guard < 4096; ++guard) {
            used[{a, b}] = true;
            loop.push_back(a);
            // proxima aresta livre saindo de b que ainda nao foi usada
            int nb = -1;
            auto r = next.equal_range(b);
            for (auto it = r.first; it != r.second; ++it) if (!used[{b, it->second}]) { nb = it->second; break; }
            if (nb < 0) break;
            a = b; b = nb;
        }
        if (loop.size() < 3) continue;
        float c[5] = {0, 0, 0, 0, 0};
        for (int id : loop) for (int k = 0; k < 5; ++k) c[k] += pos[size_t(id)][size_t(k)];
        for (float& v : c) v /= float(loop.size());
        for (size_t i = 0; i < loop.size(); ++i) {
            const auto& p = pos[size_t(loop[i])];
            const auto& q = pos[size_t(loop[(i + 1) % loop.size()])];
            // aresta livre p->q: a tampa usa q->p (orientacao oposta, normal para fora)
            const float v1[3] = {p[0] - q[0], p[1] - q[1], p[2] - q[2]}, v2[3] = {c[0] - q[0], c[1] - q[1], c[2] - q[2]};
            float nx = v1[1] * v2[2] - v1[2] * v2[1], ny = v1[2] * v2[0] - v1[0] * v2[2], nz = v1[0] * v2[1] - v1[1] * v2[0];
            const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
            if (len < 1e-9f) continue;
            nx /= len; ny /= len; nz /= len;
            const float tri[18] = {nx, ny, nz, q[0], q[1], q[2], c[3], c[4], p[0], p[1], p[2], c[3], c[4], c[0], c[1], c[2], c[3], c[4]};
            out.insert(out.end(), tri, tri + 18);
            ++added;
        }
    }
    if (capTris) *capTris = added;
    return out;
}

}  // namespace chr
