// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// inventory.h - logica do inventario (SEM GL, testavel em inventest.cpp): itens, equipamento (7 espacos), grade de armazenamento
// dinamica (9 espacos + os da mochila), validacoes sem perda nem duplicacao e peso total. A tela fica em main.cpp.
// Toda alteracao e feita numa COPIA e so e confirmada se o resultado for valido (normalize): nada some, nada duplica.
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace inv {

enum Cat : uint8_t { kTool, kArmor, kPackCat, kFood, kMaterial };
enum Equip { kHead, kTorso, kLegs, kFeet, kHandR, kHandL, kBack, kEquipN };   // kBack = mochila
enum ItemId { kTorch, kRobe, kItemN };   // v0.21.3: a tocha e o unico item; o sistema aceita novos (equipamento, mochilas, pilhas)
constexpr int kBaseCells = 9;     // grade inicial 3x3
constexpr int kMaxCells = 9 + 15;
constexpr int kCols = 3;          // colunas da grade: um item de altura h ocupa h celulas na vertical (indice, indice+3, ...)

struct ItemDef {
    const char* name;
    const char* desc;       // maiusculas sem acento (fonte do jogo)
    float weight;           // kg (por unidade)
    Cat cat;
    int8_t slot;            // espaco de armadura (kHead..kFeet), kBack para mochila, -1 nenhum
    bool hand;              // cabe numa mao
    uint8_t maxStack;
    uint8_t armor;          // atributo (so informativo nesta versao)
    uint8_t packSlots;      // espacos extras da mochila
    uint8_t w, h;           // tamanho em celulas da grade (largura x altura; a tocha e 1x2; R gira)
    float col[3];
};

inline const ItemDef& def(int id) {
    static const ItemDef D[kItemN] = {
        {"TOCHA", "TOCHA DE MADEIRA. ACENDE NO BRASEIRO.", 1.2f, kTool, -1, true, 1, 0, 0, 1, 2, {0.45f, 0.30f, 0.16f}},
        {"ROUPAO DE OCULTISTA", "ROUPAO PRETO E ROXO. VESTE NO TORSO.", 1.5f, kArmor, kTorso, false, 1, 2, 0, 2, 2, {0.13f, 0.07f, 0.20f}},
    };
    return D[id < 0 ? 0 : (id >= kItemN ? kItemN - 1 : id)];
}
inline const char* catName(Cat c) {
    static const char* const N[5] = {"FERRAMENTA", "ARMADURA", "MOCHILA", "COMIDA", "MATERIAL"};
    return N[int(c)];
}

struct Stack {
    uint32_t uid = 0;       // identificador unico do objeto
    int8_t id = -1;         // tipo (ItemId); -1 = vazio
    int16_t qty = 0;
    bool rot = false;       // girado 90 graus na grade (troca largura e altura)
    bool empty() const { return id < 0; }
};

struct Loc {
    int8_t kind = 0;        // 0 nenhum, 1 equipamento, 2 armazenamento
    int16_t idx = 0;
};
inline Loc equipLoc(int i) { Loc l; l.kind = 1; l.idx = int16_t(i); return l; }
inline Loc storeLoc(int i) { Loc l; l.kind = 2; l.idx = int16_t(i); return l; }

inline int sw(const Stack& s) { return s.empty() ? 1 : (s.rot ? def(s.id).h : def(s.id).w); }   // largura/altura na grade (com giro)
inline int sh(const Stack& s) { return s.empty() ? 1 : (s.rot ? def(s.id).w : def(s.id).h); }

inline bool canEquip(int slot, int id) {
    const ItemDef& d = def(id);
    if (slot >= kHead && slot <= kFeet) return d.slot == slot;
    if (slot == kHandR || slot == kHandL) return d.hand;
    return slot == kBack && d.slot == kBack;
}

struct Inventory {
    Stack eq[kEquipN];
    std::vector<Stack> store;
    uint32_t nextUid = 1;

    Inventory() : store(size_t(kBaseCells)) {}

    int capacity() const { return kBaseCells + (eq[kBack].empty() ? 0 : def(eq[kBack].id).packSlots); }
    const Stack* at(Loc l) const {
        if (l.kind == 1 && l.idx >= 0 && l.idx < kEquipN) return &eq[l.idx];
        if (l.kind == 2 && l.idx >= 0 && size_t(l.idx) < store.size()) return &store[size_t(l.idx)];
        return nullptr;
    }
    Stack* at(Loc l) { return const_cast<Stack*>(static_cast<const Inventory*>(this)->at(l)); }

    // Celula i -> indice do item (ancora) que a cobre, ou -1. O item ocupa w x h celulas a partir da ancora (canto superior esquerdo).
    static int coverIn(const std::vector<Stack>& st, int i) {
        if (i < 0 || size_t(i) >= st.size()) return -1;
        const int r = i / kCols, c = i % kCols;
        for (int dy = 0; dy < 4; ++dy)
            for (int dx = 0; dx < 4; ++dx) {
                if (dy > r || dx > c) continue;
                const int j = (r - dy) * kCols + (c - dx);
                const Stack& s = st[size_t(j)];
                if (!s.empty() && sw(s) > dx && sh(s) > dy) return j;
            }
        return -1;
    }
    int cover(int i) const { return coverIn(store, i); }
    // Loc de armazenamento -> Loc da ancora do item que cobre a celula (kind 0 se vazia). Equipamento volta igual.
    Loc resolve(Loc l) const {
        if (l.kind != 2) return l;
        const int a = cover(l.idx);
        return a < 0 ? Loc() : storeLoc(a);
    }
    // Um item w x h cabe com a ancora em a (ignorando o item ign, que esta saindo)?
    static bool fits(const std::vector<Stack>& st, int a, int w, int h, int ign) {
        if (a < 0 || a % kCols + w > kCols || a + (h - 1) * kCols >= int(st.size())) return false;
        for (int dy = 0; dy < h; ++dy)
            for (int dx = 0; dx < w; ++dx) { const int c = coverIn(st, a + dy * kCols + dx); if (c >= 0 && c != ign) return false; }
        return true;
    }
    static bool fitsStack(const std::vector<Stack>& st, int a, const Stack& s, int ign) { return fits(st, a, sw(s), sh(s), ign); }

    // A grade passa a ter exatamente capacity() espacos; o que sobrar fora dela e realocado para espacos livres.
    bool normalize() {
        const int cap = capacity();
        std::vector<Stack> over;
        for (int i = 0; i < int(store.size()); ++i) {
            const Stack& s = store[size_t(i)];
            if (s.empty()) continue;
            if (i % kCols + sw(s) > kCols || i + (sh(s) - 1) * kCols >= cap) { over.push_back(s); store[size_t(i)] = Stack(); }
        }
        store.resize(size_t(cap));
        for (const Stack& s : over) if (!place(s)) return false;
        return true;
    }

    // Coloca um objeto (com o uid que ele ja tem) no primeiro espaco livre (tentando o giro atual e depois o outro), juntando pilhas quando possivel.
    bool place(const Stack& s0) {
        const ItemDef& d = def(s0.id);
        if (d.maxStack > 1)
            for (Stack& t : store) if (t.id == s0.id && t.qty + s0.qty <= d.maxStack) { t.qty = int16_t(t.qty + s0.qty); return true; }
        for (int turn = 0; turn < 2; ++turn) {
            Stack s = s0;
            if (turn) { if (d.w == d.h) break; s.rot = !s.rot; }
            for (int a = 0; a < int(store.size()); ++a) if (fitsStack(store, a, s, -1)) { store[size_t(a)] = s; return true; }
        }
        return false;
    }
    Stack make(int id, int qty = 1) { Stack s; s.uid = nextUid++; s.id = int8_t(id); s.qty = int16_t(qty); return s; }
    // Recolhe um objeto novo; preferHand: tenta a mao direita e depois a esquerda (tocha).
    bool add(int id, int qty, bool preferHand = false) { return addStack(make(id, qty), preferHand); }
    bool addStack(const Stack& s0, bool preferHand = false) {
        Stack s = s0;
        if (preferHand && canEquip(kHandR, s.id)) {
            s.rot = false;
            for (int h : {int(kHandR), int(kHandL)}) if (eq[h].empty()) { eq[h] = s; return true; }
        }
        Inventory t = *this;
        if (!t.place(s)) return false;
        *this = t;
        return true;
    }

    // Move/troca/junta. rotate: gira o item 90 graus ao soltar na grade. Falha sem alterar nada (err recebe o motivo).
    bool move(Loc from, Loc to, const char** err = nullptr, bool rotate = false) {
        auto fail = [&](const char* m) { if (err) *err = m; return false; };
        from = resolve(from);
        const Stack* src = at(from);
        if (!src || src->empty()) return fail("ESPACO VAZIO");
        if (!at(to) && !(to.kind == 2 && to.idx >= 0 && to.idx < capacity())) return fail("DESTINO INVALIDO");
        if (from.kind == to.kind && from.idx == to.idx && !rotate) return fail("MESMO ESPACO");
        Inventory t = *this;
        Stack a = *t.at(from);
        const ItemDef& da = def(a.id);
        *t.at(from) = Stack();   // o item sai de onde estava (liberando as celulas dele)
        if (to.kind == 1) {
            if (!canEquip(to.idx, a.id)) return fail("NAO SERVE NESTE ESPACO");
            a.rot = false;
            const Stack b = t.eq[to.idx];
            t.eq[to.idx] = a;
            if (!b.empty()) {   // troca: o que estava no espaco volta para a origem
                if (from.kind == 1) { if (!canEquip(from.idx, b.id)) return fail("TROCA INVALIDA"); t.eq[from.idx] = b; }
                else if (fitsStack(t.store, from.idx, b, -1)) t.store[size_t(from.idx)] = b;
                else if (!t.place(b)) return fail("SEM ESPACO LIVRE");
            }
        } else {
            if (rotate) a.rot = !a.rot;
            if (to.idx < 0 || to.idx % kCols + sw(a) > kCols || to.idx + (sh(a) - 1) * kCols >= int(t.store.size())) return fail("NAO CABE AQUI");
            int hit = -1, nHit = 0;
            for (int dy = 0; dy < sh(a); ++dy)
                for (int dx = 0; dx < sw(a); ++dx) { const int c = coverIn(t.store, to.idx + dy * kCols + dx); if (c >= 0 && c != hit) { hit = c; ++nHit; } }
            if (nHit == 0) {
                t.store[size_t(to.idx)] = a;
            } else if (nHit == 1 && hit == to.idx && t.store[size_t(hit)].id == a.id && da.maxStack > 1 && t.store[size_t(hit)].qty + a.qty <= da.maxStack) {
                t.store[size_t(hit)].qty = int16_t(t.store[size_t(hit)].qty + a.qty);
            } else if (nHit == 1) {   // troca com o item que esta no caminho
                const Stack b = t.store[size_t(hit)];
                t.store[size_t(hit)] = Stack();
                if (!fitsStack(t.store, to.idx, a, -1)) return fail("NAO CABE AQUI");
                if (from.kind == 1 && !canEquip(from.idx, b.id)) return fail("TROCA INVALIDA");
                t.store[size_t(to.idx)] = a;
                if (from.kind == 1) t.eq[from.idx] = b;
                else if (fitsStack(t.store, from.idx, b, -1)) t.store[size_t(from.idx)] = b;
                else if (!t.place(b)) return fail("SEM ESPACO LIVRE");
            } else return fail("NAO CABE AQUI");
        }
        if (!t.normalize()) return fail("SEM ESPACO PARA O CONTEUDO DA MOCHILA");
        *this = t;
        return true;
    }
    // Gira o item guardado 90 graus no lugar (precisa caber).
    bool rotate(Loc l, const char** err = nullptr) {
        l = resolve(l);
        if (l.kind != 2) { if (err) *err = "SO NA GRADE"; return false; }
        const Stack s = store[size_t(l.idx)];
        if (def(s.id).w == def(s.id).h) { if (err) *err = "NAO GIRA"; return false; }
        Inventory t = *this;
        t.store[size_t(l.idx)] = Stack();
        Stack r = s; r.rot = !r.rot;
        if (!fitsStack(t.store, l.idx, r, -1)) { if (err) *err = "SEM ESPACO PARA GIRAR"; return false; }
        t.store[size_t(l.idx)] = r;
        *this = t;
        return true;
    }

    // Retira o objeto do inventario (descartar no cenario). Falha se a mochila nao puder ser removida.
    bool drop(Loc from, Stack* out, const char** err = nullptr) {
        auto fail = [&](const char* m) { if (err) *err = m; return false; };
        from = resolve(from);
        const Stack* src = at(from);
        if (!src || src->empty()) return fail("ESPACO VAZIO");
        Inventory t = *this;
        Stack a = *t.at(from);
        *t.at(from) = Stack();
        if (!t.normalize()) return fail("SEM ESPACO PARA O CONTEUDO DA MOCHILA");
        *this = t;
        a.rot = false;
        if (out) *out = a;
        return true;
    }

    // Clique direito: guardado -> equipa no espaco compativel; equipado -> vai para o primeiro espaco livre.
    bool quick(Loc from, const char** err = nullptr) {
        from = resolve(from);
        const Stack* s = at(from);
        if (!s || s->empty()) { if (err) *err = "ESPACO VAZIO"; return false; }
        if (from.kind == 2) {
            const ItemDef& d = def(s->id);
            int target = d.slot >= 0 ? d.slot : -1;
            if (target < 0 && d.hand) target = eq[kHandR].empty() ? int(kHandR) : (eq[kHandL].empty() ? int(kHandL) : -1);
            if (target < 0) { if (err) *err = d.hand ? "MAOS OCUPADAS" : "NAO PODE SER EQUIPADO"; return false; }
            return move(from, equipLoc(target), err);
        }
        {   // equipado -> primeiro espaco livre onde caiba (ou junta pilha)
            Inventory t = *this;
            const Stack a = *t.at(from);
            *t.at(from) = Stack();
            if (t.place(a) && t.normalize()) { *this = t; return true; }
        }
        if (err) *err = "SEM ESPACO LIVRE";
        return false;
    }

    void sort() {   // itens maiores primeiro (sempre cabem), depois por categoria/tipo/quantidade; so confirma se tudo coube
        std::vector<Stack> v;
        for (const Stack& s : store) if (!s.empty()) v.push_back(s);
        std::stable_sort(v.begin(), v.end(), [](const Stack& x, const Stack& y) {
            const int ax = def(x.id).w * def(x.id).h, ay = def(y.id).w * def(y.id).h;
            if (ax != ay) return ax > ay;
            if (def(x.id).cat != def(y.id).cat) return def(x.id).cat < def(y.id).cat;
            if (x.id != y.id) return x.id < y.id;
            return x.qty > y.qty;
        });
        Inventory t = *this;
        for (Stack& s : t.store) s = Stack();
        for (Stack s : v) {
            s.rot = def(s.id).h < def(s.id).w;   // padrao: em pe (mais alto que largo)
            if (def(s.id).w == def(s.id).h) s.rot = false;
            int a = 0;
            while (a < int(t.store.size()) && !fitsStack(t.store, a, s, -1)) ++a;
            if (a >= int(t.store.size()) && def(s.id).w != def(s.id).h) { s.rot = !s.rot; a = 0; while (a < int(t.store.size()) && !fitsStack(t.store, a, s, -1)) ++a; }
            if (a >= int(t.store.size())) return;   // nao deveria acontecer: mantem como estava
            t.store[size_t(a)] = s;
        }
        *this = t;
    }

    float weight() const {   // equipado + guardado
        float w = 0.0f;
        for (const Stack& s : eq) if (!s.empty()) w += def(s.id).weight * float(s.qty);
        for (const Stack& s : store) if (!s.empty()) w += def(s.id).weight * float(s.qty);
        return w;
    }
    int used() const { int n = 0; for (const Stack& s : store) if (!s.empty()) n += sw(s) * sh(s); return n; }   // celulas ocupadas
    bool inHand(int id) const { return eq[kHandR].id == id || eq[kHandL].id == id; }
    bool has(int id) const {
        if (inHand(id)) return true;
        for (const Stack& s : store) if (s.id == id) return true;
        return false;
    }
    int armorTotal() const { int a = 0; for (int i = kHead; i <= kFeet; ++i) if (!eq[i].empty()) a += def(eq[i].id).armor; return a; }
    // Se estiver so guardado, passa para uma mao livre.
    bool toHand(int id) {
        if (inHand(id)) return true;
        for (size_t i = 0; i < store.size(); ++i)
            if (store[i].id == id) return quick(storeLoc(int(i)), nullptr) && inHand(id);
        return false;
    }
    bool stowFromHand(int id) {   // tecla 1: guarda o item que esta na mao
        for (int h : {int(kHandR), int(kHandL)})
            if (eq[h].id == id) return quick(equipLoc(h), nullptr);
        return false;
    }
};

}  // namespace inv
