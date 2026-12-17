// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
// tex_core.h - texturas 8-bit (paleta por textura) estilo WAD3 / GoldSrc. C++17, header-only, SEM OpenGL.
//
//  * Dados   : Texture8 = indices + paleta de ate 256 cores (768 bytes). 64x64 ocupa ~4,9 KB na RAM.
//              Paleta indexada de 4 bits: se a textura so usa os indices 0..15 (16 cores), os indices sao guardados
//              2 por byte (metade da RAM) - automatico em add(); use at(i) para ler. As mipmaps ficam em tex_mip.h.
//  * Dimens. : multiplos de 16, de 16x16 a 256x256 (Reject = recusa; Fit = redimensiona por vizinho mais proximo).
//  * Nome    : ate 15 caracteres, sem espacos. O PREFIXO define o comportamento (parseName):
//                (nenhum)   Normal   textura estatica com tiling
//                -0..-9     Random   -0NOME..-9NOME: variante escolhida por face (deterministica)
//                +0..+9     Anim     +0NOME..+9NOME: sequencia a 10 Hz
//                +A..+J     Toggle   +ANOME..: sequencia "desligada"; o gatilho troca para +0NOME (e vice-versa)
//                {          Cutout   azul puro (0,0,255) ou indice 255 = transparente
//                !          Liquid   ondulacao de UV (feita pela camada GL)
//  * Container: le e grava WAD3 de verdade (lump 0x43 miptex), entao serve para texturas do Half-Life/Wally.
//    (Por isso os lados sao multiplos de 16: as 4 mips do miptex precisam dividir por 8.)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace tex {

constexpr int    kMaxName = 15;
constexpr int    kMinDim = 16, kMaxDim = 256, kDimStep = 16;
constexpr double kAnimHz = 10.0;
constexpr double kLiquidWrap = 62.83185307179586;  // 20*pi: periodo comum das ondas -> laco sem emenda

enum class Kind : uint8_t { Normal, Random, Anim, Toggle, Cutout, Liquid };

// ----------------------------------------------------------------------------- parser de nomes
struct NameInfo {
    Kind   kind = Kind::Normal;
    int8_t index = 0;        // Random/Anim: 0..9   Toggle: 0..9 (A..J)
    char   base[16] = {};    // nome sem prefixo ("NOME")
    bool   valid = false;
};

inline bool validName(const char* s) {
    const size_t n = s ? std::strlen(s) : 0;
    if (n == 0 || n > size_t(kMaxName)) return false;
    for (size_t i = 0; i < n; ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c <= 0x20 || c >= 0x7F) return false;   // sem espacos nem controles
    }
    return true;
}

inline NameInfo parseName(const char* s) {
    NameInfo r;
    if (!validName(s)) return r;
    r.valid = true;
    const size_t n = std::strlen(s);
    size_t skip = 0;
    const char c0 = s[0];
    if (n >= 2 && c0 == '{') { r.kind = Kind::Cutout; skip = 1; }
    else if (n >= 2 && c0 == '!') { r.kind = Kind::Liquid; skip = 1; }
    else if (n >= 3 && (c0 == '+' || c0 == '-')) {
        const char c1 = s[1];
        if (c1 >= '0' && c1 <= '9') {
            r.kind = c0 == '+' ? Kind::Anim : Kind::Random;
            r.index = int8_t(c1 - '0');
            skip = 2;
        } else if (c0 == '+' && (c1 >= 'A' && c1 <= 'J')) {
            r.kind = Kind::Toggle; r.index = int8_t(c1 - 'A'); skip = 2;
        } else if (c0 == '+' && (c1 >= 'a' && c1 <= 'j')) {
            r.kind = Kind::Toggle; r.index = int8_t(c1 - 'a'); skip = 2;
        }
    }
    std::memcpy(r.base, s + skip, n - skip);
    r.base[n - skip] = 0;
    return r;
}

