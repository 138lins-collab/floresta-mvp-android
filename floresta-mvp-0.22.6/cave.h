// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// cave.h - CAVERNA DE LARGADA (alegoria da caverna). SEM GL: tudo aqui e testavel (cavetest.cpp).
//
// Geracao (por semente, deterministica):
//   1. BSP (Binary Space Partitioning): a grade de 72 x 72 celulas (1 m) e cortada recursivamente em "folhas" (>= 15 celulas).
//   2. Cada folha ganha UM modulo (sala): SALAO (a sala do fogo, a maior folha), CAMARA (sala comum com colunas) ou
//      SAIDA (rampa estreita que sobe ate a boca da caverna; sempre uma sala sem outras ligacoes, a mais longe do salao).
//   3. Conectores (sockets): cada modulo expoe portas (sockets) em seus lados N/E/S/W, em "slots" ao longo da parede.
//      Os corredores (3 celulas de largura) so ligam sockets de lados OPOSTOS e da mesma largura (socketsMatch); um corredor
//      e sempre um caminho em Z entre os dois. As ligacoes vem das duas fontes: irmaos da arvore BSP (garantem conexo) e
//      1 laco extra opcional.
//   4. Reservas: nenhum corredor estranho encosta na rampa de saida nem atras da parede das sombras.
//   5. Alturas por vertice (piso e teto continuos), luz assada por vertice (fogueira + luz do dia da saida), malha em 2
//      materiais (rocha, blocos de pedra). Se qualquer verificacao falha, tenta de novo com outra "tentativa" (ate 64).
//
// O SALAO imita o desenho: a parede das sombras (silhuetas de cavalo, lua, arvore e homem), o jogador nasce de frente para
// ela, atras dele o murete (parapeito) e depois a fogueira; a saida (rampa para a luz) fica em outra sala.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>
#include "ritual_hit.h"   // v0.22.2: hitbox por fatias convexas (tools/gen_ritual_hit.py)

namespace cave {

constexpr int   kN = 72;            // grade kN x kN, celula = 1 m
constexpr int   kV = kN + 1;        // vertices por lado
constexpr int   kMinLeaf = 15;      // menor folha do BSP
constexpr int   kDoorW = 3;         // largura dos corredores e das portas (celulas)
constexpr float kRampRise = 4.0f;   // desnivel da rampa de saida (m): o topo da rampa e o NIVEL DA SUPERFICIE (v0.18)
constexpr int   kExitW = 6;         // largura da rampa/vala de saida (celulas; par: alinha com a malha de 2 m do terreno)
constexpr float kBlockTop = 1.15f;  // altura do murete (m)
constexpr float kFireTop = 0.75f;   // altura da borda da fogueira (m)
constexpr float kTile = 4.0f;       // metros por repeticao das texturas

enum Dir { N = 0, E = 1, S = 2, W = 3 };   // N = -z, E = +x, S = +z, W = -x
constexpr int kDX[4] = {0, 1, 0, -1};
constexpr int kDZ[4] = {-1, 0, 1, 0};
inline int opposite(int d) { return (d + 2) & 3; }

enum Cell : uint8_t { kRock = 0, kFloor = 1, kBlock = 2 };                         // kBlock: solido baixo (murete, fogueira)
enum Region : uint8_t { kRNone = 0, kRCorridor = 1, kRChamber = 2, kRHall = 3, kRExit = 4, kRRitual = 5 };
enum Mat : uint8_t { kMatRock = 0, kMatBlocks = 1 };

// ------------------------------------------------------------------ utilidades
struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) { next(); next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return uint32_t(s >> 16); }
    int range(int a, int b) { return a + int(next() % uint32_t(b - a + 1)); }   // [a, b]
    float unit() { return float(next() & 0xFFFFFF) / 16777216.0f; }
    bool chance(float p) { return unit() < p; }
};

