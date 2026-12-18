// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// inventory_art.h - objetos low-poly gerados no codigo (sem arquivos): icones 3D dos espacos, itens no cenario e equipamento
// desenhado sobre o corpo. Tudo em GL imediato; poucas dezenas de triangulos por item.
#pragma once
#include "inventory.h"
#include <cmath>

namespace art {

// manual = true: sombreamento feito aqui (sem luz GL; icones e itens no cenario). false: so normais + cor (corpo e previa, que ja tem luz).
inline bool gManual = true;
inline float gBright = 1.0f;

inline void tri(const float* a, const float* b, const float* c, const float* col) {
    float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    const float l = std::sqrt(nx * nx + ny * ny + nz * nz) + 1e-9f;
    nx /= l; ny /= l; nz /= l;
    if (gManual) {
        const float sh = (0.50f + 0.50f * std::fmax(0.0f, nx * 0.42f + ny * 0.80f + nz * 0.43f)) * gBright;
        glColor3f(std::fmin(1.0f, col[0] * sh), std::fmin(1.0f, col[1] * sh), std::fmin(1.0f, col[2] * sh));
    } else {
        glColor3fv(col);
        glNormal3f(nx, ny, nz);
    }
    glVertex3fv(a); glVertex3fv(b); glVertex3fv(c);
}
inline void quad(const float* a, const float* b, const float* c, const float* d, const float* col) { tri(a, b, c, col); tri(a, c, d, col); }

inline void box(float cx, float cy, float cz, float hx, float hy, float hz, const float* col) {
    const float p[8][3] = {{cx - hx, cy - hy, cz - hz}, {cx + hx, cy - hy, cz - hz}, {cx + hx, cy + hy, cz - hz}, {cx - hx, cy + hy, cz - hz},
                           {cx - hx, cy - hy, cz + hz}, {cx + hx, cy - hy, cz + hz}, {cx + hx, cy + hy, cz + hz}, {cx - hx, cy + hy, cz + hz}};
    glBegin(GL_TRIANGLES);
    quad(p[4], p[5], p[6], p[7], col);   // +z
    quad(p[1], p[0], p[3], p[2], col);   // -z
    quad(p[5], p[1], p[2], p[6], col);   // +x
    quad(p[0], p[4], p[7], p[3], col);   // -x
    quad(p[7], p[6], p[2], p[3], col);   // +y
    quad(p[0], p[1], p[5], p[4], col);   // -y
    glEnd();
}

// Elipsoide facetado entre as latitudes lat0..lat1 (radianos, -pi/2..pi/2); jitter deforma as facetas (pedras).
inline void ball(float cx, float cy, float cz, float rx, float ry, float rz, const float* col, int sl = 8, int st = 4, float lat0 = -1.5707963f, float lat1 = 1.5707963f, float jit = 0.0f) {
    auto P = [&](int i, int j, float* o) {
        const float la = lat0 + (lat1 - lat0) * float(j) / float(st), lo = 6.2831853f * float(i % sl) / float(sl);
        const float k = 1.0f + jit * std::sin(float(i * 7 + j * 13) * 1.7f);
        o[0] = cx + rx * k * std::cos(la) * std::cos(lo); o[1] = cy + ry * k * std::sin(la); o[2] = cz + rz * k * std::cos(la) * std::sin(lo);
    };
    glBegin(GL_TRIANGLES);
    for (int j = 0; j < st; ++j)
        for (int i = 0; i < sl; ++i) {
            float a[3], b[3], c[3], d[3];
            P(i, j, a); P(i + 1, j, b); P(i + 1, j + 1, c); P(i, j + 1, d);
            tri(a, d, c, col); tri(a, c, b, col);
        }
    glEnd();
}

// Cilindro entre dois pontos.
inline void cyl(float x0, float y0, float z0, float x1, float y1, float z1, float r, const float* col, int sides = 6) {
    float ax = x1 - x0, ay = y1 - y0, az = z1 - z0;
    const float al = std::sqrt(ax * ax + ay * ay + az * az) + 1e-9f;
    ax /= al; ay /= al; az /= al;
    float ux = 0.0f, uy = 1.0f, uz = 0.0f;
    if (std::fabs(ay) > 0.9f) { ux = 1.0f; uy = 0.0f; }
    float sx = ay * uz - az * uy, sy = az * ux - ax * uz, sz = ax * uy - ay * ux;
    const float sl = std::sqrt(sx * sx + sy * sy + sz * sz) + 1e-9f;
    sx /= sl; sy /= sl; sz /= sl;
    const float tx = ay * sz - az * sy, ty = az * sx - ax * sz, tz = ax * sy - ay * sx;
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < sides; ++i) {
        const float a0 = 6.2831853f * float(i) / float(sides), a1 = 6.2831853f * float(i + 1) / float(sides);
        float p0[3], p1[3], q0[3], q1[3];
        for (int k = 0; k < 3; ++k) {
            const float d0 = std::cos(a0) * (k == 0 ? sx : k == 1 ? sy : sz) + std::sin(a0) * (k == 0 ? tx : k == 1 ? ty : tz);
            const float d1 = std::cos(a1) * (k == 0 ? sx : k == 1 ? sy : sz) + std::sin(a1) * (k == 0 ? tx : k == 1 ? ty : tz);
            const float b0 = k == 0 ? x0 : k == 1 ? y0 : z0, e0 = k == 0 ? x1 : k == 1 ? y1 : z1;
            p0[k] = b0 + d0 * r; p1[k] = b0 + d1 * r; q0[k] = e0 + d0 * r; q1[k] = e0 + d1 * r;
        }
        quad(p0, q0, q1, p1, col);
        const float c0[3] = {x1, y1, z1}, c1[3] = {x0, y0, z0};
        tri(c0, q0, q1, col);
        tri(c1, p1, p0, col);
    }
    glEnd();
}

inline void shade(const float* c, float k, float* o) { for (int i = 0; i < 3; ++i) o[i] = std::fmin(1.0f, c[i] * k); }

// Objeto isolado (icone / cenario): cabe em ~[-0.5, 0.5]; origem no centro. Novos itens entram como novos cases.
inline void drawItem(int id, bool lit = false) {
    using namespace inv;
    const float* c = def(id).col;
    float d[3];
    shade(c, 0.6f, d);
    const float flame[3] = {1.0f, 0.62f, 0.12f}, ember[3] = {0.20f, 0.16f, 0.14f};
    switch (id) {
        case kTorch:
            cyl(-0.34f, -0.30f, 0.0f, 0.22f, 0.30f, 0.0f, 0.075f, c, 6);
            cyl(0.18f, 0.24f, 0.0f, 0.30f, 0.36f, 0.0f, 0.11f, d, 6);
            ball(0.36f, 0.42f, 0.0f, 0.12f, 0.15f, 0.12f, lit ? flame : ember, 6, 3);
            break;
        case kRobe: {   // v0.21.6: capuz + corpo em cone + barra roxa
            const float purple[3] = {0.45f, 0.20f, 0.68f};
            cyl(0.0f, -0.42f, 0.0f, 0.0f, 0.05f, 0.0f, 0.34f, c, 10);
            cyl(0.0f, -0.46f, 0.0f, 0.0f, -0.38f, 0.0f, 0.36f, purple, 10);
            ball(0.0f, 0.30f, 0.0f, 0.20f, 0.24f, 0.20f, c, 8, 4);
            break;
        }
        default: break;
    }
}

}  // namespace art