// ----------------------------------------------------------------------------- dimensoes
inline bool validDims(int w, int h) {
    return w >= kMinDim && w <= kMaxDim && h >= kMinDim && h <= kMaxDim && w % kDimStep == 0 && h % kDimStep == 0;
}
inline int fitDim(int d) {  // multiplo de 16 mais proximo, preso a [16, 256]
    if (d < kMinDim) return kMinDim;
    if (d > kMaxDim) return kMaxDim;
    return (d + kDimStep / 2) / kDimStep * kDimStep;
}

inline std::string upper(const char* s) {
    std::string o(s);
    for (char& c : o) if (c >= 'a' && c <= 'z') c = char(c - 32);
    return o;
}
inline uint32_t mix32(uint32_t x) {  // hash inteiro rapido (determinismo por face)
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}

// ----------------------------------------------------------------------------- dados
struct Texture8 {
    char     name[16] = {};
    NameInfo info;
    uint16_t w = 0, h = 0;
    uint16_t palCount = 256;
    int      group = -1;                  // grupo Random/Anim/Toggle (ou -1)
    uint8_t  bits = 8;                    // 8 = um indice por byte; 4 = dois por byte (so indices 0..15)
    std::vector<uint8_t>  px;             // w*h indices (bits = 8) ou (w*h+1)/2 bytes (bits = 4: pixel par = nibble baixo)
    std::array<uint8_t, 768> pal{};       // 256 x RGB

    // Indice do pixel i (0..w*h-1), nos dois formatos.
    uint8_t at(size_t i) const { return bits == 4 ? uint8_t((px[i >> 1] >> ((i & 1) * 4)) & 0x0F) : px[i]; }

    // Empacota para 4 bits se nenhum indice passa de 15 (devolve true se empacotou). Sem perda.
    bool pack4() {
        if (bits == 4) return true;
        for (uint8_t v : px) if (v > 15) return false;
        std::vector<uint8_t> p((px.size() + 1) / 2, 0);
        for (size_t i = 0; i < px.size(); ++i) p[i >> 1] = uint8_t(p[i >> 1] | (px[i] << ((i & 1) * 4)));
        px.swap(p);
        bits = 4;
        return true;
    }

    // Cutout: azul puro OU o ultimo indice da paleta (255) = 100% transparente
    bool transparent(uint8_t i) const {
        return i == 255 || (pal[i * 3] == 0 && pal[i * 3 + 1] == 0 && pal[i * 3 + 2] == 255);
    }
};

// Todas as texturas que compartilham um nome-base: variantes aleatorias OU frames on/off
struct Group {
    int  rndSlot[10], onSlot[10], offSlot[10];   // slots por indice (-1 = ausente)
    int  rnd[10], on[10], off[10];               // listas compactas
    int  nRnd = 0, nOn = 0, nOff = 0;            // on/off: so conta frames CONTIGUOS a partir do 0
    bool flip = false;                           // estado do gatilho (compartilhado pelo grupo)
    Group() { for (int i = 0; i < 10; ++i) rndSlot[i] = onSlot[i] = offSlot[i] = -1; }
};

class TexLib {
public:
    enum class Policy { Reject, Fit };

    int size() const { return int(tex_.size()); }
    const Texture8& get(int id) const { return tex_[size_t(id)]; }
    uint32_t tick() const { return tick_; }
    float liquidTime() const { return float(liquid_); }

    int find(const char* name) const {
        if (!name) return -1;
        auto it = byName_.find(upper(name));
        return it == byName_.end() ? -1 : it->second;
    }

