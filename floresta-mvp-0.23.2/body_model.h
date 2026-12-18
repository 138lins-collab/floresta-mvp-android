// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// body_model.h - modelos-padrao do corpo (masculino e feminino, 220 triangulos cada; dados em body_models.h).
// Inclua depois de <SDL2/SDL_opengl.h> e "character.h".
//
// Cada modelo vira UMA display list, criada uma vez (build) e compartilhada por jogador, bots e previa. Altura e grossura
// do personagem entram so como glScalef na hora de desenhar (toModelScale, character.h): nenhuma lista e refeita quando o
// personagem muda. As normais sobem corretas com escala nao uniforme porque o GL usa a inversa transposta da matriz e
// o jogo liga GL_NORMALIZE (o shader tambem normaliza).
#pragma once
#include "body_caps.h"
#include "body_joints.h"
#include "body_models.h"
#include "character.h"
#include "robe.h"

namespace chr {

// Pose procedural (anim.h): coxa (graus, + = para frente) e flexao do joelho por perna, deslocamento vertical do quadril e inclinacao do tronco.
struct Pose {
    float thigh[2] = {0, 0}, flex[2] = {0, 0};
    float pelvis = 0, lean = 0;
    float roll = 0, skirt = 0;          // v0.21.7: banking do tronco (+ = topo para a esquerda do personagem) e balanco da saia do roupao (graus)
    float headYaw = 0, headPitch = 0;   // graus: cabeca em relacao ao tronco (+ yaw = para a esquerda do personagem, + pitch = olhar para cima)
};

class BodyModel {
public:
    BodyModel() = default;
    BodyModel(const BodyModel&) = delete;
    BodyModel& operator=(const BodyModel&) = delete;

    void build() {   // chamar com o contexto GL ativo
        release();
        list_[0] = compile(kMaleGeo);
        list_[1] = compile(kFemaleGeo);
        for (int m = 0; m < 2; ++m)
            for (int p = 0; p < kBodyParts; ++p) part_[m][p] = compilePart(m ? kFemaleGeo : kMaleGeo, p);
        for (int m = 0; m < 2; ++m) torsoV_[m] = buildPart(m ? kFemaleGeo : kMaleGeo, kBodyTris, 0);   // tronco para a pele do pescoco (cabeca girando)
        for (int p = 0; p < 3; ++p) {   // roupao (robe.h)
            std::vector<float> v;
            if (p == 0) robe::buildTorso(v); else if (p == 1) robe::buildHood(v); else robe::buildSkirt(v);
            robe_[p] = glGenLists(1);
            glNewList(robe_[p], GL_COMPILE);
            glBegin(GL_TRIANGLES);
            for (size_t i = 0; i < v.size(); i += 8) { glNormal3f(v[i + 3], v[i + 4], v[i + 5]); glTexCoord2f(v[i + 6], v[i + 7]); glVertex3f(v[i], v[i + 1], v[i + 2]); }
            glEnd();
            glEndList();
        }
    }
    void release() {
        for (GLuint& l : list_) { if (l) glDeleteLists(l, 1); l = 0; }
        for (auto& m : part_) for (GLuint& l : m) { if (l) glDeleteLists(l, 1); l = 0; }
        for (GLuint& l : robe_) { if (l) glDeleteLists(l, 1); l = 0; }
    }

    // Pes na origem da matriz atual. yawDeg segue a convencao do jogo (0 = de frente para -z; frente = (-sin, -cos));
    // o rosto do modelo olha para +z, por isso o giro extra de 180 graus. rgb: cor (branca quando ha textura).
    void draw(const Body& b, Sex s, const float* rgb, float yawDeg) const {
        const GLuint l = list_[s == Sex::Male ? 0 : 1];
        if (!l) return;
        const ModelScale k = toModelScale(b);
        glColor3fv(rgb);
        glPushMatrix();
        glRotatef(yawDeg + 180.0f, 0.0f, 1.0f, 0.0f);
        glScalef(k.xz, k.y, k.xz);
        glCallList(l);
        glPopMatrix();
    }

