// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
// tex_gl.h - camada OpenGL 2.1 (compat) para tex_core.h. Inclua <SDL2/SDL_opengl.h> (ou GL/gl.h) ANTES.
//
//  * Upload   : indices (4 ou 8 bits) + paleta -> RGBA so na hora de subir (a RAM guarda apenas os indices).
//               Cutout: alpha 0 nos pixels transparentes; a cor deles vira a media das opacas
//               (sem "franja azul" com filtro/mipmap). Upload preguicoso: so o que for desenhado.
//  * Mipmaps  : cadeia completa feita na CPU (tex_mip.h, cobertura de alfa preservada nos recortes), enviada nivel a
//               nivel. Filtro de reducao trilinear (LINEAR_MIPMAP_LINEAR) + bias de LOD positivo (kLodBias*): os niveis
//               pequenos entram mais cedo => menos banda e sem cintilacao nas folhas e no chao distantes.
//               Ampliacao continua NEAREST (texels nitidos de perto) salvo setSmooth(true).
//  * VRAM     : texturas opacas sobem em 16 bits (GL_RGB5, com dither: metade da VRAM); recortes ficam em RGBA8,
//               porque o alfa fracionario das mipmaps precisa de mais de 1 bit. setCompress(false) desliga.
//  * Shader   : 1 programa minimo. Liquid = ondulacao senoidal de UV (2 ondas, ~2 texels, tileavel);
//               Cutout = discard por alpha. Sem shader (ou falha) cai no pipeline fixo:
//               alpha test + deslocamento de textura pela matriz de textura.
//  * Uso      : gl.begin(lib);  ...  gl.bind(lib, lib.resolve(face.tex, face.id));  glBegin(...)...  gl.end();
//               Ordene as faces pela textura resolvida para minimizar trocas de bind.
#pragma once
#include "tex_core.h"
#include "tex_mip.h"
#include <cstdio>

namespace tex {

#ifndef GL_ALPHA_TEST
#define GL_ALPHA_TEST 0x0BC0
#endif
#ifndef GL_GREATER
#define GL_GREATER 0x0204
#endif
#ifndef GL_REPEAT
#define GL_REPEAT 0x2901
#endif
#ifndef GL_NEAREST_MIPMAP_LINEAR
#define GL_NEAREST_MIPMAP_LINEAR 0x2702
#endif
#ifndef GL_LINEAR_MIPMAP_LINEAR
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#endif
#ifndef GL_RGB5
#define GL_RGB5 0x8050
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_TEXTURE_LOD_BIAS
#define GL_TEXTURE_LOD_BIAS 0x8501
#endif
#ifndef GL_TEXTURE_MATRIX_MODE_
#define GL_TEXTURE_MATRIX_MODE_ 0x1702  // GL_TEXTURE
#endif

// Bias de LOD (em niveis de mip): +1 = a textura passa para o nivel de metade da resolucao ~1 nivel antes.
constexpr float kLodBiasSolid = 0.5f;    // chao, casca, pele
constexpr float kLodBiasCutout = 1.0f;   // copas e arbustos (cobertura de alfa preservada, ver tex_mip.h)

struct GLFns {
    GLuint (*CreateShader)(GLenum);
    void   (*ShaderSource)(GLuint, GLsizei, const char* const*, const GLint*);
    void   (*CompileShader)(GLuint);
    void   (*GetShaderiv)(GLuint, GLenum, GLint*);
    void   (*GetShaderInfoLog)(GLuint, GLsizei, GLsizei*, char*);
    GLuint (*CreateProgram)();
    void   (*AttachShader)(GLuint, GLuint);
    void   (*LinkProgram)(GLuint);
    void   (*GetProgramiv)(GLuint, GLenum, GLint*);
    void   (*UseProgram)(GLuint);
    GLint  (*GetUniformLocation)(GLuint, const char*);
    void   (*Uniform1i)(GLint, GLint);
    void   (*Uniform1f)(GLint, GLfloat);
};

inline const char* kTexVert = R"GLSL(#version 120
varying vec2 vUV;
varying vec4 vCol;
void main() {
    vUV = gl_MultiTexCoord0.xy;
    vCol = gl_Color;
    gl_Position = ftransform();
}
)GLSL";

