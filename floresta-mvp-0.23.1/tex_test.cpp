// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
// Testes do nucleo (sem GL):  g++ -std=c++17 -O1 -Wall -Wextra tex_test.cpp -o tex_test && ./tex_test
#include "tex_core.h"
#include "tex_mip.h"
#include <cassert>
#include <cstdio>
using namespace tex;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++fails; } } while (0)

static int addSolid(TexLib& L, const char* name, int w, int h, uint8_t color, TexLib::Policy p = TexLib::Policy::Reject, std::string* e = nullptr) {
    std::vector<uint8_t> px(size_t(w) * h, color); uint8_t pal[768] = {};
    pal[color * 3] = uint8_t(color * 10);
    return L.add(name, w, h, px.data(), pal, 256, p, e);
}

int main() {
    // ---- parser
    struct { const char* n; Kind k; int idx; const char* base; } cases[] = {
        {"BRICK", Kind::Normal, 0, "BRICK"}, {"-0DIRT", Kind::Random, 0, "DIRT"}, {"-9DIRT", Kind::Random, 9, "DIRT"},
        {"+0LUZ", Kind::Anim, 0, "LUZ"}, {"+7LUZ", Kind::Anim, 7, "LUZ"}, {"+ALUZ", Kind::Toggle, 0, "LUZ"},
        {"+bLUZ", Kind::Toggle, 1, "LUZ"}, {"{FENCE", Kind::Cutout, 0, "FENCE"}, {"!WATER", Kind::Liquid, 0, "WATER"},
        {"+XLUZ", Kind::Normal, 0, "+XLUZ"}, {"-", Kind::Normal, 0, "-"}, {"+0", Kind::Normal, 0, "+0"},
    };
    for (auto& c : cases) { NameInfo r = parseName(c.n); CHECK(r.valid && r.kind == c.k && r.index == c.idx && std::strcmp(r.base, c.base) == 0); }
    CHECK(!parseName("").valid);
    CHECK(!parseName("COM ESPACO").valid);
    CHECK(parseName("123456789012345").valid);       // 15 ok
    CHECK(!parseName("1234567890123456").valid);     // 16 recusa

    // ---- dimensoes
    CHECK(validDims(16, 16) && validDims(256, 256) && validDims(64, 32));
    CHECK(!validDims(15, 16) && !validDims(272, 16) && !validDims(8, 16) && !validDims(30, 20));
    CHECK(fitDim(30) == 32 && fitDim(1) == 16 && fitDim(1000) == 256 && fitDim(24) == 32 && fitDim(23) == 16);

    TexLib L; std::string err;
    CHECK(addSolid(L, "BAD", 30, 20, 1, TexLib::Policy::Reject, &err) == -1 && !err.empty());
    int fit = addSolid(L, "FITME", 30, 20, 1, TexLib::Policy::Fit);
    CHECK(fit >= 0 && L.get(fit).w == 32 && L.get(fit).h == 16);
    CHECK(addSolid(L, "NOME COM ESPACO", 16, 16, 1, TexLib::Policy::Reject) == -1);
    CHECK(addSolid(L, "NOME COM ESPACO", 16, 16, 1, TexLib::Policy::Fit) >= 0 && L.find("NOME_COM_ESPACO") >= 0);   // 15 chars

    // ---- random deterministico por face
    for (int i = 0; i < 4; ++i) { char n[16]; std::snprintf(n, 16, "-%dDIRT", i); addSolid(L, n, 32, 32, uint8_t(i + 1)); }
    int d0 = L.find("-0DIRT"), counts[4] = {0, 0, 0, 0};
    for (uint32_t f = 0; f < 4000; ++f) {
        int r = L.resolve(d0, f); CHECK(r == L.resolve(d0, f));                 // deterministico
        CHECK(r == L.resolve(L.find("-3dirt"), f));                              // independe da variante pedida
        counts[L.get(r).info.index]++;
    }
    for (int c : counts) CHECK(c > 800 && c < 1200);                             // distribuicao ~uniforme
    int lone = addSolid(L, "-0SOLO", 16, 16, 9); CHECK(L.resolve(lone, 5) == lone);

    // ---- animacao 10 Hz
    for (int i = 0; i < 3; ++i) { char n[16]; std::snprintf(n, 16, "+%dLUZ", i); addSolid(L, n, 16, 16, uint8_t(i + 10)); }
    addSolid(L, "+ALUZ", 16, 16, 20);
    int a0 = L.find("+0LUZ"), aA = L.find("+ALUZ");
    CHECK(L.get(L.resolve(a0, 0)).info.index == 0);
    L.update(0.099); CHECK(L.get(L.resolve(a0, 0)).info.index == 0);
    L.update(0.002); CHECK(L.get(L.resolve(a0, 0)).info.index == 1);            // 0,101 s -> frame 1
    L.update(0.1);   CHECK(L.get(L.resolve(a0, 0)).info.index == 2);
    L.update(0.1);   CHECK(L.get(L.resolve(a0, 0)).info.index == 0);            // volta (3 frames)
    for (int i = 0; i < 1000; ++i) L.update(1.0 / 60.0);                          // 16,7 s: 10 Hz independente do FPS
    CHECK(L.tick() == 169);

    // ---- toggle +A <-> +0
    CHECK(L.setFlip("LUZ", false));                                              // nome-base
    CHECK(!L.setFlip("NAOEXISTE", true) && !L.toggleFlip("DIRT"));            // inexistente / grupo aleatorio
    CHECK(L.resolve(aA, 0) == aA);                                               // +A comeca desligada
    CHECK(L.get(L.resolve(a0, 0)).info.kind == Kind::Anim);
    CHECK(L.toggleFlip("LUZ") && L.flipped("+ALUZ"));
    CHECK(L.get(L.resolve(aA, 0)).info.kind == Kind::Anim);                      // gatilho: +A -> sequencia +0
    CHECK(L.resolve(a0, 0) == aA);                                               // e +0 -> +A
    CHECK(L.resolve(aA, 0, 0) == aA);                                            // estado proprio da instancia
    CHECK(L.get(L.resolve(aA, 0, 1)).info.kind == Kind::Anim);

    // ---- WAD3 ida e volta
    CHECK(L.saveWad("/tmp/t.wad"));
    TexLib M; std::string log;
    int n = M.loadWad("/tmp/t.wad", TexLib::Policy::Reject, &log);
    CHECK(n == L.size()); CHECK(M.find("-2DIRT") >= 0);
    int i1 = L.find("-1DIRT"), j1 = M.find("-1DIRT");
    CHECK(L.get(i1).px == M.get(j1).px && L.get(i1).pal == M.get(j1).pal);
    // WAD corrompido nao pode derrubar o programa
    { FILE* f = std::fopen("/tmp/t.wad", "r+b"); std::fseek(f, 4, SEEK_SET); uint32_t big = 0xFFFFFFF0u; std::fwrite(&big, 4, 1, f); std::fclose(f); }
    TexLib Z; CHECK(Z.loadWad("/tmp/t.wad", TexLib::Policy::Reject) == 0);
    CHECK(Z.loadWad("/nao/existe.wad", TexLib::Policy::Reject) == 0);


    // ---- paleta de 4 bits: so quando todos os indices cabem em 0..15; leitura identica pelos dois formatos
    { TexLib T; uint8_t pal[768] = {}; std::vector<uint8_t> a(32 * 32), b(32 * 32);
      for (size_t i = 0; i < a.size(); ++i) { a[i] = uint8_t(i * 7 % 16); b[i] = uint8_t(i * 7 % 17); }   // b usa o indice 16
      int ia = T.add("P16", 32, 32, a.data(), pal, 256, TexLib::Policy::Reject), ib = T.add("P17", 32, 32, b.data(), pal, 256, TexLib::Policy::Reject);
      CHECK(T.get(ia).bits == 4 && T.get(ia).px.size() == 512);                  // metade da RAM
      CHECK(T.get(ib).bits == 8 && T.get(ib).px.size() == 1024);
      bool same = true; for (size_t i = 0; i < a.size(); ++i) same &= T.get(ia).at(i) == a[i] && T.get(ib).at(i) == b[i];
      CHECK(same);
      CHECK(T.saveWad("/tmp/t4.wad")); TexLib U; CHECK(U.loadWad("/tmp/t4.wad", TexLib::Policy::Reject) == 2);   // WAD3 guarda 8 bits e volta a 4
      int ja = U.find("P16"); CHECK(ja >= 0 && U.get(ja).bits == 4);
      same = true; for (size_t i = 0; i < a.size(); ++i) same &= U.get(ja).at(i) == a[i];
      CHECK(same);
      // trocar a textura (mesmo nome) de 4 bits por uma de 8 bits e vice-versa
      CHECK(T.add("P16", 32, 32, b.data(), pal, 256, TexLib::Policy::Reject) == ia && T.get(ia).bits == 8 && T.get(ia).at(16) == b[16]);
      CHECK(T.add("P16", 16, 16, a.data(), pal, 256, TexLib::Policy::Reject) == ia && T.get(ia).bits == 4 && T.get(ia).px.size() == 128 && T.get(ia).at(255) == a[255]); }

    // ---- mipmaps: tamanhos (inclusive lados nao potencia de 2), media, bleed e cobertura do recorte
    CHECK(mipLevels(256, 256) == 9 && mipLevels(192, 256) == 9 && mipLevels(16, 16) == 5 && mipLevels(256, 64) == 9 && mipLevels(1, 1) == 1);
    { TexLib T; uint8_t pal[768] = {}; pal[0] = 0; pal[3] = 200; pal[4] = 100; pal[5] = 50;        // 0 = preto, 1 = (200,100,50)
      std::vector<uint8_t> px(192 * 256); for (size_t i = 0; i < px.size(); ++i) px[i] = ((i % 192 + i / 192) & 1) ? 1 : 0;   // xadrez
      T.add("XADREZ", 192, 256, px.data(), pal, 2, TexLib::Policy::Reject);
      MipChain c = buildMips(T.get(0));
      CHECK(int(c.size()) == mipLevels(192, 256) && c.front().w == 192 && c.back().w == 1 && c.back().h == 1);
      bool ok = true; for (size_t l = 1; l < c.size(); ++l) ok &= c[l].w == std::max(1, c[l - 1].w / 2) && c[l].h == std::max(1, c[l - 1].h / 2) && c[l].rgba.size() == size_t(c[l].w) * c[l].h * 4;
      CHECK(ok);
      CHECK(c[1].rgba[0] == 100 && c[1].rgba[1] == 50 && c[1].rgba[2] == 25 && c[1].rgba[3] == 255);   // media do xadrez (preto + laranja)
      CHECK(std::abs(int(c.back().rgba[0]) - 100) <= 2);                                             // o 1x1 final tambem
      CHECK(chainBytes(c, 4) < size_t(192) * 256 * 4 * 4 / 3 + 64); }
    { TexLib T; uint8_t pal[768] = {}; pal[0] = 40; pal[1] = 120; pal[2] = 40; pal[765] = 0; pal[766] = 0; pal[767] = 255;   // 0 = verde, 255 = transparente
      std::vector<uint8_t> px(64 * 64, 255);
      for (int cy = 0; cy < 32; ++cy) for (int cx = 0; cx < 32; ++cx) if (mix32(uint32_t(cy * 32 + cx) * 2654435761u + 7) % 100 < 20)   // "folhas" 2x2 espalhadas (~20%)
          for (int dy = 0; dy < 2; ++dy) for (int dx = 0; dx < 2; ++dx) px[size_t(cy * 2 + dy) * 64 + cx * 2 + dx] = 0;
      T.add("{FOLHA", 64, 64, px.data(), pal, 256, TexLib::Policy::Reject);
      MipChain c = buildMips(T.get(0));
      CHECK(c[0].rgba.size() == 64 * 64 * 4);
      size_t t0 = 0; while (px[t0] == 0) ++t0;                                                                     // primeiro texel transparente
      CHECK(c[0].rgba[t0 * 4 + 3] == 0);                                                                           // transparente tem alfa 0
      CHECK(c[0].rgba[t0 * 4 + 0] == 40 && c[0].rgba[t0 * 4 + 1] == 120 && c[0].rgba[t0 * 4 + 2] == 40);          // ...e a cor media das folhas, nao azul
      const float target = coverage(c[0]);
      CHECK(target > 0.15f && target < 0.25f);
      bool keep = true, noBlue = true;
      for (size_t l = 1; l <= 4; ++l) {            // ate 4x4: cobertura perto do alvo (sem a correcao, o nivel 3 cai a 0%)
          keep &= std::fabs(coverage(c[l]) - target) < 0.12f;
          for (size_t i = 0; i < size_t(c[l].w) * c[l].h; ++i) if (c[l].rgba[i * 4 + 3] > 0) noBlue &= c[l].rgba[i * 4 + 2] < 60;   // sem franja azul
      }
      CHECK(keep); CHECK(noBlue);
      MipLevel raw = c[0]; for (int i = 0; i < 3; ++i) raw = downsample(raw, true);                   // sem a correcao
      CHECK(coverage(raw) < 0.01f && coverage(c[3]) > 0.10f);
      MipLevel dense = c[0]; for (size_t i = 0; i < size_t(dense.w) * dense.h; ++i) dense.rgba[i * 4 + 3] = 255;
      MipLevel d1 = downsample(dense, true); keepCoverage(d1, 0.2f); CHECK(coverage(d1) == 1.0f);                         // cobertura de sobra: nao mexe
    }

    // ---- dither RGB5: valores expandidos de 5 bits (sem erro extra no driver), media preservada em area lisa
    { MipLevel L; L.w = 16; L.h = 16; L.rgba.assign(16 * 16 * 4, 255);
      for (int i = 0; i < 256; ++i) { L.rgba[size_t(i) * 4] = 70; L.rgba[size_t(i) * 4 + 1] = 83; L.rgba[size_t(i) * 4 + 2] = 100; L.rgba[size_t(i) * 4 + 3] = 77; }
      ditherRGB5(L);
      bool exact = true; double sum[3] = {0, 0, 0};
      for (int i = 0; i < 256; ++i) { for (int c = 0; c < 3; ++c) { const int v = L.rgba[size_t(i) * 4 + c]; exact &= v == (((v >> 3) << 3) | ((v >> 3) >> 2)); sum[c] += v; } exact &= L.rgba[size_t(i) * 4 + 3] == 77; }
      CHECK(exact);
      CHECK(std::fabs(sum[0] / 256 - 70) < 1.5 && std::fabs(sum[1] / 256 - 83) < 1.5 && std::fabs(sum[2] / 256 - 100) < 1.5);   // um cinza escuro nao vira "faixa": a media fica
      MipLevel W; W.w = 16; W.h = 16; W.rgba.assign(16 * 16 * 4, 255); ditherRGB5(W); CHECK(W.rgba[0] == 255);                   // branco continua branco
      MipLevel Z; Z.w = 16; Z.h = 16; Z.rgba.assign(16 * 16 * 4, 0); ditherRGB5(Z); CHECK(Z.rgba[0] == 0); }

    // ---- transparencia
    { TexLib T; uint8_t pal[768] = {}; pal[3 * 7 + 2] = 255; uint8_t px[256] = {}; T.add("{GRADE", 16, 16, px, pal, 256, TexLib::Policy::Reject);
      const Texture8& t = T.get(0); CHECK(t.transparent(7) && t.transparent(255) && !t.transparent(0)); }

    if (fails) std::printf("%d FALHA(S)\n", fails);
    else std::printf("todos os testes passaram (RAM 8-bit: %zu bytes)\n", L.memoryBytes());
    return fails != 0;
}
