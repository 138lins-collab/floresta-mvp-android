// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
// Teste do upload de tex_gl.h com um OpenGL FALSO (so grava as chamadas; nao precisa de GPU nem de SDL):
//   g++ -std=c++17 -O1 -Wall -Wextra texgl_test.cpp -o texgl_test && ./texgl_test
#include <cstdint>
#include <cstdio>
#include <vector>
typedef unsigned int GLenum, GLuint; typedef int GLint, GLsizei; typedef float GLfloat; typedef unsigned char GLboolean;
#define GL_TEXTURE_2D 0x0DE1
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_MODELVIEW 0x1700
struct Call { int level, w, h; GLenum internal; };
static std::vector<Call> gUp; static std::vector<std::pair<GLenum, float>> gParam; static GLuint gNext = 1;
inline void glEnable(GLenum) {} inline void glDisable(GLenum) {} inline void glAlphaFunc(GLenum, float) {}
inline void glMatrixMode(GLenum) {} inline void glLoadIdentity() {} inline void glTranslatef(float, float, float) {}
inline void glGenTextures(GLsizei n, GLuint* o) { for (int i = 0; i < n; ++i) o[i] = gNext++; }
inline void glDeleteTextures(GLsizei, const GLuint*) {} inline void glBindTexture(GLenum, GLuint) {} inline void glPixelStorei(GLenum, GLint) {}
inline void glTexParameteri(GLenum, GLenum p, GLint v) { gParam.push_back({p, float(v)}); }
inline void glTexParameterf(GLenum, GLenum p, GLfloat v) { gParam.push_back({p, v}); }
inline void glTexImage2D(GLenum, GLint l, GLint f, GLsizei w, GLsizei h, GLint, GLenum, GLenum, const void* d) { if (d) gUp.push_back({l, w, h, GLenum(f)}); }
#include "tex_gl.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static float param(GLenum p) { float v = -1; for (auto& q : gParam) if (q.first == p) v = q.second; return v; }

int main() {
    tex::TexLib lib; uint8_t pal[768] = {}; pal[765] = 0; pal[766] = 0; pal[767] = 255;
    std::vector<uint8_t> px(192 * 256, 3), cut(64 * 64, 255);
    for (size_t i = 0; i < cut.size(); i += 5) cut[i] = 0;
    lib.add("PELE", 192, 256, px.data(), pal, 256, tex::TexLib::Policy::Reject);          // opaca, indices 0..15 => 4 bits
    lib.add("{FOLHA", 64, 64, cut.data(), pal, 256, tex::TexLib::Policy::Reject);         // recorte
    CHECK(lib.get(0).bits == 4);
    tex::GLTextures gl;

    gl.begin(lib); gl.bind(lib, 0); gl.end();                                              // opaca
    CHECK(int(gUp.size()) == tex::mipLevels(192, 256));                                    // cadeia completa, 1 envio por nivel
    for (size_t l = 0; l < gUp.size(); ++l) CHECK(gUp[l].level == int(l) && gUp[l].internal == GL_RGB5);   // 16 bits
    CHECK(gUp.front().w == 192 && gUp.front().h == 256 && gUp.back().w == 1 && gUp.back().h == 1);
    CHECK(param(GL_TEXTURE_MIN_FILTER) == float(GL_LINEAR_MIPMAP_LINEAR) && param(GL_TEXTURE_MAG_FILTER) == float(GL_NEAREST));
    CHECK(param(GL_TEXTURE_LOD_BIAS) == tex::kLodBiasSolid);
    const size_t v1 = gl.vramBytes();
    CHECK(v1 > size_t(192) * 256 * 2);                                                    // nivel 0 em 2 bytes/texel + as mipmaps
    CHECK(v1 < size_t(192) * 256 * 4);                                                     // menos que o nivel 0 em RGBA8

    gUp.clear(); gParam.clear();
    gl.begin(lib); gl.bind(lib, 1); gl.end();                                              // recorte: RGBA8, bias maior
    CHECK(int(gUp.size()) == tex::mipLevels(64, 64));
    for (auto& u : gUp) CHECK(u.internal == GL_RGBA8);
    CHECK(param(GL_TEXTURE_LOD_BIAS) == tex::kLodBiasCutout && tex::kLodBiasCutout > tex::kLodBiasSolid);

    gUp.clear(); gl.begin(lib); gl.bind(lib, 0); gl.bind(lib, 1); gl.end();               // ja enviadas: nada novo
    CHECK(gUp.empty());

    tex::GLTextures off; off.setCompress(false); off.setSmooth(true); gUp.clear(); gParam.clear();
    off.begin(lib); off.bind(lib, 0); off.end();
    for (auto& u : gUp) CHECK(u.internal == GL_RGBA8);                                     // sem compressao: tudo RGBA8
    CHECK(param(GL_TEXTURE_MAG_FILTER) == float(GL_LINEAR));
    CHECK(off.vramBytes() > v1);

    if (fails) std::printf("%d FALHA(S)\n", fails); else std::printf("upload GL (falso): OK  (opaca 192x256: %zu KB em 16 bits, contra %zu KB em RGBA8)\n", v1 / 1024, off.vramBytes() / 1024);
    return fails != 0;
}