inline const char* kTexFrag = R"GLSL(#version 120
uniform sampler2D uTex;
uniform float uTime;     // 0..20*pi (laco sem emenda: 1.6 e 1.3 sao multiplos de 0.1)
uniform float uLiquid;   // 1 = ondular
uniform float uCut;      // 1 = descartar alpha < 0.5
uniform float uAmp;      // amplitude em fracao de tile (~2 texels)
varying vec2 vUV;
varying vec4 vCol;
void main() {
    vec2 uv = vUV;
    float shade = 1.0;
    if (uLiquid > 0.5) {
        // frequencias INTEIRAS por tile => a distorcao tambem repete sem emenda
        float a = sin(uv.y * 12.56637 + uTime * 1.6) + 0.5 * sin(uv.y * 25.13274 - uTime * 2.1);
        float b = sin(uv.x * 12.56637 + uTime * 1.3 + 1.7) + 0.5 * sin(uv.x * 25.13274 + uTime * 1.9);
        uv += vec2(a, b) * (uAmp * 0.6667);
        shade = 1.0 + 0.05 * sin((uv.x + uv.y) * 18.84956 + uTime * 2.5);   // brilho suave
    }
    vec4 c = texture2D(uTex, uv);
    if (uCut > 0.5 && c.a < 0.5) discard;
    gl_FragColor = vec4(c.rgb * vCol.rgb * shade, 1.0);
}
)GLSL";

class GLTextures {
public:
    using Loader = void* (*)(const char*);

    // get = SDL_GL_GetProcAddress. Retorna true se o shader esta ativo (false = pipeline fixo).
    bool initShader(Loader get) {
        if (!get) return false;
        bool ok = true;
        auto L = [&](auto& fn, const char* n) { fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(get(n)); ok &= fn != nullptr; };
        L(f_.CreateShader, "glCreateShader");   L(f_.ShaderSource, "glShaderSource");
        L(f_.CompileShader, "glCompileShader"); L(f_.GetShaderiv, "glGetShaderiv");
        L(f_.GetShaderInfoLog, "glGetShaderInfoLog"); L(f_.CreateProgram, "glCreateProgram");
        L(f_.AttachShader, "glAttachShader");   L(f_.LinkProgram, "glLinkProgram");
        L(f_.GetProgramiv, "glGetProgramiv");   L(f_.UseProgram, "glUseProgram");
        L(f_.GetUniformLocation, "glGetUniformLocation");
        L(f_.Uniform1i, "glUniform1i");         L(f_.Uniform1f, "glUniform1f");
        if (!ok) return false;
        const GLuint vs = compile(0x8B31, kTexVert), fs = compile(0x8B30, kTexFrag);
        if (!vs || !fs) return false;
        prog_ = f_.CreateProgram();
        f_.AttachShader(prog_, vs); f_.AttachShader(prog_, fs);
        f_.LinkProgram(prog_);
        GLint linked = 0;
        f_.GetProgramiv(prog_, 0x8B82, &linked);
        if (!linked) { prog_ = 0; return false; }
        uTime_ = f_.GetUniformLocation(prog_, "uTime");   uLiquid_ = f_.GetUniformLocation(prog_, "uLiquid");
        uCut_ = f_.GetUniformLocation(prog_, "uCut");     uAmp_ = f_.GetUniformLocation(prog_, "uAmp");
        f_.UseProgram(prog_);
        f_.Uniform1i(f_.GetUniformLocation(prog_, "uTex"), 0);
        f_.UseProgram(0);
        return true;
    }
    bool shaderActive() const { return prog_ != 0; }
    void setSmooth(bool linear) { smooth_ = linear; }   // false = texels nitidos de perto (estilo GoldSrc); chame antes do 1o bind
    void setCompress(bool on) { compress_ = on; }       // false = tudo em RGBA8 (sem 16 bits); chame antes do 1o bind
    size_t vramBytes() const { return vram_; }          // VRAM das texturas ja enviadas (com mipmaps)

