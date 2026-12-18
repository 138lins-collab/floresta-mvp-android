// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// character_view.h - previa 3D do personagem + cor/textura da pele (GL 2.1 compat, iluminacao fixa; custo desprezivel).
// Inclua depois de <SDL2/SDL_opengl.h> e "character.h".
//
// O corpo e o modelo-padrao do sexo (body_model.h), escalado pela altura e pela grossura do personagem; o desenho no jogo
// usa o mesmo modelo. + duas esferas pequenas = maos provisorias (posicao: ply::handOffsets em player.h).
// Uma regua lateral (marcas a cada 0,5 m) mostra a escala real: um kobold e um ogre cabem na mesma tela.
#pragma once
#include "body_model.h"
#include "character.h"
#include "player.h"
#include <algorithm>
#include <cmath>

namespace chr {

// Cor media da pele do modelo: usada nas maos (esferas sem textura) e no corpo quando as texturas estao desligadas.
inline const float* skinTone() {
    static const float kTone[3] = {0.945f, 0.776f, 0.592f};
    return kTone;
}

// Nome (na TexLib) da textura de pele do sexo (embutida de models/*.png em body_models.h; um textures.wad com o
// mesmo nome a substitui). Todas as racas usam a mesma pele: so a altura e a grossura mudam.
inline const char* skinTexture(Sex s, int hair = 0) {
    static const char* const kN[2][4] = {{"CORPO_M", "CORPO_M1", "CORPO_M2", "CORPO_M3"}, {"CORPO_F", "CORPO_F1", "CORPO_F2", "CORPO_F3"}};
    return kN[s == Sex::Male ? 0 : 1][hair < 0 ? 0 : (hair > 3 ? 3 : hair)];
}

// Quem desenha liga/desliga a textura da pele: begin() devolve a cor a usar (branca quando ha textura).
struct SkinHooks {
    const float* (*begin)(const struct Character&);   // personagem (pele/cabelo)
    void (*end)();
};

class Preview {
public:
    // Corpo (pes na origem; o chamador posiciona com glTranslatef). yawDeg: convencao do jogo (ply::handOffsets).
    void drawBody(const Body& b, Sex s, const float* rgb, float yawDeg, const Pose* pose = nullptr) const {
        if (pose) model_.drawPosed(b, s, rgb, yawDeg, *pose); else model_.draw(b, s, rgb, yawDeg);
    }

    void drawRobe(const Body& b, float yawDeg, const Pose* pose) const { model_.drawRobe(b, yawDeg, pose ? *pose : Pose()); }   // v0.21.6

    // Maos: off = deslocamento de cada uma em relacao a origem do corpo (ply::handOffsets).
    void drawHands(const Body& b, const float* rgb, const float off[2][3]) const {
        const float hr = handRadius(b);
        glColor3fv(rgb);
        for (int i = 0; i < 2; ++i) {
            glPushMatrix();
            glTranslatef(off[i][0], off[i][1], off[i][2]);
            glScalef(hr, hr, hr);
            glCallList(sphere_);
            glPopMatrix();
        }
    }

    void build() {   // chamar com o contexto GL ativo
        model_.build();
        constexpr int kSlices = 12, kStacks = 6;
        constexpr float kPi = 3.14159265f;
        sphere_ = glGenLists(1);
        glNewList(sphere_, GL_COMPILE);   // esfera de raio 1, UV esferico (1 volta da textura)
        for (int j = 0; j < kStacks * 2; ++j) {
            const float a0 = kPi * (float(j) / (kStacks * 2) - 0.5f), a1 = kPi * (float(j + 1) / (kStacks * 2) - 0.5f);
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= kSlices; ++i) {
                const float t = 2.0f * kPi * float(i) / kSlices, c = std::cos(t), s = std::sin(t), u = float(i) / kSlices;
                glNormal3f(c * std::cos(a1), std::sin(a1), s * std::cos(a1));
                glTexCoord2f(u, float(j + 1) / (kStacks * 2)); glVertex3f(c * std::cos(a1), std::sin(a1), s * std::cos(a1));
                glNormal3f(c * std::cos(a0), std::sin(a0), s * std::cos(a0));
                glTexCoord2f(u, float(j) / (kStacks * 2));     glVertex3f(c * std::cos(a0), std::sin(a0), s * std::cos(a0));
            }
            glEnd();
        }
        glEndList();
    }
    void release() {
        if (sphere_) glDeleteLists(sphere_, 1);
        sphere_ = 0;
        model_.release();
    }

