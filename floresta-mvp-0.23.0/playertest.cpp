#include "player.h"
#include <cstdio>
using namespace ply;
int main() {
    int fails = 0; auto CHECK = [&](bool c, const char* m) { if (!c) { std::printf("FALHOU: %s\n", m); ++fails; } };
    Player p; p.y = 5.0f;
    // no chao: nao pula duas vezes
    stepVertical(p, 5.0f, 0.016f); CHECK(p.grounded && p.y == 5.0f, "comeca no chao");
    CHECK(jump(p), "pulo no chao"); CHECK(!jump(p), "sem pulo duplo no ar");
    float maxY = p.y; int frames = 0;
    while (!p.grounded && frames < 1000) { CHECK(!jump(p), "sem pulo no ar"); stepVertical(p, 5.0f, 1.0f / 60.0f); maxY = std::max(maxY, p.y); ++frames; }
    CHECK(p.grounded && p.y == 5.0f && p.vy == 0.0f, "pousa");
    CHECK(maxY - 5.0f > 0.9f && maxY - 5.0f < 1.1f, "altura do pulo ~1 m");
    CHECK(frames > 30 && frames < 50, "tempo no ar ~0,63 s");
    // frame longo (dt = 0,05) tambem pousa e nao atravessa o chao
    Player q; jump(q); for (int i = 0; i < 100 && !q.grounded; ++i) stepVertical(q, 0.0f, 0.05f); CHECK(q.grounded && q.y == 0.0f, "dt grande");
    // rampa: sobe e desce colado no chao; degrau alto: cai
    Player r; stepVertical(r, 0.0f, 0.016f); stepVertical(r, 0.3f, 0.016f); CHECK(r.grounded && r.y == 0.3f, "sobe rampa");
    stepVertical(r, 0.0f, 0.016f); CHECK(r.grounded && r.y == 0.0f, "desce rampa suave");
    r.y = 2.0f; stepVertical(r, 0.0f, 0.016f); CHECK(!r.grounded, "cai do degrau alto");
    for (int i = 0; i < 200 && !r.grounded; ++i) { stepVertical(r, 0.0f, 0.016f); }
    CHECK(r.grounded && r.y == 0.0f, "pousa depois de cair");
    // camera
    chr::Character c; chr::Body b = chr::toBody(c); Player pl; float v[3];
    CHECK(b.radius > 0.2f && b.radius < 0.23f, "raio humano medio ~0,21");
    thirdPersonCam(pl, b, 0.0f, 0.0f, v); CHECK(std::fabs(v[0]) < 1e-5f && v[2] > 3.0f && v[1] > 1.0f, "3a pessoa atras (yaw 0 => +z)");
    firstPersonBody(pl, b, 0.0f, v); CHECK(v[2] > b.radius && v[2] < b.radius + 0.1f, "corpo recuado atras do olho");
    // o olho fica a frente da superficie frontal da capsula (nao bloqueia a visao)
    CHECK(0.0f < v[2] - b.radius, "olho fora da capsula");
    // maos (3a pessoa/bots): duas esferas simetricas nas laterais, na parte baixa, girando com o yaw
    float hd[2][3]; const float hr = chr::handRadius(b);
    handOffsets(b, 0.0f, hd);
    CHECK(hd[0][0] < -b.radius && hd[1][0] > b.radius, "maos nas laterais (yaw 0)");
    CHECK(std::fabs(hd[0][0] + hd[1][0]) < 1e-5f && std::fabs(hd[0][2]) < 1e-5f && hd[0][1] == hd[1][1], "maos simetricas");
    CHECK(hd[0][1] > hr && hd[0][1] < b.height * 0.6f, "maos na parte baixa do corpo");
    handOffsets(b, 90.0f, hd);   // yaw 90: direita do corpo = -z
    CHECK(std::fabs(hd[0][0]) < 1e-4f && std::fabs(hd[1][2]) > b.radius, "maos acompanham o yaw");
    CHECK(hr > 0.03f && hr < 0.1f, "mao pequena");
    handOffsets(b, 0.0f, hd);
    CHECK(hd[1][0] - hr > 0.38f / chr::kModelDepth * b.radius, "maos fora do quadril mais largo do modelo (feminino 0,38 m)");
    // 1a pessoa: posicao FIXA no referencial da camera para qualquer yaw/pitch (regressao: maos "rodando" ao inclinar)
    {
        Player q; q.x = 3.0f; q.y = 1.0f; q.z = -2.0f;
        float ref[3] = {}; bool first = true;
        for (float yaw : {0.0f, 40.0f, 170.0f, -75.0f}) for (float pitch : {0.0f, -40.0f, 50.0f, 85.0f}) {
            const float y = yaw * kDeg2Rad, p = pitch * kDeg2Rad, sy = std::sin(y), cy = std::cos(y), sp = std::sin(p), cp = std::cos(p);
            const float right[3] = {cy, 0.0f, -sy}, up[3] = {sp * sy, cp, sp * cy}, back[3] = {sy * cp, -sp, cy * cp};
            const float fwd[3] = {-back[0], -back[1], -back[2]};
            const float eye[3] = {q.x, q.y + eyeHeight(b), q.z};
            float org[3], h2[2][3]; firstPersonBody(q, b, yaw, org);
            firstPersonHands(b, eye, right, up, fwd, org, h2);
            float w[3]; for (int k = 0; k < 3; ++k) w[k] = org[k] + h2[1][k] - eye[k];   // mao direita, mundo -> camera
            const float cs[3] = {w[0]*right[0] + w[1]*right[1] + w[2]*right[2], w[0]*up[0] + w[1]*up[1] + w[2]*up[2],
                                 w[0]*fwd[0] + w[1]*fwd[1] + w[2]*fwd[2]};
            if (first) { for (int k = 0; k < 3; ++k) ref[k] = cs[k]; first = false;
                         CHECK(cs[0] > 0.2f && cs[1] < -0.2f && cs[2] > 0.4f, "mao a direita, abaixo e a frente do olhar"); }
            CHECK(std::fabs(cs[0] - ref[0]) < 1e-4f && std::fabs(cs[1] - ref[1]) < 1e-4f && std::fabs(cs[2] - ref[2]) < 1e-4f,
                  "mao fixa no referencial da camera (yaw/pitch)");
            // esquerda = espelho da direita
            float w0[3]; for (int k = 0; k < 3; ++k) w0[k] = org[k] + h2[0][k] - eye[k];
            CHECK(std::fabs(w0[0]*right[0] + w0[1]*right[1] + w0[2]*right[2] + cs[0]) < 1e-4f, "maos simetricas na 1a pessoa");
        }
    }
    std::puts(fails ? "FALHOU" : "testes do jogador OK"); return fails != 0;
}