    void begin(const TexLib& lib) {
        time_ = lib.liquidTime();
        if (prog_) { f_.UseProgram(prog_); f_.Uniform1f(uTime_, time_); }
        glEnable(GL_TEXTURE_2D);
    }
    void end() {
        if (prog_) f_.UseProgram(0);
        glDisable(GL_ALPHA_TEST);
        resetTexMatrix();
    }

    // Liga a textura (ja resolvida) e configura o comportamento do tipo dela.
    void bind(const TexLib& lib, int id) {
        if (id < 0 || id >= lib.size()) return;
        const Texture8& t = lib.get(id);
        if (size_t(id) >= ids_.size()) ids_.resize(size_t(lib.size()), 0);
        if (!ids_[size_t(id)]) ids_[size_t(id)] = upload(t);
        glBindTexture(GL_TEXTURE_2D, ids_[size_t(id)]);
        const bool cut = t.info.kind == Kind::Cutout, liq = t.info.kind == Kind::Liquid;
        if (prog_) {
            f_.Uniform1f(uLiquid_, liq ? 1.0f : 0.0f);
            f_.Uniform1f(uCut_, cut ? 1.0f : 0.0f);
            f_.Uniform1f(uAmp_, 2.0f / float(t.w));
        } else {
            if (cut) { glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f); } else glDisable(GL_ALPHA_TEST);
            if (liq) {   // fallback barato: balanco da textura inteira
                const float a = 2.0f / float(t.w);
                glMatrixMode(GL_TEXTURE_MATRIX_MODE_);
                glLoadIdentity();
                glTranslatef(std::sin(time_ * 1.6f) * a, std::cos(time_ * 1.3f) * a, 0.0f);
                glMatrixMode(GL_MODELVIEW);
                texMatDirty_ = true;
            } else resetTexMatrix();
        }
    }

    void release() {   // apague as texturas GL (ex.: antes de recarregar o WAD)
        for (GLuint& i : ids_) if (i) { glDeleteTextures(1, &i); i = 0; }
        vram_ = 0;
    }
    void invalidate(int id) { if (size_t(id) < ids_.size() && ids_[size_t(id)]) { glDeleteTextures(1, &ids_[size_t(id)]); ids_[size_t(id)] = 0; } }

private:
    GLuint compile(GLenum type, const char* src) {
        const GLuint s = f_.CreateShader(type);
        f_.ShaderSource(s, 1, &src, nullptr);
        f_.CompileShader(s);
        GLint ok = 0;
        f_.GetShaderiv(s, 0x8B81, &ok);
        if (!ok) { char log[512] = {0}; f_.GetShaderInfoLog(s, sizeof log, nullptr, log); std::fprintf(stderr, "tex shader: %s\n", log); return 0; }
        return s;
    }
    void resetTexMatrix() {
        if (!texMatDirty_) return;
        glMatrixMode(GL_TEXTURE_MATRIX_MODE_); glLoadIdentity(); glMatrixMode(GL_MODELVIEW);
        texMatDirty_ = false;
    }
    GLuint upload(const Texture8& t) {
        MipChain chain = buildMips(t);   // temporaria: so existe durante o upload
        const bool cut = t.info.kind == Kind::Cutout, pack16 = compress_ && !cut;
        GLuint id = 0;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smooth_ ? GL_LINEAR : GL_NEAREST);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, cut ? kLodBiasCutout : kLodBiasSolid);
        for (size_t l = 0; l < chain.size(); ++l) {
            MipLevel& m = chain[l];
            if (pack16) ditherRGB5(m);
            glTexImage2D(GL_TEXTURE_2D, int(l), pack16 ? GL_RGB5 : GL_RGBA8, m.w, m.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, m.rgba.data());
        }
        vram_ += chainBytes(chain, pack16 ? 2 : 4);
        return id;
    }

    GLFns  f_{};
    GLuint prog_ = 0;
    GLint  uTime_ = -1, uLiquid_ = -1, uCut_ = -1, uAmp_ = -1;
    std::vector<GLuint> ids_;
    float  time_ = 0.0f;
    bool   smooth_ = false, compress_ = true, texMatDirty_ = false;
    size_t vram_ = 0;
};

}  // namespace tex
