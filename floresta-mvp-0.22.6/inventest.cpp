// SPDX-License-Identifier: MIT
// inventest.cpp - inventario com a tocha como unico item: maos independentes, grade, descarte, ordenacao e conservacao.
#include "inventory.h"
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace inv;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++fails; } } while (0)

static int count(const Inventory& v) {
    int n = 0;
    for (const Stack& s : v.eq) if (!s.empty()) n += s.qty;
    for (const Stack& s : v.store) if (!s.empty()) n += s.qty;
    return n;
}
static bool consistent(const Inventory& v) {
    if (int(v.store.size()) != v.capacity()) return false;
    std::set<uint32_t> u;
    for (const Stack& s : v.eq) if (!s.empty() && !u.insert(s.uid).second) return false;
    for (const Stack& s : v.store) if (!s.empty() && !u.insert(s.uid).second) return false;
    for (int i = 0; i < kEquipN; ++i) if (!v.eq[i].empty() && !canEquip(i, v.eq[i].id)) return false;
    std::set<int> cells;   // pegadas (altura em celulas) dentro da grade e sem sobreposicao
    for (int i = 0; i < int(v.store.size()); ++i) {
        if (v.store[size_t(i)].empty()) continue;
        const Stack& s = v.store[size_t(i)];
        if (i % kCols + sw(s) > kCols) return false;
        for (int dy = 0; dy < sh(s); ++dy) for (int dx = 0; dx < sw(s); ++dx) { const int c = i + dy * kCols + dx; if (c >= int(v.store.size()) || !cells.insert(c).second) return false; }
    }
    return true;
}

int main() {
    Inventory v;
    CHECK(v.capacity() == 9 && v.store.size() == 9);
    CHECK(kItemN == 2 && def(kTorch).hand && def(kTorch).slot < 0);
    CHECK(def(kRobe).slot == kTorso && def(kRobe).w == 2 && def(kRobe).h == 2 && canEquip(kTorso, kRobe) && !canEquip(kHandR, kRobe));
    // pegar a tocha: vai para a mao direita; depois para a esquerda; depois para a grade
    CHECK(v.add(kTorch, 1, true) && v.eq[kHandR].id == kTorch && v.inHand(kTorch));
    CHECK(v.add(kTorch, 1, true) && v.eq[kHandL].id == kTorch);
    CHECK(v.add(kTorch, 1, true) && v.used() == 2 && v.cover(0) == 0 && v.cover(3) == 0 && v.cover(6) == -1);   // a tocha ocupa 2 celulas
    CHECK(std::abs(v.weight() - 3 * def(kTorch).weight) < 1e-4f);
    // nao serve em armadura nem mochila
    const char* err = nullptr;
    CHECK(!v.move(storeLoc(3), equipLoc(kHead), &err) && err);   // a celula de baixo tambem pega o item
    CHECK(!v.move(storeLoc(0), equipLoc(kBack), &err));
    // troca entre maos e guardar
    const uint32_t a = v.eq[kHandR].uid, b = v.eq[kHandL].uid;
    CHECK(v.move(equipLoc(kHandR), equipLoc(kHandL)) && v.eq[kHandR].uid == b && v.eq[kHandL].uid == a);
    CHECK(v.stowFromHand(kTorch) && v.used() == 4 && v.inHand(kTorch));
    CHECK(v.stowFromHand(kTorch) && v.used() == 6 && !v.inHand(kTorch) && v.has(kTorch));
    CHECK(v.toHand(kTorch) && v.inHand(kTorch));
    // descartar e recolher mantem o uid
    Stack out;
    CHECK(v.drop(equipLoc(kHandR), &out) && out.id == kTorch && !v.eq[kHandR].empty() == false);
    CHECK(v.addStack(out, true) && v.eq[kHandR].uid == out.uid);
    CHECK(!v.drop(storeLoc(8), &out, &err));   // espaco vazio
    { Inventory m; m.add(kTorch, 1); m.add(kTorch, 1);
      CHECK(m.cover(0) == 0 && m.cover(3) == 0 && m.cover(1) == 1 && m.cover(4) == 1);
      CHECK(!m.move(storeLoc(0), storeLoc(7), &err));                      // 7 -> 10: fora da grade
      CHECK(m.move(storeLoc(0), storeLoc(2)) && m.cover(2) == 2 && m.cover(5) == 2 && m.cover(0) == -1);   // mover para coluna livre
      CHECK(m.move(storeLoc(5), storeLoc(0)) && m.cover(0) == 0);          // pegando pela celula de baixo
      CHECK(m.move(storeLoc(0), storeLoc(4)) && m.cover(4) == 4 && m.cover(7) == 4);   // sobre a outra: trocam (a outra vai para onde esta saindo)
      CHECK(m.cover(0) == 0 && m.cover(3) == 0 && m.cover(1) == -1);   // a outra tocha foi para onde a primeira estava
      CHECK(consistent(m)); }
    // girar: a tocha 1x2 vira 2x1; so gira se couber; mover girada respeita as colunas
    { Inventory m; m.add(kTorch, 1);
      CHECK(m.cover(0) == 0 && m.cover(3) == 0 && m.cover(1) == -1);
      CHECK(m.rotate(storeLoc(0)) && m.cover(0) == 0 && m.cover(1) == 0 && m.cover(3) == -1);   // deitada
      CHECK(m.move(storeLoc(0), storeLoc(1)) && m.cover(1) == 1 && m.cover(2) == 1);              // andar uma coluna
      CHECK(!m.move(storeLoc(1), storeLoc(2), &err));                                              // 2+2 colunas > 3
      CHECK(m.move(storeLoc(1), storeLoc(3), &err, true) && m.cover(3) == 3 && m.cover(6) == 3 && m.cover(4) == -1);   // soltar girando: volta em pe
      m.add(kTorch, 1); m.add(kTorch, 1);   // enche as 3 colunas
      CHECK(!m.rotate(storeLoc(0)) || m.cover(0) == 0);
      CHECK(consistent(m)); }
    // grade cheia: nao recolhe nem perde
    Inventory f;
    for (int i = 0; i < 4 + 2; ++i) CHECK(f.add(kTorch, 1, true));   // 2 nas maos + 4 na grade (3 em pe + 1 deitada na ultima linha)
    CHECK(!f.add(kTorch, 1, true) && count(f) == 6 && f.used() == 8 && consistent(f));
    // ordenar e fuzz: operacoes aleatorias nunca perdem nem duplicam
    f.sort(); CHECK(count(f) == 6 && consistent(f) && f.cover(0) == 0 && f.cover(1) == 1 && f.cover(2) == 2);
    std::srand(7);
    int total = count(f);
    for (int it = 0; it < 20000; ++it) {
        Loc x = (std::rand() % 3 == 0) ? equipLoc(std::rand() % kEquipN) : storeLoc(std::rand() % 12);
        Loc y = (std::rand() % 3 == 0) ? equipLoc(std::rand() % kEquipN) : storeLoc(std::rand() % 12);
        switch (std::rand() % 5) {
            case 4: f.rotate(x); break;
            case 0: f.move(x, y, nullptr, std::rand() % 2 == 0); break;
            case 1: f.quick(x); break;
            case 2: { Stack o; if (f.drop(x, &o)) { if (!f.addStack(o)) --total; } break; }
            default: f.sort(); break;
        }
        if (!consistent(f) || count(f) != total) { std::printf("FUZZ quebrou na iteracao %d\n", it); ++fails; break; }
    }
    std::printf(fails ? "INVENTEST: %d FALHAS\n" : "INVENTEST: OK\n", fails);
    return fails ? 1 : 0;
}