    // Desenha dentro do retangulo (x, y, w, h) em pixels (origem embaixo-esquerda). c == nullptr: so o cenario.
    // skin (opcional): liga a textura de pele do personagem durante o desenho do corpo (nao das maos).
    // bg: cor de fundo (nullptr = padrao). extra: chamado depois do corpo, com a matriz na origem do corpo (equipamento, itens nas maos);
    // hands = maos desta previa (ply::handOffsets, yaw 0).
    typedef void (*Extra)(const Body& b, const float hands[2][3], void* user);
    void draw(const Character* c, int x, int y, int w, int h, const SkinHooks* skin = nullptr, bool ruler = true, const float* bg = nullptr, Extra extra = nullptr, void* user = nullptr) {
        glViewport(x, y, w, h);
        glEnable(GL_SCISSOR_TEST); glScissor(x, y, w, h);
        if (bg) glClearColor(bg[0], bg[1], bg[2], 1.0f); else glClearColor(0.10f, 0.13f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_SCISSOR_TEST);

        const float tanY = std::tan(19.0f * 3.14159265f / 180.0f), tanX = tanY * float(w) / float(h > 0 ? h : 1), zn = 0.5f;
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        glFrustum(-zn * tanX, zn * tanX, -zn * tanY, zn * tanY, zn, 50.0f);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
const float bodyH = c ? toBody(*c).height : 1.7f;
        if (headY > 0.0f) { glTranslatef(0.0f, 0.0f, -std::max(0.62f, 1.35f * bodyH / 1.7f)); glTranslatef(0.0f, -headY, 0.0f); }   // rosto: camera perto da cabeca
        else if (!ruler) { const float k = std::min(4.5f, std::max(0.7f, 2.3f / bodyH)); glTranslatef(0.0f, 0.0f, -5.9f); glRotatef(8.0f, 1.0f, 0.0f, 0.0f); glScalef(k, k, k); glTranslatef(0.0f, -0.5f * bodyH, 0.0f); }   // inventario: enquadra o corpo todo
        else { glTranslatef(0.0f, 0.0f, -5.9f); glRotatef(10.0f, 1.0f, 0.0f, 0.0f); glTranslatef(0.0f, -1.6f, 0.0f); }

        glEnable(GL_DEPTH_TEST); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D); glDisable(GL_BLEND);
        glDisable(GL_LIGHT0); glDisable(GL_LIGHT2);   // a cena do jogo religa as suas a cada quadro
        const GLfloat amb[4] = {0.34f, 0.34f, 0.36f, 1.0f}, dif[4] = {0.85f, 0.82f, 0.78f, 1.0f}, pos[4] = {0.45f, 0.75f, 0.65f, 0.0f};
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, dif); glLightfv(GL_LIGHT1, GL_POSITION, pos);
        glEnable(GL_LIGHT1); glEnable(GL_LIGHTING);

        glColor3f(0.17f, 0.21f, 0.17f);   // chao
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 1.0f, 0.0f); glVertex3f(0.0f, 0.0f, 0.0f);
        for (int i = 0; i <= 24; ++i) glVertex3f(std::cos(float(i) * 0.2617994f) * 1.7f, 0.0f, std::sin(float(i) * 0.2617994f) * 1.7f);
        glEnd();

        if (c) {
            const Body b = toBody(*c);
            float hands[2][3];
            ply::handOffsets(b, 0.0f, hands);   // yaw 0: de frente para a camera da previa
            drawBody(b, c->sex, skin ? skin->begin(*c) : c->skinRGB, 180.0f);   // 180: de frente para a camera da previa
            if (skin) skin->end();
            drawHands(b, c->skinRGB, hands);
            if (extra) extra(b, hands, user);
        }

        if (!ruler) return;
        glDisable(GL_LIGHTING);           // regua: marcas a cada 0,5 m, maiores em 1, 2 e 3 m
        glColor3f(0.62f, 0.64f, 0.62f);
        glBegin(GL_LINES);
        glVertex3f(-1.5f, 0.0f, 0.0f); glVertex3f(-1.5f, 3.5f, 0.0f);
        for (int i = 0; i <= 7; ++i) { const float m = 0.5f * float(i); glVertex3f(-1.5f, m, 0.0f); glVertex3f(-1.5f + (i % 2 ? 0.12f : 0.26f), m, 0.0f); }
        glEnd();
    }

public:
    float headY = 0.0f;   // > 0: enquadra o rosto a essa altura (m) em vez do corpo inteiro
private:
    GLuint sphere_ = 0;
    BodyModel model_;   // modelos masculino/feminino (tambem usados pelo jogo: jogador e bots)
};

}  // namespace chr
