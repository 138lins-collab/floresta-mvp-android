// SPDX-License-Identifier: MIT
// cavetest.cpp - testa a geracao da caverna (cave.h) sem GL: invariantes em muitas sementes + andada aleatoria.
//   ./cavetest            roda os testes     ./cavetest --dump SEMENTE arq.ppm   mapa 2D para conferir a olho
#include "cave.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FALHOU (semente %u): ", seed); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static uint64_t hashLayout(const cave::Layout& L) {
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < cave::kN * cave::kN; ++i) { h ^= L.cell[i]; h *= 1099511628211ull; h ^= L.region[i]; h *= 1099511628211ull; }
    for (int i = 0; i < cave::kV * cave::kV; ++i) { uint32_t b; std::memcpy(&b, &L.fv[i], 4); h ^= b; h *= 1099511628211ull; std::memcpy(&b, &L.cv[i], 4); h ^= b; h *= 1099511628211ull; }
    return h;
}

static void dump(const cave::Layout& L, const char* path) {
    const int S = 10, W = cave::kN * S;
    std::vector<uint8_t> img(size_t(W) * W * 3);
    auto put = [&](int x, int y, int r, int g, int b) { if (x < 0 || y < 0 || x >= W || y >= W) return; uint8_t* p = &img[(size_t(y) * W + x) * 3]; p[0] = uint8_t(r); p[1] = uint8_t(g); p[2] = uint8_t(b); };
    for (int z = 0; z < cave::kN; ++z) for (int x = 0; x < cave::kN; ++x) {
        int r = 25, g = 22, b = 20;
        const int c = L.cell[cave::idx(x, z)], rg = L.region[cave::idx(x, z)];
        if (c == cave::kFloor) { if (rg == cave::kRHall) { r = 150; g = 130; b = 90; } else if (rg == cave::kRExit) { r = 90; g = 140; b = 170; } else if (rg == cave::kRChamber) { r = 110; g = 105; b = 100; } else { r = 80; g = 78; b = 75; } }
        if (c == cave::kBlock) { r = 200; g = 90; b = 40; }
        if (c == cave::kFloor && rg == cave::kRExit) { const float t = std::fmin(1.0f, L.fv[z * cave::kV + x] / cave::kRampRise); r = int(60 + 120 * t); g = int(120 + 100 * t); b = 200; }
        for (int dy = 0; dy < S; ++dy) for (int dx = 0; dx < S; ++dx) put(x * S + dx, z * S + dy, (dx == 0 || dy == 0) ? r * 8 / 10 : r, (dx == 0 || dy == 0) ? g * 8 / 10 : g, (dx == 0 || dy == 0) ? b * 8 / 10 : b);
    }
    auto dot = [&](float fx, float fz, int r, int g, int b, int rad) { for (int dy = -rad; dy <= rad; ++dy) for (int dx = -rad; dx <= rad; ++dx) if (dx * dx + dy * dy <= rad * rad) put(int(fx * S) + dx, int(fz * S) + dy, r, g, b); };
    for (const cave::Socket& s : L.sockets) dot(float(s.x) + 0.5f, float(s.z) + 0.5f, 255, 255, 0, 3);
    dot(L.spawnX, L.spawnZ, 255, 30, 30, 5);
    const int fx = int((L.spawnX + 4.0f * -std::sin(L.spawnYaw * 0.0174533f)) * S), fz = int((L.spawnZ + 4.0f * -std::cos(L.spawnYaw * 0.0174533f)) * S);
    for (int i = 0; i < 40; ++i) put(int(L.spawnX * S + (fx - L.spawnX * S) * i / 40.0f), int(L.spawnZ * S + (fz - L.spawnZ * S) * i / 40.0f), 255, 30, 30);
    dot(L.exitX, L.exitZ, 30, 255, 60, 5);
    dot(L.fireX, L.fireZ, 255, 160, 0, 4);
    FILE* f = std::fopen(path, "wb");
    std::fprintf(f, "P6\n%d %d\n255\n", W, W);
    std::fwrite(img.data(), 1, img.size(), f);
    std::fclose(f);
}

