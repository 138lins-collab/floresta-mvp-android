// strands.h - v0.21.9: fios 1D de Verlet "follow-the-leader", desacoplados (sem molas entre fios vizinhos).
// Usado na capa dos Neanderthals e no cabelo comprido. Cada fio = N pontos (N <= 8): o ponto 0 e preso ao corpo, os outros
// seguem por inercia (Verlet), gravidade e arrasto; comprimento fixo por FTL (sem iteracoes); um plano "atras do corpo" impede
// de atravessar costas/pernas e o chao impede de afundar. Custo por fio: ~N*20 flops; sem alocacao. Puro (testado em strandtest.cpp).
#pragma once
#include <cmath>

namespace strand {

constexpr int kMax = 8;

struct Chain {
    int n = 0;
    float seg = 0.1f;          // comprimento de cada segmento (m)
    float p[kMax][3] = {};     // posicao atual (mundo)
    float o[kMax][3] = {};     // posicao anterior
    bool init = false;
};

// Fio pendurado (reto para baixo) a partir de root.
inline void reset(Chain& c, const float root[3], int n, float seg) {
    c.n = n < 2 ? 2 : (n > kMax ? kMax : n);
    c.seg = seg;
    for (int i = 0; i < c.n; ++i) {
        c.p[i][0] = c.o[i][0] = root[0];
        c.p[i][1] = c.o[i][1] = root[1] - seg * float(i);
        c.p[i][2] = c.o[i][2] = root[2];
    }
    c.init = true;
}

inline void ftl(Chain& c) {   // follow-the-leader: cada ponto a `seg` do anterior
    for (int i = 1; i < c.n; ++i) {
        float d[3] = {c.p[i][0] - c.p[i - 1][0], c.p[i][1] - c.p[i - 1][1], c.p[i][2] - c.p[i - 1][2]};
        const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        const float k = l > 1e-6f ? c.seg / l : 0.0f;
        if (l <= 1e-6f) { d[0] = 0.0f; d[1] = -1.0f; d[2] = 0.0f; for (int q = 0; q < 3; ++q) c.p[i][q] = c.p[i - 1][q] + d[q] * c.seg; continue; }
        for (int q = 0; q < 3; ++q) c.p[i][q] = c.p[i - 1][q] + d[q] * k;
    }
}

// back = direcao horizontal "para tras" do personagem (unitaria, xz); fig = posicao xz do personagem; backMin = distancia minima
// (m) ao longo de `back` que os pontos i>=1 devem ter (fica atras das costas). floorY = altura do chao.
inline void step(Chain& c, const float root[3], const float back[2], const float fig[2], float backMin, float floorY, float dt,
                 float gravity = 9.0f, float drag = 4.0f, float backGrow = 0.0f, float planeBelowY = 1e9f) {
    if (!c.init) return;
    if (dt > 0.05f) dt = 0.05f;
    if (dt < 1e-5f) return;
    const float damp = 1.0f - std::fmin(0.9f, drag * dt);
    for (int q = 0; q < 3; ++q) { c.o[0][q] = c.p[0][q]; c.p[0][q] = root[q]; }
    for (int i = 1; i < c.n; ++i) {
        for (int q = 0; q < 3; ++q) {
            const float v = (c.p[i][q] - c.o[i][q]) * damp;
            c.o[i][q] = c.p[i][q];
            c.p[i][q] += v;
        }
        c.p[i][1] -= gravity * dt * dt;
    }
    ftl(c);
    for (int pass = 0; pass < 2; ++pass) {   // atras do corpo e acima do chao (a 2a passada re-fixa o comprimento; a ultima restricao vence)
        for (int i = 1; i < c.n; ++i) {
            const float d = (c.p[i][0] - fig[0]) * back[0] + (c.p[i][2] - fig[1]) * back[1];
            const float bm = backMin + backGrow * float(i) / float(c.n - 1);   // o plano se afasta para baixo (saia/roupao mais larga)
            if (d < bm && c.p[i][1] < planeBelowY) { c.p[i][0] += back[0] * (bm - d); c.p[i][2] += back[1] * (bm - d); }
            if (c.p[i][1] < floorY + 0.02f) c.p[i][1] = floorY + 0.02f;
        }
        if (pass == 0) ftl(c);
    }
}


// v0.21.9 (2): passo "com forma": alem da inercia (Verlet amortecido), cada ponto e puxado de volta a uma posicao de repouso
// (rest[i], no referencial do corpo/cabeca) com rigidez k decrescente da raiz (kRoot) a ponta (kTip) - 1/s. Sem gravidade explicita
// (o repouso ja e o fio pendurado). Velocidade limitada (maxVel m/s) e comprimento por FTL: estavel em qualquer taxa de quadros
// (use passos fixos) e sem "espasmos" quando a raiz se mexe (cabeca girando, andar).
inline void stepShaped(Chain& c, const float root[3], const float (*rest)[3], float dt, float kRoot, float kTip, float drag, float maxVel) {
    if (!c.init || dt < 1e-5f) return;
    const float damp = std::exp(-drag * dt), vmax = maxVel * dt;
    for (int q = 0; q < 3; ++q) { c.o[0][q] = c.p[0][q]; c.p[0][q] = root[q]; }
    for (int i = 1; i < c.n; ++i) {
        float v[3] = {(c.p[i][0] - c.o[i][0]) * damp, (c.p[i][1] - c.o[i][1]) * damp, (c.p[i][2] - c.o[i][2]) * damp};
        const float vl = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (vl > vmax) { const float k = vmax / vl; v[0] *= k; v[1] *= k; v[2] *= k; }
        const float a = 1.0f - std::exp(-(kRoot + (kTip - kRoot) * float(i) / float(c.n - 1)) * dt);
        for (int q = 0; q < 3; ++q) { c.o[i][q] = c.p[i][q]; c.p[i][q] += v[q]; c.p[i][q] += (rest[i][q] - c.p[i][q]) * a; }
    }
    ftl(c);
}

inline float length(const Chain& c) {   // soma dos segmentos reais (teste)
    float s = 0.0f;
    for (int i = 1; i < c.n; ++i) {
        const float a = c.p[i][0] - c.p[i - 1][0], b = c.p[i][1] - c.p[i - 1][1], d = c.p[i][2] - c.p[i - 1][2];
        s += std::sqrt(a * a + b * b + d * d);
    }
    return s;
}

// v0.21.9 (3): cadeia de JUNTAS com atraso (follow-through). Cada junta i guarda dois angulos (a[i][0] = balanco lateral em torno de z,
// a[i][1] = balanco frente/tras em torno de x). A raiz recebe um "impulso" de inercia (drive) e cada junta segue o angulo da anterior com
// uma mola amortecida (atraso crescente ate a ponta) + retorno ao repouso. Nenhuma posicao e simulada: so angulos pequenos (estavel).
struct Joints { static constexpr int N = 7; float a[N][2], w[N][2]; bool init = false; };
inline void jointsReset(Joints& j) { for (int i = 0; i < Joints::N; ++i) for (int q = 0; q < 2; ++q) j.a[i][q] = j.w[i][q] = 0.0f; j.init = true; }
inline void jointsStep(Joints& j, const float drive[2], float dt, float follow, float damp, float rest, float lim) {
    for (int i = 0; i < Joints::N; ++i)
        for (int q = 0; q < 2; ++q) {
            const float tgt = i == 0 ? drive[q] : j.a[i - 1][q];
            const float acc = follow * (tgt - j.a[i][q]) - damp * j.w[i][q] - rest * j.a[i][q];
            j.w[i][q] += acc * dt;
            j.a[i][q] += j.w[i][q] * dt;
            if (j.a[i][q] > lim) { j.a[i][q] = lim; if (j.w[i][q] > 0.0f) j.w[i][q] = 0.0f; }
            if (j.a[i][q] < -lim) { j.a[i][q] = -lim; if (j.w[i][q] < 0.0f) j.w[i][q] = 0.0f; }
        }
}

}  // namespace strand