    // Mesmo modelo, em pecas rigidas (tronco/cabeca, e coxa + canela de cada perna) movidas pela pose: cada triangulo vai para a peca do seu centro.
    void drawPosed(const Body& b, Sex s, const float* rgb, float yawDeg, const Pose& p) const {
        const int m = s == Sex::Male ? 0 : 1;
        if (!part_[m][0]) return;
        const ModelScale k = toModelScale(b);
        glColor3fv(rgb);
        glPushMatrix();
        glRotatef(yawDeg + 180.0f, 0.0f, 1.0f, 0.0f);
        glScalef(k.xz, k.y, k.xz);
        glPushMatrix();   // tronco: sobe/desce com o quadril e inclina para frente em torno dele
        glTranslatef(0.0f, p.pelvis + kHipY, 0.0f);
        glRotatef(-p.roll, 0.0f, 0.0f, 1.0f);
        glRotatef(p.lean, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -kHipY, 0.0f);
        if (std::fabs(p.headYaw) + std::fabs(p.headPitch) > 0.05f) drawTorsoSkinned(m, p.headYaw, p.headPitch);
        else glCallList(part_[m][0]);
        glTranslatef(0.0f, kNeckY, 0.0f);   // cabeca: gira no pescoco, junto com o tronco
        glRotatef(p.headYaw, 0.0f, 1.0f, 0.0f);
        glRotatef(-p.headPitch, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -kNeckY, 0.0f);
        glCallList(part_[m][5]);
        glPopMatrix();
        for (int i = 0; i < 2; ++i) {   // perna i = lado -x (0) ou +x (1)
            const float hx = i == 0 ? -kHipX : kHipX;
            glPushMatrix();
            glTranslatef(hx, kHipY + p.pelvis, 0.0f);
            glRotatef(-p.thigh[i], 1.0f, 0.0f, 0.0f);   // + = coxa para frente (+z)
            glTranslatef(-hx, -kHipY, 0.0f);
            glCallList(part_[m][1 + 2 * i]);
            glTranslatef(hx, kKneeY, 0.0f);
            glRotatef(p.flex[i], 1.0f, 0.0f, 0.0f);     // joelho dobra para tras
            glTranslatef(-hx, -kKneeY, 0.0f);
            glCallList(part_[m][2 + 2 * i]);
            glPopMatrix();
        }
        glPopMatrix();
    }