int main(int argc, char** argv) {
    if (argc >= 4 && !std::strcmp(argv[1], "--dump")) {
        cave::Layout* L = new cave::Layout();
        const bool ok = cave::generate(*L, uint32_t(std::atoi(argv[2])));
        std::printf("ok=%d tentativa=%d salas=%zu\n", ok, L->attempt, L->rooms.size());
        dump(*L, argv[3]);
        delete L;
        return 0;
    }
    cave::Layout* Lp = new cave::Layout();
    cave::Layout& L = *Lp;
    int attemptsHist[65] = {};
    size_t roomsMin = 99, roomsMax = 0, trisMax = 0;
    const int kSeeds = 400;
    for (uint32_t seed = 1; seed <= uint32_t(kSeeds); ++seed) {
        const bool ok = cave::generate(L, seed);
        CHECK(ok, "geracao falhou em 64 tentativas");
        if (!ok) continue;
        ++attemptsHist[L.attempt];
        roomsMin = std::min(roomsMin, L.rooms.size()); roomsMax = std::max(roomsMax, L.rooms.size());
        // determinismo
        { cave::Layout* B = new cave::Layout(); cave::generate(*B, seed); CHECK(hashLayout(*B) == hashLayout(L), "nao deterministica"); delete B; }
        // conectores: lados opostos, mesma largura, pares coerentes
        for (const cave::Edge& e : L.edges) {
            const cave::Socket& a = L.sockets[size_t(e.sa)]; const cave::Socket& b = L.sockets[size_t(e.sb)];
            CHECK(cave::socketsMatch(a, b), "sockets nao casam");
            CHECK(a.peer == e.sb && b.peer == e.sa, "peer errado");
            CHECK(L.cell[cave::idx(a.x, a.z)] == cave::kFloor && L.cell[cave::idx(b.x, b.z)] == cave::kFloor, "socket fora do piso");
        }
        // saida: grau 1, sala de rampa, subida ~ kRampRise (v0.18: topo da rampa = superficie)
        int deg = 0; for (const cave::Edge& e : L.edges) if (e.a == L.exitRoom || e.b == L.exitRoom) ++deg;
        CHECK(deg == 1, "saida com grau %d", deg);
        CHECK(L.rooms[size_t(L.hall)].type == cave::kRHall && L.hall != L.exitRoom, "salao/saida");
        const float lowH = cave::floorAt(L, L.exitX - L.exitDX * 10.0f, L.exitZ - L.exitDZ * 10.0f), topH = cave::floorAt(L, L.exitX, L.exitZ);
        CHECK(topH - lowH > 1.5f, "rampa sobe pouco: %.2f", double(topH - lowH));
        // v0.18: a rampa sobe ate a superficie; vala 6 x par (alinha com a malha de 2 m do terreno); topo plano e liso no nivel da superficie
        CHECK(L.exitRect.x1 - L.exitRect.x0 >= 6 && L.exitRect.z1 - L.exitRect.z0 >= 6, "saida pequena");
        CHECK(((L.exitRect.x1 - L.exitRect.x0) & 1) == 0 && ((L.exitRect.z1 - L.exitRect.z0) & 1) == 0, "saida de lados impares (desalinha o buraco do terreno)");
        CHECK(std::fabs(L.surfY - cave::kRampRise) < 1e-4f, "surfY != kRampRise");
        {
            int open = 0;
            for (int z = L.exitRect.z0; z < L.exitRect.z1; ++z)
                for (int x = L.exitRect.x0; x < L.exitRect.x1; ++x) {
                    const int a = z * cave::kV + x;
                    if (std::fmin(std::fmin(L.cv[a], L.cv[a + 1]), std::fmin(L.cv[a + cave::kV], L.cv[a + cave::kV + 1])) >= L.surfY - 0.001f) ++open;
                }
            CHECK(open >= 18, "vala a ceu aberto pequena: %d celulas", open);   // 3 fileiras planas x 6 no minimo
        }
        // v0.22.1: sala de rituais hexagonal, beco sem saida, ao lado do salao das sombras
        {
            int nr = 0, rid = -1;
            for (size_t i = 0; i < L.rooms.size(); ++i) if (L.rooms[i].type == cave::kRRitual) { ++nr; rid = int(i); }
            CHECK(nr == 1 && L.hasRitual, "salas de ritual: %d", nr);
            if (nr == 1) {
                int sock = 0; for (const cave::Socket& s : L.sockets) if (s.room == rid) ++sock;
                CHECK(sock == 1, "sala de rituais com %d portas (deve ser 1: sem saida)", sock);
                int edges = 0, toHall = 0;
                for (const cave::Edge& e : L.edges) if (e.a == rid || e.b == rid) { ++edges; if (e.a == L.hall || e.b == L.hall) ++toHall; }
                CHECK(edges == 1 && toHall == 1, "sala de rituais: %d ligacoes, %d para o salao", edges, toHall);
                CHECK(rid != L.exitRoom && rid != L.hall, "ritual = saida/salao");
                int cells = 0;
                for (int z = 0; z < cave::kN; ++z) for (int x = 0; x < cave::kN; ++x) if (L.region[cave::idx(x, z)] == cave::kRRitual) ++cells;
                CHECK(cells >= 120, "sala de rituais pequena: %d celulas", cells);
                int kinds[4] = {0, 0, 0, 0}; bool bigStatue = false;
                for (const cave::RitualProp& p : L.props) {
                    ++kinds[p.kind & 3];
                    float du, dv; cave::ritualLocal(L, p.x, p.z, du, dv);
                    CHECK(cave::inHexLocal(du, dv, L.rtA - 0.3f, 0.0f), "objeto fora do hexagono (tipo %d)", p.kind);
                    if (p.kind == 2) { bigStatue = p.scale >= 2.0f; CHECK(1.74f * p.scale < cave::kRitualH - 0.3f, "estatua toca o teto"); }
                }
                CHECK(kinds[0] == 1 && kinds[1] == 1 && kinds[2] == 1 && kinds[3] == 1, "objetos: altar %d mesa %d estatua %d livro %d", kinds[0], kinds[1], kinds[2], kinds[3]);
                CHECK(bigStatue, "estatua pequena");
                CHECK(L.torches.size() >= 4, "braseiros");
                // andada aleatoria a partir do centro (colisao da grade + parede hexagonal): o centro nunca sai do hexagono, exceto pela porta
                std::mt19937 rr(seed * 7u + 1u);
                float x = L.rtX, z = L.rtZ, ang = 0.0f; bool bad = false;
                for (int i = 0; i < 8000 && !bad; ++i) {
                    if (i % 30 == 0) ang = float(rr() % 6283) / 1000.0f;
                    x += std::cos(ang) * 0.12f; z += std::sin(ang) * 0.12f;
                    cave::collide(L, x, z, 0.4f); cave::ritualClamp(L, x, z, 0.4f);
                    float du, dv; cave::ritualLocal(L, x, z, du, dv);
                    if (L.region[cave::idx(int(x), int(z))] == cave::kRRitual && !cave::inHexLocal(du, dv, L.rtA, 0.05f) && !(du < -L.rtA + 0.5f)) bad = true;
                }
                CHECK(!bad, "jogador atravessou a parede do hexagono");
                {   // v0.22.2: hitbox por fatias: o centro do jogador nunca entra no volume do altar/mesa/estatua, e cada item e alcancavel (encosta nele)
                    float px = L.rtX, pz = L.rtZ, a2 = 0.0f; bool in = false; int touched[3] = {0, 0, 0};
                    std::mt19937 r2(seed * 13u + 5u);
                    for (int i = 0; i < 12000 && !in; ++i) {
                        if (i % 25 == 0) a2 = float(r2() % 6283) / 1000.0f;
                        px += std::cos(a2) * 0.10f; pz += std::sin(a2) * 0.10f;
                        cave::collide(L, px, pz, 0.35f); cave::ritualClamp(L, px, pz, 0.35f);
                        for (const cave::RitualProp& p : L.props) {
                            const float fy = cave::floorAt(L, p.x, p.z);
                            const float bx = px, bz = pz;
                            if (cave::propPush(p, fy, px, pz, 0.35f, fy, 1.9f)) { if (p.kind < 3) ++touched[p.kind]; (void)bx; (void)bz; }
                            for (float h : {0.3f, 0.8f, 1.5f}) if (cave::propContains(p, fy, px, fy + h, pz, -0.02f)) in = true;
                        }
                    }
                    CHECK(!in, "jogador entrou no volume de um item (hitbox)");
                    (void)touched;
                    for (const cave::RitualProp& p : L.props) {   // cada item: vindo de 8 direcoes contra o centro, o jogador para na superficie (e nao dentro)
                        if (p.kind > 2) continue;
                        const float fy = cave::floorAt(L, p.x, p.z);
                        int pushed = 0;
                        for (int k = 0; k < 8; ++k) {
                            const float an = float(k) * 0.785398f, sx = std::cos(an), sz = std::sin(an);
                            float qx = p.x + sx * std::fmin(4.0f * p.scale, 4.5f), qz = p.z + sz * std::fmin(4.0f * p.scale, 4.5f);
                            float du, dv; cave::ritualLocal(L, qx, qz, du, dv);
                            if (!cave::inHexLocal(du, dv, L.rtA - 0.4f, 0.0f)) continue;   // ponto de partida fora da sala
                            for (int i = 0; i < 90; ++i) {
                                qx -= sx * 0.08f * p.scale; qz -= sz * 0.08f * p.scale;
                                cave::ritualClamp(L, qx, qz, 0.35f);
                                if (cave::propPush(p, fy, qx, qz, 0.35f, fy, 1.9f)) ++pushed;
                            }
                            CHECK(!cave::propContains(p, fy, qx, fy + 0.6f, qz, -0.02f), "item %d: jogador terminou dentro do volume", p.kind);
                        }
                        CHECK(pushed > 0, "item %d: nunca colidiu vindo de fora", p.kind);
                    }
                    {   // sombra assada: atras do altar (vindo de uma luz do outro lado) escurece; ao lado, nao; contato no piso escurece
                        const cave::RitualProp& al = L.props[0]; const float fy = cave::floorAt(L, al.x, al.z);
                        const float c = cave::propCos(al), sn = cave::propSin(al);
                        auto W = [&](float u, float v, float& x, float& z) { x = al.x + c * u + sn * v; z = al.z - sn * u + c * v; };
                        float ax, az, bx, bz, cx2, cz2; W(-3.0f, 0.0f, ax, az); W(3.0f, 0.0f, bx, bz); W(0.0f, 4.0f, cx2, cz2);
                        CHECK(cave::propOcclusion(L, ax, fy + 0.7f, az, bx, fy + 0.7f, bz) > 0.9f, "altar nao faz sombra");
                        CHECK(cave::propOcclusion(L, ax, fy + 0.7f, az, cx2, fy + 0.7f, cz2) < 0.1f, "sombra onde nao devia");
                        float ex, ez; W(0.0f, 1.45f, ex, ez);
                        CHECK(cave::propContactAO(L, ex, fy, ez) < 0.9f && cave::propContactAO(L, cx2, fy, cz2) > 0.99f, "oclusao de contato");
                    }
                    // pes acima do topo do altar (1,12 x 1,3 m) passam por cima
                    { const cave::RitualProp& al = L.props[0]; const float fy = cave::floorAt(L, al.x, al.z); float qx = al.x, qz = al.z; CHECK(!cave::propPush(al, fy, qx, qz, 0.35f, fy + 1.6f, 1.9f), "pes acima do altar ainda colidem"); }
                }
            }
        }
        // inclinacao maxima do piso entre celulas vizinhas (andavel: < 0.5)
        float maxSlope = 0.0f;
        for (int z = 1; z < cave::kN - 1; ++z) for (int x = 1; x < cave::kN - 1; ++x) {
            if (L.cell[cave::idx(x, z)] != cave::kFloor) continue;
            const float h = cave::floorAt(L, float(x) + 0.5f, float(z) + 0.5f);
            if (L.cell[cave::idx(x + 1, z)] == cave::kFloor) maxSlope = std::fmax(maxSlope, std::fabs(cave::floorAt(L, float(x) + 1.5f, float(z) + 0.5f) - h));
            if (L.cell[cave::idx(x, z + 1)] == cave::kFloor) maxSlope = std::fmax(maxSlope, std::fabs(cave::floorAt(L, float(x) + 0.5f, float(z) + 1.5f) - h));
        }
        CHECK(maxSlope < 0.45f, "piso ingreme demais: %.2f por metro", double(maxSlope));
        // teto sempre >= 2,7 m acima do piso em vertices abertos; no salao >= 4,5
        for (int vz = 1; vz < cave::kN; ++vz) for (int vx = 1; vx < cave::kN; ++vx) {
            const cave::Layout& R = L;
            bool open = false;
            for (int dz = -1; dz <= 0; ++dz) for (int dx = -1; dx <= 0; ++dx) if (R.cell[cave::idx(vx + dx, vz + dz)] != cave::kRock) open = true;
            if (!open) continue;
            if (R.cv[vz * cave::kV + vx] >= R.surfY - 0.001f) continue;   // v0.18: vala de saida a ceu aberto (teto = plano da superficie)
            const float h = R.cv[vz * cave::kV + vx] - R.fv[vz * cave::kV + vx];
            if (h < 2.7f) { CHECK(false, "teto baixo (%.2f) em %d,%d", double(h), vx, vz); goto doneCeil; }
        }
        doneCeil:
        // largada: dentro do salao, de frente para a parede (nao ha rocha entre o olhar e a parede nos primeiros 3 m)
        {
            const int sx = int(L.spawnX), sz = int(L.spawnZ);
            CHECK(L.region[cave::idx(sx, sz)] == cave::kRHall && L.cell[cave::idx(sx, sz)] == cave::kFloor, "largada fora do salao");
            const float fx = -std::sin(L.spawnYaw * 0.0174533f), fz = -std::cos(L.spawnYaw * 0.0174533f);
            CHECK(std::fabs(fx - float(cave::kDX[L.shadowDir])) < 0.02f && std::fabs(fz - float(cave::kDZ[L.shadowDir])) < 0.02f, "largada nao olha a parede");
            float qx = L.spawnX, qz = L.spawnZ; cave::collide(L, qx, qz, 0.4f);
            CHECK(std::fabs(qx - L.spawnX) < 1e-3f && std::fabs(qz - L.spawnZ) < 1e-3f, "largada colide");
            CHECK(cave::clearFraction(L, L.spawnX, L.spawnZ, L.spawnX + fx * 3.0f, L.spawnZ + fz * 3.0f, 0.0f) > 0.9f, "parede das sombras muito perto");
            // fogueira e murete atras do jogador (a profundidade cresce a partir da parede)
            const float dFire = (L.fireX - L.swX) * L.swNX + (L.fireZ - L.swZ) * L.swNZ;
            CHECK(dFire > 7.0f, "fogueira perto da parede (%.1f)", double(dFire));
        }
        // andada aleatoria com colisao: nunca entra em rocha
        {
            std::mt19937 rng(seed);
            float x = L.spawnX, z = L.spawnZ;
            float ang = 0.0f; bool bad = false;
            for (int i = 0; i < 20000 && !bad; ++i) {
                if (i % 40 == 0) ang = float(rng() % 6283) / 1000.0f;
                x += std::cos(ang) * 0.12f; z += std::sin(ang) * 0.12f;
                cave::collide(L, x, z, 0.4f);
                if (cave::solidCell(L, int(std::floor(x)), int(std::floor(z)))) bad = true;
            }
            CHECK(!bad, "andada entrou em rocha");
        }
        cave::Mesh* M = new cave::Mesh();
        cave::buildMesh(L, *M);
        const size_t tris = (M->v[0].size() + M->v[1].size()) / 3;
        trisMax = std::max(trisMax, tris);
        CHECK(tris > 2000 && tris < 120000, "triangulos fora do esperado: %zu", tris);
        CHECK(!M->sil.empty() && M->sil.size() % 9 == 0, "silhuetas");
        bool finite = true;
        for (int m = 0; m < 2; ++m) for (const cave::Vtx& v : M->v[m]) for (int k = 0; k < 3; ++k) if (!std::isfinite(v.p[k]) || !std::isfinite(v.n[k]) || !std::isfinite(v.c[k])) finite = false;
        CHECK(finite, "vertice nao finito");
        delete M;
    }
    std::printf("sementes: %d | salas %zu..%zu | triangulos max %zu | tentativas: ", kSeeds, roomsMin, roomsMax, trisMax);
    for (int i = 0; i < 65; ++i) if (attemptsHist[i]) std::printf("[%d]x%d ", i, attemptsHist[i]);
    std::printf("\n%s\n", fails ? "CAVETEST: FALHAS" : "CAVETEST: OK");
    delete Lp;
    return fails ? 1 : 0;
}