inline float hash01(int x, int z, uint32_t seed) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return float(h & 0xFFFFFF) / 16777216.0f;
}
inline float vnoise(float x, float z, uint32_t seed) {
    const int ix = int(std::floor(x)), iz = int(std::floor(z));
    float fx = x - float(ix), fz = z - float(iz);
    fx = fx * fx * (3.0f - 2.0f * fx);
    fz = fz * fz * (3.0f - 2.0f * fz);
    const float a = hash01(ix, iz, seed), b = hash01(ix + 1, iz, seed), c = hash01(ix, iz + 1, seed), d = hash01(ix + 1, iz + 1, seed);
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fz;
}
inline float fbm2(float x, float z, uint32_t seed) {
    return 0.60f * vnoise(x, z, seed) + 0.30f * vnoise(x * 2.0f, z * 2.0f, seed + 1u) + 0.10f * vnoise(x * 4.0f, z * 4.0f, seed + 2u);
}
inline float sstep(float a, float b, float x) {
    const float t = std::fmin(std::fmax((x - a) / (b - a), 0.0f), 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// Yaw do jogo (frente = (-sin yaw, -cos yaw)) que olha na direcao (dx, dz).
inline float yawFor(float dx, float dz) { return std::atan2(-dx, -dz) * 57.2957795f; }

// ------------------------------------------------------------------ estruturas
struct Rect {
    int x0 = 0, z0 = 0, x1 = 0, z1 = 0;   // [x0, x1) x [z0, z1)
    int w() const { return x1 - x0; }
    int h() const { return z1 - z0; }
    float cx() const { return 0.5f * float(x0 + x1); }
    float cz() const { return 0.5f * float(z0 + z1); }
};

struct Room {
    Rect leaf, r;                 // folha do BSP e sala dentro dela
    uint8_t type = kRChamber;     // kRHall, kRChamber, kRExit
    int cut = 0;                  // corte dos cantos (sala "redonda")
    uint8_t slots[4] = {0, 0, 0, 0};   // slots ocupados por lado (mascara de bits)
};

// Conector: porta no lado 'dir' da sala; (x, z) = celula da sala no centro da porta. peer = socket do outro lado.
struct Socket { int room = -1, dir = 0, x = 0, z = 0, width = kDoorW, peer = -1; };
struct Edge { int a = -1, b = -1, dA = 0, sa = -1, sb = -1; };   // dA = lado de 'a' voltado para 'b'

inline bool socketsMatch(const Socket& a, const Socket& b) { return a.dir == opposite(b.dir) && a.width == b.width; }

// v0.19.1: tocha acesa fixa na parede. (x, y, z) = ponto de fixacao na parede (local da caverna); (nx, nz) = normal para dentro da sala.
struct WallTorch { float x, y, z, nx, nz; };

// v0.22.1: SALA DE RITUAIS - hexagono regular (apotema kRitualA) ao lado do salao das sombras, num dos lados do salao que nao e a parede das
// sombras, ligada por UM tunel curto de 3 celulas (sem saida: e um beco; nao tem outra porta nem rampa). Quadro local: U = do salao para a sala,
// V = lateral; a aresta da porta fica em u = -a (alinhada a grade). As paredes sao geometria propria (arestas de 60 graus nao cabem em celulas de 1 m).
constexpr float kRitualA = 7.0f, kRitualH = 5.6f, kRitualDoorV = 1.5f, kRitualDoorH = 2.8f, kRitualTol = 0.683f;
struct RitualProp { uint8_t kind = 0; float x = 0, z = 0, y = 0, yaw = 0, scale = 1, r = 0, h = 0; };   // kind: 0 altar, 1 mesa, 2 busto, 3 livro; y = altura sobre o piso; r/h = colisao (r = 0: sem)

struct Layout {
    bool ok = false;
    uint32_t seed = 0;
    int attempt = 0;
    uint8_t cell[kN * kN] = {};
    uint8_t region[kN * kN] = {};
    uint8_t mat[kN * kN] = {};
    float   top[kN * kN] = {};      // topo dos blocos
    float   fv[kV * kV] = {};       // altura do piso por vertice
    float   cv[kV * kV] = {};       // altura do teto por vertice
    std::vector<Room> rooms;
    std::vector<Socket> sockets;
    std::vector<Edge> edges;
    std::vector<WallTorch> torches;   // braseiros pequenos (placeWallTorches)
    float pickX = -1, pickZ = -1;     // tocha apagada da sala das sombras
    int hall = -1, exitRoom = -1, shadowDir = W;
    Rect hallRect, exitRect;
    int exitLowDir = E;             // lado da sala de saida voltado para o corredor (ponta baixa da rampa)
    float spawnX = 0, spawnZ = 0, spawnYaw = 0;
    float fireX = 0, fireZ = 0;
    float exitX = 0, exitZ = 0, exitDX = 0, exitDZ = 1;   // gatilho de saida e direcao de subida (unitaria)
    float endX = 0, endZ = 0, endY = 0;                    // centro do topo da rampa (parede do fundo)
    float surfY = kRampRise;                               // altura local do nivel da superficie (topo da rampa); tetos da saida param aqui
    float swX = 0, swZ = 0, swNX = 1, swNZ = 0;            // parede das sombras: ponto central no plano e normal (para dentro)
    float swFlat = 10.0f;                                   // largura plana (m) da parede das sombras
    bool hasRitual = false;                                 // v0.22.1: sala de rituais hexagonal
    float rtX = 0, rtZ = 0, rtUX = 1, rtUZ = 0, rtA = 7.0f;   // centro, eixo U (do salao para a sala) e apotema
    std::vector<RitualProp> props;
};

// quadro da sala de rituais: (du, dv) de um ponto; ponto do quadro; pertence ao hexagono (apotema a, folga tol nas arestas de 60 graus)?
inline void ritualLocal(const Layout& L, float x, float z, float& du, float& dv) {
    const float dx = x - L.rtX, dz = z - L.rtZ;
    du = dx * L.rtUX + dz * L.rtUZ; dv = -dx * L.rtUZ + dz * L.rtUX;
}
inline void ritualWorld(const Layout& L, float u, float v, float& x, float& z) {
    x = L.rtX + L.rtUX * u - L.rtUZ * v; z = L.rtZ + L.rtUZ * u + L.rtUX * v;
}
inline bool inHexLocal(float du, float dv, float a, float tol) {
    return std::fabs(du) <= a && std::fabs(0.5f * du + 0.8660254f * dv) <= a + tol && std::fabs(0.5f * du - 0.8660254f * dv) <= a + tol;
}
// Mantem o circulo (x, z, r) dentro do hexagono (as celulas passam um pouco da parede: a colisao fina e esta). Na aresta da porta, a abertura de 3 m fica livre.
inline void ritualClamp(const Layout& L, float& x, float& z, float r) {
    if (!L.hasRitual) return;
    float du, dv;
    ritualLocal(L, x, z, du, dv);
    const float a = L.rtA;
    if (du < -a || du > a + 0.5f || std::fabs(dv) > 9.0f) return;   // fora do hexagono (tunel / outras salas)
    const float nu[3] = {1.0f, 0.5f, 0.5f}, nv[3] = {0.0f, 0.8660254f, -0.8660254f};
    for (int it = 0; it < 2; ++it)
        for (int k = 0; k < 3; ++k)
            for (int sg = -1; sg <= 1; sg += 2) {
                if (k == 0 && sg < 0 && std::fabs(dv) < kRitualDoorV) continue;   // porta
                const float s = float(sg) * (nu[k] * du + nv[k] * dv), lim = a - r;
                if (s > lim) { du -= float(sg) * nu[k] * (s - lim); dv -= float(sg) * nv[k] * (s - lim); }
            }
    ritualWorld(L, du, dv, x, z);
}

inline int idx(int x, int z) { return z * kN + x; }
inline bool inGrid(int x, int z) { return x >= 0 && z >= 0 && x < kN && z < kN; }
inline bool solidCell(const Layout& L, int x, int z) { return !inGrid(x, z) || L.cell[idx(x, z)] != kFloor; }

// ------------------------------------------------------------------ BSP
struct Node { Rect r; int a = -1, b = -1, room = -1; };

static void bspSplit(std::vector<Node>& nodes, int id, Rng& rng, int depth) {
    const Rect r = nodes[size_t(id)].r;
    const int w = r.w(), h = r.h();
    const bool canV = w >= 2 * kMinLeaf, canH = h >= 2 * kMinLeaf;
    if (!canV && !canH) return;
    if (depth >= 1 && w < 44 && h < 44 && rng.chance(0.30f)) return;   // folhas maiores sobram para o salao
    bool vert;
    if (canV && canH) vert = (float(w) > float(h) * 1.25f) ? true : (float(h) > float(w) * 1.25f ? false : rng.chance(0.5f));
    else vert = canV;
    Rect ra = r, rb = r;
    if (vert) { const int s = rng.range(r.x0 + kMinLeaf, r.x1 - kMinLeaf); ra.x1 = s; rb.x0 = s; }
    else      { const int s = rng.range(r.z0 + kMinLeaf, r.z1 - kMinLeaf); ra.z1 = s; rb.z0 = s; }
    Node na, nb; na.r = ra; nb.r = rb;
    const int ia = int(nodes.size());
    nodes.push_back(na);
    const int ib = int(nodes.size());
    nodes.push_back(nb);
    nodes[size_t(id)].a = ia;
    nodes[size_t(id)].b = ib;
    bspSplit(nodes, ia, rng, depth + 1);
    bspSplit(nodes, ib, rng, depth + 1);
}

static void bspLeaves(const std::vector<Node>& nodes, int id, std::vector<int>& out) {
    const Node& n = nodes[size_t(id)];
    if (n.a < 0) { out.push_back(id); return; }
    bspLeaves(nodes, n.a, out);
    bspLeaves(nodes, n.b, out);
}

// Liga o par de folhas (uma de cada lado) mais proximo, em cada no interno: arvore geradora conexa.
static void bspConnect(const std::vector<Node>& nodes, int id, std::vector<Edge>& edges) {
    const Node& n = nodes[size_t(id)];
    if (n.a < 0) return;
    bspConnect(nodes, n.a, edges);
    bspConnect(nodes, n.b, edges);
    std::vector<int> la, lb;
    bspLeaves(nodes, n.a, la);
    bspLeaves(nodes, n.b, lb);
    float best = 1e30f;
    int ba = -1, bb = -1;
    for (int a : la)
        for (int b : lb) {
            const Rect& ra = nodes[size_t(a)].r; const Rect& rb = nodes[size_t(b)].r;
            const float dx = ra.cx() - rb.cx(), dz = ra.cz() - rb.cz();
            const float d = dx * dx + dz * dz;
            if (d < best) { best = d; ba = a; bb = b; }
        }
    Edge e;
    e.a = nodes[size_t(ba)].room;
    e.b = nodes[size_t(bb)].room;
    edges.push_back(e);
}

// Lado de A voltado para B quando as folhas estao separadas em algum eixo (maior folga vence).
static bool sepDir(const Rect& A, const Rect& B, int& dA) {
    const int gx = std::max(B.x0 - A.x1, A.x0 - B.x1);
    const int gz = std::max(B.z0 - A.z1, A.z0 - B.z1);
    if (gx < 0 && gz < 0) return false;
    if (gx >= gz) dA = (A.x1 <= B.x0) ? E : W;
    else          dA = (A.z1 <= B.z0) ? S : N;
    return true;
}

// ------------------------------------------------------------------ sockets
// Centro da porta no lado 'dir' da sala, no slot k (0 = centro, 1 = -4, 2 = +4, 3 = -8, 4 = +8). false se nao cabe.
static bool doorPos(const Room& rm, int dir, int slot, int& x, int& z) {
    const Rect& r = rm.r;
    const bool alongX = (dir == N || dir == S);
    const int a0 = alongX ? r.x0 : r.z0, a1 = alongX ? r.x1 : r.z1;
    const int c = (a0 + a1 - 1) / 2;
    const int off = slot == 0 ? 0 : ((slot + 1) / 2) * 4 * ((slot & 1) ? -1 : 1);
    const int p = c + off;
    const int inset = rm.cut + 1;   // a porta (3 celulas) precisa ficar fora dos cantos cortados
    if (p < a0 + inset || p > a1 - 1 - inset) return false;
    x = alongX ? p : (dir == E ? r.x1 - 1 : r.x0);
    z = alongX ? (dir == S ? r.z1 - 1 : r.z0) : p;
    return true;
}

static int allocSocket(Layout& L, int room, int dir) {
    Room& rm = L.rooms[size_t(room)];
    const int maxSlot = rm.type == kRExit ? 1 : 5;
    for (int s = 0; s < maxSlot; ++s) {
        if (rm.slots[dir] & (1u << s)) continue;
        int x, z;
        if (!doorPos(rm, dir, s, x, z)) continue;
        rm.slots[dir] |= uint8_t(1u << s);
        Socket k; k.room = room; k.dir = dir; k.x = x; k.z = z;
        L.sockets.push_back(k);
        return int(L.sockets.size()) - 1;
    }
    return -1;
}

// ------------------------------------------------------------------ escavacao
static void carveRect(Layout& L, const Rect& r, uint8_t region, uint8_t mat, int cut) {
    for (int z = r.z0; z < r.z1; ++z)
        for (int x = r.x0; x < r.x1; ++x) {
            if (x < 1 || z < 1 || x > kN - 2 || z > kN - 2) continue;
            const int dx = std::min(x - r.x0, r.x1 - 1 - x), dz = std::min(z - r.z0, r.z1 - 1 - z);
            if (dx + dz < cut) continue;   // canto cortado
            L.cell[idx(x, z)] = kFloor;
            L.region[idx(x, z)] = region;
            L.mat[idx(x, z)] = mat;
        }
}

static void pathCells(const Socket& A, const Socket& B, std::vector<std::pair<int, int>>& out) {
    out.clear();
    auto horiz = [&](int xs, int xe, int z) {
        for (int x = std::min(xs, xe); x <= std::max(xs, xe); ++x)
            for (int d = -1; d <= 1; ++d) out.emplace_back(x, z + d);
    };
    auto vert = [&](int zs, int ze, int x) {
        for (int z = std::min(zs, ze); z <= std::max(zs, ze); ++z)
            for (int d = -1; d <= 1; ++d) out.emplace_back(x + d, z);
    };
    if (A.dir == E || A.dir == W) {
        const int mx = (A.x + B.x) / 2;
        horiz(A.x, mx, A.z); vert(A.z, B.z, mx); horiz(mx, B.x, B.z);
    } else {
        const int mz = (A.z + B.z) / 2;
        vert(A.z, mz, A.x); horiz(A.x, B.x, mz); vert(mz, B.z, B.x);
    }
}

// ------------------------------------------------------------------ consultas (jogo)
inline float floorAt(const Layout& L, float x, float z) {
    const float fx = std::fmin(std::fmax(x, 0.0f), float(kN) - 0.001f), fz = std::fmin(std::fmax(z, 0.0f), float(kN) - 0.001f);
    const int ix = int(fx), iz = int(fz);
    const float tx = fx - float(ix), tz = fz - float(iz);
    const float* f = L.fv;
    return lerpf(lerpf(f[iz * kV + ix], f[iz * kV + ix + 1], tx), lerpf(f[(iz + 1) * kV + ix], f[(iz + 1) * kV + ix + 1], tx), tz);
}

// v0.22.2: HITBOX DOS ITENS (altar, mesa, estatua). Cada modelo tem fatias horizontais com o casco convexo (x, z) do que existe naquela faixa
// (hit::kModels, gerado dos .obj). O circulo do jogador so colide com as fatias que cruzam a altura do corpo (pes + 0,25 m de degrau ate a cabeca):
// da para passar por baixo do pescoco fino da estatua? nao (a base e a cabeca bloqueiam), mas a mesa triangular e o pe do altar sao fieis ao desenho.
inline float propSin(const RitualProp& p) { return std::sin(p.yaw * 0.0174532925f); }
inline float propCos(const RitualProp& p) { return std::cos(p.yaw * 0.0174532925f); }
// Empurra o circulo (x, z, r) para fora do casco convexo (px, pz = coordenadas locais ja divididas pela escala). Devolve true se empurrou.
inline bool circleOutOfHull(const hit::Slice& s, float& lx, float& lz, float rr) {
    float best = -1e9f; int bi = 0;
    for (int i = 0; i < s.n; ++i) {
        const float ax = s.p[i][0], az = s.p[i][1], bx = s.p[(i + 1) % s.n][0], bz = s.p[(i + 1) % s.n][1];
        float ex = bx - ax, ez = bz - az;
        const float l = std::sqrt(ex * ex + ez * ez);
        if (l < 1e-6f) continue;
        const float nx = ez / l, nz = -ex / l;   // normal para fora (casco anti-horario, x para a direita e z para baixo no plano: ver o teste)
        const float d = (lx - ax) * nx + (lz - az) * nz;
        if (d > best) { best = d; bi = i; }
    }
    if (best >= rr) return false;
    if (best <= 0.0f) {   // centro dentro do casco: sai pela aresta mais proxima
        const int i = bi;
        const float ax = s.p[i][0], az = s.p[i][1], bx = s.p[(i + 1) % s.n][0], bz = s.p[(i + 1) % s.n][1];
        float ex = bx - ax, ez = bz - az; const float l = std::sqrt(ex * ex + ez * ez);
        lx += ez / l * (rr - best); lz += -ex / l * (rr - best);
        return true;
    }
    float bd = 1e9f, qx = 0, qz = 0;   // fora do casco, perto: ponto mais proximo do contorno
    for (int i = 0; i < s.n; ++i) {
        const float ax = s.p[i][0], az = s.p[i][1], bx = s.p[(i + 1) % s.n][0], bz = s.p[(i + 1) % s.n][1];
        const float ex = bx - ax, ez = bz - az, l2 = ex * ex + ez * ez;
        float t = l2 > 1e-9f ? ((lx - ax) * ex + (lz - az) * ez) / l2 : 0.0f;
        t = std::fmin(1.0f, std::fmax(0.0f, t));
        const float cx = ax + ex * t, cz = az + ez * t, dd = (lx - cx) * (lx - cx) + (lz - cz) * (lz - cz);
        if (dd < bd) { bd = dd; qx = cx; qz = cz; }
    }
    const float d = std::sqrt(bd);
    if (d >= rr || d < 1e-6f) return false;
    lx = qx + (lx - qx) / d * rr; lz = qz + (lz - qz) / d * rr;
    return true;
}
// feetY e floorY (piso sob o item) no mesmo referencial. Livro (kind 3) nao colide.
inline bool propPush(const RitualProp& p, float floorY, float& x, float& z, float r, float feetY, float headH) {
    if (p.kind > 2) return false;
    const hit::Model& m = hit::kModels[p.kind];
    const float c = propCos(p), sn = propSin(p), sc = p.scale;
    const float dx = x - p.x, dz = z - p.z;
    float lx = (c * dx - sn * dz) / sc, lz = (sn * dx + c * dz) / sc;
    const float rr = r / sc, lo = (feetY + 0.25f - (floorY + p.y)) / sc, hi = (feetY + headH - (floorY + p.y)) / sc;
    bool any = false;
    for (int it = 0; it < 2; ++it)
        for (int i = 0; i < m.n; ++i) {
            const hit::Slice& s = m.s[i];
            if (s.y1 <= lo || s.y0 >= hi) continue;
            if (circleOutOfHull(s, lx, lz, rr)) any = true;
        }
    if (!any) return false;
    const float ox = lx * sc, oz = lz * sc;
    x = p.x + c * ox + sn * oz; z = p.z - sn * ox + c * oz;
    return true;
}
// O ponto (x, y, z) esta dentro do volume do item? (camera em 3a pessoa, raios)
inline bool propContains(const RitualProp& p, float floorY, float x, float y, float z, float margin) {
    if (p.kind > 2) return false;
    const hit::Model& m = hit::kModels[p.kind];
    const float c = propCos(p), sn = propSin(p), sc = p.scale;
    const float dx = x - p.x, dz = z - p.z;
    const float lx = (c * dx - sn * dz) / sc, lz = (sn * dx + c * dz) / sc, ly = (y - floorY - p.y) / sc, mg = margin / sc;
    for (int i = 0; i < m.n; ++i) {
        const hit::Slice& s = m.s[i];
        if (ly < s.y0 - mg || ly > s.y1 + mg) continue;
        bool in = true;
        for (int k = 0; k < s.n && in; ++k) {
            const float ax = s.p[k][0], az = s.p[k][1], bx = s.p[(k + 1) % s.n][0], bz = s.p[(k + 1) % s.n][1];
            const float ex = bx - ax, ez = bz - az, l = std::sqrt(ex * ex + ez * ez);
            if (l > 1e-6f && ((lx - ax) * ez - (lz - az) * ex) / l > mg) in = false;
        }
        if (in) return true;
    }
    return false;
}
inline float ceilAt(const Layout& L, float x, float z) {
    const float fx = std::fmin(std::fmax(x, 0.0f), float(kN) - 0.001f), fz = std::fmin(std::fmax(z, 0.0f), float(kN) - 0.001f);
    const int ix = int(fx), iz = int(fz);
    const float tx = fx - float(ix), tz = fz - float(iz);
    const float* c = L.cv;
    return lerpf(lerpf(c[iz * kV + ix], c[iz * kV + ix + 1], tx), lerpf(c[(iz + 1) * kV + ix], c[(iz + 1) * kV + ix + 1], tx), tz);
}

// Empurra o circulo (x, z, r) para fora das celulas solidas (rocha e blocos).
inline void collide(const Layout& L, float& x, float& z, float r) {
    for (int iter = 0; iter < 3; ++iter) {
        const int cx0 = int(std::floor(x - r)), cx1 = int(std::floor(x + r));
        const int cz0 = int(std::floor(z - r)), cz1 = int(std::floor(z + r));
        for (int cz = cz0; cz <= cz1; ++cz)
            for (int cx = cx0; cx <= cx1; ++cx) {
                if (!solidCell(L, cx, cz)) continue;
                const float qx = std::fmin(std::fmax(x, float(cx)), float(cx + 1));
                const float qz = std::fmin(std::fmax(z, float(cz)), float(cz + 1));
                float dx = x - qx, dz = z - qz;
                const float d2 = dx * dx + dz * dz;
                if (d2 >= r * r) continue;
                if (d2 > 1e-10f) {
                    const float d = std::sqrt(d2), k = (r - d) / d;
                    x += dx * k; z += dz * k;
                } else {   // centro dentro da celula: sai pelo lado mais proximo
                    const float l = x - float(cx), rr = float(cx + 1) - x, t = z - float(cz), b = float(cz + 1) - z;
                    const float m = std::min(std::min(l, rr), std::min(t, b));
                    if (m == l) x = float(cx) - r; else if (m == rr) x = float(cx + 1) + r;
                    else if (m == t) z = float(cz) - r; else z = float(cz + 1) + r;
                }
            }
    }
}

// Igual a collide(), mas quem decide se a celula (cx, cz) e solida e o chamador (v0.18: a rocha so bloqueia quem esta abaixo da
// superficie; no alto da vala o jogador passa por cima da parede baixa).
template <class F>
inline void collideIf(const Layout&, float& x, float& z, float r, F solidFn) {
    for (int iter = 0; iter < 3; ++iter) {
        const int cx0 = int(std::floor(x - r)), cx1 = int(std::floor(x + r));
        const int cz0 = int(std::floor(z - r)), cz1 = int(std::floor(z + r));
        for (int cz = cz0; cz <= cz1; ++cz)
            for (int cx = cx0; cx <= cx1; ++cx) {
                if (!solidFn(cx, cz)) continue;
                const float qx = std::fmin(std::fmax(x, float(cx)), float(cx + 1));
                const float qz = std::fmin(std::fmax(z, float(cz)), float(cz + 1));
                float dx = x - qx, dz = z - qz;
                const float d2 = dx * dx + dz * dz;
                if (d2 >= r * r) continue;
                if (d2 > 1e-10f) {
                    const float d = std::sqrt(d2), k = (r - d) / d;
                    x += dx * k; z += dz * k;
                } else {
                    const float l = x - float(cx), rr = float(cx + 1) - x, t = z - float(cz), b = float(cz + 1) - z;
                    const float m = std::min(std::min(l, rr), std::min(t, b));
                    if (m == l) x = float(cx) - r; else if (m == rr) x = float(cx + 1) + r;
                    else if (m == t) z = float(cz) - r; else z = float(cz + 1) + r;
                }
            }
    }
}

// Trecho livre de (x0, z0) ate (x1, z1): fracao [0, 1] andavel antes de bater em rocha (camera em 3a pessoa).
// v0.22.1: ponto dentro de uma celula do hexagono mas atras da parede de 60 graus? (a camera em 3a pessoa nao pode ir para la)
inline bool ritualBehindWall(const Layout& L, float x, float z, float m) {
    if (!L.hasRitual) return false;
    const int cx = int(std::floor(x)), cz = int(std::floor(z));
    if (!inGrid(cx, cz) || L.region[idx(cx, cz)] != kRRitual) return false;
    float du, dv; ritualLocal(L, x, z, du, dv);
    if (du < -L.rtA + m && std::fabs(dv) < kRitualDoorV) return false;
    return !inHexLocal(du, dv, L.rtA - m, 0.0f);
}
inline float clearFraction(const Layout& L, float x0, float z0, float x1, float z1, float margin) {
    const float dx = x1 - x0, dz = z1 - z0, len = std::sqrt(dx * dx + dz * dz);
    if (len < 1e-4f) return 1.0f;
    const int steps = int(len / 0.15f) + 1;
    for (int i = 1; i <= steps; ++i) {
        const float t = float(i) / float(steps);
        bool hitProp = false;   // v0.22.2: estatua/mesa/altar tambem barram a camera (altura do olho ~1,5 m)
        for (const RitualProp& p : L.props) {
            const float px = x0 + dx * t - p.x, pz = z0 + dz * t - p.z;
            if (p.kind <= 2 && px * px + pz * pz < 9.0f * p.scale * p.scale && propContains(p, floorAt(L, p.x, p.z), x0 + dx * t, floorAt(L, p.x, p.z) + 1.5f, z0 + dz * t, 0.15f)) { hitProp = true; break; }
        }
        if (hitProp || solidCell(L, int(std::floor(x0 + dx * t)), int(std::floor(z0 + dz * t))) || ritualBehindWall(L, x0 + dx * t, z0 + dz * t, 0.25f)) return std::fmax(0.0f, t - margin / len - 1.0f / float(steps));
    }
    return 1.0f;
}

// Gatilho da saida: passou da linha a ~1,3 m da abertura brilhante, dentro da largura da rampa.
inline bool atExit(const Layout& L, float x, float z) {
    const float dx = x - L.exitX, dz = z - L.exitZ;
    const float along = dx * L.exitDX + dz * L.exitDZ, lateral = -dx * L.exitDZ + dz * L.exitDX;
    return along > 0.0f && std::fabs(lateral) < 2.4f;
}

// ------------------------------------------------------------------ geracao
struct Gen {
    Layout& L;
    Rng rng;
    std::vector<uint8_t> reserved;
    Gen(Layout& l, uint32_t seed, int attempt) : L(l), rng(uint64_t(seed) * 7919u + uint64_t(attempt) * 104729u + 17u), reserved(size_t(kN) * kN, 0) {}

    bool hasEdge(int a, int b) const {
        for (const Edge& e : L.edges) if ((e.a == a && e.b == b) || (e.a == b && e.b == a)) return true;
        return false;
    }

    // posicao no salao: t = profundidade (m) a partir da parede das sombras, s = deslocamento lateral (m) do centro
    void hallPos(float t, float s, float& x, float& z) const {
        const Rect& r = L.hallRect;
        switch (L.shadowDir) {
            case W: x = float(r.x0) + t; z = r.cz() + s; break;
            case E: x = float(r.x1) - t; z = r.cz() + s; break;
            case N: z = float(r.z0) + t; x = r.cx() + s; break;
            default: z = float(r.z1) - t; x = r.cx() + s; break;
        }
    }

    // v0.22.1: SALA DE RITUAIS. Uma folha do BSP vizinha do salao das sombras vira a sala hexagonal (beco: so a ligacao com o salao; as outras
    // ligacoes da folha sao refeitas sem ela). apotema 7 (ou 6 se a folha for menor). Aqui: escolha da folha, retangulo e arestas.
    int ritualRoom = -1, ritualA = 7;
    // retangulo do salao dentro da folha (o mesmo calculo do passo 5), e o centro lateral da porta (slot 0 do lado)
    static Rect hallRectOf(const Rect& lf) {
        Rect r; const int hw = std::min(lf.w() - 4, 30), hh = std::min(lf.h() - 4, 22);
        r.x0 = lf.x0 + (lf.w() - hw) / 2; r.x1 = r.x0 + hw; r.z0 = lf.z0 + (lf.h() - hh) / 2; r.z1 = r.z0 + hh;
        return r;
    }
    int ritualHalfRows(int a) const { return a == 7 ? 8 : 7; }
    bool pickRitual(int nr) {
        const Rect& hl = L.rooms[size_t(L.hall)].leaf;
        float best = -1.0f; int bestA = 0;
        for (int i = 0; i < nr; ++i) {
            if (i == L.hall || i == L.exitRoom) continue;
            const Rect& lf = L.rooms[size_t(i)].leaf;
            int d;
            if (!sepDir(hl, lf, d)) continue;
            const bool alongX = (d == E || d == W);        // U corre em x
            const int Ulen = alongX ? lf.w() : lf.h(), Llen = alongX ? lf.h() : lf.w();
            int a = 0;
            for (int cand : {7, 6}) if (Ulen >= 2 * cand + 2 && Llen >= 2 * ritualHalfRows(cand) + 1 + 2) { a = cand; break; }
            if (!a) continue;
            {   // a sala fica alinhada com o slot 0 do salao (tunel reto): o centro lateral cabe na folha
                const Rect h2 = hallRectOf(hl);
                const int latPref = alongX ? (h2.z0 + h2.z1 - 1) / 2 : (h2.x0 + h2.x1 - 1) / 2;
                const int hrows = ritualHalfRows(a);
                const int lo = (alongX ? lf.z0 : lf.x0) + hrows + 1, hi = (alongX ? lf.z1 : lf.x1) - hrows - 2;
                if (latPref < lo || latPref > hi) continue;
            }
            // sem a folha, o resto do grafo continua conexo?
            std::vector<uint8_t> seen(size_t(nr), 0); std::vector<int> q; q.push_back(L.hall); seen[size_t(L.hall)] = 1;
            for (size_t h = 0; h < q.size(); ++h)
                for (const Edge& e : L.edges) {
                    if (e.a == i || e.b == i) continue;
                    const int u = q[h], v = e.a == u ? e.b : (e.b == u ? e.a : -1);
                    if (v >= 0 && !seen[size_t(v)]) { seen[size_t(v)] = 1; q.push_back(v); }
                }
            bool conn = true;
            for (int k = 0; k < nr; ++k) if (k != i && !seen[size_t(k)]) conn = false;
            if (!conn) continue;
            const int gap = alongX ? std::max(lf.x0 - hl.x1, hl.x0 - lf.x1) : std::max(lf.z0 - hl.z1, hl.z0 - lf.z1);
            const int ov = alongX ? std::min(lf.z1, hl.z1) - std::max(lf.z0, hl.z0) : std::min(lf.x1, hl.x1) - std::max(lf.x0, hl.x0);
            const float score = float(a) * 100.0f - float(std::max(gap, 0)) * 8.0f + float(std::max(ov, 0)) * 3.0f + rng.unit() * 5.0f;
            if (score > best) { best = score; ritualRoom = i; bestA = a; }
        }
        if (ritualRoom < 0) return false;
        ritualA = bestA;
        // refaz as ligacoes: so salao <-> sala de rituais
        std::vector<Edge> keep;
        for (const Edge& e : L.edges) if (e.a != ritualRoom && e.b != ritualRoom) keep.push_back(e);
        L.edges = keep;
        Edge e; e.a = L.hall; e.b = ritualRoom;
        L.edges.insert(L.edges.begin(), e);   // primeiro: o salao reserva o slot 0 (centro do lado) para a porta do beco
        return true;
    }

    // retangulo (caixa do hexagono) dentro da folha, porta voltada para o salao; define o quadro L.rt*
    bool setupRitualRect() {
        Room& rr = L.rooms[size_t(ritualRoom)];
        const Rect& lf = rr.leaf; const Rect& hr = L.hallRect;
        int d;
        if (!sepDir(L.rooms[size_t(L.hall)].leaf, lf, d)) return false;
        const int a = ritualA, hrows = ritualHalfRows(a);
        L.rtA = float(a);
        const bool alongX = (d == E || d == W);
        const int latPref = alongX ? (hr.z0 + hr.z1 - 1) / 2 : (hr.x0 + hr.x1 - 1) / 2;
        const int lo = (alongX ? lf.z0 : lf.x0) + hrows + 1, hi = (alongX ? lf.z1 : lf.x1) - hrows - 2;
        if (hi < lo) return false;
        const int tc = std::min(std::max(latPref, lo), hi);
        Rect& r = rr.r;
        const int ua = 2 * a;
        if (alongX) {
            r.z0 = tc - hrows; r.z1 = tc + hrows + 1;
            if (d == E) { r.x0 = lf.x0 + 1; r.x1 = r.x0 + ua; L.rtX = float(r.x0 + a); L.rtUX = 1.0f; }
            else        { r.x1 = lf.x1 - 1; r.x0 = r.x1 - ua; L.rtX = float(r.x1 - a); L.rtUX = -1.0f; }
            L.rtZ = float(tc) + 0.5f; L.rtUZ = 0.0f;
        } else {
            r.x0 = tc - hrows; r.x1 = tc + hrows + 1;
            if (d == S) { r.z0 = lf.z0 + 1; r.z1 = r.z0 + ua; L.rtZ = float(r.z0 + a); L.rtUZ = 1.0f; }
            else        { r.z1 = lf.z1 - 1; r.z0 = r.z1 - ua; L.rtZ = float(r.z1 - a); L.rtUZ = -1.0f; }
            L.rtX = float(tc) + 0.5f; L.rtUX = 0.0f;
        }
        rr.cut = 0;
        L.hasRitual = true;
        return true;
    }

    // hexagono (celulas cujo centro cai dentro; nas arestas de 60 graus conta a celula que toca) + mobiliario
    void carveRitual() {
        for (int z = 1; z < kN - 1; ++z)
            for (int x = 1; x < kN - 1; ++x) {
                float du, dv; ritualLocal(L, float(x) + 0.5f, float(z) + 0.5f, du, dv);
                if (!inHexLocal(du, dv, L.rtA, kRitualTol)) continue;
                L.cell[idx(x, z)] = kFloor; L.region[idx(x, z)] = kRRitual; L.mat[idx(x, z)] = kMatBlocks;
            }
        const float a = L.rtA;
        auto faceYaw = [&](float dx, float dz) { return std::atan2(dx, dz) * 57.2957795f; };
        auto addProp = [&](int kind, float u, float v, float lookU, float lookV, float y, float scale, float r, float h) {
            RitualProp p; p.kind = uint8_t(kind); ritualWorld(L, u, v, p.x, p.z);
            float lx, lz; ritualWorld(L, lookU, lookV, lx, lz);
            p.yaw = faceYaw(lx - p.x, lz - p.z); p.y = y; p.scale = scale; p.r = r; p.h = h;
            L.props.push_back(p);
        };
        addProp(0, 0.0f, 0.0f, -a, 0.0f, 0.0f, 1.3f, 1.15f, 1.45f);                 // altar de sacrificios (x1,3), no centro, frente para a porta
        {   // ESTATUA GRANDE (busto de pedra x2,6 = 4,5 m): na parede do fundo, costas a 0,35 m dela, de frente para a porta
            const float S = 2.6f;
            addProp(2, a - 0.35f - 0.66f * S, 0.0f, -a, 0.0f, 0.0f, S, 1.55f, 4.4f);
        }
        {   // mesa triangular com o livro: encostada na parede lateral do fundo (normal a 60 graus), lado largo para o centro
            const float ang = 60.0f * 0.0174532925f, td = a - 1.35f;
            const float tu = td * std::cos(ang), tv = td * std::sin(ang);
            addProp(1, tu, tv, 0.0f, 0.0f, 0.0f, 1.0f, 0.80f, 1.09f);
            addProp(3, tu, tv, 0.0f, 0.0f, 1.07f, 0.85f, 0.0f, 0.0f);   // o livro fica sobre a mesa (tampo ~1,04-1,09 m)
        }
    }

    bool run() {
        // 1. BSP e salas (uma por folha)
        std::vector<Node> nodes;
        Node root; root.r.x0 = 1; root.r.z0 = 1; root.r.x1 = kN - 1; root.r.z1 = kN - 1;
        nodes.push_back(root);
        bspSplit(nodes, 0, rng, 0);
        std::vector<int> leaves;
        bspLeaves(nodes, 0, leaves);
        if (leaves.size() < 5) return false;
        for (int lf : leaves) {
            Room rm; rm.leaf = nodes[size_t(lf)].r;
            nodes[size_t(lf)].room = int(L.rooms.size());
            L.rooms.push_back(rm);
        }
        const int nr = int(L.rooms.size());
        bspConnect(nodes, 0, L.edges);

        // 2. salao = maior folha (precisa caber o desenho: 20 x 15)
        float bestA = 0.0f;
        for (int i = 0; i < nr; ++i) {
            const Rect& lf = L.rooms[size_t(i)].leaf;
            const bool fits = (lf.w() >= 20 && lf.h() >= 15) || (lf.w() >= 15 && lf.h() >= 20);
            const float a = float(lf.w() * lf.h());
            if (fits && a > bestA) { bestA = a; L.hall = i; }
        }
        if (L.hall < 0) return false;

        // 3. saida = sala de grau 1 mais distante do salao (no grafo); ligacao unica => a rampa so tem uma porta
        std::vector<int> deg(size_t(nr), 0), dist(size_t(nr), -1);
        for (const Edge& e : L.edges) { ++deg[size_t(e.a)]; ++deg[size_t(e.b)]; }
        {
            std::vector<int> q; q.push_back(L.hall); dist[size_t(L.hall)] = 0;
            for (size_t h = 0; h < q.size(); ++h)
                for (const Edge& e : L.edges) {
                    const int u = q[h];
                    const int v = e.a == u ? e.b : (e.b == u ? e.a : -1);
                    if (v >= 0 && dist[size_t(v)] < 0) { dist[size_t(v)] = dist[size_t(u)] + 1; q.push_back(v); }
                }
        }
        float bestD = -1.0f;
        for (int i = 0; i < nr; ++i) {
            if (i == L.hall || deg[size_t(i)] != 1 || dist[size_t(i)] < 2) continue;
            const Rect& a = L.rooms[size_t(i)].leaf; const Rect& b = L.rooms[size_t(L.hall)].leaf;
            const float dx = a.cx() - b.cx(), dz = a.cz() - b.cz();
            const float score = float(dist[size_t(i)]) * 1000.0f + std::sqrt(dx * dx + dz * dz);
            if (score > bestD) { bestD = score; L.exitRoom = i; }
        }
        if (L.exitRoom < 0) return false;

        // 4. laco extra opcional (nunca na saida)
        if (rng.chance(0.7f)) {
            for (int tries = 0; tries < 12; ++tries) {
                const int a = rng.range(0, nr - 1), b = rng.range(0, nr - 1);
                if (a == b || a == L.exitRoom || b == L.exitRoom || hasEdge(a, b)) continue;
                int d;
                if (!sepDir(L.rooms[size_t(a)].leaf, L.rooms[size_t(b)].leaf, d)) continue;
                Edge e; e.a = a; e.b = b;
                L.edges.push_back(e);
                break;
            }
        }
        if (!pickRitual(nr)) return false;   // v0.22.1: sala de rituais (hexagono, beco ao lado do salao das sombras)
        for (Edge& e : L.edges) {
            if (!sepDir(L.rooms[size_t(e.a)].leaf, L.rooms[size_t(e.b)].leaf, e.dA)) return false;
        }

        // 5. tipos, retangulos das salas e lado da parede das sombras
        L.rooms[size_t(L.hall)].type = kRHall;
        L.rooms[size_t(L.exitRoom)].type = kRExit;
        {   // lados do salao ja usados por corredores
            int used = 0;
            for (const Edge& e : L.edges) {
                if (e.a == L.hall) used |= 1 << e.dA;
                if (e.b == L.hall) used |= 1 << opposite(e.dA);
            }
            Room& hr = L.rooms[size_t(L.hall)];
            const Rect& lf = hr.leaf;
            const int hw = std::min(lf.w() - 4, 30), hh = std::min(lf.h() - 4, 22);
            hr.r.x0 = lf.x0 + (lf.w() - hw) / 2; hr.r.x1 = hr.r.x0 + hw;
            hr.r.z0 = lf.z0 + (lf.h() - hh) / 2; hr.r.z1 = hr.r.z0 + hh;
            hr.cut = 4;
            L.hallRect = hr.r;
            const bool longX = hw >= hh;
            int cand[4];   // prefere os lados curtos (a profundidade do salao fica no eixo longo)
            if (longX) { cand[0] = W; cand[1] = E; cand[2] = N; cand[3] = S; } else { cand[0] = N; cand[1] = S; cand[2] = W; cand[3] = E; }
            if (rng.chance(0.5f)) std::swap(cand[0], cand[1]);
            L.shadowDir = -1;
            for (int k = 0; k < 4 && L.shadowDir < 0; ++k) if (!(used & (1 << cand[k]))) L.shadowDir = cand[k];
            if (L.shadowDir < 0) return false;
            const bool sx = (L.shadowDir == W || L.shadowDir == E);
            const int depth = sx ? hw : hh, across = sx ? hh : hw;
            if (depth < 14 || across < 10) return false;
        }
        {   // saida: rampa de 6 x (<= 16, par), ponta baixa no lado que olha o vizinho; o topo e a superficie (v0.18)
            Room& xr = L.rooms[size_t(L.exitRoom)];
            int low = -1;
            for (const Edge& e : L.edges) {
                if (e.a == L.exitRoom) low = e.dA;
                if (e.b == L.exitRoom) low = opposite(e.dA);
            }
            if (low < 0) return false;
            L.exitLowDir = low;
            const Rect& lf = xr.leaf;
            const bool alongX = (low == E || low == W);
            int len = std::min((alongX ? lf.w() : lf.h()) - 4, 16);
            len &= ~1;   // comprimento par (alinha o buraco do terreno)
            if (len < 12) return false;
            const int across = alongX ? lf.h() : lf.w();
            const int c = (alongX ? lf.z0 : lf.x0) + rng.range(5, across - 5);
            if (alongX) {
                xr.r.z0 = c - 3; xr.r.z1 = c + 3;
                if (low == E) { xr.r.x1 = lf.x1 - 2; xr.r.x0 = xr.r.x1 - len; } else { xr.r.x0 = lf.x0 + 2; xr.r.x1 = xr.r.x0 + len; }
            } else {
                xr.r.x0 = c - 3; xr.r.x1 = c + 3;
                if (low == S) { xr.r.z1 = lf.z1 - 2; xr.r.z0 = xr.r.z1 - len; } else { xr.r.z0 = lf.z0 + 2; xr.r.z1 = xr.r.z0 + len; }
            }
            xr.cut = 0;
            L.exitRect = xr.r;
        }
        L.rooms[size_t(ritualRoom)].type = kRRitual;
        if (!setupRitualRect()) return false;
        for (int i = 0; i < nr; ++i) {   // camaras: retangulo aleatorio dentro da folha
            Room& rm = L.rooms[size_t(i)];
            if (rm.type != kRChamber) continue;
            const Rect& lf = rm.leaf;
            const int w = rng.range(9, lf.w() - 4), h = rng.range(9, lf.h() - 4);
            rm.r.x0 = lf.x0 + 2 + rng.range(0, lf.w() - 4 - w); rm.r.x1 = rm.r.x0 + w;
            rm.r.z0 = lf.z0 + 2 + rng.range(0, lf.h() - 4 - h); rm.r.z1 = rm.r.z0 + h;
            rm.cut = rng.range(2, 3);
        }

        // 6. sockets: cada ligacao tem um conector em cada sala, em lados opostos
        for (Edge& e : L.edges) {
            e.sa = allocSocket(L, e.a, e.dA);
            e.sb = allocSocket(L, e.b, opposite(e.dA));
            if (e.sa < 0 || e.sb < 0) return false;
            L.sockets[size_t(e.sa)].peer = e.sb;
            L.sockets[size_t(e.sb)].peer = e.sa;
            if (!socketsMatch(L.sockets[size_t(e.sa)], L.sockets[size_t(e.sb)])) return false;
        }

        // 7. reservas: ao redor da rampa e atras da parede das sombras (nenhum corredor estranho passa ali)
        auto reserve = [&](int x0, int z0, int x1, int z1, uint8_t v) {
            for (int z = std::max(z0, 0); z < std::min(z1, kN); ++z)
                for (int x = std::max(x0, 0); x < std::min(x1, kN); ++x) reserved[size_t(idx(x, z))] = v;
        };
        reserve(L.exitRect.x0 - 2, L.exitRect.z0 - 2, L.exitRect.x1 + 2, L.exitRect.z1 + 2, 1);
        {
            const Rect& r = L.hallRect;
            switch (L.shadowDir) {
                case W: reserve(r.x0 - 4, r.z0 - 1, r.x0, r.z1 + 1, 2); break;
                case E: reserve(r.x1, r.z0 - 1, r.x1 + 4, r.z1 + 1, 2); break;
                case N: reserve(r.x0 - 1, r.z0 - 4, r.x1 + 1, r.z0, 2); break;
                default: reserve(r.x0 - 1, r.z1, r.x1 + 1, r.z1 + 4, 2); break;
            }
        }

        // 8. escavacao: salas e depois corredores (so em rocha)
        for (const Room& rm : L.rooms) {
            if (rm.type == kRRitual) continue;   // o hexagono e escavado a parte (carveRitual)
            const uint8_t reg = rm.type == kRHall ? kRHall : (rm.type == kRExit ? kRExit : kRChamber);
            carveRect(L, rm.r, reg, rm.type == kRChamber ? kMatRock : kMatBlocks, rm.cut);
        }
        std::vector<std::pair<int, int>> cells;
        for (const Edge& e : L.edges) {
            pathCells(L.sockets[size_t(e.sa)], L.sockets[size_t(e.sb)], cells);
            const bool ownsExit = (e.a == L.exitRoom || e.b == L.exitRoom);
            const bool ownsRitual = (e.a == ritualRoom || e.b == ritualRoom);
            for (const auto& c : cells) {
                if (c.first < 1 || c.second < 1 || c.first > kN - 2 || c.second > kN - 2) return false;
                if (!ownsRitual) {   // corredor alheio nao pode tocar o hexagono (nao ha outra porta)
                    float du, dv; ritualLocal(L, float(c.first) + 0.5f, float(c.second) + 0.5f, du, dv);
                    if (inHexLocal(du, dv, L.rtA + 1.5f, kRitualTol)) return false;
                }
                const uint8_t rv = reserved[size_t(idx(c.first, c.second))];
                if (rv == 2) return false;
                if (rv == 1 && !ownsExit && L.cell[idx(c.first, c.second)] == kRock) return false;
                if (rv == 1 && !ownsExit && L.region[idx(c.first, c.second)] == kRExit) return false;
            }
            for (const auto& c : cells) {
                const int i = idx(c.first, c.second);
                if (L.cell[i] == kRock) { L.cell[i] = kFloor; L.region[i] = kRCorridor; L.mat[i] = kMatRock; }
            }
        }

        carveRitual();

        // 9. colunas nas camaras grandes (rocha de piso a teto), longe das portas
        for (int i = 0; i < nr; ++i) {
            const Room& rm = L.rooms[size_t(i)];
            if (rm.type != kRChamber || rm.r.w() < 11 || rm.r.h() < 11) continue;
            std::vector<std::pair<int, int>> placed;
            const int want = rng.range(0, 3);
            for (int t = 0; t < 10 && int(placed.size()) < want; ++t) {
                const int px = rng.range(rm.r.x0 + 3, rm.r.x1 - 5), pz = rng.range(rm.r.z0 + 3, rm.r.z1 - 5);
                bool bad = false;
                for (const Socket& s : L.sockets)
                    if (s.room == i && std::max(std::abs(s.x - px), std::abs(s.z - pz)) < 6) bad = true;
                for (const auto& q : placed) if (std::max(std::abs(q.first - px), std::abs(q.second - pz)) < 5) bad = true;
                if (bad) continue;
                placed.emplace_back(px, pz);
                for (int dz = 0; dz < 2; ++dz) for (int dx = 0; dx < 2; ++dx) L.cell[idx(px + dx, pz + dz)] = kRock;
            }
        }

        // 10. salao: parede das sombras, murete, fogueira e ponto de largada
        {
            const Rect& r = L.hallRect;
            const bool sx = (L.shadowDir == W || L.shadowDir == E);
            const int depthN = sx ? r.w() : r.h(), acrossN = sx ? r.h() : r.w();
            const float ac = float(acrossN - 1) * 0.5f;
            const int dPar = int(std::lround(0.42f * float(depthN))), dFire = int(std::lround(0.64f * float(depthN)));
            for (int z = r.z0; z < r.z1; ++z)
                for (int x = r.x0; x < r.x1; ++x) {
                    const int i = idx(x, z);
                    if (L.cell[i] != kFloor || L.region[i] != kRHall) continue;
                    int d, a;
                    switch (L.shadowDir) {
                        case W: d = x - r.x0; a = z - r.z0; break;
                        case E: d = r.x1 - 1 - x; a = z - r.z0; break;
                        case N: d = z - r.z0; a = x - r.x0; break;
                        default: d = r.z1 - 1 - z; a = x - r.x0; break;
                    }
                    if (d == dPar && std::fabs(float(a) - ac) <= 0.30f * float(acrossN)) { L.cell[i] = kBlock; L.top[i] = kBlockTop; }
                    if (d == dFire && a == int(std::floor(ac))) { L.cell[i] = kBlock; L.top[i] = kFireTop; L.fireX = float(x) + 0.5f; L.fireZ = float(z) + 0.5f; }
                }
            float sx0, sz0;
            hallPos(4.8f, 0.0f, sx0, sz0);
            L.spawnX = sx0; L.spawnZ = sz0;
            L.spawnYaw = yawFor(float(kDX[L.shadowDir]), float(kDZ[L.shadowDir]));
            hallPos(0.0f, 0.0f, L.swX, L.swZ);
            L.swNX = -float(kDX[L.shadowDir]); L.swNZ = -float(kDZ[L.shadowDir]);
            L.swFlat = float(acrossN - 2 * L.rooms[size_t(L.hall)].cut);
        }

        // 11. alturas (piso e teto continuos por vertice)
        buildHeights();

        // 12. saida: gatilho e abertura brilhante
        {
            const Rect& r = L.exitRect;
            const float ux = -float(kDX[L.exitLowDir]), uz = -float(kDZ[L.exitLowDir]);   // direcao de subida
            L.exitDX = ux; L.exitDZ = uz;
            float ex, ez;   // centro da parede do fundo (plano)
            switch (L.exitLowDir) {
                case E: ex = float(r.x0); ez = r.cz(); break;
                case W: ex = float(r.x1); ez = r.cz(); break;
                case S: ez = float(r.z0); ex = r.cx(); break;
                default: ez = float(r.z1); ex = r.cx(); break;
            }
            L.endX = ex; L.endZ = ez;
            L.endY = floorAt(L, ex - ux * 0.5f, ez - uz * 0.5f);
            L.exitX = ex - ux * 1.3f; L.exitZ = ez - uz * 1.3f;
        }
        return validate();
    }

    void buildHeights() {
        const uint32_t sd = L.seed;
        const Rect& xr = L.exitRect;
        const float rampLen = float((L.exitLowDir == E || L.exitLowDir == W) ? xr.w() : xr.h()) - 3.0f;
        auto ramp = [&](float x, float z) {
            if (x < float(xr.x0) - 0.01f || x > float(xr.x1) + 0.01f || z < float(xr.z0) - 0.01f || z > float(xr.z1) + 0.01f) return 0.0f;
            float along;   // distancia a partir da ponta baixa
            switch (L.exitLowDir) {
                case E: along = float(xr.x1) - x; break;
                case W: along = x - float(xr.x0); break;
                case S: along = float(xr.z1) - z; break;
                default: along = z - float(xr.z0); break;
            }
            return kRampRise * std::fmin(std::fmax(along / rampLen, 0.0f), 1.0f);
        };
        std::vector<uint8_t> open(size_t(kV) * kV, 0);
        for (int vz = 0; vz < kV; ++vz)
            for (int vx = 0; vx < kV; ++vx)
                for (int dz = -1; dz <= 0; ++dz)
                    for (int dx = -1; dx <= 0; ++dx) {
                        const int cx = vx + dx, cz = vz + dz;
                        if (inGrid(cx, cz) && L.cell[idx(cx, cz)] != kRock) open[size_t(vz * kV + vx)] = 1;
                    }
        std::vector<float> ct(size_t(kV) * kV, 0.0f);   // altura do teto acima do piso (alvo)
        std::vector<uint8_t> ritV(size_t(kV) * kV, 0);   // v0.22.1: vertices que tocam a sala de rituais
        for (int vz = 0; vz < kV; ++vz)
            for (int vx = 0; vx < kV; ++vx) {
                const float x = float(vx), z = float(vz);
                bool hall = false, rit = false;
                float want = 0.0f;
                for (int dz = -1; dz <= 0; ++dz)
                    for (int dx = -1; dx <= 0; ++dx) {
                        const int cx = vx + dx, cz = vz + dz;
                        if (!inGrid(cx, cz) || L.cell[idx(cx, cz)] == kRock) continue;
                        const uint8_t rg = L.region[idx(cx, cz)];
                        const float n = fbm2(x * 0.13f, z * 0.13f, sd + 31u);
                        float h;
                        if (rg == kRRitual) { h = kRitualH; rit = true; }
                        else if (rg == kRHall) { h = 5.6f + 2.4f * n; hall = true; }
                        else if (rg == kRChamber) h = 3.7f + 1.7f * n;
                        else if (rg == kRExit) h = 3.3f;
                        else h = 3.1f + 0.9f * n;
                        want = std::fmax(want, h);
                    }
                ct[size_t(vz * kV + vx)] = want;
                const bool inExit = x >= float(xr.x0) - 0.01f && x <= float(xr.x1) + 0.01f && z >= float(xr.z0) - 0.01f && z <= float(xr.z1) + 0.01f;
                const float amp = (inExit || rit) ? 0.0f : (hall ? 0.05f : 0.14f);
                if (rit) ritV[size_t(vz * kV + vx)] = 1;   // rampa lisa: o topo encosta exato no plano da superficie
                L.fv[vz * kV + vx] = amp * (fbm2(x * 0.17f, z * 0.17f, sd + 9u) - 0.5f) * 2.0f + ramp(x, z);
            }
        for (int pass = 0; pass < 2; ++pass) {   // suaviza o teto entre salas e corredores (so entre vertices abertos)
            std::vector<float> src = ct;
            for (int vz = 0; vz < kV; ++vz)
                for (int vx = 0; vx < kV; ++vx) {
                    if (!open[size_t(vz * kV + vx)]) continue;
                    float sum = 0.0f; int cnt = 0;
                    for (int dz = -1; dz <= 1; ++dz)
                        for (int dx = -1; dx <= 1; ++dx) {
                            const int ax = vx + dx, az = vz + dz;
                            if (ax < 0 || az < 0 || ax >= kV || az >= kV || !open[size_t(az * kV + ax)]) continue;
                            sum += src[size_t(az * kV + ax)]; ++cnt;
                        }
                    ct[size_t(vz * kV + vx)] = sum / float(cnt);
                }
        }
        for (int i = 0; i < kV * kV; ++i) L.cv[i] = L.fv[i] + std::fmax(ct[size_t(i)], 2.8f);
        for (int vz = 0; vz < kV; ++vz)   // sala de rituais: teto plano (menos na linha da porta, que segue o tunel)
            for (int vx = 0; vx < kV; ++vx) {
                if (!ritV[size_t(vz * kV + vx)]) continue;
                bool cor = false;
                for (int dz = -1; dz <= 0; ++dz) for (int dx = -1; dx <= 0; ++dx) {
                    const int cx = vx + dx, cz = vz + dz;
                    if (inGrid(cx, cz) && L.cell[idx(cx, cz)] == kFloor && L.region[idx(cx, cz)] == kRCorridor) cor = true;
                }
                if (!cor) L.cv[vz * kV + vx] = L.fv[vz * kV + vx] + kRitualH;
            }
        // v0.18: a rampa de saida sobe ate a superficie. Dentro do retangulo da saida o teto nunca passa do plano da superficie
        // (L.surfY): onde o piso esta a menos de ~3,3 m dele, o trecho fica a CEU ABERTO (vala) e as paredes terminam rente ao chao da floresta.
        L.surfY = kRampRise;
        for (int vz = xr.z0; vz <= xr.z1; ++vz)
            for (int vx = xr.x0; vx <= xr.x1; ++vx) {
                float& c = L.cv[vz * kV + vx];
                if (c > L.surfY) c = L.surfY;
            }
    }

    bool validate() {
        // todas as salas e a saida alcancaveis a partir da largada, andando so em piso (4 vizinhos)
        const int sx = int(std::floor(L.spawnX)), sz = int(std::floor(L.spawnZ));
        if (L.cell[idx(sx, sz)] != kFloor) return false;
        std::vector<uint8_t> seen(size_t(kN) * kN, 0);
        std::vector<int> q; q.push_back(idx(sx, sz)); seen[size_t(idx(sx, sz))] = 1;
        for (size_t h = 0; h < q.size(); ++h) {
            const int c = q[h], cx = c % kN, cz = c / kN;
            for (int d = 0; d < 4; ++d) {
                const int nx = cx + kDX[d], nz = cz + kDZ[d];
                if (!inGrid(nx, nz) || seen[size_t(idx(nx, nz))] || L.cell[idx(nx, nz)] != kFloor) continue;
                seen[size_t(idx(nx, nz))] = 1; q.push_back(idx(nx, nz));
            }
        }
        for (const Socket& s : L.sockets) if (!seen[size_t(idx(s.x, s.z))]) return false;
        if (L.hasRitual && !seen[size_t(idx(int(std::floor(L.rtX)), int(std::floor(L.rtZ))))]) return false;
        const int ex = int(std::floor(L.exitX)), ez = int(std::floor(L.exitZ));
        if (!seen[size_t(idx(ex, ez))]) return false;
        const float dx = L.exitX - L.spawnX, dz = L.exitZ - L.spawnZ;
        if (std::sqrt(dx * dx + dz * dz) < 28.0f) return false;      // saida longe da largada
        if (L.cell[idx(int(L.fireX), int(L.fireZ))] != kBlock) return false;
        // paredes da borda sempre rocha
        for (int i = 0; i < kN; ++i)
            if (L.cell[idx(i, 0)] || L.cell[idx(i, kN - 1)] || L.cell[idx(0, i)] || L.cell[idx(kN - 1, i)]) return false;
        return true;
    }
};

// v0.20.0: BRASEIROS acesos (braseiro.obj) pelas salas (um por sala, menos a de saida e a das sombras), distantes entre si (>= 8 m) e da fogueira;
// so em salas largas: as 5 celulas vizinhas fora do lado da parede tem de ser piso (nunca fecha corredor nem porta). (x, z) = centro; y = piso.
// A sala das sombras (salao) tem so o braseiro grande sobre a base de pedra da antiga fogueira, e uma tocha apagada no chao (pickX/pickZ).
constexpr float kBrazScale = 0.90f, kBrazRadius = 0.40f;     // modelo de 1,1 m x 0,96 m (braseiro.obj) reduzido
constexpr float kBigBrazScale = 1.30f, kBigBrazRadius = 0.58f;   // braseiro grande da sala das sombras (sobre a base de kFireTop)
inline void torchTip(const WallTorch& t, float& x, float& y, float& z) {   // chama do braseiro pequeno, local da caverna
    x = t.x; z = t.z; y = t.y + 0.96f * kBrazScale - 0.05f;   // v0.21.6: chama afundada na bacia (a de 0.21.5 ainda flutuava)
}
inline void placeWallTorches(Layout& L) {
    L.torches.clear();
    Rng rng(uint64_t(L.seed) ^ 0x70C4C0DEull);
    auto farEnough = [&](float x, float z, float d) {
        for (const WallTorch& t : L.torches) { const float dx = t.x - x, dz = t.z - z; if (dx * dx + dz * dz < d * d) return false; }
        return true;
    };
    auto tryCell = [&](int x, int z, float minD) -> bool {
        if (!inGrid(x, z) || L.cell[idx(x, z)] != kFloor || L.region[idx(x, z)] != kRChamber) return false;
        static const int dx4[4] = {1, -1, 0, 0}, dz4[4] = {0, 0, 1, -1};
        int wallDir = -1, walls = 0;
        for (int d = 0; d < 4; ++d) if (solidCell(L, x + dx4[d], z + dz4[d])) { ++walls; wallDir = d; }
        if (walls != 1) return false;
        for (int j = -1; j <= 1; ++j)   // 5 vizinhas livres (fora do lado da parede)
            for (int i = -1; i <= 1; ++i) {
                if ((i == 0 && j == 0) || (i * dx4[wallDir] + j * dz4[wallDir]) > 0) continue;
                if (solidCell(L, x + i, z + j)) return false;
            }
        const float cx = float(x) + 0.5f, cz = float(z) + 0.5f;
        if (floorAt(L, cx, cz) + 2.4f > ceilAt(L, cx, cz)) return false;
        const float fx = cx - L.fireX, fz = cz - L.fireZ;
        if (fx * fx + fz * fz < 36.0f) return false;
        const float sx = cx - L.spawnX, sz = cz - L.spawnZ;
        if (sx * sx + sz * sz < 16.0f) return false;
        if (!farEnough(cx, cz, minD)) return false;
        const float px = cx - float(dx4[wallDir]) * 0.05f, pz = cz - float(dz4[wallDir]) * 0.05f;   // v0.21.5: um palmo da parede (antes a base de ~1 m entrava na pedra)
        L.torches.push_back({px, floorAt(L, px, pz), pz, -float(dx4[wallDir]), -float(dz4[wallDir])});
        return true;
    };
    for (int ri = 0; ri < int(L.rooms.size()); ++ri) {   // um por sala (dois no salao)
        const Room& R = L.rooms[size_t(ri)];
        if (R.type == kRExit || R.type == kRRitual || ri == L.hall) continue;
        for (int rep = 0; rep < 1; ++rep)
            for (int a = 0; a < 120; ++a)
                if (tryCell(rng.range(R.r.x0, R.r.x1 - 1), rng.range(R.r.z0, R.r.z1 - 1), 8.0f)) break;
    }
    for (int a = 0; a < 800 && L.torches.size() < 10; ++a) tryCell(rng.range(1, kN - 2), rng.range(1, kN - 2), 9.0f);
    if (L.hasRitual) {   // v0.22.1: 4 braseiros nos vertices do fundo do hexagono (30, 90, 270 e 330 graus), 1,15 m para dentro
        const float R = L.rtA / 0.8660254f;
        for (int k = 0; k < 4; ++k) {
            static const float kAng[4] = {30.0f, 90.0f, 270.0f, 330.0f};
            const float ang = kAng[k] * 0.0174532925f, nu = std::cos(ang), nv = std::sin(ang);
            float x, z; ritualWorld(L, (R - 1.15f) * nu, (R - 1.15f) * nv, x, z);
            float dx, dz; ritualWorld(L, -nu, -nv, dx, dz);   // normal para dentro (posicao relativa ao centro)
            L.torches.push_back({x, floorAt(L, x, z), z, dx - L.rtX, dz - L.rtZ});
        }
    }
    // tocha apagada da sala das sombras: no piso do salao, a 3,5-6,5 m da fogueira, longe de paredes
    L.pickX = L.pickZ = -1.0f;
    if (L.hall >= 0) {
        const Rect& R = L.rooms[size_t(L.hall)].r;
        for (int a = 0; a < 400 && L.pickX < 0.0f; ++a) {
            const int x = rng.range(R.x0, R.x1 - 1), z = rng.range(R.z0, R.z1 - 1);
            if (!inGrid(x, z) || L.cell[idx(x, z)] != kFloor) continue;
            bool open = true;
            for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) if (solidCell(L, x + i, z + j)) open = false;
            const float dx = float(x) + 0.5f - L.fireX, dz = float(z) + 0.5f - L.fireZ, d = std::sqrt(dx * dx + dz * dz);
            if (open && d > 3.5f && d < 6.5f) { L.pickX = float(x) + 0.5f; L.pickZ = float(z) + 0.5f; }
        }
        if (L.pickX < 0.0f) { L.pickX = L.fireX; L.pickZ = L.fireZ + 3.0f; }
    }
}

// Gera a caverna da semente. Ate 64 tentativas (cada uma e deterministica); false so se todas falharem.
inline bool generate(Layout& L, uint32_t seed) {
    for (int attempt = 0; attempt < 64; ++attempt) {
        L = Layout();
        L.seed = seed;
        L.attempt = attempt;
        Gen g(L, seed, attempt);
        if (g.run()) { L.ok = true; placeWallTorches(L); return true; }
    }
    L = Layout();
    return false;
}

// ================================================================== malha
struct Vtx { float p[3], n[3], uv[2], c[3]; };
struct Mesh {
    std::vector<Vtx> v[2];      // por material (kMatRock, kMatBlocks): 3 vertices por triangulo
    std::vector<float> sil;     // silhuetas da parede das sombras: triangulos (x, y, z) x 3
};

struct Light { float x, y, z, r, g, b, range, k; };

// 2D: o raio (x0,z0)->(x1,z1) chega sem cruzar rocha? (ignora o fim: o alvo fica na superficie)
inline bool visible2D(const Layout& L, float x0, float z0, float x1, float z1) {
    const float dx = x1 - x0, dz = z1 - z0, len = std::sqrt(dx * dx + dz * dz);
    const int steps = int(len / 0.4f);
    for (int i = 1; i < steps; ++i) {
        const float t = float(i) / float(steps);
        const int cx = int(std::floor(x0 + dx * t)), cz = int(std::floor(z0 + dz * t));
        if (!inGrid(cx, cz) || L.cell[idx(cx, cz)] == kRock) return false;
    }
    return true;
}


// v0.22.2: SOMBRAS ASSADAS dos itens da sala de rituais. A luz assada (vertices da malha, corpos e itens) agora sabe que o altar, a mesa e a estatua
// existem: o raio luz -> ponto que atravessa o volume de um item deixa o ponto na sombra (penumbra: teste com o volume "engordado" 0,3 m), e o
// piso encostado neles recebe oclusao de contato. 'skip' = o proprio item (para a luz que chega nele mesmo).
inline float propOcclusion(const Layout& L, float lx, float ly, float lz, float px, float py, float pz, int skip = -1) {
    if (L.props.empty()) return 0.0f;
    float occ = 0.0f;
    const float dx = px - lx, dz = pz - lz, dy = py - ly, len2 = dx * dx + dz * dz;
    for (int i = 0; i < int(L.props.size()); ++i) {
        const RitualProp& p = L.props[size_t(i)];
        if (i == skip || p.kind > 2) continue;
        const float R = 1.35f * p.scale + 0.4f;
        float t = len2 > 1e-6f ? ((p.x - lx) * dx + (p.z - lz) * dz) / len2 : 0.0f;
        t = std::fmin(1.0f, std::fmax(0.0f, t));
        const float cx = lx + dx * t - p.x, cz = lz + dz * t - p.z;
        if (cx * cx + cz * cz > R * R) continue;
        const float fy = floorAt(L, p.x, p.z), len = std::sqrt(len2 + dy * dy);
        const int steps = int(len / 0.18f) + 2;
        float o = 0.0f;
        for (int k = 1; k < steps; ++k) {
            const float u = float(k) / float(steps);
            const float x = lx + dx * u, y = ly + dy * u, z = lz + dz * u;
            if (propContains(p, fy, x, y, z, 0.0f)) { o = 1.0f; break; }
            if (o < 0.45f && propContains(p, fy, x, y, z, 0.30f)) o = 0.45f;
        }
        occ = std::fmax(occ, o);
    }
    return occ;
}
// Oclusao de contato no piso/parede junto dos itens (1 = livre, menor = mais escuro)
inline float propContactAO(const Layout& L, float x, float y, float z, int skip = -1) {
    float ao = 1.0f;
    for (int i = 0; i < int(L.props.size()); ++i) {
        const RitualProp& p = L.props[size_t(i)];
        if (i == skip || p.kind > 2) continue;
        const float R = 1.35f * p.scale + 1.0f, dx = x - p.x, dz = z - p.z;
        if (dx * dx + dz * dz > R * R) continue;
        const float fy = floorAt(L, p.x, p.z);
        if (propContains(p, fy, x, std::fmin(y, fy + 0.4f * p.scale), z, 0.18f * p.scale)) ao = std::fmin(ao, 0.55f);
        else if (propContains(p, fy, x, std::fmin(y, fy + 0.4f * p.scale), z, 0.55f * p.scale)) ao = std::fmin(ao, 0.78f);
        else if (propContains(p, fy, x, std::fmin(y, fy + 0.4f * p.scale), z, 1.0f * p.scale)) ao = std::fmin(ao, 0.92f);
    }
    return ao;
}

// Luzes assadas: a fogueira e a luz do dia na abertura da rampa.
inline std::vector<Light> makeLights(const Layout& L) {
    std::vector<Light> v;
    v.push_back({L.fireX, 2.30f, L.fireZ, 1.00f, 0.52f, 0.20f, 32.0f, 7.5f});   // v0.20.0: chama do braseiro grande (mais alta)
    v.push_back({L.endX - L.exitDX * 0.8f, L.endY + 1.6f, L.endZ - L.exitDZ * 0.8f, 0.50f, 0.56f, 0.65f, 18.0f, 4.5f});   // v0.18.3: mais fraca (a vala agora tem teto; antes saturava em branco)
    {   // v0.18: ceu aberto sobre a vala: luz larga no meio da rampa, acima do plano da superficie (escalada pela luz do dia em main.cpp)
        const Rect& r = L.exitRect;
        v.push_back({0.5f * float(r.x0 + r.x1), L.surfY + 2.5f, 0.5f * float(r.z0 + r.z1), 0.34f, 0.39f, 0.48f, 24.0f, 8.0f});
    }
    for (const WallTorch& t : L.torches) {   // v0.20.0: luz na chama de cada braseiro
        float x, y, z; torchTip(t, x, y, z);
        v.push_back({x, y + 0.10f, z, 1.00f, 0.60f, 0.24f, 16.0f, 3.4f});
    }
    return v;
}

// Luz assada num ponto (sem normal): para os corpos (jogador), que nao fazem parte da malha.
inline void lightAt(const Layout& L, float x, float y, float z, float out[3]) {
    float c[3] = {0.070f, 0.076f, 0.092f};
    for (const Light& l : makeLights(L)) {
        const float dx = l.x - x, dy = l.y - y, dz = l.z - z;
        const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (d > l.range) continue;
        const float q = d / l.k;
        const float att = (1.0f / (1.0f + q * q)) * (1.0f - sstep(l.range * 0.55f, l.range, d));
        if (att < 0.003f || !visible2D(L, l.x, l.z, x, z)) continue;
        const float sh = L.hasRitual ? 1.0f - 0.85f * propOcclusion(L, l.x, l.y, l.z, x, y, z) : 1.0f;   // v0.22.2: sombra dos itens
        c[0] += l.r * att * sh; c[1] += l.g * att * sh; c[2] += l.b * att * sh;
    }
    for (int i = 0; i < 3; ++i) out[i] = std::fmin(c[i], 1.0f);
}

struct Builder {
    const Layout& L;
    Mesh& M;
    std::vector<Light> lights;
    std::vector<float> dnx, dnz;       // soma das normais (para dentro da rocha) das paredes que tocam o vertice
    std::vector<uint8_t> flatV;        // vertice encostado em parede plana (nao desloca)
    const uint8_t* skyHole = nullptr;  // v0.18.1: celulas (kN x kN) sob o buraco do terreno (sem teto); fora dele uma tampa fica logo abaixo do chao

    bool ritualMode = false;   // v0.22.1: geometria propria da sala de rituais: luzes dentro do hexagono sempre enxergam as paredes
    bool ritualLight(const Light& l) const { float du, dv; ritualLocal(L, l.x, l.z, du, dv); return inHexLocal(du, dv, L.rtA + 0.2f, 0.0f); }
    Builder(const Layout& l, Mesh& m) : L(l), M(m), dnx(size_t(kV) * kV, 0.0f), dnz(size_t(kV) * kV, 0.0f), flatV(size_t(kV) * kV, 0) {}

    static float len3(const float* a) { return std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); }

    void shade(const float* p, const float* n, float ao, float* out) const {
        float c[3] = {0.070f, 0.076f, 0.092f};
        // ponto alvo da visibilidade: um pouco para o lado aberto
        float tx = p[0], tz = p[2];
        const float hl = std::sqrt(n[0] * n[0] + n[2] * n[2]);
        if (hl > 0.5f) { tx += n[0] / hl * 0.45f; tz += n[2] / hl * 0.45f; }
        else {   // piso/teto: para o centro das celulas abertas em volta do vertice
            const int vx = int(std::lround(p[0])), vz = int(std::lround(p[2]));
            float sx = 0, sz = 0; int cnt = 0;
            for (int dz = -1; dz <= 0; ++dz) for (int dx = -1; dx <= 0; ++dx)
                if (!solidCell(L, vx + dx, vz + dz)) { sx += float(vx + dx) + 0.5f; sz += float(vz + dz) + 0.5f; ++cnt; }
            if (cnt) { const float mx = sx / float(cnt) - p[0], mz = sz / float(cnt) - p[2], m = std::sqrt(mx * mx + mz * mz); if (m > 1e-4f) { const float s = std::fmin(0.3f, m) / m; tx += mx * s; tz += mz * s; } }
        }
        for (const Light& l : lights) {
            const float dx = l.x - p[0], dy = l.y - p[1], dz = l.z - p[2];
            const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (d > l.range || d < 1e-4f) continue;
            const float ndl = (n[0] * dx + n[1] * dy + n[2] * dz) / d;
            const float wrap = std::fmin(std::fmax(ndl * 0.75f + 0.25f, 0.0f), 1.0f);
            if (wrap <= 0.0f) continue;
            const float q = d / l.k;
            const float att = (1.0f / (1.0f + q * q)) * (1.0f - sstep(l.range * 0.55f, l.range, d));
            if (att < 0.003f) continue;
            if (!(ritualMode && ritualLight(l)) && !visible2D(L, l.x, l.z, tx, tz)) continue;
            float k = wrap * att;
            if (L.hasRitual) k *= 1.0f - 0.85f * propOcclusion(L, l.x, l.y, l.z, p[0] + n[0] * 0.06f, p[1] + n[1] * 0.06f, p[2] + n[2] * 0.06f);   // v0.22.2: sombra assada dos itens
            c[0] += l.r * k; c[1] += l.g * k; c[2] += l.b * k;
        }
        if (L.hasRitual) ao *= propContactAO(L, p[0], p[1], p[2]);   // v0.22.2: oclusao de contato junto dos itens
        for (int i = 0; i < 3; ++i) out[i] = std::fmin(c[i] * ao, 1.0f);
    }

    void tri(int mat, const float (*P)[3], const float (*UV)[2], const float* ao, const float* n) {
        for (int i = 0; i < 3; ++i) {
            Vtx v;
            for (int k = 0; k < 3; ++k) { v.p[k] = P[i][k]; v.n[k] = n[k]; }
            v.uv[0] = UV[i][0]; v.uv[1] = UV[i][1];
            shade(v.p, v.n, ao[i], v.c);
            M.v[mat].push_back(v);
        }
    }

    // quad P0..P3 (em volta), normal orientada para 'hint'
    void quad(int mat, const float (*P)[3], const float (*UV)[2], const float* ao, const float* hint) {
        float a[3], b[3], n[3];
        for (int k = 0; k < 3; ++k) { a[k] = P[1][k] - P[0][k]; b[k] = P[3][k] - P[0][k]; }
        n[0] = a[1] * b[2] - a[2] * b[1]; n[1] = a[2] * b[0] - a[0] * b[2]; n[2] = a[0] * b[1] - a[1] * b[0];
        float l = len3(n);
        if (l < 1e-8f) { n[0] = hint[0]; n[1] = hint[1]; n[2] = hint[2]; l = 1.0f; }
        for (int k = 0; k < 3; ++k) n[k] /= l;
        if (n[0] * hint[0] + n[1] * hint[1] + n[2] * hint[2] < 0.0f) for (int k = 0; k < 3; ++k) n[k] = -n[k];
        const float (*P1)[3] = P;
        const float T0[3][3] = {{P1[0][0], P1[0][1], P1[0][2]}, {P1[1][0], P1[1][1], P1[1][2]}, {P1[2][0], P1[2][1], P1[2][2]}};
        const float U0[3][2] = {{UV[0][0], UV[0][1]}, {UV[1][0], UV[1][1]}, {UV[2][0], UV[2][1]}};
        const float A0[3] = {ao[0], ao[1], ao[2]};
        tri(mat, T0, U0, A0, n);
        const float T1[3][3] = {{P1[0][0], P1[0][1], P1[0][2]}, {P1[2][0], P1[2][1], P1[2][2]}, {P1[3][0], P1[3][1], P1[3][2]}};
        const float U1[3][2] = {{UV[0][0], UV[0][1]}, {UV[2][0], UV[2][1]}, {UV[3][0], UV[3][1]}};
        const float A1[3] = {ao[0], ao[2], ao[3]};
        tri(mat, T1, U1, A1, n);
    }

    int rockAround(int vx, int vz) const {
        int c = 0;
        for (int dz = -1; dz <= 0; ++dz) for (int dx = -1; dx <= 0; ++dx) if (solidCell(L, vx + dx, vz + dz) && !(inGrid(vx + dx, vz + dz) && L.cell[idx(vx + dx, vz + dz)] == kBlock)) ++c;
        return c;
    }

    int wallMat(int cx, int cz, int d) const {
        const uint8_t rg = L.region[idx(cx, cz)];
        if (rg == kRExit) return kMatBlocks;
        if (rg == kRHall && d == L.shadowDir) return kMatBlocks;
        return kMatRock;
    }

    // v0.18.3: a vala (celulas de skyHole) ganha um teto em ARCO (meia elipse: largura da vala x kArchH sobre surfY), igual ao teto de pedra que
    // main.cpp desenha por fora; na parede do fundo (onde o tunel comeca) uma face de blocos fecha o espaco entre o teto do tunel e o arco.
    static constexpr float kArchH = 4.0f;
    bool archOn = false;
    float archCx = 0, archCz = 0, archHw = 1;
    int archUx = 0, archUz = 1;
    void computeArch() {
        archOn = false;
        if (!skyHole) return;
        int x0 = kN, x1 = -1, z0 = kN, z1 = -1;
        for (int cz = 0; cz < kN; ++cz)
            for (int cx = 0; cx < kN; ++cx)
                if (skyHole[idx(cx, cz)]) { x0 = std::min(x0, cx); x1 = std::max(x1, cx); z0 = std::min(z0, cz); z1 = std::max(z1, cz); }
        if (x1 < x0) return;
        archOn = true;
        archUx = int(std::lround(L.exitDX)); archUz = int(std::lround(L.exitDZ));
        archCx = 0.5f * float(x0 + x1 + 1); archCz = 0.5f * float(z0 + z1 + 1);
        archHw = archUx != 0 ? 0.5f * float(z1 + 1 - z0) : 0.5f * float(x1 + 1 - x0);
    }
    float archY(float x, float z) const {
        const float lat = -(x - archCx) * float(archUz) + (z - archCz) * float(archUx);
        const float q = std::fmin(std::fabs(lat) / archHw, 1.0f);
        return L.surfY - 0.3f + (kArchH + 0.3f) * std::sqrt(1.0f - q * q);   // nasce 0,3 m dentro da parede: sem fresta no encontro
    }
    // comprimento de arco (m) do centro ate a lateral `lat` (assinado): as texturas do arco nao esticam nas laterais
    float archS(float lat) const {
        const float sg = lat < 0 ? -1.0f : 1.0f;
        const float a = std::fabs(lat);
        float s = 0.0f, prev = kArchH * 1.0f;
        for (float t = 0.05f; t < a + 0.0001f; t += 0.05f) {
            const float q = std::fmin(t / archHw, 1.0f), y = kArchH * std::sqrt(1.0f - q * q);
            s += std::sqrt(0.0025f + (y - prev) * (y - prev));
            prev = y;
        }
        return sg * s;
    }
    void archUVf(float x, float z, float* uv) const {
        const float lat = -(x - archCx) * float(archUz) + (z - archCz) * float(archUx);
        uv[0] = (x * float(archUx) + z * float(archUz)) / kTile;
        uv[1] = archS(lat) / kTile;
    }
    void archCell(int cx, int cz) {
        const float up[3] = {0, 1, 0}, down[3] = {0, -1, 0};
        (void)up;
        for (int sz = 0; sz < 2; ++sz)
            for (int sx = 0; sx < 2; ++sx) {
                const float x0 = float(cx) + 0.5f * float(sx), x1 = x0 + 0.5f, z0 = float(cz) + 0.5f * float(sz), z1 = z0 + 0.5f;
                const float P[4][3] = {{x0, archY(x0, z0), z0}, {x0, archY(x0, z1), z1}, {x1, archY(x1, z1), z1}, {x1, archY(x1, z0), z0}};
                float UV[4][2];
                archUVf(x0, z0, UV[0]); archUVf(x0, z1, UV[1]); archUVf(x1, z1, UV[2]); archUVf(x1, z0, UV[3]);
                const float ao[4] = {0.92f, 0.92f, 0.92f, 0.92f};
                quad(kMatRock, P, UV, ao, down);
            }
        // parede do fundo: vizinho "para tras" fora do buraco
        const int nx = cx - archUx, nz = cz - archUz;
        if (inGrid(nx, nz) && skyHole[idx(nx, nz)]) return;
        const float ex = archUx != 0 ? float(archUx > 0 ? cx : cx + 1) : 0.0f, ez = archUz != 0 ? float(archUz > 0 ? cz : cz + 1) : 0.0f;
        for (int s2 = 0; s2 < 2; ++s2) {
            float xa, za, xb, zb;
            if (archUz != 0) { xa = float(cx) + 0.5f * float(s2); xb = xa + 0.5f; za = zb = ez; }
            else             { za = float(cz) + 0.5f * float(s2); zb = za + 0.5f; xa = xb = ex; }
            const float ya = archY(xa, za), yb = archY(xb, zb);
            if (ya < L.surfY - 0.25f && yb < L.surfY - 0.25f) continue;
            const float yb0 = L.surfY - 0.35f;   // desce abaixo do teto do tunel: sem fresta com a tampa
            const float P[4][3] = {{xa, yb0, za}, {xb, yb0, zb}, {xb, yb, zb}, {xa, ya, za}};
            const float al = archUz != 0 ? 1.0f : 0.0f;
            const float UV[4][2] = {{(al ? xa : za) / kTile, L.surfY / kTile}, {(al ? xb : zb) / kTile, L.surfY / kTile}, {(al ? xb : zb) / kTile, yb / kTile}, {(al ? xa : za) / kTile, ya / kTile}};
            const float ao[4] = {0.85f, 0.85f, 0.85f, 0.85f};
            const float hint[3] = {float(archUx), 0.0f, float(archUz)};
            quad(kMatBlocks, P, UV, ao, hint);
        }
    }

    void build() {
        computeArch();
        // luzes assadas: a fogueira e a luz do dia na abertura da rampa
        lights = makeLights(L);

        // normais medias das paredes (deslocamento organico das paredes de rocha)
        for (int cz = 0; cz < kN; ++cz)
            for (int cx = 0; cx < kN; ++cx) {
                if (L.cell[idx(cx, cz)] == kRock || L.region[idx(cx, cz)] == kRRitual) continue;
                for (int d = 0; d < 4; ++d) {
                    if (!solidCell(L, cx + kDX[d], cz + kDZ[d]) || (inGrid(cx + kDX[d], cz + kDZ[d]) && L.cell[idx(cx + kDX[d], cz + kDZ[d])] == kBlock)) continue;
                    int va[2][2];
                    wallVerts(cx, cz, d, va);
                    for (int k = 0; k < 2; ++k) {
                        const size_t vi = size_t(va[k][1] * kV + va[k][0]);
                        dnx[vi] += float(kDX[d]); dnz[vi] += float(kDZ[d]);
                        if (wallMat(cx, cz, d) == kMatBlocks) flatV[vi] = 1;
                    }
                }
            }

        const float tile = kTile;
        for (int cz = 0; cz < kN; ++cz)
            for (int cx = 0; cx < kN; ++cx) {
                const uint8_t ck = L.cell[idx(cx, cz)];
                if (ck == kRock || L.region[idx(cx, cz)] == kRRitual) continue;
                const int m = L.mat[idx(cx, cz)];
                const float x0 = float(cx), x1 = float(cx + 1), z0 = float(cz), z1 = float(cz + 1);
                const float f00 = L.fv[cz * kV + cx], f10 = L.fv[cz * kV + cx + 1], f01 = L.fv[(cz + 1) * kV + cx], f11 = L.fv[(cz + 1) * kV + cx + 1];
                const float c00 = L.cv[cz * kV + cx], c10 = L.cv[cz * kV + cx + 1], c01 = L.cv[(cz + 1) * kV + cx], c11 = L.cv[(cz + 1) * kV + cx + 1];
                const float up[3] = {0, 1, 0}, down[3] = {0, -1, 0};
                const float uvq[4][2] = {{x0 / tile, z0 / tile}, {x1 / tile, z0 / tile}, {x1 / tile, z1 / tile}, {x0 / tile, z1 / tile}};
                const float aoF[4] = {1.0f - 0.10f * float(rockAround(cx, cz)), 1.0f - 0.10f * float(rockAround(cx + 1, cz)),
                                      1.0f - 0.10f * float(rockAround(cx + 1, cz + 1)), 1.0f - 0.10f * float(rockAround(cx, cz + 1))};
                if (ck == kFloor) {
                    const float P[4][3] = {{x0, f00, z0}, {x1, f10, z0}, {x1, f11, z1}, {x0, f01, z1}};
                    quad(m, P, uvq, aoF, up);
                } else {   // bloco (murete / fogueira): topo + 4 lados ate o piso
                    const float ty = std::fmax(std::fmax(f00, f10), std::fmax(f01, f11)) + L.top[idx(cx, cz)];
                    const float P[4][3] = {{x0, ty, z0}, {x1, ty, z0}, {x1, ty, z1}, {x0, ty, z1}};
                    const float ao1[4] = {1, 1, 1, 1};
                    quad(kMatBlocks, P, uvq, ao1, up);
                    for (int d = 0; d < 4; ++d) {
                        if (solidCell(L, cx + kDX[d], cz + kDZ[d])) continue;
                        int va[2][2];
                        wallVerts(cx, cz, d, va);
                        const float ax = float(va[0][0]), az = float(va[0][1]), bx = float(va[1][0]), bz = float(va[1][1]);
                        const float fa = L.fv[va[0][1] * kV + va[0][0]], fb = L.fv[va[1][1] * kV + va[1][0]];
                        const float Q[4][3] = {{ax, fa, az}, {bx, fb, bz}, {bx, ty, bz}, {ax, ty, az}};
                        const float along0 = (d == N || d == S) ? ax : az, along1 = (d == N || d == S) ? bx : bz;
                        const float UVw[4][2] = {{along0 / tile, fa / tile}, {along1 / tile, fb / tile}, {along1 / tile, ty / tile}, {along0 / tile, ty / tile}};
                        const float hint[3] = {float(kDX[d]), 0.0f, float(kDZ[d])};
                        const float aow[4] = {0.8f, 0.8f, 1.0f, 1.0f};
                        quad(kMatBlocks, Q, UVw, aow, hint);
                    }
                }
                const float Pc[4][3] = {{x0, c00, z0}, {x0, c01, z1}, {x1, c11, z1}, {x1, c10, z0}};
                const float uvc[4][2] = {{x0 / tile, z0 / tile}, {x0 / tile, z1 / tile}, {x1 / tile, z1 / tile}, {x1 / tile, z0 / tile}};
                const float aoC[4] = {1.0f - 0.14f * float(rockAround(cx, cz)), 1.0f - 0.14f * float(rockAround(cx, cz + 1)),
                                      1.0f - 0.14f * float(rockAround(cx + 1, cz + 1)), 1.0f - 0.14f * float(rockAround(cx + 1, cz))};
                const bool openSky = std::fmin(std::fmin(c00, c10), std::fmin(c01, c11)) >= L.surfY - 0.001f && L.region[idx(cx, cz)] == kRExit;
                const bool inHole = openSky && (!skyHole || skyHole[idx(cx, cz)]);
                if (inHole && archOn) archCell(cx, cz);   // v0.18.3: teto em arco sobre a vala
                if (!inHole) {   // teto de rocha; celula a ceu aberto coberta pelo terreno ganha uma tampa 4 cm abaixo dele
                    float Pt[4][3];
                    for (int k = 0; k < 4; ++k) { Pt[k][0] = Pc[k][0]; Pt[k][1] = Pc[k][1] - (openSky ? 0.04f : 0.0f); Pt[k][2] = Pc[k][2]; }
                    quad(kMatRock, Pt, uvc, aoC, down);
                }

                // paredes de rocha: do piso ao teto, em kWallSeg faixas, com deslocamento organico nas faixas do meio
                for (int d = 0; d < 4; ++d) {
                    const int nx = cx + kDX[d], nz = cz + kDZ[d];
                    if (!solidCell(L, nx, nz) || (inGrid(nx, nz) && L.cell[idx(nx, nz)] == kBlock)) continue;
                    wall(cx, cz, d);
                }
            }
        if (L.hasRitual) buildRitual();
        buildSilhouettes();
    }

    // quad com enrolamento coerente com 'hint' (a normal sai para o lado de hint)
    void quadF(int mat, float (*P)[3], const float (*UV)[2], const float* ao, const float* hint) {
        const float ax = P[1][0] - P[0][0], ay = P[1][1] - P[0][1], az = P[1][2] - P[0][2];
        const float bx = P[2][0] - P[0][0], by = P[2][1] - P[0][1], bz = P[2][2] - P[0][2];
        const float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        if (nx * hint[0] + ny * hint[1] + nz * hint[2] >= 0.0f) { quad(mat, P, UV, ao, hint); return; }
        float Q[4][3], U2[4][2], A2[4];
        for (int i = 0; i < 4; ++i) { for (int k = 0; k < 3; ++k) Q[i][k] = P[3 - i][k]; U2[i][0] = UV[3 - i][0]; U2[i][1] = UV[3 - i][1]; A2[i] = ao[3 - i]; }
        quad(mat, Q, U2, A2, hint);
    }

    // v0.22.1: sala de rituais: piso e teto em aneis (iluminacao por vertice), 6 paredes retas de pedra (a da porta tem a abertura de 3 m)
    void buildRitual() {
        ritualMode = true;
        const float a = L.rtA, R = a / 0.8660254f, tile = kTile, H = kRitualH;
        float HV[7][2];   // vertices do hexagono em (u, v); o 7o repete o 1o
        for (int k = 0; k < 7; ++k) { const float ang = (30.0f + 60.0f * float(k)) * 0.0174532925f; HV[k][0] = R * std::cos(ang); HV[k][1] = R * std::sin(ang); }
        auto W = [&](float u, float v, float y, float* p) { ritualWorld(L, u, v, p[0], p[2]); p[1] = y; };
        constexpr int kRings = 5, kSub = 3;
        auto ringPt = [&](int ring, int j, float* uv) {   // ponto j (0..6*kSub-1) do anel 'ring' (0 = centro)
            const float t = float(ring) / float(kRings);
            const int e = (j / kSub) % 6, s = j % kSub;
            const float f = float(s) / float(kSub);
            uv[0] = t * (HV[e][0] + (HV[e + 1][0] - HV[e][0]) * f); uv[1] = t * (HV[e][1] + (HV[e + 1][1] - HV[e][1]) * f);
        };
        for (int pass = 0; pass < 2; ++pass) {   // 0 = piso (pedra), 1 = teto (rocha)
            const float y = pass == 0 ? 0.0f : H;
            const float hint[3] = {0.0f, pass == 0 ? 1.0f : -1.0f, 0.0f};
            const int mat = pass == 0 ? kMatBlocks : kMatRock;
            for (int ring = 0; ring < kRings; ++ring)
                for (int j = 0; j < 6 * kSub; ++j) {
                    const int j1 = (j + 1) % (6 * kSub);
                    float a0[2], a1[2], b0[2], b1[2];
                    ringPt(ring, j, a0); ringPt(ring, j1, a1); ringPt(ring + 1, j, b0); ringPt(ring + 1, j1, b1);
                    const float* q[4] = {a0, b0, b1, a1};
                    float P[4][3], UV[4][2];
                    for (int k = 0; k < 4; ++k) { W(q[k][0], q[k][1], y, P[k]); UV[k][0] = P[k][0] / tile; UV[k][1] = P[k][2] / tile; }
                    const float ao[4] = {1, 1, 1, 1};
                    quadF(mat, P, UV, ao, hint);
                }
        }
        // paredes: 6 arestas; a da porta (normal -U: vertices 150 e 210 graus) tem a abertura de 3 m (so a verga acima de 2,8 m)
        for (int e = 0; e < 6; ++e) {
            const float u0 = HV[e][0], v0 = HV[e][1], u1 = HV[e + 1][0], v1 = HV[e + 1][1];
            const float mu = 0.5f * (u0 + u1), mv = 0.5f * (v0 + v1);   // normal para fora = (mu, mv)
            float hx, hz; ritualWorld(L, -mu, -mv, hx, hz); hx -= L.rtX; hz -= L.rtZ;
            const float hint[3] = {hx, 0.0f, hz};
            const bool door = std::fabs(mv) < 0.01f && mu < 0.0f;
            const float len = std::sqrt((u1 - u0) * (u1 - u0) + (v1 - v0) * (v1 - v0));
            std::vector<float> ts;   // parametros t (0..1) dos cortes ao longo da aresta, crescentes
            if (!door) { for (int k = 0; k <= 8; ++k) ts.push_back(float(k) / 8.0f); }
            else {
                const float lo = std::fmin(v0, v1), hi = std::fmax(v0, v1), span = hi - lo;
                std::vector<float> vs;
                for (int k = 0; k <= 3; ++k) vs.push_back(lo + (-kRitualDoorV - lo) * float(k) / 3.0f);
                vs.push_back(0.0f);
                for (int k = 0; k <= 3; ++k) vs.push_back(kRitualDoorV + (hi - kRitualDoorV) * float(k) / 3.0f);
                for (float vv : vs) ts.push_back(v1 > v0 ? (vv - lo) / span : 1.0f - (vv - lo) / span);
                std::sort(ts.begin(), ts.end());
            }
            for (size_t s = 0; s + 1 < ts.size(); ++s) {
                const float t0 = ts[s], t1 = ts[s + 1];
                if (t1 - t0 < 1e-5f) continue;
                const float ua = u0 + (u1 - u0) * t0, va = v0 + (v1 - v0) * t0, ub = u0 + (u1 - u0) * t1, vb = v0 + (v1 - v0) * t1;
                const bool opening = door && std::fabs(0.5f * (va + vb)) < kRitualDoorV;
                const float ya0 = opening ? kRitualDoorH : 0.0f;
                const int strips = opening ? 1 : 2;
                for (int st = 0; st < strips; ++st) {
                    const float ya = opening ? kRitualDoorH : H * 0.5f * float(st), yb = opening ? H : H * 0.5f * float(st + 1);
                    float P[4][3];
                    W(ua, va, ya, P[0]); W(ub, vb, ya, P[1]); W(ub, vb, yb, P[2]); W(ua, va, yb, P[3]);
                    const float s0 = len * t0, s1 = len * t1;
                    const float UV[4][2] = {{s0 / tile, ya / tile}, {s1 / tile, ya / tile}, {s1 / tile, yb / tile}, {s0 / tile, yb / tile}};
                    const float bot = (st == 0 && !opening) ? 0.82f : 1.0f;
                    const float ao[4] = {bot, bot, 1.0f, 1.0f};
                    quadF(kMatBlocks, P, UV, ao, hint);
                }
                (void)ya0;
            }
        }
        ritualMode = false;
    }

    static void wallVerts(int cx, int cz, int d, int va[2][2]) {
        switch (d) {
            case E: va[0][0] = cx + 1; va[0][1] = cz;     va[1][0] = cx + 1; va[1][1] = cz + 1; break;
            case W: va[0][0] = cx;     va[0][1] = cz;     va[1][0] = cx;     va[1][1] = cz + 1; break;
            case N: va[0][0] = cx;     va[0][1] = cz;     va[1][0] = cx + 1; va[1][1] = cz;     break;
            default: va[0][0] = cx;    va[0][1] = cz + 1; va[1][0] = cx + 1; va[1][1] = cz + 1; break;
        }
    }

    static constexpr int kWallSeg = 5;

    void wallPoint(int vx, int vz, int k, float* out) const {
        const size_t vi = size_t(vz * kV + vx);
        const float t = float(k) / float(kWallSeg);
        float x = float(vx), z = float(vz);
        const float y = lerpf(L.fv[vi], L.cv[vi], t);
        if (k > 0 && k < kWallSeg && !flatV[vi]) {
            const float l = std::sqrt(dnx[vi] * dnx[vi] + dnz[vi] * dnz[vi]);
            if (l > 0.2f) {
                const float amp = 0.34f * hash01(vx * 7 + k * 131, vz * 13 + k * 17, L.seed + 77u);
                x += dnx[vi] / l * amp; z += dnz[vi] / l * amp;
            }
        }
        out[0] = x; out[1] = y; out[2] = z;
    }

    void wall(int cx, int cz, int d) {
        const int m = wallMat(cx, cz, d);
        int va[2][2];
        wallVerts(cx, cz, d, va);
        const float hint[3] = {-float(kDX[d]), 0.0f, -float(kDZ[d])};   // para o lado aberto
        const bool alongX = (d == N || d == S);
        for (int k = 0; k < kWallSeg; ++k) {
            float P[4][3];
            wallPoint(va[0][0], va[0][1], k, P[0]);
            wallPoint(va[1][0], va[1][1], k, P[1]);
            wallPoint(va[1][0], va[1][1], k + 1, P[2]);
            wallPoint(va[0][0], va[0][1], k + 1, P[3]);
            float uv[4][2];
            for (int i = 0; i < 4; ++i) {
                const float along = alongX ? float(va[i == 0 || i == 3 ? 0 : 1][0]) : float(va[i == 0 || i == 3 ? 0 : 1][1]);
                uv[i][0] = along / kTile;
                uv[i][1] = P[i][1] / kTile;
            }
            const float t0 = float(k) / float(kWallSeg), t1 = float(k + 1) / float(kWallSeg);
            auto aoOf = [](float t) { return 0.76f + 0.24f * std::sqrt(std::sin(3.14159265f * t) + 1e-4f); };
            const float ao[4] = {aoOf(t0), aoOf(t0), aoOf(t1), aoOf(t1)};
            quad(m, P, uv, ao, hint);
        }
    }

    // ---- silhuetas na parede das sombras (cavalo, lua, arvore, homem): poligonos escuros colados na parede
    std::vector<float>& silv() { return M.sil; }

    void poly(const std::vector<std::pair<float, float>>& pts, float u0, float y0, float sc, bool mirror) {
        const float ux = -L.swNZ, uz = L.swNX;   // tangente da parede
        auto P = [&](const std::pair<float, float>& q, float* o) {
            const float uu = u0 + (mirror ? -q.first : q.first) * sc;
            o[0] = L.swX + L.swNX * 0.035f + ux * uu;
            o[1] = y0 + q.second * sc;
            o[2] = L.swZ + L.swNZ * 0.035f + uz * uu;
        };
        for (size_t i = 1; i + 1 < pts.size(); ++i) {
            float a[3], b[3], c[3];
            P(pts[0], a); P(pts[i], b); P(pts[i + 1], c);
            for (int k = 0; k < 3; ++k) silv().push_back(a[k]);
            for (int k = 0; k < 3; ++k) silv().push_back(b[k]);
            for (int k = 0; k < 3; ++k) silv().push_back(c[k]);
        }
    }

    void buildSilhouettes() {
        typedef std::vector<std::pair<float, float>> Poly;
        Rng rng(uint64_t(L.seed) * 31u + 5u);
        const float base = floorAt(L, L.swX - L.swNX * 0.0f + L.swNX * 0.6f, L.swZ + L.swNZ * 0.6f) + 1.3f;
        int order[4] = {0, 1, 2, 3};
        for (int i = 3; i > 0; --i) std::swap(order[i], order[rng.range(0, i)]);
        const float span = std::fmin(L.swFlat * 0.78f, 18.0f);
        for (int slot = 0; slot < 4; ++slot) {
            const float u0 = -0.5f * span + span * (float(slot) + 0.5f) / 4.0f;
            const bool mir = rng.chance(0.5f);
            switch (order[slot]) {
                case 0: {   // cavalo
                    const float sc = 2.7f;
                    poly(Poly{{-0.45f, 0.40f}, {0.32f, 0.40f}, {0.36f, 0.66f}, {-0.42f, 0.68f}}, u0, base, sc, mir);
                    poly(Poly{{0.22f, 0.55f}, {0.40f, 0.55f}, {0.52f, 0.92f}, {0.40f, 0.95f}}, u0, base, sc, mir);
                    poly(Poly{{0.40f, 0.95f}, {0.52f, 0.99f}, {0.72f, 0.80f}, {0.68f, 0.72f}, {0.46f, 0.82f}}, u0, base, sc, mir);
                    poly(Poly{{-0.45f, 0.68f}, {-0.62f, 0.50f}, {-0.48f, 0.45f}}, u0, base, sc, mir);
                    poly(Poly{{-0.45f, 0.0f}, {-0.36f, 0.0f}, {-0.36f, 0.42f}, {-0.45f, 0.42f}}, u0, base, sc, mir);
                    poly(Poly{{-0.30f, 0.0f}, {-0.21f, 0.0f}, {-0.21f, 0.42f}, {-0.30f, 0.42f}}, u0, base, sc, mir);
                    poly(Poly{{0.16f, 0.0f}, {0.25f, 0.0f}, {0.25f, 0.42f}, {0.16f, 0.42f}}, u0, base, sc, mir);
                    poly(Poly{{0.28f, 0.0f}, {0.37f, 0.0f}, {0.37f, 0.42f}, {0.28f, 0.42f}}, u0, base, sc, mir);
                    break;
                }
                case 1: {   // lua (crescente)
                    const float sc = 2.4f;
                    const int n = 20;
                    for (int i = 0; i < n; ++i) {
                        const float a0 = (90.0f + 180.0f * float(i) / float(n)) * 0.0174532925f, a1 = (90.0f + 180.0f * float(i + 1) / float(n)) * 0.0174532925f;
                        const float w0 = std::sin(3.14159265f * float(i) / float(n)), w1 = std::sin(3.14159265f * float(i + 1) / float(n));
                        const float R = 0.5f, T = 0.42f;
                        poly(Poly{{std::cos(a0) * R, 0.5f + std::sin(a0) * R}, {std::cos(a1) * R, 0.5f + std::sin(a1) * R},
                                  {std::cos(a1) * (R - T * w1), 0.5f + std::sin(a1) * (R - T * w1)}, {std::cos(a0) * (R - T * w0), 0.5f + std::sin(a0) * (R - T * w0)}},
                             u0, base + 0.4f, sc, mir);
                    }
                    break;
                }
                case 2: {   // arvore
                    const float sc = 3.1f;
                    poly(Poly{{-0.05f, 0.0f}, {0.05f, 0.0f}, {0.05f, 0.22f}, {-0.05f, 0.22f}}, u0, base, sc, mir);
                    poly(Poly{{-0.30f, 0.18f}, {0.30f, 0.18f}, {0.0f, 0.55f}}, u0, base, sc, mir);
                    poly(Poly{{-0.24f, 0.42f}, {0.24f, 0.42f}, {0.0f, 0.78f}}, u0, base, sc, mir);
                    poly(Poly{{-0.17f, 0.65f}, {0.17f, 0.65f}, {0.0f, 1.0f}}, u0, base, sc, mir);
                    break;
                }
                default: {  // homem
                    const float sc = 2.9f;
                    Poly head;
                    for (int i = 0; i < 8; ++i) head.push_back({0.09f * std::cos(6.2831853f * float(i) / 8.0f), 0.90f + 0.09f * std::sin(6.2831853f * float(i) / 8.0f)});
                    poly(head, u0, base, sc, mir);
                    poly(Poly{{-0.12f, 0.80f}, {0.12f, 0.80f}, {0.10f, 0.45f}, {-0.10f, 0.45f}}, u0, base, sc, mir);
                    poly(Poly{{-0.10f, 0.45f}, {-0.01f, 0.45f}, {-0.02f, 0.0f}, {-0.11f, 0.0f}}, u0, base, sc, mir);
                    poly(Poly{{0.01f, 0.45f}, {0.10f, 0.45f}, {0.11f, 0.0f}, {0.02f, 0.0f}}, u0, base, sc, mir);
                    poly(Poly{{-0.13f, 0.80f}, {-0.11f, 0.80f}, {-0.19f, 0.47f}, {-0.23f, 0.49f}}, u0, base, sc, mir);
                    poly(Poly{{0.11f, 0.80f}, {0.13f, 0.80f}, {0.23f, 0.49f}, {0.19f, 0.47f}}, u0, base, sc, mir);
                    break;
                }
            }
        }
    }
};

inline void buildMesh(const Layout& L, Mesh& M, const uint8_t* skyHole = nullptr) {
    M.v[0].clear(); M.v[1].clear(); M.sil.clear();
    Builder b(L, M);
    b.skyHole = skyHole;
    b.build();
}

}  // namespace cave