    // v0.21.6: roupao por cima do corpo (mesma cadeia de transformacoes de drawPosed). Textura ROBE ja ligada pelo chamador.
    void drawRobe(const Body& b, float yawDeg, const Pose& p) const {
        if (!robe_[0]) return;
        const ModelScale k = toModelScale(b);
        glColor3f(1.0f, 1.0f, 1.0f);
        glPushMatrix();
        glRotatef(yawDeg + 180.0f, 0.0f, 1.0f, 0.0f);
        glScalef(k.xz, k.y, k.xz);
        glPushMatrix();   // tronco + capuz
        glTranslatef(0.0f, p.pelvis + kHipY, 0.0f);
        glRotatef(-p.roll, 0.0f, 0.0f, 1.0f);
        glRotatef(p.lean, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -kHipY, 0.0f);
        glCallList(robe_[0]);
        glTranslatef(0.0f, kNeckY, 0.0f);
        glRotatef(p.headYaw, 0.0f, 1.0f, 0.0f);
        glRotatef(-p.headPitch, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -kNeckY, 0.0f);
        glCallList(robe_[1]);
        glPopMatrix();
        glPushMatrix();   // saia: pende do quadril; balanca com as pernas, acompanha metade da inclinacao
        glTranslatef(0.0f, p.pelvis + kHipY, 0.0f);
        glRotatef(-p.roll * 0.5f, 0.0f, 0.0f, 1.0f);
        glRotatef(0.5f * p.lean + 0.30f * (p.thigh[0] + p.thigh[1]) + p.skirt, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -kHipY, 0.0f);
        glCallList(robe_[2]);
        glPopMatrix();
        glPopMatrix();
    }

private:
    // v0.21.7: "pele" do pescoco: os vertices do tronco acima de ~1,58 acompanham a rotacao da cabeca com peso crescente ate 1,75 (anel da cabeca),
    // entao o alargamento do pescoco/ombros gira junto em vez de ficar parado enquanto so a metade de cima vira.
    void drawTorsoSkinned(int m, float yawDeg, float pitchDeg) const {
        const float ya = yawDeg * 0.017453292f, pb = -pitchDeg * 0.017453292f;
        const float cy = std::cos(ya), sy = std::sin(ya), cx = std::cos(pb), sx = std::sin(pb);
        auto rot = [&](float x, float y, float z, float* o) {   // Ry * Rx
            const float y1 = y * cx - z * sx, z1 = y * sx + z * cx;
            o[0] = x * cy + z1 * sy; o[1] = y1; o[2] = -x * sy + z1 * cy;
        };
        glBegin(GL_TRIANGLES);
        const std::vector<float>& v = torsoV_[m];
        for (size_t t = 0; t < v.size() / 18; ++t) {
            const float* q = &v[t * 18];
            float n[3]; rot(q[0], q[1], q[2], n);
            float nm[3] = {q[0], q[1], q[2]};
            for (int k = 0; k < 3; ++k) {
                const float* s = q + 3 + 5 * k;
                float w = (s[1] - 1.58f) / 0.17f; w = w < 0.0f ? 0.0f : (w > 1.0f ? 1.0f : w); w = w * w * (3.0f - 2.0f * w);
                float r[3]; rot(s[0], s[1] - kNeckY, s[2], r);
                const float px = s[0] + (r[0] - s[0]) * w, py = s[1] + (r[1] + kNeckY - s[1]) * w, pz = s[2] + (r[2] - s[2]) * w;
                const float wn = w;   // normal: mistura pela media do triangulo (o modelo tem sombreamento chapado)
                glNormal3f(nm[0] + (n[0] - nm[0]) * wn, nm[1] + (n[1] - nm[1]) * wn, nm[2] + (n[2] - nm[2]) * wn);
                glTexCoord2f(s[3], s[4]);
                glVertex3f(px, py, pz);
            }
        }
        glEnd();
    }
    std::vector<float> torsoV_[2];
    GLuint robe_[3] = {0, 0, 0};
    static GLuint compilePart(const float* g, int part) {   // peca rigida + tampas dos aneis abertos (body_caps.h)
        const std::vector<float> v = buildPart(g, kBodyTris, part);
        const GLuint l = glGenLists(1);
        glNewList(l, GL_COMPILE);
        glBegin(GL_TRIANGLES);
        for (size_t t = 0; t < v.size() / 18; ++t) {
            const float* q = &v[t * 18];
            glNormal3fv(q);
            for (int k = 0; k < 3; ++k) { glTexCoord2f(q[3 + 5 * k + 3], q[3 + 5 * k + 4]); glVertex3f(q[3 + 5 * k], q[3 + 5 * k + 1], q[3 + 5 * k + 2]); }
        }
        glEnd();
        glEndList();
        return l;
    }
    static GLuint compile(const float* g) {
        const GLuint l = glGenLists(1);
        glNewList(l, GL_COMPILE);
        glBegin(GL_TRIANGLES);
        for (int t = 0; t < kBodyTris; ++t, g += 18) {
            glNormal3fv(g);   // normal da face (modelo com sombreamento chapado, como o original)
            for (int v = 0; v < 3; ++v) {
                glTexCoord2f(g[3 + 5 * v + 3], g[3 + 5 * v + 4]);
                glVertex3f(g[3 + 5 * v], g[3 + 5 * v + 1], g[3 + 5 * v + 2]);
            }
        }
        glEnd();
        glEndList();
        return l;
    }

    GLuint list_[2] = {0, 0};   // [0] masculino, [1] feminino
    GLuint part_[2][kBodyParts] = {};    // pecas da pose (drawPosed)
};

}  // namespace chr