    // Adiciona (ou substitui) uma textura indexada. Retorna o id ou -1 (motivo em *err).
    int add(const char* name, int w, int h, const uint8_t* idx, const uint8_t* pal768, int palCount,
            Policy pol, std::string* err = nullptr) {
        auto fail = [&](const std::string& m) { if (err) *err = std::string(name ? name : "?") + ": " + m; return -1; };
        if (!name || !idx || !pal768 || w <= 0 || h <= 0 || w > 8192 || h > 8192) return fail("argumentos invalidos");

        char nm[16] = {};
        if (pol == Policy::Reject) {
            if (!validName(name)) return fail("nome invalido (1..15 chars, sem espacos)");
            std::memcpy(nm, name, std::strlen(name));
        } else {
            size_t n = std::min<size_t>(std::strlen(name), size_t(kMaxName));
            if (n == 0) return fail("nome vazio");
            for (size_t i = 0; i < n; ++i) { const unsigned char c = static_cast<unsigned char>(name[i]); nm[i] = (c <= 0x20 || c >= 0x7F) ? '_' : name[i]; }
        }

        int nw = w, nh = h;
        if (!validDims(w, h)) {
            if (pol == Policy::Reject)
                return fail("dimensoes " + std::to_string(w) + "x" + std::to_string(h) + " invalidas (multiplos de 16, 16..256)");
            nw = fitDim(w); nh = fitDim(h);
        }

        const std::string key = upper(nm);
        auto it = byName_.find(key);
        const int id = it == byName_.end() ? int(tex_.size()) : it->second;
        if (it == byName_.end()) { tex_.emplace_back(); byName_[key] = id; }

        Texture8& t = tex_[size_t(id)];
        std::memcpy(t.name, nm, 16);
        t.info = parseName(nm);
        t.w = uint16_t(nw); t.h = uint16_t(nh);
        t.palCount = uint16_t(std::min(std::max(palCount, 1), 256));
        t.pal.fill(0);
        std::memcpy(t.pal.data(), pal768, size_t(t.palCount) * 3);
        t.px.resize(size_t(nw) * size_t(nh));
        if (nw == w && nh == h) {
            std::memcpy(t.px.data(), idx, t.px.size());
        } else {   // vizinho mais proximo: indices continuam validos na mesma paleta
            for (int y = 0; y < nh; ++y)
                for (int x = 0; x < nw; ++x)
                    t.px[size_t(y) * size_t(nw) + size_t(x)] = idx[size_t(y * h / nh) * size_t(w) + size_t(x * w / nw)];
        }
        t.bits = 8;
        t.pack4();   // 16 cores ou menos: 4 bits por pixel
        linkGroup(id);
        return id;
    }

    // ---------------------------------------------------------------- update loop
    // Chame 1x por quadro. O relogio de 10 Hz e independente do FPS.
    void update(double dt) {
        clock_ += dt;
        tick_ = uint32_t(clock_ * kAnimHz);
        liquid_ = std::fmod(clock_, kLiquidWrap);
    }

    // Gatilho (botao, alavanca...): inverte o estado de TODAS as faces do grupo.
    // Aceita o nome-base ("LUZ") ou o nome de qualquer frame ("+0LUZ", "+ALUZ"). Retorna false se nao existe.
    bool setFlip(const char* name, bool flipped) {
        const int g = animGroup(name);
        if (g < 0) return false;
        groups_[size_t(g)].flip = flipped;
        return true;
    }
    bool toggleFlip(const char* name) {
        const int g = animGroup(name);
        if (g < 0) return false;
        groups_[size_t(g)].flip = !groups_[size_t(g)].flip;
        return true;
    }
    bool flipped(const char* name) const { const int g = animGroup(name); return g >= 0 && groups_[size_t(g)].flip; }

    // ---------------------------------------------------------------- resolve: textura CONCRETA a desenhar
    // texId  : o que o mapa/face pediu (ex.: "-0DIRT", "+0LUZ", "+ALUZ", "AGUA")
    // faceId : identificador estavel da face (semente da escolha aleatoria)
    // flip   : -1 = usa o gatilho do grupo; 0/1 = estado proprio da instancia (ex.: um botao especifico)
    // O(1), sem alocacao: pode ser chamada para cada face a cada quadro.
    int resolve(int texId, uint32_t faceId, int flip = -1) const {
        if (texId < 0 || texId >= size()) return texId;
        const Texture8& t = tex_[size_t(texId)];
        if (t.group < 0) return texId;
        const Group& g = groups_[size_t(t.group)];
        switch (t.info.kind) {
        case Kind::Random:
            return g.nRnd > 1 ? g.rnd[mix32(faceId * 0x9E3779B1u ^ uint32_t(t.group) * 0x85EBCA6Bu) % uint32_t(g.nRnd)] : texId;
        case Kind::Anim:
        case Kind::Toggle: {
            bool on = t.info.kind == Kind::Anim;          // +0 comeca ligada, +A comeca desligada
            if (flip < 0 ? g.flip : flip != 0) on = !on;
            if (on)  return g.nOn  ? g.on[tick_ % uint32_t(g.nOn)]   : texId;
            else     return g.nOff ? g.off[tick_ % uint32_t(g.nOff)] : texId;
        }
        default: return texId;
        }
    }

