// v0.22.5 - gera roads_data.h: rede de estradas entre as cidades (offline).
//  1) Triangulacao de Delaunay das cidades (forca bruta no globo: copias deslocadas +-largura do mundo)
//  2) A* de 8 vizinhos (vizinhanca de Moore) na grade macro, custo = distancia x (1 + penalidade de inclinacao), agua intransponivel, rio = ponte cara
//  3) Arvore geradora minima (Kruskal pelo custo do A*) + algumas arestas extras curtas (circuitos)
//  4) Chaikin + reamostragem a cada 500 m; a rota termina no portao (lado voltado para a chegada) da cidade
// Uso: g++ -O2 -std=c++17 -I. tools/gen_roads.cpp -o /tmp/gen_roads && /tmp/gen_roads > roads_data.h
#include <algorithm>
#include <functional>
#include <cstdio>
#include <queue>
#include <vector>
#include "macro.h"
using namespace macro;
struct P { double x, z; };
static double wdx(double a, double b) { double d = a - b; while (d > kWorldW / 2) d -= kWorldW; while (d < -kWorldW / 2) d += kWorldW; return d; }
static bool landC(int i, int j) { return cellH(i, j) > 1.0f && (gD.a[at(i, j)] & 15) != kOcean; }
static const int kDI[8] = {1, -1, 0, 0, 1, 1, -1, -1}, kDJ[8] = {0, 0, 1, -1, 1, -1, 1, -1};
static float stepCost(int i, int j, int d) {
    const int ni = ci(i + kDI[d]), nj = j + kDJ[d];
    if (nj < 0 || nj >= kH || !landC(ni, nj)) return -1.0f;
    const double len = (kDI[d] && kDJ[d]) ? 1.4142 * kCell : kCell;
    const float sl = std::fabs(cellH(ni, nj) - cellH(i, j)) / float(len);
    float m = 1.0f + std::pow(sl / 0.02f, 2.0f);
    if (m > 40.0f) m = 40.0f;
    if ((gD.a[at(ni, nj)] >> 4) & 3) m += 1.5f;   // rio: ponte
    return float(len) * m;
}
static bool astar(int si, int sj, int ti, int tj, std::vector<P>& out, double& cost) {
    const size_t N = size_t(kW) * kH;
    std::vector<float> g(N, 1e30f);
    std::vector<int32_t> par(N, -1);
    typedef std::pair<float, int32_t> Q;
    std::priority_queue<Q, std::vector<Q>, std::greater<Q>> pq;
    auto H = [&](int i, int j) { const double dx = wdx((i + 0.5) * kCell, (ti + 0.5) * kCell), dz = (j - tj) * kCell; return float(std::sqrt(dx * dx + dz * dz)); };
    const int32_t s = sj * kW + si, t = tj * kW + ti;
    g[s] = 0; pq.push({H(si, sj), s});
    while (!pq.empty()) {
        const Q q = pq.top(); pq.pop();
        const int32_t u = q.second;
        if (u == t) break;
        const int i = u % kW, j = u / kW;
        if (q.first > g[u] + H(i, j) + 1.0f) continue;
        for (int d = 0; d < 8; ++d) {
            const float c = stepCost(i, j, d);
            if (c < 0) continue;
            const int ni = ci(i + kDI[d]), nj = j + kDJ[d];
            const int32_t v = nj * kW + ni;
            if (g[u] + c < g[v]) { g[v] = g[u] + c; par[v] = u; pq.push({g[v] + H(ni, nj), v}); }
        }
    }
    if (g[t] > 1e29f) return false;
    cost = g[t];
    std::vector<int32_t> cells;
    for (int32_t u = t; u >= 0; u = par[u]) cells.push_back(u);
    std::reverse(cells.begin(), cells.end());
    out.clear();
    double px = 0;
    for (size_t k = 0; k < cells.size(); ++k) {
        const double x = (cells[k] % kW + 0.5) * kCell, z = (cells[k] / kW + 0.5) * kCell;
        if (k == 0) px = x; else px += wdx(x, std::fmod(px, kWorldW) < 0 ? std::fmod(px, kWorldW) + kWorldW : std::fmod(px, kWorldW));
        out.push_back({px, z});
    }
    return true;
}
struct Edge { int a, b; double sx; double cost; bool inTree; };   // sx: deslocamento de x da copia de b
int main() {
    if (!load()) return 1;
    const int n = macrodata::kCities;
    std::vector<P> pts;   // copias: [0,n) original, [n,2n) -W, [2n,3n) +W
    for (int s = -1; s <= 1; ++s) for (int i = 0; i < n; ++i) pts.push_back({double(macrodata::kCity[i].x) + s * kWorldW, double(macrodata::kCity[i].z)});
    auto idxOf = [&](int s, int i) { return (s == 0 ? 0 : (s < 0 ? n : 2 * n)) + i; };
    (void)idxOf;
    const int M = int(pts.size());
    std::vector<Edge> edges;
    auto addEdge = [&](int p, int q) {
        int a = p % n, b = q % n;
        const int sa = p < n ? 0 : (p < 2 * n ? -1 : 1), sb = q < n ? 0 : (q < 2 * n ? -1 : 1);
        if (a == b) return;
        double sx = (sb - sa) * kWorldW;
        if (a > b || (a == b)) { std::swap(a, b); sx = -sx; }
        for (const Edge& e : edges) if (e.a == a && e.b == b && std::fabs(e.sx - sx) < 1) return;
        edges.push_back({a, b, sx, 0, false});
    };
    for (int i = 0; i < M; ++i) for (int j = i + 1; j < M; ++j) for (int k = j + 1; k < M; ++k) {
        if (!(i < n || j < n || k < n)) continue;
        const P &A = pts[i], &B = pts[j], &C = pts[k];
        const double d = 2 * (A.x * (B.z - C.z) + B.x * (C.z - A.z) + C.x * (A.z - B.z));
        if (std::fabs(d) < 1e-6) continue;
        const double ux = ((A.x * A.x + A.z * A.z) * (B.z - C.z) + (B.x * B.x + B.z * B.z) * (C.z - A.z) + (C.x * C.x + C.z * C.z) * (A.z - B.z)) / d;
        const double uz = ((A.x * A.x + A.z * A.z) * (C.x - B.x) + (B.x * B.x + B.z * B.z) * (A.x - C.x) + (C.x * C.x + C.z * C.z) * (B.x - A.x)) / d;
        const double r2 = (A.x - ux) * (A.x - ux) + (A.z - uz) * (A.z - uz);
        bool ok = true;
        for (int m = 0; m < M && ok; ++m) { if (m == i || m == j || m == k) continue; const double dx = pts[m].x - ux, dz = pts[m].z - uz; if (dx * dx + dz * dz < r2 * 0.999999) ok = false; }
        if (!ok) continue;
        addEdge(i, j); addEdge(j, k); addEdge(i, k);
    }
    std::fprintf(stderr, "Delaunay: %zu arestas\n", edges.size());
    std::vector<std::vector<P>> paths(edges.size());
    for (size_t e = 0; e < edges.size(); ++e) {
        Edge& E = edges[e];
        const double len = std::hypot(wdx(macrodata::kCity[E.b].x, macrodata::kCity[E.a].x), double(macrodata::kCity[E.b].z - macrodata::kCity[E.a].z));
        E.cost = 1e30;
        if (len > 600000.0) continue;
        double c;
        if (astar(int(macrodata::kCity[E.a].x / kCell), int(macrodata::kCity[E.a].z / kCell), int(macrodata::kCity[E.b].x / kCell), int(macrodata::kCity[E.b].z / kCell), paths[e], c)) E.cost = c;
    }
    std::vector<int> ord(edges.size());
    for (size_t i = 0; i < ord.size(); ++i) ord[i] = int(i);
    std::sort(ord.begin(), ord.end(), [&](int a, int b) { return edges[a].cost < edges[b].cost; });
    std::vector<int> uf(n);
    for (int i = 0; i < n; ++i) uf[i] = i;
    std::function<int(int)> fd = [&](int x) { return uf[x] == x ? x : uf[x] = fd(uf[x]); };
    int tree = 0, extra = 0;
    for (int e : ord) {
        Edge& E = edges[e];
        if (E.cost > 1e29) break;
        const int ra = fd(E.a), rb = fd(E.b);
        if (ra != rb) { uf[ra] = rb; E.inTree = true; ++tree; }
    }
    for (int e : ord) {   // circuitos: arestas curtas e retas (custo <= 1,35 x a reta, <= 220 km)
        Edge& E = edges[e];
        if (E.cost > 1e29) break;
        if (E.inTree) continue;
        const double len = std::hypot(wdx(macrodata::kCity[E.b].x, macrodata::kCity[E.a].x), double(macrodata::kCity[E.b].z - macrodata::kCity[E.a].z));
        if (len < 220000.0 && E.cost < 1.35 * len) { E.inTree = true; ++extra; }
    }
    std::fprintf(stderr, "MST %d arestas + %d extras\n", tree, extra);
    // saida
    std::vector<std::vector<P>> routes; std::vector<std::pair<int, int>> ends;
    std::vector<uint8_t> gates(n, 0);
    const double S = 480.0;
    for (size_t e = 0; e < edges.size(); ++e) {
        if (!edges[e].inTree) continue;
        std::vector<P> p = paths[e];
        if (p.size() < 2) continue;
        // alinha as pontas as cidades (centro exato) e acha o lado do portao
        p.front() = {double(macrodata::kCity[edges[e].a].x), double(macrodata::kCity[edges[e].a].z)};
        // (x desenrolado: o ponto 0 e a cidade a em [0,W); a cidade b pode estar deslocada)
        const double bx = p.front().x + wdx(macrodata::kCity[edges[e].b].x, macrodata::kCity[edges[e].a].x);
        p.back() = {bx, double(macrodata::kCity[edges[e].b].z)};
        // Chaikin x2
        for (int it = 0; it < 2; ++it) {
            std::vector<P> q; q.push_back(p.front());
            for (size_t k = 0; k + 1 < p.size(); ++k) {
                q.push_back({0.75 * p[k].x + 0.25 * p[k + 1].x, 0.75 * p[k].z + 0.25 * p[k + 1].z});
                q.push_back({0.25 * p[k].x + 0.75 * p[k + 1].x, 0.25 * p[k].z + 0.75 * p[k + 1].z});
            }
            q.push_back(p.back()); p = q;
        }
        // reamostra a cada 500 m
        std::vector<P> r; r.push_back(p[0]);
        double acc = 0, next = 500;
        for (size_t k = 0; k + 1 < p.size(); ++k) {
            const double dx = p[k + 1].x - p[k].x, dz = p[k + 1].z - p[k].z, L = std::hypot(dx, dz);
            while (acc + L >= next) { const double t = (next - acc) / L; r.push_back({p[k].x + dx * t, p[k].z + dz * t}); next += 500; }
            acc += L;
        }
        r.push_back(p.back());
        // portoes: direcao de chegada em cada ponta (ponto a ~1,5 km)
        auto gate = [&](int city, const P c, const P from, std::vector<P>& path, bool atEnd) {
            double dx = from.x - c.x, dz = from.z - c.z;   // da cidade para a estrada
            int side;   // 0 +x, 1 -x, 2 +z, 3 -z
            if (std::fabs(dx) > std::fabs(dz)) side = dx > 0 ? 0 : 1; else side = dz > 0 ? 2 : 3;
            gates[city] |= uint8_t(1u << side);
            const double ox = (side == 0 ? 1 : side == 1 ? -1 : 0), oz = (side == 2 ? 1 : side == 3 ? -1 : 0);
            const P g = {c.x + ox * (S / 2 + 70), c.z + oz * (S / 2 + 70)};
            const P g2 = {c.x + ox * (S / 2 + 400), c.z + oz * (S / 2 + 400)};
            // remove os pontos a menos de 900 m da cidade e liga ate o portao em reta
            if (atEnd) { while (path.size() > 2 && std::hypot(path.back().x - c.x, path.back().z - c.z) < 900) path.pop_back(); path.push_back(g2); path.push_back(g); }
            else { while (path.size() > 2 && std::hypot(path.front().x - c.x, path.front().z - c.z) < 900) path.erase(path.begin()); path.insert(path.begin(), g2); path.insert(path.begin(), g); }
        };
        const size_t m = r.size();
        const P from1 = r[std::min<size_t>(3, m - 1)], from2 = r[m >= 4 ? m - 4 : 0];
        gate(edges[e].a, r.front(), from1, r, false);
        gate(edges[e].b, r.back(), from2, r, true);
        routes.push_back(r); ends.push_back({edges[e].a, edges[e].b});
    }
    for (int i = 0; i < n; ++i) if (!gates[i]) gates[i] = uint8_t(1u << ((i * 7 + 3) % 4));   // cidade sem estrada: um portao qualquer
    for (int i = 0; i < n; ++i) if (!(gates[i] & (gates[i] - 1))) for (int k = 0; k < 4; ++k) { const int b = (i * 5 + 1 + k) % 4; if (!(gates[i] & (1u << b))) { gates[i] |= uint8_t(1u << b); break; } }   // pelo menos 2 portoes
    std::vector<int> deg(n, 0); for (auto& pr : ends) { ++deg[pr.first]; ++deg[pr.second]; }
    std::vector<uint8_t> big(n, 0); int nbig = 0;
    for (int i = 0; i < n; ++i) if (deg[i] >= 4) { big[i] = 1; ++nbig; }   // cidade grande = entroncamento (4+ estradas)
    std::fprintf(stderr, "cidades grandes: %d de %d\n", nbig, n);
    std::printf("// gerado por tools/gen_roads.cpp (v0.22.5): estradas entre as cidades (Delaunay + MST + A*); nao editar\n#pragma once\n#include <cstdint>\nnamespace roaddata {\n");
    size_t tot = 0; for (auto& r : routes) tot += r.size();
    std::printf("constexpr int kRoutes = %zu, kPts = %zu;\nstatic const int32_t kStart[] = {", routes.size(), tot);
    size_t o = 0; for (auto& r : routes) { std::printf("%zu,", o); o += r.size(); } std::printf("%zu};\n", o);
    std::printf("static const int32_t kXZ[] = {");
    int col = 0;
    for (auto& r : routes) for (auto& q : r) { std::printf("%d,%d,", int(std::lround(q.x)), int(std::lround(q.z))); if (++col % 12 == 0) std::printf("\n"); }
    std::printf("};\nstatic const uint8_t kGates[] = {");
    for (int i = 0; i < n; ++i) std::printf("%u,", gates[i]);
    std::printf("};\nstatic const uint8_t kBig[] = {");
    for (int i = 0; i < n; ++i) std::printf("%u,", big[i]);
    std::printf("};\nstatic const uint8_t kStone[] = {");   // estrada de pedra se alguma ponta e cidade grande
    for (auto& pr : ends) std::printf("%u,", (big[pr.first] || big[pr.second]) ? 1u : 0u);
    std::printf("};\n}\n");
    std::fprintf(stderr, "%zu rotas, %zu pontos\n", routes.size(), tot);
}
