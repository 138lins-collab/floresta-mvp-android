// SPDX-License-Identifier: MIT
// ui_font.h - texto da interface com a fonte Inter (nao e mais fonte de pixel). Mantem a API antiga (emitText/textWidth dentro de glBegin(GL_QUADS)):
// os glifos viram quads em uma fila e sao desenhados (textura de alfa, filtro linear + mipmaps) logo no proximo glEnd(), na mesma ordem das caixas.
// Para saber a cor atual sem glGet (proibido dentro de glBegin), glColor* e glEnd sao redirecionados por macros no fim deste arquivo.
#pragma once
#include <cstdint>
#include <vector>
#include "ui_font_data.h"

namespace uifont {
struct Q { float x0, y0, x1, y1, u0, v0, u1, v1, c[4]; };
inline std::vector<Q>& queue() { static std::vector<Q> q; return q; }
inline float* cur() { static float c[4] = {1, 1, 1, 1}; return c; }
inline GLuint& tex() { static GLuint t = 0; return t; }
inline const float kScale = 0.0f;   // (reservado)

// Escala: a altura das maiusculas = 7 * px (como a fonte 5x7 antiga), entao os layouts continuam valendo.
inline float scaleFor(float px) { return 7.0f * px / kUiFontCap; }
inline float advance(unsigned char ch, float s) { return (ch >= 32 && ch < 127 ? kUiFontAdv[ch - 32] : 0.0f) * s; }
inline float width(const char* t, float px) {
    const float s = scaleFor(px); float w = 0.0f;
    for (; *t; ++t) w += advance(static_cast<unsigned char>(*t), s);
    return w;
}
inline void init() {
    if (tex()) return;
    std::vector<uint8_t> a(size_t(kUiFontW) * size_t(kUiFontH));
    size_t o = 0;
    for (size_t i = 0; i < sizeof kUiFontRle && o < a.size();) {
        if (kUiFontRle[i] == 0) { const size_t n = kUiFontRle[i + 1]; for (size_t k = 0; k < n && o < a.size(); ++k) a[o++] = 0; i += 2; }
        else a[o++] = kUiFontRle[i++];
    }
    glGenTextures(1, &tex());
    glBindTexture(GL_TEXTURE_2D, tex());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    int w = kUiFontW, h = kUiFontH, lvl = 0;
    std::vector<uint8_t> cur_ = a;
    for (;;) {   // mipmaps por media 2x2 (sem depender de glu)
        glTexImage2D(GL_TEXTURE_2D, lvl, GL_ALPHA, w, h, 0, GL_ALPHA, GL_UNSIGNED_BYTE, cur_.data());
        if (w == 1 && h == 1) break;
        const int nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
        std::vector<uint8_t> nx(size_t(nw) * size_t(nh));
        for (int y = 0; y < nh; ++y)
            for (int x = 0; x < nw; ++x) {
                const int x1 = std::min(w - 1, 2 * x + 1), y1 = std::min(h - 1, 2 * y + 1);
                nx[size_t(y) * size_t(nw) + size_t(x)] = uint8_t((int(cur_[size_t(2 * y) * size_t(w) + size_t(2 * x)]) + cur_[size_t(2 * y) * size_t(w) + size_t(x1)] + cur_[size_t(y1) * size_t(w) + size_t(2 * x)] + cur_[size_t(y1) * size_t(w) + size_t(x1)] + 2) / 4);
            }
        cur_.swap(nx); w = nw; h = nh; ++lvl;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
inline void emit(float x, float y, const char* t, float px) {
    const float s = scaleFor(px), base = y + 7.0f * px;   // y = topo das maiusculas
    for (; *t; ++t) {
        const unsigned char ch = static_cast<unsigned char>(*t);
        if (ch > 32 && ch < 127) {
            const int i = ch - 32, cx = (i % kUiFontCols) * kUiFontCW, cy = (i / kUiFontCols) * kUiFontCH;
            Q q;
            q.x0 = x - 4.0f * s; q.y0 = base - float(kUiFontBase) * s; q.x1 = q.x0 + float(kUiFontCW) * s; q.y1 = q.y0 + float(kUiFontCH) * s;
            q.u0 = float(cx) / float(kUiFontW); q.v0 = float(cy) / float(kUiFontH); q.u1 = float(cx + kUiFontCW) / float(kUiFontW); q.v1 = float(cy + kUiFontCH) / float(kUiFontH);
            for (int k = 0; k < 4; ++k) q.c[k] = cur()[k];
            queue().push_back(q);
        }
        x += advance(ch, s);
    }
}
inline void flush() {
    std::vector<Q>& q = queue();
    if (q.empty()) return;
    init();
    GLboolean tex2d = glIsEnabled(GL_TEXTURE_2D), blend = glIsEnabled(GL_BLEND);
    GLint bound = 0; glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
    GLint srcF = GL_SRC_ALPHA, dstF = GL_ONE_MINUS_SRC_ALPHA; glGetIntegerv(GL_BLEND_SRC, &srcF); glGetIntegerv(GL_BLEND_DST, &dstF);
    glEnable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, tex());
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glBegin(GL_QUADS);
    for (const Q& e : q) {
        glColor4f(e.c[0], e.c[1], e.c[2], e.c[3]);
        glTexCoord2f(e.u0, e.v0); glVertex2f(e.x0, e.y0);
        glTexCoord2f(e.u1, e.v0); glVertex2f(e.x1, e.y0);
        glTexCoord2f(e.u1, e.v1); glVertex2f(e.x1, e.y1);
        glTexCoord2f(e.u0, e.v1); glVertex2f(e.x0, e.y1);
    }
    glEnd();
    q.clear();
    glBindTexture(GL_TEXTURE_2D, GLuint(bound));
    if (!tex2d) glDisable(GL_TEXTURE_2D);
    if (!blend) glDisable(GL_BLEND);
    glBlendFunc(GLenum(srcF), GLenum(dstF));
    glColor4f(cur()[0], cur()[1], cur()[2], cur()[3]);
}
}  // namespace uifont

inline void uiColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { uifont::cur()[0] = r; uifont::cur()[1] = g; uifont::cur()[2] = b; uifont::cur()[3] = a; glColor4f(r, g, b, a); }
inline void uiColor3f(GLfloat r, GLfloat g, GLfloat b) { uiColor4f(r, g, b, 1.0f); }
inline void uiColor3fv(const GLfloat* v) { uiColor4f(v[0], v[1], v[2], 1.0f); }
inline void uiEnd() { glEnd(); uifont::flush(); }
#define glColor4f uiColor4f
#define glColor3f uiColor3f
#define glColor3fv uiColor3fv
#define glEnd uiEnd