    // ---------------------------------------------------------------- WAD3
    int loadWad(const char* path, Policy pol, std::string* log = nullptr) {
        auto note = [&](const std::string& s) { if (log) { *log += s; *log += '\n'; } };
        std::vector<uint8_t> f;
        if (!readFile(path, f)) { note(std::string("nao abriu: ") + path); return 0; }
        if (f.size() < 12 || std::memcmp(f.data(), "WAD3", 4) != 0) { note("nao e um WAD3"); return 0; }
        const uint32_t n = rd32(&f[4]), tab = rd32(&f[8]);
        if (n > 65536 || uint64_t(tab) + uint64_t(n) * 32 > f.size()) { note("tabela de lumps invalida"); return 0; }
        int loaded = 0;
        for (uint32_t i = 0; i < n; ++i) {
            const uint8_t* e = &f[size_t(tab) + size_t(i) * 32];
            const uint32_t pos = rd32(e), disk = rd32(e + 4);
            char name[17]; std::memcpy(name, e + 16, 16); name[16] = 0;
            if (e[12] != 0x43 || e[13] != 0) { note(std::string(name) + ": ignorado (nao e miptex sem compressao)"); continue; }
            if (uint64_t(pos) + disk > f.size() || disk < 40) { note(std::string(name) + ": lump fora do arquivo"); continue; }
            const uint8_t* m = &f[pos];
            const uint32_t w = rd32(m + 16), h = rd32(m + 20), o0 = rd32(m + 24);
            if (w == 0 || h == 0 || w > 1024 || h > 1024) { note(std::string(name) + ": tamanho absurdo"); continue; }
            const uint64_t np = uint64_t(w) * h, mips = np + np / 4 + np / 16 + np / 64;
            if (o0 == 0 || uint64_t(o0) + mips + 2 > disk) { note(std::string(name) + ": sem pixels/paleta embutidos"); continue; }
            const uint8_t* pp = m + o0 + mips;
            uint32_t pc = rd16(pp);
            if (pc == 0 || pc > 256 || uint64_t(o0) + mips + 2 + uint64_t(pc) * 3 > disk) { note(std::string(name) + ": paleta invalida"); continue; }
            std::string err;
            if (add(name, int(w), int(h), m + o0, pp + 2, int(pc), pol, &err) >= 0) ++loaded; else note(err);
        }
        return loaded;
    }

    // Grava um WAD3 valido (miptex com 4 mips por decimacao de indices) - util para empacotar texturas geradas.
    bool saveWad(const char* path) const {
        FILE* fp = std::fopen(path, "wb");
        if (!fp) return false;
        uint8_t hdr[12] = {'W', 'A', 'D', '3'};
        std::fwrite(hdr, 1, 12, fp);
        std::vector<uint8_t> table;
        uint32_t off = 12;
        for (const Texture8& t : tex_) {
            const uint32_t w = t.w, h = t.h, np = w * h;
            std::vector<uint8_t> m(40 + np + np / 4 + np / 16 + np / 64 + 2 + 768 + 2, 0);
            std::memcpy(m.data(), t.name, 16);
            wr32(&m[16], w); wr32(&m[20], h);
            uint32_t o = 40;
            for (int k = 0; k < 4; ++k) {
                wr32(&m[24 + 4 * size_t(k)], o);
                const uint32_t mw = w >> k, mh = h >> k;
                for (uint32_t y = 0; y < mh; ++y)
                    for (uint32_t x = 0; x < mw; ++x) m[o + y * mw + x] = t.at(size_t(y << k) * w + (x << k));
                o += mw * mh;
            }
            m[o] = 0; m[o + 1] = 1;                        // 256 cores (little-endian)
            std::memcpy(&m[o + 2], t.pal.data(), 768);
            std::fwrite(m.data(), 1, m.size(), fp);
            uint8_t e[32] = {};
            wr32(e, off); wr32(e + 4, uint32_t(m.size())); wr32(e + 8, uint32_t(m.size()));
            e[12] = 0x43;
            std::memcpy(e + 16, t.name, 16);
            table.insert(table.end(), e, e + 32);
            off += uint32_t(m.size());
        }
        std::fwrite(table.data(), 1, table.size(), fp);
        wr32(hdr + 4, uint32_t(tex_.size())); wr32(hdr + 8, off);
        std::fseek(fp, 0, SEEK_SET);
        std::fwrite(hdr, 1, 12, fp);
        std::fclose(fp);
        return true;
    }

    size_t memoryBytes() const {   // RAM ocupada pelos dados 8-bit (sem a VRAM do upload)
        size_t b = 0;
        for (const Texture8& t : tex_) b += t.px.size() + t.pal.size();
        return b;
    }

private:
    static uint32_t rd32(const uint8_t* p) { uint32_t v; std::memcpy(&v, p, 4); return v; }   // host little-endian
    static uint16_t rd16(const uint8_t* p) { uint16_t v; std::memcpy(&v, p, 2); return v; }
    static void wr32(uint8_t* p, uint32_t v) { std::memcpy(p, &v, 4); }
    static bool readFile(const char* path, std::vector<uint8_t>& out) {
        FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        const long n = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        if (n < 0 || n > (1L << 28)) { std::fclose(f); return false; }
        out.resize(size_t(n));
        const size_t r = std::fread(out.data(), 1, out.size(), f);
        std::fclose(f);
        return r == out.size();
    }

    int animGroup(const char* name) const {
        if (!name) return -1;
        auto it = groupMap_.find("+" + upper(name));          // nome-base
        if (it != groupMap_.end()) return it->second;
        const int id = find(name);                             // ou nome completo de um frame
        return id >= 0 && tex_[size_t(id)].info.kind != Kind::Random ? tex_[size_t(id)].group : -1;
    }

    // Insere a textura no grupo do seu nome-base e recompacta as listas (incremental, O(10)).
    void linkGroup(int id) {
        Texture8& t = tex_[size_t(id)];
        const Kind k = t.info.kind;
        if (k != Kind::Random && k != Kind::Anim && k != Kind::Toggle) { t.group = -1; return; }
        const std::string key = std::string(k == Kind::Random ? "-" : "+") + upper(t.info.base);
        auto it = groupMap_.find(key);
        if (it == groupMap_.end()) { it = groupMap_.emplace(key, int(groups_.size())).first; groups_.emplace_back(); }
        const int gid = it->second;
        Group& g = groups_[size_t(gid)];
        (k == Kind::Random ? g.rndSlot : k == Kind::Anim ? g.onSlot : g.offSlot)[t.info.index] = id;
        g.nRnd = 0;
        for (int i = 0; i < 10; ++i) if (g.rndSlot[i] >= 0) g.rnd[g.nRnd++] = g.rndSlot[i];
        g.nOn = 0;  while (g.nOn < 10 && g.onSlot[g.nOn] >= 0) { g.on[g.nOn] = g.onSlot[g.nOn]; ++g.nOn; }
        g.nOff = 0; while (g.nOff < 10 && g.offSlot[g.nOff] >= 0) { g.off[g.nOff] = g.offSlot[g.nOff]; ++g.nOff; }
        t.group = gid;
    }

    std::vector<Texture8> tex_;
    std::unordered_map<std::string, int> byName_;
    std::vector<Group> groups_;
    std::unordered_map<std::string, int> groupMap_;
    double   clock_ = 0.0, liquid_ = 0.0;
    uint32_t tick_ = 0;
};

}  // namespace tex
