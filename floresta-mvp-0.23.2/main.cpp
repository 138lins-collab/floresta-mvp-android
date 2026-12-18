// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
// Floresta MVP v0.9 - FPS 3D minimalista em C++17 + SDL2 + OpenGL 2.1 (compat)
//
// Menu inicial: JOGAR / NOVO MUNDO (semente, arvores) / SAIR
// Todo jogo novo (JOGAR sem mundo, ou NOVO MUNDO > CRIAR PERSONAGEM) passa antes pela tela PERSONAGEM.
// Mundo procedural: planicies e montanhas (heightmap 81x81 gerado por ruido), floresta por semente
// Controles: W A S D mover | ESPACO pula | V camera 1a/3a pessoa | mouse olhar | T hora do dia | Q qualidade
//            E: pega a tocha da parede | 1: mao | 2: tocha (v0.19.0: a lanterna foi removida)
//            ESC menu de pausa (W/S + Enter ou mouse) | F11 tela cheia
// Opcoes:    --fullscreen / -f      --quality=auto|low|medium|high      --no-textures      --no-compress (texturas em RGBA8)
//
// Niveis de qualidade (desce sozinho se o FPS cair; "Baixo" = pipeline fixo v0.2):
//   Baixo : iluminacao fixa do OpenGL + sol/lua visiveis + feixe da lanterna
//   Medio : + PBR (GGX) em shader GLSL 1.20 + GI pre-calculada (lightmap) + espalhamento
//             atmosferico analitico (nevoa com brilho em direcao ao sol/lua)
//   Alto  : + luz volumetrica em meia resolucao (raios de sol/lua entre montanhas e copas,
//             ray-march de 10 passos + reprojecao temporal, fase Henyey-Greenstein g = 0,6)
//
// v0.21.9 - tipos de cabelo (liso..muito crespo, fino/medio/grosso, calvo) com texturas de referencia, roupao com pregas
// v0.21.9 - MENUS em Dark Mode / brutalismo digital suave (hover = sobreposicao de elevacao), fonte Inter (nao pixel, OFL), costas com relevo, comprimento do
//           cabelo (1d100), manto do ocultista e cabelo comprido por fios de Verlet 1D (strands.h), Neanderthais so nas cavernas, tocha na cintura
// v0.21.8 - CORRECOES: pe nao sobe mais quando se encosta numa parede da caverna (o chao dos pes caia no relevo da colina), corrida inclina menos o corpo
//          (tronco 4 graus a mais em vez de 11; banking ate 9), pele do pescoco: o alargamento do pescoco/ombros gira junto com a cabeca (antes so a metade de cima virava).
// v0.21.7 - CAMERA (C/V): 1a pessoa -> 3a pessoa -> camera DE FRENTE para o personagem -> 1a pessoa; capuz do roupao com a frente aberta (o rosto aparece).
//          NPCs sem roupao (so o jogador o veste, como item 2x2); frente do roupao refeita (saia mais larga a frente, fecho roxo, sem pernas furando);
//          APOIO EM PAREDES E OBSTACULOS (3a pessoa: perto de parede, tronco ou braseiro as maos se apoiam na superficie e o tronco se inclina para ela);
//          CORRIDA com passos mais longos, INCLINACAO/BANKING procedural (tronco para frente e rolagem para dentro das curvas) e ARRASTO/INERCIA
//          (molas amortecidas: maos, cabeca e barra do roupao ficam para tras ao acelerar e oscilam ao parar). Tudo em anim.h (testado em animtest.cpp).
// v0.21.6 - ROUPAO = item de 2x2 do inventario (equipa no TORSO, da para tirar arrastando ou com O). CABECA presa ao pescoco (o alargamento do pescoco gira junto com ela), chama dos braseiros afundada na bacia, SHIFT corre (x1,65), ROUPAO de ocultista
//          preto e roxo (robe.h + robe_tex.h; O veste/guarda; 1 em cada 3 NPCs usa), caverna ligada ao mundo (NPCs vivem la dentro e o grupo segue o jogador,
//          que tambem reaparece perto dele se ficar preso), MUNDO 400 x 400 m (antes 160 x 160) com grade espacial de arvores, LOD de tronco/copa e aneis de
//          terreno distante, soco com a mao equipada (clique esquerdo; o menu F nao tem mais ATACAR).
// v0.21.5 - AGACHAR (CTRL, segurar: quadril desce, joelhos dobram, camera baixa, metade da velocidade). PEGAR ITEM com Hand IK: E no item faz a mao ir ate ele (tronco inclina,
//          quadril desce) e o item entra no inventario no meio do gesto; a tocha e presa a MAO do personagem (3a pessoa). CABECA olha para onde a camera olha (o corpo gira atras,
//          so depois de ~55 graus parado). 1a pessoa mostra as proprias pernas andando. Arranque rapido sem "agachar". Inventario: R gira o item (1x2 <-> 2x1), fundo unico do item.
//          Estatisticas em pedra (aba GRUPO removida; grupo dentro de ESTATIST.), Face ID no canto inferior direito. Braseiros pequenos afastados da parede, chama maior; troncos das folhosas moldados.
// v0.21.4 - CORPO FECHADO: cada peca rigida (tronco, coxas, canelas) ganha tampas nos aneis de arestas livres (body_caps.h; antes dava para ver o "oco" no quadril/joelho).
//          ANDAR sem "pulinho": passos por tempo, sempre em alternancia (um pe, depois o outro); devagar ha dois pes no chao entre os passos, rapido vira corrida com
//          fase de voo curta; degraus/descidas curtas nao levantam as duas pernas. A TOCHA OCUPA 2 CELULAS (grade 3 colunas; itens altos em qualquer cela).
//          INVENTARIO em estilo pedra medieval: placas de pedra com moldura de bronze, espacos de equipamento fundos, celulas de couro com grade e rebites.
// v0.21.3 - So a tocha existe como item (os demais foram removidos). ANDAR PROCEDURAL (anim.h): cada perna e um osso duplo resolvido por IK; o pe so da um passo
//          quando fica para tras do ponto ideal ("pose matching": passada acompanha a velocidade real, pe plantado nao desliza), o tronco inclina e os bracos
//          balancam em oposicao. O corpo e dividido em pecas rigidas (tronco, 2 coxas, 2 canelas). Vale para NPCs, seguidores do grupo e jogador (3a pessoa).
// v0.21.2 - INVENTARIO (I): 7 espacos de equipamento (capacete, torso, calcas, botas, 2 maos, mochila), grade 3x3 que cresce com a mochila,
//           arrastar e soltar, botao direito equipa/guarda, descarte no cenario, E recolhe, peso carregado x BF, icones 3D low-poly, sons sinteticos.
//           Logica em inventory.h (testada em inventest.cpp); arte em inventory_art.h; sons em sfx.h. A tocha agora e um item do inventario.
// v0.21.1 - modificador de peso da Forca limitado a -3..+6; fonte do HUD com traco grosso (aproximacao do estilo Pricedown).
// v0.21.0 - ATRIBUTOS, GRUPOS E FORCA COLETIVA (group.h): Forca (3d6 + bonus racial + modificador de peso), Vida maxima = Forca, BF = Forca^2/10 kg,
//           levantamento = BF*8. Forca coletiva = sqrt(soma das BF * 10) (nao soma as Forcas). E (sem tocha ao alcance) abre o painel do personagem
//           e do grupo; F na mira abre ATACAR / GRUPO / EMPURRAR. Integrantes seguem o jogador, somam BF se vivos, em pe e a ate 15 m.
// v0.20.2 - OLHOS E PELOS: olhos = branco com pupila grande na cor sorteada; o cabelo da nuca deixou de pintar as costas (a UV da nuca dividia texels com
//           o torso: agora tem area propria numa textura 128x256, tools/remap_head_uv.py); pelagem dos Boreanos em fios (24 tons da cor do cabelo).
// v0.20.1 - TEXTURAS EM CAMADAS: a pele-base ganha uma mascara de cabelo (nuca e laterais da cabeca, antes sem cabelo), cor dos olhos (iris + pupila)
//           por tabela d100 de cada raca, e tudo e montado por personagem (pele, cabelo, olhos, fios grisalhos). Tela do personagem mostra OLHOS.
// v0.20.0 - BRASEIROS: os pilares de tocha saem; entram braseiros acesos (braseiro.obj / braseiro_128.png) pelas salas (com colisao e luz) e UM braseiro
//           grande, sobre a base de pedra, na sala das sombras (substitui a fogueira e gera as sombras na parede). Ali ha uma tocha APAGADA no chao:
//           E pega; com ela na mao (tecla 2), E perto de um braseiro a ACENDE (so entao tem chama e luz). Geracao do personagem: COR DE CABELO
//           (tabelas: geral e Boreanos; Neanderthals pintam de loiro) e COR DE PELE (Humano d100 em 5 faixas, Pele de suino branco-prateado/avermelhado,
//           Neanderthals marrom-escuro, Boreanos pelagem); cada personagem ganha a propria textura (troca de paleta sobre a pele-base), com fios
//           grisalhos / grisalho / branco pela idade.
// v0.19.2 - PILARES DE TOCHA: a tocha de parede agora fica na lateral de um pilar de pedra (braseiro.obj / braseiro_128.png, encostado na parede, com
//           colisao) em vez de flutuar; so em salas largas (nunca fecha corredor). Novo atributo FORCA (so aparece na tela do personagem, sem mecanica):
//           modificador pelo peso em relacao ao medio da tabela (+1 a cada X kg acima, -1 a cada Y kg abaixo; por raca).
// v0.19.1 - ILUMINACAO + IDADES: tochas ACESAS fixas nas paredes da caverna (luz assada na malha + chama/halo; 1 por sala, 14 no maximo) no lugar das
//           tochas apagadas do chao; E (perto e de frente) pega uma copia para a mao, a da parede continua. Luz minima da caverna maior (nao fica mais
//           tudo preto sem tocha). O corpo do jogador, dentro da caverna, e desenhado so no passe da caverna com a luz assada do lugar (antes alternava
//           branco/preto entre o passe da floresta e o da caverna). Faixas etarias (character.h): IDADE 0, BEBE, CRIANCA, PUBERDADE, JOVEM, ADULTO,
//           MEIA IDADE, VELHICE, VENERAVEL; altura/peso = % do jovem adulto (20/5, 40/40, 80/60, 90/80, 100, 100, 99/110, 98/110, 97/110) e cabelo
//           (meia idade: alguns fios grisalhos; velhice: grisalho; veneravel: branco) por variantes de paleta da textura de pele.
// v0.19.0 - TOCHAS: a lanterna (F / botao direito e o feixe volumetrico) saiu. Ha tochas apagadas (tocha.obj / tocha.png) em salas da caverna;
//           E pega (perto e de frente), 1 = mao, 2 = tocha acesa na mao (chama + luz omni quente que tremula; 3a pessoa: ao lado do personagem).
//           Correcoes: boca vista de fora recebe a nevoa da floresta (era um recorte preto); a colina dos ombros desce suave diante da boca
//           (sem o degrau/vao); a extremidade traseira da casca nao pende mais para dentro do salao (laje com textura esticada).
//
// v0.18.8 - CORRECAO DA ENTRADA: sem frestas (void) entre o teto de pedra e o terreno/paredes (borda do teto = altura dos ombros, saias laterais,
//           arco nasce dentro da parede, face do fundo desce sob a tampa), sem cunhas diante da boca, fisica do arco (a cabeca nao
//           atravessa o teto baixo das laterais), luz do dia assada mais fraca dentro da vala coberta.
// v0.18.3 - ENTRADA ARREDONDADA + GRAMA NOVA: a vala da caverna ganhou um teto de pedra em arco (meia elipse; por fora pedra com musgo e
//           aro de blocos na boca, por dentro o arco de cave.h) com uma calota de rocha no fundo e ombros de colina dos lados; o relevo
//           e o chao seguem o teto (groundFor/underRoof). A touceira de grama agora vem de grama02.png (world_tex.h; o capim seco da neve e a mesma
//           imagem com a paleta amarelada).
// v0.18.1 - CORRECAO DE EMERGENCIA: a vala a ceu aberto usa a MESMA iluminacao dinamica da floresta (ambiente, sol, lua, lanterna) e a
//           mesma nevoa/cor de horizonte (acabou a pedra brilhosa de dia e a placa preta vista de longe); o trecho do teto fora do buraco
//           do terreno ganhou uma tampa de rocha logo abaixo do chao (a boca do tunel nao mostra mais uma folha fina de terra).
//
// v0.18.0 - CAVERNA NO MAPA, SEM CARREGAMENTO + FRUSTUM CULLING: a caverna fica embaixo da floresta, no mesmo mundo e no mesmo quadro
//           (sem fade nem troca de espaco). A rampa de saida sobe ate o nivel do chao e vira uma vala a ceu aberto com um buraco no
//           terreno (platô plano na entrada, colina baixa sobre os saloes). View Frustum Culling: arvores, plantas, pedacos do chao e
//           pedacos da caverna fora do campo de visao nao vao para a GPU; de dentro da caverna a floresta so e desenhada se a vala
//           aparece na tela; da superficie a caverna so e desenhada ao olhar para dentro da vala.
//
// v0.17.0 - CAVERNA DE LARGADA (cave.h, testada em cavetest.cpp): todo mundo tem uma caverna (alegoria da caverna) e a partida comeca
//           dentro dela. Geracao por semente: BSP (folhas >= 15 celulas) + modulos de sala (SALAO da fogueira, CAMARAS com colunas,
//           SAIDA em rampa) ligados por CONECTORES (sockets de lados opostos) e corredores em Z; piso/teto por vertice, luz da
//           fogueira assada na malha, texturas de rocha e de blocos (cave_tex.h <- tools/gen_cave_tex.py). Salao: o jogador nasce
//           de frente para a parede das sombras (silhuetas de cavalo, lua, arvore e homem); atras, o murete e a fogueira. A rampa
//           de saida leva a uma boca de pedra (dolmen) na floresta, na origem; entrar nela volta a caverna. Dentro da caverna so
//           ela e desenhada, no pipeline fixo (sem ceu/sombras/volumetrico). --no-cave: largada na floresta.
//
// v0.16.0 - MODELOS DE PERSONAGEM: a capsula saiu; entram os modelos-padrao masculino e feminino (models/*.obj + *.png,
//           220 triangulos e textura 128x128 cada, embutidos em body_models.h; tools/gen_body_models.py). As racas sao
//           variacoes do MESMO modelo: altura = escala Y, grossura (peso) = escala X/Z (body_model.h, character.h). O corpo
//           agora gira com o yaw (a capsula era simetrica). Display lists criadas UMA vez e compartilhadas por jogador, bots
//           e previa (antes: uma lista por personagem, refeita a cada mudanca). Sai a pele do Boreano (boreano_tex.h).
//           Maos provisorias ficam logo fora das coxas/quadris (o modelo nao tem bracos).
//
// v0.15.0 - Vegetacao: (1) Alpha Test (recorte alfa) em PLANOS CRUZADOS para arbustos e GRAMA (touceiras geradas por codigo,
//           grass_art.h; 2 planos a 90 graus, 3 de perto; display lists, sem billboard por quadro); arbustos antes eram um
//           unico sprite virado para a camera. (2) Arvores proporcionais de 10 a 20 m (antes ~6-9 m). (3) Pinheiros: tronco
//           CONICO que afina ate a ponta (a copa ja saia do chao ate o topo). (4) Neblina/horizonte de dia menos azulados
//           (cinza claro quente; o azul fica so no zenite). Sombras, AO e colisao acompanham a nova altura (Tree::crownBase).
//
// v0.14.0 - Mipmaps agressivos + texturas comprimidas (tex_mip.h, tex_gl.h): cadeia de mipmaps completa feita na CPU (com a
//           cobertura de alfa das copas preservada), filtro trilinear + bias de LOD (+0,5 chao/casca/pele, +1 copas e
//           arbustos), texturas opacas em 16 bits (GL_RGB5 com dither) e paletas de 4 bits (16 cores) na casca e na
//           pele do Boreano, guardadas 2 indices por byte na RAM (tex_core.h).
// v0.13.1 - Correcao de iluminacao das copas (shader): folhagem agora e difusa (luz envolvente, sem especular/Fresnel, que dava
//           brilho de metal e faixas prateadas), normais estaveis nos dois lados (uSoft) e material fosco.
//
// v0.13 - Copas por Foliage Cards (planos cruzados, Double-Sided, Alpha Test 0,5, sombreamento por vertice, LOD): sem cones.
//         Folhosa (folhagem02.png) e conifera (copa01/copa02.png). Transicao gradual grama -> neve (chao, arvores e arbustos);
//         arbusto comum (arbusto.png) no bioma temperado.
//
// v0.12 - Bioma de neve (manchas ~40% do mapa, geradas pela semente; chao gramaneve.png, copas nevadas e arbustos 2D
//         arbustonevado.png). Montanhas pequenas (~10 m) e suaves, todas escalaveis. NOVO MUNDO nao escolhe mais terreno/bioma.
//
// v0.11 - Texturas do mundo (folhas, grama, madeira) vindas dos PNGs (world_tex.h) e ceu estrelado de noite (stars_tex.h,
//         catalogo extraido da foto do ceu). Correcoes: as maos da 1a pessoa ficam ancoradas na camera (antes "orbitavam"
//         ao inclinar a cabeca); a lanterna da 3a pessoa sai do personagem (antes saia da camera, atras dele).
//         Novo: 8 bots (personagens sorteados com a mesma tabela) vagam pelo mundo, gerados com a semente do mundo.
//
// v0.10 - Fluxo: a tela PERSONAGEM (GERAR OUTRO / COMECAR) aparece SEMPRE antes de um jogo ou mundo novo (o item
//         PERSONAGEM saiu do menu inicial). Pele: textura BOREANO (boreano_tex.h, 128x128 8-bit tileavel) na capsula
//         do fenotipo Boreano, UV por comprimento de arco (sem distorcao). Armas desativadas por kWeapons = false;
//         no lugar, duas maos provisorias (esferas) nas laterais do corpo, visiveis em 1a e 3a pessoa.
//         Noite bem mais escura: luz ambiente global ~4x menor; a luz da lua continua ligada (silhuetas).
//
// v0.9 - Personagem na gameplay: a capsula sorteada (altura/espessura) vira o jogador. V alterna 1a/3a pessoa
//        (1a: corpo recuado atras do olho, visivel ao olhar para baixo; 3a: camera orbita atras), ESPACO pula
//        (gravidade + ground check, player.h). Espessura base da capsula +24%. Arma so na 1a pessoa.
//
// v0.8 - Tela PERSONAGEM (menu principal): botao GERAR sorteia fenotipo, sexo, idade, altura e peso pela
//        "Tabela de Personagens" (character.h) e mostra uma capsula 3D (character_view.h): altura = escala Y,
//        peso/porte = largura (X e Z). Prototipo: o personagem ainda nao entra no jogo.
//
// v0.7 - Revolver em primeira pessoa (weapon.h): clique esquerdo atira (clarao aditivo + coice), R recarrega,
//        6 balas, mira e pinos de municao. Sprites em pixel art 8-bit (weapon_art.h), ~15 KB de RAM.
//        Botao direito continua sendo a lanterna.
//
// v0.6 - Sistema de texturas 8-bit (tex_core.h / tex_gl.h, estilo WAD3):
//   * Chao (-0GRASS..-3GRASS: variante por celula), troncos (BARK) e copas ({BROADLEAF, {CONIFER, {CONIFERSNOW: Foliage Cards) das texturas embutidas
//   * RAM: ~10 KB de indices 8-bit + paleta; o upload RGBA e preguicoso (so o que e desenhado)
//   * A textura multiplica a cor de vertice (detalhe sobre o verde/marrom/rocha/neve do relevo)
//   * Um WAD3 proprio sobrescreve os nomes acima: ./textures.wad ou /usr/share/games/floresta-mvp/textures.wad
//   * Medio/Alto: amostrado no shader PBR (unidade 3); Baixo: pipeline fixo com GL_TEXTURE_2D
//
// v0.5 - Sombras de longo alcance + luz volumetrica (sem shadow map de GPU):
//   * Cascata 0: sombras de arvores/AO (lightmap 0,625 m/texel, +-80 m) - v0.4
//   * Cascata A: sombra de terreno +-160 m, 1,25 m/texel    (varredura de "teto de sombra", CPU)
//   * Cascata B: sombra de terreno +-5,12 km, 40 m/texel     (idem; montanhas ate ~5 km)
//   * Montanhas distantes: clipmap de 6 aneis (80 m -> 5 km), ~20 mil triangulos
//   * Sol/lua atras de montanha => terreno E arvores ficam na sombra; arvore encoberta nao projeta sombra
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include "android_port.h"   // v0.22.5-android: GLES via gl4es, dicas do SDL, toque (no desktop nao muda nada)
#ifdef _WIN32
// v0.23.2: o windows.h (puxado pelo SDL_opengl.h) define near/far/IN/OUT como macros vazias e min/max como funcoes-macro:
// o codigo usa esses nomes como variaveis e funcoes (far, OUT()), entao eles saem de cena aqui.
#undef near
#undef far
#undef IN
#undef OUT
#undef min
#undef max
#endif

#include "tex_gl.h"
#include "weapon.h"
#include "body_models.h"
#include "world_tex.h"
#include "shrub_art.h"   // v0.22.6: flores roxas, arbusto outonal, samambaia (tools/gen_shrub_art.py)
#include "grass_art.h"
#include "stars_tex.h"
#include "character_view.h"
#include "group.h"
#include "inventory.h"
#include "inventory_art.h"
#include "sfx.h"
#include "anim.h"
#include "player.h"
#include "cave.h"
#include "macro.h"      // v0.22.3: mundo macro pre-gerado (macro_data.h, tools/gen_macro.py) + funcoes globais de relevo/bioma
#include "cave_tex.h"
#include "road_tex.h"   // v0.22.5: piso das estradas (pedra e terra) <- tools/gen_road_tex.py
#include "robe_tex.h"
#include "ritual_data.h"     // v0.22.1: altar, mesa, busto e livro da sala de rituais (ritual/*.obj, tools/gen_ritual.py)
#include "braseiro_data.h"   // v0.19.2: pilar de pedra para a tocha de parede (braseiro.obj / braseiro_128.png)
#include "torch_data.h"   // v0.19.0: tocha (malha + textura de tocha.obj / tocha.png)

#include <algorithm>
#include <unordered_map>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define FL_MKDIR(p) _mkdir(p)
#else
#define FL_MKDIR(p) mkdir((p), 0755)
#endif
#include <string>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <deque>
#include <atomic>
#include <cstring>
#include <random>
#include <vector>
#include <string>
#include <cctype>
#include "strands.h"
#include "hair_tex_data.h"
#include "ui_font.h"   // v0.21.9: fonte Inter (texto suave); redefine glColor*/glEnd, por isso fica depois de todos os outros includes

namespace {

constexpr float kPi      = 3.14159265f;
constexpr float kDeg2Rad = kPi / 180.0f;

// Mundo
constexpr float kWorldHalf  = 200.0f;   // v0.21.6: mapa de 400 x 400 m (antes 160 x 160); o custo por quadro continua limitado pela nevoa (viewDist) e pelo LOD
constexpr float kMountBase = 1.5f;   // relevo "montanhoso": base + amplitude * crista (m). Pequeno e suave: da para subir
constexpr float kMountAmp  = 8.5f;
constexpr int   kTerrainMode = 1;    // relevo "misto" fixo: o mundo nao tem mais escolha de terreno/bioma na criacao
constexpr int   kTerrainBlur = 2;    // passadas de suavizacao do relevo
constexpr float kSnowCover = 0.42f;  // fracao do mapa em bioma de neve
constexpr float kSnowBlend = 0.26f;  // largura da transicao grama -> neve (fracao do mapa, em percentis do ruido)
constexpr float kMaxSlope   = 1.35f;   // inclinacao maxima caminhavel (subida / distancia)
constexpr float kSpawnClear = 7.0f;   // sem arvores/arbustos ao redor da boca da caverna (origem)

// Jogador
constexpr float kEyeHeight    = 1.7f;
constexpr float kPlayerRadius = 0.35f;
constexpr float kMoveSpeed    = 4.5f;
bool gRobePlayer = true;   // v0.21.6: roupao de ocultista (O liga/desliga)
float gTouch[3] = {0, 0, 0};   // v0.21.7: apoio em obstaculo: frente, esquerda, direita (0..1)
float gSprintK = 0.0f;   // v0.21.6: 0 andando, 1 correndo (SHIFT); suaviza a transicao
constexpr float kMouseSens    = 0.12f;

// Chao
constexpr float kTile     = 2.0f;
constexpr int   kGridHalf = 100;
constexpr int   kGridVerts = 2 * kGridHalf + 1;  // 201x201 vertices, celula de 2 m

// Ciclo do dia
constexpr float kHourSpeed = 4.0f;                  // velocidade do salto da tecla T (h/s)
constexpr float kDayHoursPerSec = 24.0f / 600.0f;   // ciclo natural: 24 h simuladas = 10 min reais

// Lightmap (GI pre-calculada): 256x256 texels cobrindo o mundo (0,625 m/texel)
constexpr int   kLM    = 256;
constexpr float kTexel = (2.0f * kWorldHalf) / kLM;

// Mundo distante: aneis aninhados (clipmap de baixa resolucao) de 80 m ate ~5 km
constexpr int   kRings     = 8;       // v0.22.5: raios internos 200..25600 -> externo 51200 m (< kZFar)
constexpr int   kRingCells = 16;      // celulas por largura de anel (referencia)
// v0.23.1: resolucao por anel (celulas por largura): os aneis internos (200-800 m) sao bem mais finos e a qualidade cai gradualmente com a distancia.
// celula = raio_interno / N: 6,25 / 16,7 / 40 / 100 / 200 / 400 / 800 / 1600 m (antes 12,5 / 25 / 50 / 100 / 200 ...)
constexpr int   kRingN[kRings] = {32, 24, 20, 16, 16, 16, 16, 16};
constexpr float kZNear = 0.25f, kZFar = 60000.0f;   // v0.22.5: alcance maximo ~45 km (aneis ate 51 km)
constexpr float kRayleigh[3] = {5.8e-6f * 1.4f, 13.5e-6f * 1.4f, 33.1e-6f * 1.4f};   // Rayleigh (nivel do mar) x1,4: leve exagero artistico (v0.22.5: era x3)

// Cascatas de sombra de TERRENO: guardam o "teto de sombra" (altura em metros), 8 bits por luz.
// Um ponto a altura y esta iluminado se y >= teto. Serve para o chao, para as arvores e para o ar.
// (Os mesmos numeros 160 / 320 / 5120 / 10240 aparecem nos shaders GLSL abaixo.)
constexpr int   kCN     = 256;
constexpr float kCAHalf = 160.0f;                  // cascata A: +-160 m  (1,25 m/texel)
constexpr float kCBHalf = 5120.0f;                 // cascata B: +-5,12 km (40 m/texel)
constexpr float kCACell = 2.0f * kCAHalf / float(kCN);
constexpr float kCBCell = 2.0f * kCBHalf / float(kCN);

// Qualidade
constexpr int kTierLow = 0, kTierMid = 1, kTierHigh = 2;
const char* const kTierName[3] = {"Baixo", "Medio", "Alto"};
const char* const kTierUpper[3] = {"BAIXO", "MEDIO", "ALTO"};

// Copas = Foliage Cards (planos cruzados com recorte alfa). Duas especies: folhosa (folhagem02.png) e conifera (copa01/02.png).
enum : uint8_t { kBroad = 0, kConifer = 1 };
constexpr int kCardVariants = 6;   // variacoes de geometria/brilho por especie (display lists)
constexpr int kCardLods     = 3;   // 0 perto (muitos planos), 1 medio, 2 longe (so 3 planos)

struct Tree {
    float x, z, y;
    float trunkR, trunkH;
    float crownR, crownH;
    float crownBase;   // altura (m acima de y) em que a copa comeca; o topo da arvore = crownBase + crownH
    float rot;         // giro da copa em torno do tronco (graus)
    bool snow;         // conifera nevada (so existe no bioma de neve e na transicao)
    uint8_t species;   // kBroad / kConifer (qual copa)
    uint8_t variant;   // 0..kCardVariants-1
    uint8_t kind = 0;  // v0.22.6: tipo de tronco (kKind*): 0 padrao
};

// v0.22.6: tipos de arvore (so o TRONCO e novo: a folhagem e a textura sao as ja existentes).
enum : uint8_t { kKindStd = 0, kKindDead = 1, kKindKapok = 2, kKindAcacia = 3, kKindBaobab = 4, kKindCypress = 5, kKindOak = 6, kKinds = 7 };
const char* const kKindName[kKinds] = {"Padrao", "Arvore morta", "Sumauma", "Acacia", "Baoba", "Cipreste de brejo", "Carvalho"};
constexpr float kKindTrunkRatio[kKinds] = {0.0f, 0.040f, 0.040f, 0.050f, 0.270f, 0.032f, 0.140f};   // raio do tronco / altura do tronco (a malha usa os mesmos valores)

// Sorteio do tipo pelo bioma dominante (r em [0,1): hash por arvore). Funcao pura: a janela e a floresta distante usam a mesma.
inline uint8_t pickKind(const macro::Local& L, float r) {
    float c = 0.0f;
    auto in = [&](float p) { c += p; return r < c; };
    switch (L.biome) {
        case 15: if (in(0.55f)) return kKindCypress; break;                                   // pantano
        case 8:  if (in(0.07f)) return kKindKapok; break;                                     // tropical chuvosa
        case 7:  if (in(0.03f)) return kKindKapok; if (in(0.03f)) return kKindBaobab; break;  // tropical sazonal
        case 10: if (in(0.58f)) return kKindAcacia; if (in(0.07f)) return kKindBaobab; break; // savana
        case 12: if (in(0.40f)) return kKindAcacia; if (in(0.03f)) return kKindBaobab; break; // caatinga
        case 11: if (in(0.25f)) return kKindOak; break;                                       // mediterraneo
        case 5:  if (in(0.38f)) return kKindOak; break;                                       // temperada folhosa/mista
        case 6:  if (in(0.18f)) return kKindOak; break;                                       // chuvosa temperada
        case 9:  if (in(0.15f)) return kKindOak; if (in(0.06f)) return kKindAcacia; break;    // campo
        default: break;
    }
    const float dead = 0.02f + 0.16f * L.volc + ((L.biome == 2 || L.biome == 13) ? 0.20f : 0.0f) + (L.biome == 12 ? 0.08f : 0.0f) + (L.biome == 15 ? 0.05f : 0.0f);
    if (in(dead)) return kKindDead;
    return kKindStd;
}
struct TreeDims { float H, trunkR, trunkH, crownBase, crownH, crownR, cardW; bool conifer; };
// Medidas por tipo (kind 0 = formulas originais). rh, ra em [0,1); hs = escala do bioma.
inline TreeDims treeDims(uint8_t kind, bool conifer, float rh, float ra, float hs) {
    TreeDims d{};
    d.conifer = conifer;
    switch (kind) {
        case kKindOak:     d.H = (12.0f + 9.0f * rh) * hs; d.trunkH = 0.40f * d.H; d.crownBase = d.trunkH * 0.50f; d.crownH = d.H - d.crownBase; d.crownR = d.crownH * (0.62f + 0.08f * ra); d.cardW = d.H * 1.10f; break;
        case kKindAcacia:  d.H = (6.5f + 4.5f * rh) * hs;  d.trunkH = 0.78f * d.H; d.crownBase = 0.60f * d.H; d.crownH = d.H - d.crownBase; d.crownR = d.H * 0.72f; d.cardW = d.H * 1.50f; break;
        case kKindBaobab:  d.H = (9.0f + 5.0f * rh) * hs;  d.trunkH = 0.66f * d.H; d.crownBase = 0.52f * d.H; d.crownH = d.H - d.crownBase; d.crownR = d.H * 0.52f; d.cardW = d.H * 0.90f; break;
        case kKindKapok:   d.H = (26.0f + 14.0f * rh) * hs; d.trunkH = 0.80f * d.H; d.crownBase = 0.68f * d.H; d.crownH = d.H - d.crownBase; d.crownR = d.H * 0.30f; d.cardW = d.H * 0.60f; break;
        case kKindCypress: d.conifer = true; d.H = (14.0f + 8.0f * rh) * hs; d.trunkH = 0.985f * d.H; d.crownBase = 0.30f * d.H; d.crownH = d.H - d.crownBase; d.crownR = d.crownH * 0.30f; d.cardW = d.H * 0.50f; break;
        case kKindDead:    d.H = (8.0f + 8.0f * rh) * hs;  d.trunkH = 0.90f * d.H; d.crownBase = d.trunkH; d.crownH = 0.01f; d.crownR = 0.35f * d.trunkH; d.cardW = 0.0f; break;
        default:
            d.H = (10.0f + 10.0f * rh) * hs;
            if (conifer) { d.trunkR = d.H * (0.022f + 0.008f * ra); d.trunkH = d.H * 0.985f; d.crownBase = d.H * 0.16f; d.crownH = d.H - d.crownBase; d.crownR = d.crownH * (0.27f + 0.06f * ra); d.cardW = d.H * 0.52f; }
            else { d.trunkR = d.H * (0.026f + 0.010f * ra); d.trunkH = d.H * 0.42f; d.crownBase = d.trunkH * 0.55f; d.crownH = d.H - d.crownBase; d.crownR = d.crownH * (0.36f + 0.07f * ra); d.cardW = d.H * 0.85f; }
            return d;
    }
    d.trunkR = kKindTrunkRatio[kind] * d.trunkH;
    return d;
}

std::vector<Tree> gTrees;
GLuint gListCylinder = 0;   // tronco cilindrico (folhosas)
GLuint gListCylinderLo = 0, gListTaperLo = 0;   // v0.21.6: troncos LOD (>= 45 m): 6 lados, poucos segmentos
float gLodX = 0.0f, gLodZ = 0.0f;               // posicao da camera no quadro (LOD)
GLuint gListTaper = 0;      // tronco conico (pinheiros): raio 1 na base -> ~0 na ponta
GLuint gListKind[kKinds][3][2] = {};   // v0.22.6: troncos com galhos por tipo: [tipo][variante][0 perto / 1 longe]; altura do tronco = 1 (escala uniforme por trunkH)
GLuint gListCrown[2][kCardLods][kCardVariants] = {};

// Chao: uma display list por textura resolvida (variantes -0GRASS..-3GRASS espalhadas por celula)
struct GroundBatch { GLuint list; int tex; float lo[3], hi[3]; bool ov = false; };   // ov: camada de estrada (alfa), desenhada depois do chao   // pedaco do chao (10x10 celulas) de uma textura, com a caixa p/ frustum culling
std::vector<GroundBatch> gGround;

// Texturas (tex_core.h / tex_gl.h)
tex::TexLib      gTex;
tex::GLTextures  gTexGL;
bool gTexOn = true;
int  gTexRoadStone = -1, gTexRoadDirt = -1, gTexRoadSnow = -1, gTexRoadSnowStone = -1, gTexRoadSand = -1;   // v0.22.5
int  gTexSp[5] = {-1, -1, -1, -1, -1};   // v0.22.6: texturas por especie de arbusto: 0 comum, 1 nevado, 2 flores roxas, 3 outonal, 4 samambaia
int  gTexGround = -1, gTexSnow = -1, gTexBark = -1, gTexShrub = -1, gTexBush = -1, gTexGrass = -1, gTexGrassDry = -1;
int  gTexBroad = -1, gTexConifer = -1, gTexConiferSnow = -1;   // copas (cutout); carregadas mesmo com --no-textures (dao a forma)
// ARMAS: desativadas temporariamente (maos provisorias no lugar). Para religar o revolver: kWeapons = true.
constexpr bool kWeapons = false;
wpn::Weapon gGun;   // revolver (weapon.h)
chr::Preview gPreview;   // previa 3D do personagem (character_view.h)
float gFlashWorld[3] = {0, 0, 0};          // origem da lanterna no mundo (1a pessoa: a frente do olho; 3a: ombro do personagem)
float gFlashEye[3] = {0.15f, -0.15f, 0};   // a mesma origem no referencial da camera (direita, cima, tras)
float gFogBaseH = 0.0f;          // altura do chao sob o jogador (base da nevoa por altura)
float gPlayerR = 0.35f;          // raio de colisao do jogador (vem da espessura do personagem)
struct PlayerBody {
    bool on = false;
    float pos[3] = {0, 0, 0};          // origem do corpo desenhado
    float hand[2][3] = {};             // maos: deslocamento em relacao a origem (ply::handOffsets / firstPersonHands)
    chr::Body b{1.78f, 0.21f};
    chr::Sex sex = chr::Sex::Male;
    chr::Character ch;                 // v0.20.0: pele/cabelo do personagem (texturas por raca)
    float yaw = 0.0f;                  // giro do corpo (graus; convencao do jogo)
    const anim::Gait* gait = nullptr;  // pose de andar (v0.21.5: tambem na 1a pessoa, para ver as proprias pernas)
    struct Extra { float headYaw = 0, headPitch = 0; bool armsDone = false, noLean = false; int holdHand = -1; } fe;
};
anim::Gait gPlayerGait;           // v0.21.3
float gBodyYaw = 0.0f; bool gBodyYawInit = false;   // v0.21.5: o corpo gira atras da camera; a cabeca faz o resto (3a pessoa)
float gLastPx = 0.0f, gLastPz = 0.0f;
float gHoldK = 0.0f; int gHoldHand = 1;             // mao que segura a tocha (Object Attachment) e o quanto ja subiu
float gReachT = -1.0f, gReachPos[3] = {0, 0, 0}; uint32_t gReachUid = 0; bool gReachPicked = false;   // Hand IK: pegar item do chao
PlayerBody gBody;                // corpo do jogador desenhado na cena (1a e 3a pessoa)

// Caverna de largada (cave.h). gInCave: o jogador esta DENTRO dela (outro espaco: px/pz sao coordenadas da grade da caverna).
cave::Layout gCaveL;
bool gInCave = false;
int  gTexCaveRock = -1, gTexCaveBlocks = -1, gTexMound = -1;
int  gTexTorch = -1, gTexBraz = -1, gTexRobe = -1;
int  gTexRit[4] = {-1, -1, -1, -1};   // altar, mesa, busto, livro
GLuint gListRit[4] = {0, 0, 0, 0};
GLuint gListBraz = 0;
// v0.19.0: tochas (sem lanterna). Tochas apagadas espalhadas na caverna: E pega; 1 = mao, 2 = tocha (acesa na mao, ilumina)
struct TorchPick { float x, y, z, nx, nz; };   // v0.19.2: pilar de tocha (x, z = centro; y = piso; nx, nz = lado da tocha, para a sala), mundo
std::vector<TorchPick> gTorches;
bool gTorchEquipped = false;   // tocha na mao (slot 2)
bool gTorchLit = false;        // v0.20.0: a tocha da mao esta acesa (acende-se num braseiro)
struct HallTorch { float x, y, z; bool taken, valid; };
HallTorch gHallTorch = {0, 0, 0, false, false};   // tocha apagada da sala das sombras (mundo)
bool gThirdView = false;       // camera em 3a pessoa (a tocha aparece ao lado do personagem)
GLuint gListTorch = 0;
constexpr float kTorchScale = 0.62f;                       // tamanho da tocha na mao (a malha tem 0,87 m)
constexpr float kTorchTip1[3] = {0.306f, -0.046f, -0.748f};  // ponta da tocha na mao (referencial da camera: direita, cima, tras)
struct Mouth {   // boca da caverna na floresta: dolmen na origem, de frente para (ox, oz); rot = giro (graus) do espaco local (+z = para fora)
    bool on = false;
    float x = 0, y = 0, z = 0, ox = 0, oz = 1, rot = 0;
} gMouth;

// Colisao com o dolmen (3 caixas no espaco local: macico, pilar esquerdo, pilar direito).
void resolveMouth(float& px, float& pz, float r) {
    if (!gMouth.on) return;
    const float dx = px - gMouth.x, dz = pz - gMouth.z;
    float lx = dx * gMouth.oz - dz * gMouth.ox, lz = dx * gMouth.ox + dz * gMouth.oz;
    static const float kB[3][4] = {{-3.5f, -3.1f, 3.5f, -0.1f}, {-2.4f, -0.5f, -1.4f, 0.5f}, {1.4f, -0.5f, 2.4f, 0.5f}};   // x0 z0 x1 z1
    for (const auto& b : kB) {
        const float qx = std::fmin(std::fmax(lx, b[0]), b[2]), qz = std::fmin(std::fmax(lz, b[1]), b[3]);
        const float ex = lx - qx, ez = lz - qz, d2 = ex * ex + ez * ez;
        if (d2 >= r * r) continue;
        if (d2 > 1e-8f) { const float d = std::sqrt(d2), k = (r - d) / d; lx += ex * k; lz += ez * k; }
        else lz = b[3] + r;
    }
    px = gMouth.x + lx * gMouth.oz + lz * gMouth.ox;
    pz = gMouth.z - lx * gMouth.ox + lz * gMouth.oz;
}

// AO baked vai em texcoord1.x (texcoord0 e o UV da textura)
void (*gMultiTexCoord2f)(GLenum, GLfloat, GLfloat) = nullptr;
inline void aoCoord(float ao) { if (gMultiTexCoord2f) gMultiTexCoord2f(0x84C1 /*GL_TEXTURE1*/, ao, 0.0f); }

// ------------------------------------------------------------ utilidades
inline float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) {  // funciona tambem com a > b
    float t = clamp01((x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
inline float lum(const float* c) { return 0.3f * c[0] + 0.6f * c[1] + 0.1f * c[2]; }

// Funcao de fase de Henyey-Greenstein (anisotropia g = 0,6, dentro da faixa 0,5..0,7 pedida).
// Mesma formula no C++ e no GLSL: 0,30 de espalhamento isotropico + lobo frontal HG.
constexpr float kHG_G = 0.6f;
inline float phaseCPU(float c) {
    const float d = 1.0f + kHG_G * kHG_G - 2.0f * kHG_G * c;
    const float hg = (1.0f - kHG_G * kHG_G) / (d * std::sqrt(d));
    return 0.30f + 0.07f * hg;
}

// Direcao (para a luz) do sol ou da lua, usada nas sombras e nos raios de sol.
// Elevacao minima de ~8 graus para que as sombras nao fiquem infinitas.
void shadowDir(bool moon, float hour, float out[3]) {
    float th = (hour - 6.0f) / 12.0f * kPi;
    float sx = std::cos(th), sy = std::sin(th), sz = 0.3f;
    float l = std::sqrt(sx * sx + sy * sy + sz * sz);
    sx /= l; sy /= l; sz /= l;
    if (moon) { sx = -sx; sy = -sy; sz = -sz; }
    if (sy < 0.14f) {
        sy = 0.14f;
        float n = std::sqrt(sx * sx + sy * sy + sz * sz);
        sx /= n; sy /= n; sz /= n;
    }
    out[0] = sx; out[1] = sy; out[2] = sz;
}

// ------------------------------------------------- iluminacao / hora do dia
struct Env {
    GLfloat sky[4], zenith[4], ambient[4], sun[4], moon[4], flash[4];
    GLfloat sunDir[4], moonDir[4];  // w = 0 => direcionais
    float domDir[3];
    float domMoon;  // 1 se a luz dominante e a lua
    float sunDisc[3];
    float sunVis, moonVis;
    float starVis, starAng;   // estrelas: visibilidade (0 de dia) e giro com a hora (graus, em torno do eixo do sol/lua)
    float fogDensity, viewDist, flashLevel, bounceLevel;
    float fogK, fogB, hazeK, hazeB;  // nevoa por altura: camada baixa da floresta + bruma fina global
};

Env computeEnv(float hour) {
    Env e{};
    float th   = (hour - 6.0f) / 12.0f * kPi;
    float elev = std::sin(th);
    float sx = std::cos(th), sy = elev, sz = 0.3f;
    float inv = 1.0f / std::sqrt(sx * sx + sy * sy + sz * sz);
    sx *= inv; sy *= inv; sz *= inv;

    float dayF = smooth(-0.12f, 0.30f, elev);
    float tw   = std::exp(-(elev / 0.25f) * (elev / 0.25f));

    const float nightSky[3] = {0.015f, 0.025f, 0.050f};
    const float daySky[3]   = {0.76f, 0.78f, 0.77f};   // horizonte/neblina de dia: cinza claro quente (era 0,55/0,75/0,95 = azulado); o azul fica so no zenite
    const float twiSky[3]   = {0.85f, 0.45f, 0.30f};
    const float nightZ[3]   = {0.004f, 0.008f, 0.025f};
    const float dayZ[3]     = {0.20f, 0.42f, 0.85f};
    const float twiZ[3]     = {0.12f, 0.16f, 0.32f};
    const float nightAmb[3] = {0.012f, 0.014f, 0.026f};   // ambiente global da noite (era 0,05 / 0,06 / 0,10): sombras bem mais escuras
    const float dayAmb[3]   = {0.38f, 0.40f, 0.44f};
    const float twiAmb[3]   = {0.26f, 0.18f, 0.18f};
    const float white[3]    = {1.00f, 0.97f, 0.90f};
    const float orange[3]   = {1.00f, 0.55f, 0.30f};
    const float moonC[3]    = {0.55f, 0.65f, 1.00f};
    const float flashC[3]   = {1.00f, 0.60f, 0.26f};   // tocha: laranja quente

    // Luz direta so existe com o astro ACIMA do horizonte (antes ele iluminava um pouco abaixo dele)
    float sunI  = smooth(0.0f, 0.22f, elev) * 0.95f;
    float warm  = 1.0f - smooth(0.0f, 0.5f, elev);
    float moonI = smooth(0.0f, 0.22f, -elev) * 0.17f;   // luz da lua continua ativa (era 0,22): so o suficiente para silhuetas
    e.flashLevel = 1.0f - dayF;

    for (int c = 0; c < 3; ++c) {
        float sky = lerp(nightSky[c], daySky[c], dayF);
        e.sky[c] = lerp(sky, twiSky[c], tw * 0.75f);
        e.zenith[c] = lerp(lerp(nightZ[c], dayZ[c], dayF), twiZ[c], tw * 0.6f);
        float amb = lerp(nightAmb[c], dayAmb[c], dayF);
        e.ambient[c] = lerp(amb, twiAmb[c], tw * 0.4f);
        e.sunDisc[c] = lerp(white[c], orange[c], warm);
        e.sun[c]   = e.sunDisc[c] * sunI;
        e.moon[c]  = moonC[c] * moonI;
        e.flash[c] = flashC[c] * e.flashLevel;
    }
    e.sky[3] = e.zenith[3] = e.ambient[3] = e.sun[3] = e.moon[3] = e.flash[3] = 1.0f;

    e.sunDir[0] = sx;   e.sunDir[1] = sy;   e.sunDir[2] = sz;   e.sunDir[3] = 0.0f;
    e.moonDir[0] = -sx; e.moonDir[1] = -sy; e.moonDir[2] = -sz; e.moonDir[3] = 0.0f;
    e.domMoon = lum(e.moon) > lum(e.sun) ? 1.0f : 0.0f;
    shadowDir(e.domMoon > 0.5f, hour, e.domDir);

    e.sunVis  = smooth(-0.08f, 0.06f, elev);
    e.moonVis = smooth(-0.08f, 0.06f, -elev);
    e.starVis = smooth(0.0f, -0.20f, elev);
    e.starAng = (hour - 6.0f) * 15.0f;
    e.fogDensity  = lerp(0.014f, 0.009f, dayF);   // v0.22.5: so o nivel Baixo (GL_FOG); antes 0,040 / 0,030
    e.viewDist    = std::fmin(80.0f, 2.1f / e.fogDensity);
    // Nevoa por altura (relativa ao chao sob o jogador): camada densa e baixa na floresta (escala ~5 m)
    // + bruma fina com escala ~400 m. Dai montanhas a 2-5 km aparecem azuladas com o pe escondido.
    e.fogK  = lerp(0.0032f, 0.0012f, dayF);   // v0.22.5: camada baixa quase some (antes 0,024/0,011 escondia o chao a ~100 m e deixava so as montanhas visiveis)   // v0.22.2: neblina baixa mais rala (antes 0,075/0,055): enxerga-se mais longe (impostors cobrem o resto)
    e.fogB  = 0.18f;
    e.hazeK = lerp(0.00022f, 0.00016f, dayF);   // bruma gradual (visibilidade ~20-30 km): chao nitido ate ~1 km, 3-5 km ja azulado, horizonte funde com o ceu   // v0.22.5: Mie de dia claro (visibilidade ~45 km); a cor distante vem do Rayleigh (shader)
    e.hazeB = 0.00013f;   // v0.22.5: bruma com escala de ~1,8 km (antes 400 m): as montanhas tambem ficam enevoadas, sem faixa clara no chao e picos nitidos acima
    e.bounceLevel = lum(e.sun) * 0.25f + lum(e.moon) * 0.25f + lum(e.ambient) * 0.5f;
    return e;
}


// ---------------------------------------------------------------- v0.22.5: CLIMA
// Mapa de clima 2D (ruido de baixa frequencia sobre as coordenadas GLOBAIS, derivando com o vento) -> cobertura de nuvens, chuva/neve, tempestade.
// Modo manual pelo menu de mods (F1): AUTO, LIMPO, NUBLADO, CHUVA, TEMPESTADE. Deserto chove pouco; frio vira neve.
struct Weather {
    float cover = 0.55f, rain = 0.0f, snow = 0.0f, storm = 0.0f, wet = 0.0f, flash = 0.0f;
    float tCover = 0.55f, tRain = 0.0f, tSnow = 0.0f, tStorm = 0.0f;
    float nextFlash = 6.0f, thunderIn = -1.0f, pulse = 0.0f, probeT = 0.0f, time = 0.0f;
    int mode = 0;
} gWx;
const char* const kWxName[5] = {"AUTO", "LIMPO", "NUBLADO", "CHUVA", "TEMPESTADE"};
void weatherUpdate(float dt, double gx, double gz, bool inCave, Env& e) {
    Weather& W = gWx;
    W.time += dt;
    W.probeT -= dt;
    if (W.probeT <= 0.0f) {   // alvo (a cada 0,5 s)
        W.probeT = 0.5f;
        const macro::Local L = macro::sample(gx, gz);
        float tc = 0.5f, tr = 0.0f, ts = 0.0f;
        if (W.mode == 0) {
            const float wm = macro::fbmP(gx + double(W.time) * 9.0, gz + double(W.time) * 4.0, 22, 3, 7771u);   // ~150 km, ~32 km/h
            tc = lerp(0.40f, 0.98f, smooth(0.30f, 0.72f, wm));
            const float dry = 1.0f - 0.88f * smooth(0.35f, 0.9f, L.dry);
            tr = smooth(0.58f, 0.74f, wm) * dry;
            ts = smooth(0.74f, 0.88f, wm) * dry;
        } else if (W.mode == 1) { tc = 0.38f; }
        else if (W.mode == 2) { tc = 0.96f; }
        else if (W.mode == 3) { tc = 0.98f; tr = 0.85f; }
        else { tc = 1.0f; tr = 1.0f; ts = 1.0f; }
        const float cold = smooth(0.30f, 0.60f, L.snow);
        W.tCover = tc; W.tRain = tr * (1.0f - cold); W.tSnow = tr * cold; W.tStorm = ts * (1.0f - cold * 0.7f);
    }
    const float k = std::fmin(1.0f, dt * 0.15f);   // transicao de ~7 s
    W.cover += (W.tCover - W.cover) * k; W.rain += (W.tRain - W.rain) * k; W.snow += (W.tSnow - W.snow) * k; W.storm += (W.tStorm - W.storm) * k;
    if (inCave) { W.rain = W.snow = 0.0f; }
    // umidade (PBR): molha rapido na chuva, seca devagar
    const float wt = std::fmax(W.rain * 1.0f, 0.0f);
    W.wet += (wt > W.wet ? (wt - W.wet) * std::fmin(1.0f, dt * 0.25f) : (wt - W.wet) * std::fmin(1.0f, dt * 0.012f));
    if (inCave) W.wet = 0.0f;
    // relampagos: pulsos duplos; o trovao chega depois (velocidade do som exagerada)
    W.flash *= std::exp(-dt * 7.0f);
    W.nextFlash -= dt;
    if (W.storm > 0.35f && !inCave && W.nextFlash <= 0.0f) {
        W.flash = 1.0f; W.pulse = 0.12f;
        W.thunderIn = 0.8f + 3.2f * float((SDL_GetTicks() >> 3) & 255) / 255.0f;
        W.nextFlash = 5.0f + 14.0f * float((SDL_GetTicks() >> 2) & 255) / 255.0f / std::fmax(0.5f, W.storm);
    }
    if (W.pulse > 0.0f) { W.pulse -= dt; if (W.pulse <= 0.0f) W.flash = std::fmax(W.flash, 0.7f); }
    if (W.thunderIn >= 0.0f) { W.thunderIn -= dt; if (W.thunderIn < 0.0f) { sfx::play(sfx::kThunder); W.thunderIn = -1.0f; } }
    // ---- aplica no ambiente
    const float o = smooth(0.55f, 1.0f, W.cover), p = std::fmax(W.rain, W.snow * 0.8f), s = W.storm;
    const float sunK = 1.0f - 0.72f * o - 0.12f * p;
    for (int c = 0; c < 3; ++c) {
        e.sun[c] *= sunK; e.moon[c] *= 1.0f - 0.55f * o; e.sunDisc[c] *= 1.0f;
        e.ambient[c] *= 1.0f - 0.30f * o - 0.12f * s;
        const float skyL = 0.30f * e.sky[0] + 0.59f * e.sky[1] + 0.11f * e.sky[2], zL = 0.30f * e.zenith[0] + 0.59f * e.zenith[1] + 0.11f * e.zenith[2];
        e.sky[c] = lerp(e.sky[c], skyL * 0.80f, 0.65f * o) * (1.0f - 0.30f * s - 0.10f * p);
        e.zenith[c] = lerp(e.zenith[c], zL * 0.78f, 0.70f * o) * (1.0f - 0.40f * s - 0.10f * p);
    }
    const float fl = W.flash;
    if (fl > 0.01f) {
        e.ambient[0] += fl * 0.35f; e.ambient[1] += fl * 0.38f; e.ambient[2] += fl * 0.55f;
        e.sky[0] += fl * 0.45f; e.sky[1] += fl * 0.48f; e.sky[2] += fl * 0.65f;
        e.zenith[0] += fl * 0.35f; e.zenith[1] += fl * 0.38f; e.zenith[2] += fl * 0.60f;
    }
    e.hazeK *= 1.0f + 1.0f * o + 2.2f * p;       // visibilidade cai na chuva (referencia: serra cinza em camadas)
    e.fogK += 0.0035f * p + 0.004f * s;
}

const char* periodName(float hour) {
    int h = int(std::floor(hour)) % 24;
    if (h >= 5 && h < 8)   return "Amanhecer";
    if (h >= 8 && h < 16)  return "Dia";
    if (h >= 16 && h < 20) return "Entardecer";
    return "Noite";
}

// --------------------------------------------------------------- geometria
// Cada vertice leva um "AO baked" em texcoord0.x (GI pre-calculada na propria malha)
// Tronco unitario (raio 1, altura 1; drawTrunk escala). Folhosa: cilindro. Pinheiro: cone que afina ate a ponta
// (raio(y) = 0,04 + 0,96 (1-y)^0,85). O escurecimento de base (AO) vale so para o 1o ~1,7 m: fracao ao longo do tronco = aoLen.
void buildTrunk(GLuint& list, int S, float v0, float aoLen, bool taper, int sides = 0) {
    const int N = sides > 0 ? sides : (taper ? 10 : 12);   // pinheiro intacto (10 lados)
    // v0.21.5: folhosa nao e mais um cilindro: raizes abertas na base, afina ~30% ate o alto e o eixo ondula de leve (pinheiro intacto)
    auto radius = [&](float y) {
        if (taper) return 0.04f + 0.96f * std::pow(1.0f - y, 0.85f);
        const float flare = y < 0.16f ? std::pow(1.0f - y / 0.16f, 2.0f) : 0.0f;
        return (1.0f - 0.30f * y) * (1.0f + 0.60f * flare) * (1.0f + 0.035f * std::sin(y * 31.0f));   // + nos leve da casca
    };
    auto axisX = [&](float y) { return taper ? 0.0f : 0.30f * std::sin(y * 3.4f + 0.6f) * y; };
    auto axisZ = [&](float y) { return taper ? 0.0f : 0.24f * std::sin(y * 2.7f + 2.1f) * y; };
    if (list) glDeleteLists(list, 1);
    list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    for (int s = 0; s < S; ++s) {
        const float y0 = float(s) / S, y1 = float(s + 1) / S;
        const float r0 = radius(y0), r1 = radius(y1);
        const float ny = (r0 - r1) / (y1 - y0);   // inclinacao da parede (0 no cilindro); o GL corrige pela escala nao uniforme
        const float ao0 = 0.45f + 0.55f * smooth(0.0f, aoLen, y0);
        const float ao1 = 0.45f + 0.55f * smooth(0.0f, aoLen, y1);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= N; ++i) {
            const float a = 2.0f * kPi * i / N, c = std::cos(a), sn = std::sin(a);
            const float u = 2.0f * float(i) / N;   // 2 repeticoes em volta; v0 repeticoes ao longo do tronco
            glNormal3f(c, ny, sn);
            aoCoord(ao0); glTexCoord2f(u, y0 * v0); glVertex3f(c * r0 + axisX(y0), y0, sn * r0 + axisZ(y0));
            aoCoord(ao1); glTexCoord2f(u, y1 * v0); glVertex3f(c * r1 + axisX(y1), y1, sn * r1 + axisZ(y1));
        }
        glEnd();
    }
    glEndList();
}


// ---- v0.22.6: troncos por tipo (carvalho, acacia, baoba, sumauma, cipreste de brejo, arvore morta). Malhas procedurais de tubos afilados
// (tronco + galhos) em espaco de altura 1; drawTrunk escala por trunkH (uniforme). Sem textura nova: a casca e a mesma, com tinta por tipo.
struct TP { float x, y, z, r; };
void tubeRun(const std::vector<TP>& p, int N, float mScale, float aoBase) {
    if (p.size() < 2) return;
    const float urep = std::max(1.0f, std::floor(2.0f * kPi * p[0].r * mScale / 2.0f + 0.5f));
    float v = 0.0f;
    for (size_t k = 0; k + 1 < p.size(); ++k) {
        const TP& a = p[k]; const TP& b = p[k + 1];
        float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
        const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (len < 1e-5f) continue;
        dx /= len; dy /= len; dz /= len;
        // base ortonormal (u, w) perpendicular ao eixo
        float ux, uy, uz;
        if (std::fabs(dy) < 0.9f) { ux = -dz; uy = 0.0f; uz = dx; } else { ux = 1.0f; uy = 0.0f; uz = 0.0f; }
        const float ul = std::sqrt(ux * ux + uy * uy + uz * uz); ux /= ul; uy /= ul; uz /= ul;
        const float wx = dy * uz - dz * uy, wy = dz * ux - dx * uz, wz = dx * uy - dy * ux;
        const float v1 = v + len * mScale / 2.0f;
        const float ao0 = aoBase > 0.0f ? 0.45f + 0.55f * smooth(0.0f, aoBase, a.y) : 0.9f, ao1 = aoBase > 0.0f ? 0.45f + 0.55f * smooth(0.0f, aoBase, b.y) : 0.9f;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= N; ++i) {
            const float an = 2.0f * kPi * float(i) / float(N), c = std::cos(an), sn = std::sin(an);
            const float nx = ux * c + wx * sn, ny = uy * c + wy * sn, nz = uz * c + wz * sn;
            const float u = urep * float(i) / float(N);
            glNormal3f(nx, ny, nz);
            aoCoord(ao0); glTexCoord2f(u, v);  glVertex3f(a.x + nx * a.r, a.y + ny * a.r, a.z + nz * a.r);
            aoCoord(ao1); glTexCoord2f(u, v1); glVertex3f(b.x + nx * b.r, b.y + ny * b.r, b.z + nz * b.r);
        }
        glEnd();
        v = v1;
    }
}
// galho curvo: de (x,y,z) para o azimute az (rad), elevacao el (rad), comprimento len; afila r0 -> r1; "droop" cai na ponta
std::vector<TP> branchPts(float x, float y, float z, float az, float el, float len, float r0, float r1, int segs, float droop) {
    std::vector<TP> p;
    for (int k = 0; k <= segs; ++k) {
        const float f = float(k) / float(segs);
        const float e = el - droop * f;   // curva para baixo
        const float cx = std::cos(az) * std::cos(e), cy = std::sin(e), cz = std::sin(az) * std::cos(e);
        if (k == 0) { p.push_back({x, y, z, r0}); continue; }
        const TP& q = p.back();
        const float st = len / float(segs);
        p.push_back({q.x + cx * st, q.y + cy * st, q.z + cz * st, lerp(r0, r1, f)});
    }
    return p;
}
void buildKindTrunks() {
    const float kM[kKinds] = {0.0f, 8.0f, 30.0f, 6.0f, 7.0f, 14.0f, 6.0f};   // metros por unidade de altura do tronco (tipico): densidade de textura
    for (int kind = 1; kind < kKinds; ++kind)
        for (int var = 0; var < 3; ++var)
            for (int lod = 0; lod < 2; ++lod) {
                GLuint& L = gListKind[kind][var][lod];
                if (L) glDeleteLists(L, 1);
                L = glGenLists(1);
                std::mt19937 rng(uint32_t(40503 * (kind + 1) + 9176 * (var + 1)));
                std::uniform_real_distribution<float> U(0.0f, 1.0f);
                auto J = [&](float a, float b) { return a + (b - a) * U(rng); };
                const bool hi = lod == 0;
                const int N = hi ? 8 : 5, Nb = hi ? 6 : 4;   // lados do tronco / dos galhos
                const float mS = kM[kind], R = kKindTrunkRatio[kind];
                const float lean = J(-0.05f, 0.05f), leanz = J(-0.05f, 0.05f), az0 = J(0.0f, 6.283f);
                glNewList(L, GL_COMPILE);
                std::vector<TP> t;
                auto limb = [&](float y, float az, float el, float len, float r0, float r1, int segs, float droop) {
                    float cx = lean * y * y * 6.0f, cz = leanz * y * y * 6.0f;
                    if (!hi) segs = 1;
                    tubeRun(branchPts(cx, y, cz, az, el, len, r0, r1, segs, droop), Nb, mS, 0.0f);
                };
                if (kind == kKindOak) {
                    const int rings = hi ? 7 : 3;
                    for (int i = 0; i <= rings; ++i) {
                        const float y = 0.78f * float(i) / float(rings), f = std::pow(1.0f - y / 0.78f, 3.0f);
                        t.push_back({lean * y * y * 6.0f, y, leanz * y * y * 6.0f, R * (1.0f - 0.18f * y) * (1.0f + 0.9f * f)});   // raizes abertas
                    }
                    tubeRun(t, N, mS, 0.28f);
                    const int nl = 5;
                    for (int k = 0; k < nl; ++k) limb(0.72f + 0.12f * J(0.0f, 1.0f), az0 + k * (6.283f / nl) + J(-0.3f, 0.3f), J(0.65f, 1.0f), J(0.34f, 0.50f), R * 0.36f, R * 0.10f, 3, J(0.05f, 0.25f));
                    t.clear();   // tronco central continua
                    t.push_back({lean * 6.0f * 0.61f, 0.78f, leanz * 6.0f * 0.61f, R * 0.66f});
                    t.push_back({lean * 6.0f * 0.9f, 0.98f, leanz * 6.0f * 0.9f, R * 0.40f});
                    t.push_back({lean * 6.0f * 1.2f, 1.15f, leanz * 6.0f * 1.2f, R * 0.18f});
                    tubeRun(t, Nb, mS, 0.0f);
                } else if (kind == kKindAcacia) {
                    const int rings = hi ? 6 : 3;
                    for (int i = 0; i <= rings; ++i) {
                        const float y = 0.72f * float(i) / float(rings);
                        t.push_back({0.10f * std::sin(y * 4.0f + az0) * y, y, 0.08f * std::sin(y * 3.0f + az0 * 2.0f) * y, R * (1.0f - 0.35f * y)});
                    }
                    tubeRun(t, N, mS, 0.25f);
                    const float tx = t.back().x, tz = t.back().z;
                    const int nl = hi ? 4 : 3;
                    for (int k = 0; k < nl; ++k) {
                        const float az = az0 + k * (6.283f / nl) + J(-0.4f, 0.4f);
                        tubeRun(branchPts(tx, 0.70f, tz, az, J(0.45f, 0.75f), J(0.45f, 0.65f), R * 0.55f, R * 0.18f, hi ? 3 : 1, J(0.0f, 0.2f)), Nb, mS, 0.0f);
                    }
                } else if (kind == kKindBaobab) {
                    const int rings = hi ? 8 : 4;
                    for (int i = 0; i <= rings; ++i) {
                        const float y = 0.95f * float(i) / float(rings);
                        const float prof = 1.0f + 0.22f * std::sin(kPi * std::min(1.0f, y / 0.6f)) - 0.30f * smooth(0.55f, 0.95f, y) + 0.55f * std::pow(std::fmax(0.0f, 1.0f - y / 0.10f), 2.0f);   // barriga, afina no alto, raizes
                        t.push_back({0.0f, y, 0.0f, R * prof});
                    }
                    tubeRun(t, hi ? 10 : 6, mS, 0.20f);
                    const int nl = hi ? 6 : 4;
                    for (int k = 0; k < nl; ++k) {
                        const float az = az0 + k * (6.283f / nl) + J(-0.3f, 0.3f);
                        tubeRun(branchPts(std::cos(az) * R * 0.5f, 0.90f, std::sin(az) * R * 0.5f, az, J(0.5f, 0.9f), J(0.38f, 0.60f), R * 0.34f, R * 0.17f, hi ? 2 : 1, J(0.0f, 0.3f)), Nb, mS, 0.0f);
                    }
                } else if (kind == kKindKapok) {
                    const int rings = hi ? 8 : 4;
                    for (int i = 0; i <= rings; ++i) {
                        const float y = float(i) / float(rings);
                        const float f = std::pow(std::fmax(0.0f, 1.0f - y / 0.20f), 2.0f);
                        t.push_back({0.0f, y, 0.0f, R * (1.0f - 0.22f * y) * (1.0f + 1.6f * f)});
                    }
                    tubeRun(t, N, mS, 0.10f);
                    // sapopemas: 4 abas triangulares verticais na base
                    glBegin(GL_TRIANGLES);
                    for (int k = 0; k < 4; ++k) {
                        const float a = az0 + k * 1.5708f + J(-0.2f, 0.2f), c = std::cos(a), sn = std::sin(a);
                        const float nx = -sn, nz = c, w = 0.012f * (kM[kind] > 0 ? 1.0f : 1.0f);
                        const float r0 = R * 1.1f, r1 = R * 3.6f;
                        glNormal3f(nx, 0.2f, nz);
                        for (int side = -1; side <= 1; side += 2) {
                            aoCoord(0.55f);
                            glTexCoord2f(0.0f, 0.0f); glVertex3f(c * r0 + nx * w * side, 0.30f * 0.0f + 0.12f, sn * r0 + nz * w * side);
                            glTexCoord2f(1.0f, 0.0f); glVertex3f(c * r1 + nx * w * side, -0.01f, sn * r1 + nz * w * side);
                            glTexCoord2f(0.0f, 1.0f); glVertex3f(c * r0 + nx * w * side, 0.0f, sn * r0 + nz * w * side);
                        }
                    }
                    glEnd();
                    const int nl = hi ? 5 : 3;
                    for (int k = 0; k < nl; ++k) limb(0.92f + 0.05f * U(rng), az0 + k * (6.283f / nl) + J(-0.3f, 0.3f), J(0.35f, 0.65f), J(0.25f, 0.40f), R * 0.40f, R * 0.14f, 2, J(0.0f, 0.2f));
                } else if (kind == kKindCypress) {
                    const int rings = hi ? 7 : 3;
                    for (int i = 0; i <= rings; ++i) {
                        const float y = float(i) / float(rings);
                        const float f = std::pow(std::fmax(0.0f, 1.0f - y / 0.12f), 2.0f);
                        t.push_back({0.0f, y, 0.0f, R * (1.0f - 0.65f * y) * (1.0f + 1.8f * f)});
                    }
                    tubeRun(t, N, mS, 0.08f);
                    // "joelhos" do cipreste: cones curtos ao redor da base
                    const int nk = hi ? 9 : 5;
                    glBegin(GL_TRIANGLES);
                    for (int k = 0; k < nk; ++k) {
                        const float a = az0 + k * (6.283f / nk) + J(-0.3f, 0.3f), d = R * J(2.4f, 5.0f), h = J(0.015f, 0.050f), w = R * J(0.30f, 0.55f);
                        const float c = std::cos(a), sn = std::sin(a), nx = -sn, nz = c;
                        glNormal3f(c * 0.5f, 0.8f, sn * 0.5f);
                        aoCoord(0.7f);
                        glTexCoord2f(0.0f, 0.0f); glVertex3f(c * d + nx * w, 0.0f, sn * d + nz * w);
                        glTexCoord2f(1.0f, 0.0f); glVertex3f(c * d - nx * w, 0.0f, sn * d - nz * w);
                        glTexCoord2f(0.5f, 1.0f); glVertex3f(c * d, h, sn * d);
                    }
                    glEnd();
                } else if (kind == kKindDead) {
                    const int rings = hi ? 6 : 3;
                    for (int i = 0; i <= rings; ++i) {
                        const float y = float(i) / float(rings);
                        t.push_back({0.07f * std::sin(y * 5.0f + az0) * y, y, 0.06f * std::sin(y * 4.0f + az0 * 1.7f) * y, R * (1.0f - 0.72f * y) * (1.0f + 0.5f * std::pow(std::fmax(0.0f, 1.0f - y / 0.10f), 2.0f))});
                    }
                    tubeRun(t, N, mS, 0.25f);
                    const int nl = hi ? 6 : 4;
                    for (int k = 0; k < nl; ++k) {
                        const float y = 0.40f + 0.50f * float(k) / float(nl) + J(-0.04f, 0.04f);
                        const float az = az0 + k * 2.4f + J(-0.3f, 0.3f), el = J(0.45f, 0.95f), len = J(0.22f, 0.38f);
                        const float bx = 0.07f * std::sin(y * 5.0f + az0) * y, bz = 0.06f * std::sin(y * 4.0f + az0 * 1.7f) * y;
                        const std::vector<TP> b = branchPts(bx, y, bz, az, el, len, R * 0.42f * (1.0f - 0.7f * y) * 2.0f, R * 0.06f, hi ? 2 : 1, J(0.0f, 0.25f));
                        tubeRun(b, Nb - 1, mS, 0.0f);
                        if (hi) { const TP& m = b[b.size() / 2]; tubeRun(branchPts(m.x, m.y, m.z, az + J(0.5f, 1.0f), el + 0.25f, len * 0.5f, m.r * 0.7f, R * 0.04f, 1, 0.1f), 4, mS, 0.0f); }
                    }
                }
                glEndList();
            }
}

void buildCylinder() {
    buildKindTrunks();   // v0.22.6
    buildTrunk(gListCylinder, 9, 3.0f, 0.28f, false);    // folhosa: 4-8 m de tronco
    buildTrunk(gListCylinderLo, 3, 3.0f, 0.28f, false, 6);
    buildTrunk(gListTaperLo, 4, 8.0f, 0.10f, true, 6);
    buildTrunk(gListTaper, 10, 8.0f, 0.10f, true);       // pinheiro: 10-20 m, mais repeticoes de casca (~1,5 m cada)
}

// ---- Copas: Foliage Cards. Cada copa e um aglomerado de "asas": quadrados verticais (subdivididos) que saem do eixo do
// tronco para fora, em angulos variados e levemente inclinados; vistas de frente e de tras (sem culling) elas se cruzam
// e simulam volume. A forma vem do canal alfa da textura (Alpha Test, limiar 0,5: sem alpha blend, sem ordenacao).
// O escurecimento interno e por vertice (glColor): miolo e base mais escuros, pontas e topo claros (profundidade sem custo
// de iluminacao). Espaco unitario (raio 1, altura 1); drawCrown escala por crownR / crownH. Normais "de esfera" (do centro
// da copa para fora): iluminacao macia e igual nos dois lados.
struct Wing { float ang, len, y0, h, lean; bool left; };

void emitWing(const Wing& w, int cols, int rows, float bright, bool conifer) {
    const float c = std::cos(w.ang), sn = std::sin(w.ang);
    const float ca = std::cos(w.lean), sa = std::sin(w.lean);
    // base do plano: es = direcao do eixo da asa (para fora, inclinada), ey = "para cima" do plano
    const float esx = c * ca, esy = sa, esz = sn * ca;
    const float eyx = -c * sa, eyy = ca, eyz = -sn * sa;
    glBegin(GL_QUADS);
    for (int r = 0; r < rows; ++r) {
        for (int q = 0; q < cols; ++q) {
            const int ci[4] = {q, q + 1, q + 1, q}, ri[4] = {r, r, r + 1, r + 1};
            for (int k = 0; k < 4; ++k) {
                const float sN = float(ci[k]) / float(cols), yN = float(ri[k]) / float(rows);   // 0..1 ao longo da asa / da altura
                const float s = sN * w.len, y = yN * w.h;
                const float px = esx * s + eyx * y, py = w.y0 + esy * s + eyy * y, pz = esz * s + eyz * y;
                // sombreamento por vertice: miolo (perto do eixo) e base mais escuros
                const float inner = conifer ? lerp(0.40f, 1.0f, smooth(0.0f, 0.70f, sN)) : lerp(0.32f, 1.0f, smooth(0.0f, 0.80f, sN));
                const float low   = conifer ? lerp(0.62f, 1.0f, smooth(0.0f, 0.80f, yN)) : lerp(0.55f, 1.0f, smooth(0.0f, 0.85f, yN));
                const float sh = bright * inner * low;
                glColor3f(sh, sh, sh);
                // Normal de iluminacao da folhagem (igual nos dois lados do plano, sem depender do lado visto): aponta para fora
                // (na direcao da asa) e para cima, mais para cima no topo. Sempre bem definida, mesmo junto do eixo.
                // Compensa a escala nao uniforme (R, H) da copa: o y entra multiplicado por ~H/R, senao a normal "deitaria".
                const float outw = 0.35f + 0.65f * sN, upw = (0.30f + 0.70f * yN) * (conifer ? 2.5f : 1.8f);
                const float nx = c * outw, ny = upw, nz = sn * outw;
                const float nl = std::sqrt(nx * nx + ny * ny + nz * nz);
                glNormal3f(nx / nl, ny / nl, nz / nl);
                // atlas da conifera: metade direita (copa02) = u 0,5..1; esquerda (copa01) = u 0,5..0 (tronco no meio).
                // folhosa: tronco na borda esquerda (u = 0).
                const float u = conifer ? (w.left ? 0.5f - 0.5f * sN : 0.5f + 0.5f * sN) : sN;
                glTexCoord2f(u, 1.0f - yN);   // v = 1 na base, 0 no topo (linha 0 do PNG = topo)
                aoCoord(1.0f);
                glVertex3f(px, py, pz);
            }
        }
    }
    glEnd();
}

void buildCrowns() {
    for (int sp = 0; sp < 2; ++sp) {
        for (int v = 0; v < kCardVariants; ++v) {
            std::mt19937 rng(uint32_t(7919 * (sp + 1) + 104729 * (v + 1)));
            std::uniform_real_distribution<float> u(0.0f, 1.0f);
            auto J = [&](float a, float b) { return a + (b - a) * u(rng); };
            const float bright = 0.84f + 0.16f * float(v) / float(kCardVariants - 1);   // brilho por variante (cor da copa)
            // asas do LOD 0 (completo); LOD 1 e 2 usam as primeiras n asas (ja bem espalhadas em angulo)
            std::vector<Wing> wings;
            if (sp == kConifer) {
                // 6 asas = 3 planos cruzados a 60 graus; cada plano tem a metade esquerda e a direita da arvore
                const float base = J(0.0f, 1.0f);
                const int order[6] = {0, 3, 1, 4, 2, 5};   // LOD baixo pega pares bem espalhados
                for (int k = 0; k < 6; ++k) {
                    const int o = order[k];
                    wings.push_back({base + float(o) * (kPi / 3.0f) + J(-0.12f, 0.12f), J(1.02f, 1.18f), J(-0.03f, 0.05f), J(0.92f, 1.04f),
                                     J(-0.07f, 0.07f), (o % 2) != 0});
                }
            } else {
                // folhosa: camada baixa (5 asas levantadas) + camada alta (3 asas menores) = copa redonda.
                // Ordem pensada para o LOD: as 3 primeiras ja cobrem o redor; as 5 primeiras ja tem as duas camadas.
                const float base = J(0.0f, 6.283f);
                auto low = [&](int k) {
                    return Wing{base + float(k) * (2.0f * kPi / 5.0f) + J(-0.2f, 0.2f), J(1.0f, 1.15f), J(0.0f, 0.06f), J(0.80f, 0.92f), J(0.10f, 0.26f), false};
                };
                auto high = [&](int k) {
                    return Wing{base + 0.63f + float(k) * (2.0f * kPi / 3.0f) + J(-0.2f, 0.2f), J(0.70f, 0.88f), J(0.38f, 0.48f), J(0.58f, 0.68f), J(-0.10f, 0.12f), false};
                };
                wings = {low(0), low(2), low(4), high(0), high(1), low(1), low(3), high(2)};
            }
            for (int lod = 0; lod < kCardLods; ++lod) {
                const int nW = sp == kConifer ? (lod == 0 ? 6 : (lod == 1 ? 4 : 3)) : (lod == 0 ? 8 : (lod == 1 ? 5 : 3));
                const int cols = lod == 0 ? 3 : (lod == 1 ? 2 : 1);
                const int rows = lod == 0 ? 4 : (lod == 1 ? 2 : 1);
                GLuint& L = gListCrown[sp][lod][v];
                if (L) glDeleteLists(L, 1);
                L = glGenLists(1);
                glNewList(L, GL_COMPILE);
                for (int k = 0; k < nW; ++k) emitWing(wings[size_t(k)], cols, rows, bright, sp == kConifer);
                glEndList();
            }
        }
    }
}

// ----------------------------------------------------------------- texturas
// 8-bit (paleta de 256 cores) e tileaveis. Nomes seguem o WAD3 (ver tex_core.h). Os dados vem dos PNGs (world_tex.h).
void addEmbedded(const char* name, int w, int h, const uint8_t* px, const uint8_t* pal) {
    std::string err;
    if (gTex.add(name, w, h, px, pal, 256, tex::TexLib::Policy::Reject, &err) < 0)
        std::fprintf(stderr, "textura %s: %s\n", name, err.c_str());
}
void addEmbedded(const char* name, int size, const uint8_t* px, const uint8_t* pal) { addEmbedded(name, size, size, px, pal); }

// Copas de Foliage Cards (cutout). Sao carregadas SEMPRE (mesmo com --no-textures): o canal alfa e que da a forma das folhas.
void addCrownTextures() {
    addEmbedded("{BROADLEAF", kBroadW, kBroadH, kBroadPx, kBroadPal);
    addEmbedded("{CONIFER", kConiferW, kConiferH, kConiferPx, kConiferPal);
    // Conifera nevada: mesmos indices, paleta clareada em direcao a neve (mais nas partes claras). Indice 255 continua transparente.
    uint8_t sp[768];
    for (int i = 0; i < 255; ++i) {
        const float lum = (0.30f * kConiferPal[i * 3] + 0.59f * kConiferPal[i * 3 + 1] + 0.11f * kConiferPal[i * 3 + 2]) / 255.0f;
        const float f = 0.40f + 0.50f * clamp01(lum * 2.5f);
        const float snow[3] = {218.0f, 228.0f, 240.0f};
        for (int c = 0; c < 3; ++c) sp[i * 3 + c] = uint8_t(lerp(float(kConiferPal[i * 3 + c]), snow[c], f));
    }
    sp[765] = 0; sp[766] = 0; sp[767] = 255;
    addEmbedded("{CONIFERSNOW", kConiferW, kConiferH, kConiferPx, sp);
    gTexBroad = gTex.find("{BROADLEAF");
    gTexConifer = gTex.find("{CONIFER");
    gTexConiferSnow = gTex.find("{CONIFERSNOW");
}

void makeTextures() {
    addEmbedded("BARK", kBarkSize, kBarkPx, kBarkPal);
    addEmbedded("{SHRUB", kShrubW, kShrubH, kShrubPx, kShrubPal);   // sprite 2D do arbusto nevado (cutout)
    addEmbedded("{BUSH", kBushW, kBushH, kBushPx, kBushPal);        // arbusto comum (cutout, faixa larga) em planos cruzados
    addEmbedded("{FLOWER", kFlowerW, kFlowerH, kFlowerPx, kFlowerPal);   // v0.22.6
    addEmbedded("{AUTUMN", kAutumnW, kAutumnH, kAutumnPx, kAutumnPal);
    addEmbedded("{FERN", kFernW, kFernH, kFernPx, kFernPal);
    {   // touceira de grama (v0.18.3: grama02.png em world_tex.h): verde e seca (bioma de neve = mesma imagem com a paleta amarelada/palida)
        addEmbedded("{GRASSTUFT", kGrassTuftW, kGrassTuftH, kGrassTuftPx, kGrassTuftPal);
        uint8_t dp[768];
        for (int i = 0; i < 255; ++i) {
            const float r = float(kGrassTuftPal[i * 3]), g = float(kGrassTuftPal[i * 3 + 1]), b = float(kGrassTuftPal[i * 3 + 2]);
            const float l = 0.30f * r + 0.59f * g + 0.11f * b;   // capim seco: luminancia da folha com tom palha (mais claro e menos saturado)
            const float t[3] = {l * 1.30f + 22.0f, l * 1.18f + 16.0f, l * 0.80f + 6.0f};
            const float o[3] = {r, g, b};
            for (int c = 0; c < 3; ++c) dp[i * 3 + c] = uint8_t(std::fmin(255.0f, std::fmax(0.0f, lerp(o[c], t[c], 0.85f))));
        }
        dp[765] = 0; dp[766] = 0; dp[767] = 255;
        addEmbedded("{GRASSDRY", kGrassTuftW, kGrassTuftH, kGrassTuftPx, dp);
    }
    // 4 variantes de cada chao (original, espelhada em x, em y e nos dois): o chao escolhe uma por celula
    auto ground4 = [&](const char* tag, int n, const uint8_t* px, const uint8_t* pal) {
        std::vector<uint8_t> v(size_t(n) * size_t(n));
        for (int k = 0; k < 4; ++k) {
            for (int y = 0; y < n; ++y)
                for (int x = 0; x < n; ++x)
                    v[size_t(y) * size_t(n) + size_t(x)] = px[size_t((k & 2) ? n - 1 - y : y) * size_t(n) + size_t((k & 1) ? n - 1 - x : x)];
            char nm[16];
            std::snprintf(nm, sizeof nm, "-%d%s", k, tag);
            addEmbedded(nm, n, v.data(), pal);
        }
    };
    ground4("GRASS", kGrassSize, kGrassPx, kGrassPal);
    ground4("SNOW", kSnowSize, kSnowPx, kSnowPal);
    addEmbedded("CAVEROCK", kCaveRockSize, kCaveRockPx, kCaveRockPal);       // caverna: rocha e blocos de pedra (cave_tex.h)
    addEmbedded("CAVEBLOCKS", kCaveBlocksSize, kCaveBlocksPx, kCaveBlocksPal);
    addEmbedded("ROADSTONE", kRoadStoneSize, kRoadStonePx, kRoadStonePal); addEmbedded("ROADDIRT", kRoadDirtSize, kRoadDirtPx, kRoadDirtPal);   // v0.22.5
    {   // v0.22.5: variantes SAZONAIS da trilha, mesmo desenho (indices) com outra paleta: o caminho continua legivel na neve e na areia sem mexer na logica do mapa
        uint8_t ps[768], pd[768], pk[768];
        for (int q = 0; q < 256; ++q) {
            const float ld = (0.299f * kRoadDirtPal[q * 3] + 0.587f * kRoadDirtPal[q * 3 + 1] + 0.114f * kRoadDirtPal[q * 3 + 2]) / 255.0f;   // relevo da terra (media ~0,22)
            const float k = std::fmin(1.6f, std::fmax(0.35f, ld / 0.22f));
            const float sn[3] = {0.60f, 0.67f, 0.80f}, sd[3] = {0.58f, 0.48f, 0.34f};   // neve compactada azulada / areia clara batida
            for (int c = 0; c < 3; ++c) {
                ps[q * 3 + c] = uint8_t(255.0f * std::fmin(1.0f, sn[c] * (0.62f + 0.38f * k)));
                pd[q * 3 + c] = uint8_t(255.0f * std::fmin(1.0f, sd[c] * (0.60f + 0.40f * k)));
                const float st = kRoadStonePal[q * 3 + c] / 255.0f, w[3] = {0.78f, 0.82f, 0.92f};
                pk[q * 3 + c] = uint8_t(255.0f * std::fmin(1.0f, st * 0.55f + w[c] * 0.45f * (0.7f + 0.3f * st / 0.5f)));
            }
        }
        addEmbedded("ROADSNOW", kRoadDirtSize, kRoadDirtPx, ps); addEmbedded("ROADSAND", kRoadDirtSize, kRoadDirtPx, pd); addEmbedded("ROADSNOWSTONE", kRoadStoneSize, kRoadStonePx, pk);
    }
    addEmbedded("CAVEMOUND", kCaveMoundSize, kCaveMoundPx, kCaveMoundPal);       // v0.18.2: pedra com musgo da entrada rochosa
    addEmbedded("BRASEIRO", kBraseiroSize, kBraseiroPx, kBraseiroPal);
    addEmbedded("RIT_ALTAR", kAltarSize, kAltarPx, kAltarPal); addEmbedded("RIT_MESA", kMesaSize, kMesaPx, kMesaPal);   // v0.22.1
    addEmbedded("RIT_BUSTO", kBustoSize, kBustoPx, kBustoPal); addEmbedded("RIT_LIVRO", kLivroSize, kLivroPx, kLivroPal);
    addEmbedded("ROBE", kRobeSize, kRobePx, kRobePal);   // v0.21.6: roupao de ocultista (robe_tex.h)
    addEmbedded("TORCH", kTorchSize, kTorchPx, kTorchPal);                         // v0.19.0: tocha
}

// Pele dos modelos-padrao: texturas embutidas (body_models.h). Um textures.wad com "CORPO_M" / "CORPO_F" as substitui.
void addSkinTextures() {   // texturas-base (o jogo gera a de cada personagem por cima delas: skinTexId)
    std::string err;
    if (gTex.add(chr::skinTexture(chr::Sex::Male), kMaleSize, kMaleTexH, kMalePx, kMalePal, 256, tex::TexLib::Policy::Reject, &err) < 0)
        std::fprintf(stderr, "textura: %s\n", err.c_str());
    if (gTex.add(chr::skinTexture(chr::Sex::Female), kFemaleSize, kFemaleTexH, kFemalePx, kFemalePal, 256, tex::TexLib::Policy::Reject, &err) < 0)
        std::fprintf(stderr, "textura: %s\n", err.c_str());
}

void initTextures(bool on) {
    gTexOn = on;
    addCrownTextures();
    if (!on) return;
    makeTextures();
    addSkinTextures();
    static const char* const kWads[] = {"textures.wad", "/usr/share/games/floresta-mvp/textures.wad"};
    for (const char* p : kWads) {   // WAD3 do usuario sobrescreve por nome (Fit: ajusta tamanhos ao multiplo de 16)
        std::string log;
        const int n = gTex.loadWad(p, tex::TexLib::Policy::Fit, &log);
        if (n > 0) std::printf("WAD3 %s: %d texturas\n%s", p, n, log.c_str());
    }
    gTexTorch = gTex.find("TORCH"); gTexBraz = gTex.find("BRASEIRO"); gTexRit[0] = gTex.find("RIT_ALTAR"); gTexRit[1] = gTex.find("RIT_MESA"); gTexRit[2] = gTex.find("RIT_BUSTO"); gTexRit[3] = gTex.find("RIT_LIVRO"); gTexRobe = gTex.find("ROBE"); gTexCaveRock = gTex.find("CAVEROCK"); gTexCaveBlocks = gTex.find("CAVEBLOCKS"); gTexMound = gTex.find("CAVEMOUND"); gTexRoadStone = gTex.find("ROADSTONE"); gTexRoadDirt = gTex.find("ROADDIRT"); gTexRoadSnow = gTex.find("ROADSNOW"); gTexRoadSnowStone = gTex.find("ROADSNOWSTONE"); gTexRoadSand = gTex.find("ROADSAND");
    gTexGround = gTex.find("-0GRASS");
    gTexBark = gTex.find("BARK");
    gTexSnow = gTex.find("-0SNOW");
    gTexShrub = gTex.find("{SHRUB");   // o nome completo leva a chave "{" (recorte)
    gTexBush = gTex.find("{BUSH");
    gTexSp[0] = gTexBush; gTexSp[1] = gTexShrub; gTexSp[2] = gTex.find("{FLOWER"); gTexSp[3] = gTex.find("{AUTUMN"); gTexSp[4] = gTex.find("{FERN");
    gTexGrass = gTex.find("{GRASSTUFT"); gTexGrassDry = gTex.find("{GRASSDRY");
    gTexBroad = gTex.find("{BROADLEAF"); gTexConifer = gTex.find("{CONIFER"); gTexConiferSnow = gTex.find("{CONIFERSNOW");   // (um WAD pode ter trocado)
    std::printf("Texturas: %d (%zu bytes de RAM)\n", gTex.size(), gTex.memoryBytes());
}

// ------------------------------------------------------------------ terreno
// Heightmap 81x81 (celula de 2 m) gerado por ruido de valor (fBm): planicies suaves + montanhas
// em cristas. A mascara de montanhas usa percentis do proprio ruido, entao a cobertura
// (planicie / misto / montanhas) e previsivel para qualquer semente. Tudo em CPU, uma vez.
std::vector<float> gHeight;
std::vector<float> gSnow;   // grade do bioma de neve (0..1)
// v0.22.3: a janela jogavel (400 x 400 m) e um recorte do mundo macro. gOx/gOz = posicao GLOBAL (m) do centro da janela; o y local e
// altura global + gYoff (mantem o relevo perto de y=100 local: as cascatas de sombra guardam alturas em 8 bits).
double gOx = 0.0, gOz = 0.0;
float  gYoff = 100.0f;
int    gWinCave = -1;                 // indice da caverna fixa cuja entrada esta no centro da janela (-1 = janela livre)
std::vector<float> gGroundCol;        // cor media do chao por vertice (3 floats), do bioma
std::vector<float> gInfraW;             // v0.22.5: por vertice: peso da estrada, pavimento da cidade
std::vector<float> gInfraClr;           // v0.22.5: por vertice: 1 = sem vegetacao (estrada/cidade)
std::vector<float> gWaterY;             // v0.22.6: por vertice: nivel d'agua local (rio/lago) ou -1e9
std::vector<float> gWaterRiv, gWaterLake;
std::vector<float> gWaterRivA;   // v0.23.0: 4 floats por vertice de gWaterRiv: correnteza (fx, fz), velocidade (m/s) e profundidade local (m); (0,0,0,d) = lago/sem correnteza
std::vector<float> gWaterFl;     // v0.23.0: por vertice da grade: fx, fz, sp   // v0.22.6: malhas d'agua (triangulos; rio: x y z u v, lago: x y z)
std::vector<float> gDry;              // aridez por vertice (0..1): grama seca
struct EcoNode { float shrub, grass, dry; };
constexpr int kEcoN = 26;             // nos de 16 m sobre a janela: ecologia local para arbustos e grama
std::vector<EcoNode> gEco;
// v0.22.5: 1 = sem vegetacao (estrada / cidade): vertice mais proximo (grade de 2 m)
inline bool infraClear(float x, float z) {
    if (gInfraClr.empty()) return false;
    const int n = kGridVerts;
    const int i = std::min(n - 1, std::max(0, int((x + kWorldHalf) / kTile + 0.5f))), j = std::min(n - 1, std::max(0, int((z + kWorldHalf) / kTile + 0.5f)));
    return gInfraClr[size_t(j) * size_t(n) + size_t(i)] > 0.45f;
}
inline EcoNode ecoAt(float x, float z) {
    const int i = std::min(kEcoN - 1, std::max(0, int((x + kWorldHalf) / 16.0f + 0.5f))), j = std::min(kEcoN - 1, std::max(0, int((z + kWorldHalf) / 16.0f + 0.5f)));
    return gEco.empty() ? EcoNode{0.5f, 0.8f, 0.0f} : gEco[size_t(j) * kEcoN + size_t(i)];
}
constexpr float kWaterDepth = 1.25f;  // mais fundo que isso (abaixo do nivel do mar) o jogador nao entra

inline float hashF(int x, int z, uint32_t seed) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return float(h & 0xFFFFFFu) / 16777216.0f;
}

float vnoise(float x, float z, uint32_t seed) {
    const int xi = int(std::floor(x)), zi = int(std::floor(z));
    float fx = x - float(xi), fz = z - float(zi);
    fx = fx * fx * (3.0f - 2.0f * fx);
    fz = fz * fz * (3.0f - 2.0f * fz);
    const float a = hashF(xi, zi, seed),     b = hashF(xi + 1, zi, seed);
    const float c = hashF(xi, zi + 1, seed), d = hashF(xi + 1, zi + 1, seed);
    return lerp(lerp(a, b, fx), lerp(c, d, fx), fz);
}

float fbm(float x, float z, int oct, uint32_t seed) {
    float sum = 0.0f, amp = 0.5f, norm = 0.0f;
    for (int o = 0; o < oct; ++o) {
        sum += amp * vnoise(x, z, seed + uint32_t(o) * 101u);
        norm += amp;
        x *= 2.03f; z *= 2.03f; amp *= 0.5f;
    }
    return sum / norm;
}

// Interpolacao bilinear numa grade do mundo (kGridVerts x kGridVerts, celula kTile)
float gridAt(const std::vector<float>& grid, float x, float z) {
    if (grid.empty()) return 0.0f;
    const float maxI = float(kGridVerts - 1) - 0.001f;
    const float fx = std::min(std::max(x / kTile + float(kGridHalf), 0.0f), maxI);
    const float fz = std::min(std::max(z / kTile + float(kGridHalf), 0.0f), maxI);
    const int ix = int(fx), iz = int(fz);
    const float tx = fx - float(ix), tz = fz - float(iz);
    const float* g = grid.data();
    const int n = kGridVerts;
    const float h00 = g[iz * n + ix],       h10 = g[iz * n + ix + 1];
    const float h01 = g[(iz + 1) * n + ix], h11 = g[(iz + 1) * n + ix + 1];
    return lerp(lerp(h00, h10, tx), lerp(h01, h11, tx), tz);
}

float heightAt(float x, float z) { return gridAt(gHeight, x, z); }
// v0.22.6: agua de rio/lago no vertice mais proximo: nivel local (ou -1e9) e profundidade (m, > 0 = dentro d'agua)
float waterLevelAt(float x, float z) {
    if (gWaterY.empty()) return -1e9f;
    const int i = std::min(std::max(int(std::floor((x + kWorldHalf) / kTile + 0.5f)), 0), kGridVerts - 1), j = std::min(std::max(int(std::floor((z + kWorldHalf) / kTile + 0.5f)), 0), kGridVerts - 1);
    return gWaterY[size_t(j) * size_t(kGridVerts) + size_t(i)];
}
float waterDepthAt(float x, float z) { const float l = waterLevelAt(x, z); return l > -1e8f ? l - heightAt(x, z) : -1.0f; }
bool wetLocal(float x, float z) { const float l = waterLevelAt(x, z); return l > -1e8f && l > heightAt(x, z) - 0.5f; }   // agua ou margem encharcada
// Bioma de neve: 0 = floresta temperada, 1 = neve (manchas grandes; transicao suave)
float snowAt(float x, float z) { return gridAt(gSnow, x, z); }

float slopeAt(float x, float z) {
    const float dx = heightAt(x + 0.5f, z) - heightAt(x - 0.5f, z);
    const float dz = heightAt(x, z + 0.5f) - heightAt(x, z - 0.5f);
    return std::sqrt(dx * dx + dz * dz);
}

// ================================================================== CAVERNA NO MAPA (v0.18)
// A caverna deixou de ser outro espaco: ela fica EMBAIXO da floresta, no mesmo mapa e no mesmo sistema de coordenadas (sem
// carregamento nem fade). A "grade local" da caverna (cave.h, 0..72 m) e simplesmente deslocada por (ox, oy, oz). A rampa de saida
// sobe ate o nivel da superficie e vira uma vala a ceu aberto: o terreno ganha ali um platô plano (padY) com um BURACO (celulas
// do chao nao desenhadas) e, sobre os saloes, uma colina baixa que cobre os tetos. Tudo derivado da semente.
struct CaveSite {
    bool on = false;
    float ox = 0, oy = 0, oz = 0;            // local -> mundo: x + ox, y + oy, z + oz
    float padY = 0;                          // altura (mundo) do plano da superficie no topo da rampa
    float rx0 = 0, rx1 = 0, rz0 = 0, rz1 = 0;   // retangulo da rampa/vala (mundo)
    float hx0 = 0, hx1 = 0, hz0 = 0, hz1 = 0;   // caixa do buraco (parte a ceu aberto), mundo
    float ex = 0, ez = 1, hcx = 0, hcz = 0, hl = 0, hw = 0;   // v0.18.2: direcao de subida, centro, meio-comprimento e meia-largura do buraco
} gSite;
std::vector<float> gMoundV;                  // v0.18.3: altura (m acima do platô) da entrada rochosa em cada vertice do terreno (vazio = sem caverna)
constexpr float kHa = 4.0f;                  // altura do arco (m) sobre o piso do topo da rampa
constexpr float kT0 = 1.4f;                  // espessura vertical do teto de pedra (igual a altura dos ombros na borda: sem fresta)
constexpr float kRa = 4.5f;                  // raio da calota traseira (a colina que fecha o tunel)

// Entrada rochosa (v0.18.3): a vala vira um tunel coberto por um teto de pedra arredondado (meia elipse, largura da vala x kHa), aberto na
// boca (extremo alto da rampa). No fundo do tunel fica uma calota de rocha que fecha o terreno, e a beira do teto desce em "ombros".
// Coordenadas: a = ao longo da subida (0 no centro do buraco), v = lateral. roofD = altura da superficie externa acima de padY.
void entranceAV(float x, float z, float& a, float& v) {
    const float px = x - gSite.hcx, pz = z - gSite.hcz;
    a = px * gSite.ex + pz * gSite.ez;
    v = -px * gSite.ez + pz * gSite.ex;
}
float roofD(float x, float z) {
    if (!gSite.on) return 0.0f;
    float a, v;
    entranceAV(x, z, a, v);
    const float av = std::fabs(v), hl = gSite.hl, hw = gSite.hw;
    const float rear = std::max(0.0f, -hl - a);
    const float rf = 1.0f - smooth(kRa * 0.6f, kRa * 1.4f, rear);
    if (av < hw) {
        if (a >= hl - 0.01f) return 0.0f;   // diante da boca: platô
        const float q = av / hw, r = rear / kRa, s2 = q * q + r * r;
        return kT0 * rf + (s2 < 1.0f ? kHa * std::sqrt(1.0f - s2) : 0.0f);
    }
    const float ff = a < hl - 0.01f ? 1.0f : 1.0f - smooth(hl - 0.01f, hl + 3.0f, a);   // v0.19.0: a colina lateral desce suave diante da boca (nao corta em degrau)
    return kT0 * (1.0f - smooth(hw, hw + 4.0f, av)) * rf * ff;   // ombros: colina baixa dos lados (kT0 na borda = altura do teto)
}
// Altura (mundo) do topo do teto sobre a vala, para quem anda em cima dele (o buraco do terreno fica sob ele)
float roofTopAt(float x, float z) {
    float a, v;
    entranceAV(x, z, a, v);
    const float q = std::fmin(std::fabs(v) / std::fmax(gSite.hw, 0.1f), 1.0f);
    return gSite.padY + kT0 + kHa * std::sqrt(1.0f - q * q);
}
// v0.19.0: um ponto (camera) esta dentro da pedra da entrada (entre o intradorso do arco e o topo do teto, ou nos ombros)?
bool inEntranceStone(float x, float y, float z) {
    if (!gSite.on) return false;
    float a, v;
    entranceAV(x, z, a, v);
    if (a < -gSite.hl - 0.3f || a >= gSite.hl + 3.0f) return false;
    const float av = std::fabs(v);
    if (av > gSite.hw + 4.0f) return false;
    if (a >= gSite.hl - 0.02f && av < gSite.hw) return false;   // diante da boca, no corredor: ar livre
    const float rel = y - gSite.padY;
    if (av >= gSite.hw) return rel > -0.5f && rel < roofD(x, z) + 0.25f && roofD(x, z) > 0.05f;
    const float q = av / gSite.hw, inner = kHa * std::sqrt(1.0f - q * q), outer = kT0 + inner;
    return rel > inner - 0.3f && rel < outer + 0.25f;
}
std::vector<uint8_t> gHole;                  // (kGridVerts-1)^2 celulas do chao que NAO sao desenhadas (vala)

bool holeAt(float x, float z) {
    if (gHole.empty()) return false;
    const int i = int(std::floor(x / kTile)) + kGridHalf, j = int(std::floor(z / kTile)) + kGridHalf;
    if (i < 0 || j < 0 || i >= kGridVerts - 1 || j >= kGridVerts - 1) return false;
    return gHole[size_t(j) * size_t(kGridVerts - 1) + size_t(i)] != 0;
}
bool caveCellAt(float wx, float wz, int& cx, int& cz) {
    if (!gSite.on) return false;
    cx = int(std::floor(wx - gSite.ox)); cz = int(std::floor(wz - gSite.oz));
    return cave::inGrid(cx, cz);
}
bool caveOpenAt(float wx, float wz) {   // celula de piso ou bloco (nao rocha)?
    int cx, cz;
    return caveCellAt(wx, wz, cx, cz) && gCaveL.cell[cave::idx(cx, cz)] != cave::kRock;
}
bool caveFloorCellAt(float wx, float wz) {
    int cx, cz;
    return caveCellAt(wx, wz, cx, cz) && gCaveL.cell[cave::idx(cx, cz)] == cave::kFloor;
}
float caveFloorW(float wx, float wz) { return cave::floorAt(gCaveL, wx - gSite.ox, wz - gSite.oz) + gSite.oy; }
float caveCeilW(float wx, float wz)  { return cave::ceilAt(gCaveL, wx - gSite.ox, wz - gSite.oz) + gSite.oy; }
// Perto do platô da entrada (retangulo da rampa + margem): sem arvores, arbustos, grama nem bots.
bool nearCaveEntrance(float x, float z, float margin) {
    if (!gSite.on) return false;
    if (roofD(x, z) > 0.02f) return true;   // nada cresce na entrada rochosa
    return x > gSite.rx0 - margin && x < gSite.rx1 + margin && z > gSite.rz0 - margin && z < gSite.rz1 + margin;
}

// Chao sob (x, z) para quem esta com os pes em feetY: o mais alto entre o relevo e o piso da caverna que fique ate 0,75 m acima dos
// pes (como um degrau). Na vala (buraco) so existe o piso da caverna; sob o teto de rocha o relevo esta alto demais e e ignorado.
float groundFor(float x, float z, float feetY) {
    float best = -1e9f, lowest = 1e9f;
    bool has = false;
    auto consider = [&](float g) {
        lowest = std::min(lowest, g);
        if (g <= feetY + 0.75f && g > best) { best = g; has = true; }
    };
    if (!holeAt(x, z)) consider(heightAt(x, z));
    else consider(roofTopAt(x, z));   // v0.18.3: sobre a vala fica o teto de pedra
    if (gSite.on && caveFloorCellAt(x, z)) consider(caveFloorW(x, z));
    if (has) return best;
    return lowest < 1e8f ? lowest : heightAt(x, z);
}
// Esta debaixo do teto (rocha/terreno por cima)? Na vala o teto e o arco de pedra da entrada (v0.18.3).
bool underRoof(float x, float z, float y) { return gSite.on && caveOpenAt(x, z) && y < (holeAt(x, z) ? roofTopAt(x, z) : heightAt(x, z)) - 0.5f; }

// Colisao com a grade da caverna em coordenadas de mundo. A rocha so bloqueia quem esta ABAIXO do topo dela (o terreno): no alto da vala
// (parede baixa) o jogador passa por cima; os blocos baixos (murete, fogueira) bloqueiam so a altura deles.
void collideCaveWorld(float& x, float& z, float r, float feetY, float headH = 1.9f) {
    if (!gSite.on) return;
    if (x < gSite.ox - 2.0f || x > gSite.ox + float(cave::kN) + 2.0f || z < gSite.oz - 2.0f || z > gSite.oz + float(cave::kN) + 2.0f) return;
    float lx = x - gSite.ox, lz = z - gSite.oz;
    cave::collideIf(gCaveL, lx, lz, r, [&](int cx, int cz) {
        if (cave::inGrid(cx, cz)) {
            const uint8_t c = gCaveL.cell[cave::idx(cx, cz)];
            if (c == cave::kFloor) return false;
            if (c == cave::kBlock) {
                const float f = cave::floorAt(gCaveL, float(cx) + 0.5f, float(cz) + 0.5f) + gSite.oy;
                return feetY < f + gCaveL.top[cave::idx(cx, cz)] - 0.45f;
            }
        }
        return feetY < heightAt(float(cx) + 0.5f + gSite.ox, float(cz) + 0.5f + gSite.oz) - 0.6f;   // rocha: sob o terreno
    });
    cave::ritualClamp(gCaveL, lx, lz, r);   // v0.22.1: o hexagono tem paredes de 60 graus (as celulas passam um pouco): colisao fina
    x = lx + gSite.ox; z = lz + gSite.oz;
    auto circle = [&](float cx, float cz, float cy, float h, float cr) {   // v0.20.0: braseiros (cilindros)
        if (feetY > cy + h) return;
        const float dx = x - cx, dz = z - cz, rr = cr + r, d2 = dx * dx + dz * dz;
        if (d2 >= rr * rr) return;
        const float d = std::sqrt(d2);
        if (d > 1e-4f) { x = cx + dx / d * rr; z = cz + dz / d * rr; } else x += rr;
    };
    if (gSite.on && gCaveL.ok) circle(gCaveL.fireX + gSite.ox, gCaveL.fireZ + gSite.oz, cave::floorAt(gCaveL, gCaveL.fireX, gCaveL.fireZ) + gSite.oy, 3.0f, cave::kBigBrazRadius);
    for (const TorchPick& tp : gTorches) circle(tp.x, tp.z, tp.y, 1.0f, cave::kBrazRadius);
    if (gSite.on && gCaveL.ok && gCaveL.hasRitual)   // v0.22.2: altar, mesa e estatua: hitbox por fatias convexas dos modelos (cave::propPush)
        for (const cave::RitualProp& p : gCaveL.props) {
            float px = x - gSite.ox, pz = z - gSite.oz;
            if (std::fabs(px - p.x) > 3.4f * p.scale || std::fabs(pz - p.z) > 3.4f * p.scale) continue;
            if (cave::propPush(p, cave::floorAt(gCaveL, p.x, p.z) + gSite.oy, px, pz, r, feetY, headH)) { x = px + gSite.ox; z = pz + gSite.oz; }
        }
    // v0.18.3: sob o arco da entrada o teto baixa nas laterais: a cabeca (olho + folga, v0.18.8: depende do corpo) nao pode atravessa-lo; empurra para o centro
    {
        float a, v;
        entranceAV(x, z, a, v);
        const float qv = std::fmin(std::fabs(v) / std::fmax(gSite.hw, 0.1f), 1.0f);
        const float innerY = gSite.padY + kHa * std::sqrt(1.0f - qv * qv);
        // v0.18.8: vale tambem para quem pula (pes acima de padY+0,5) por baixo do arco; quem anda EM CIMA do teto (pes >= intradorso) fica de fora
        if ((feetY < gSite.padY + 0.5f || feetY < innerY - 0.3f) && a > -gSite.hl - 0.3f && a < gSite.hl && std::fabs(v) < gSite.hw + 0.5f) {
            const float need = feetY + headH - gSite.padY;   // altura do arco necessaria acima de padY
            float lim = gSite.hw;
            if (need > 0.0f) lim = need >= kHa ? 0.0f : gSite.hw * std::sqrt(1.0f - (need / kHa) * (need / kHa));
            lim = std::fmax(lim - r * 0.6f, 0.0f);
            if (std::fabs(v) > lim) {
                v = v < 0.0f ? -lim : lim;
                x = gSite.hcx + a * gSite.ex - v * gSite.ez;
                z = gSite.hcz + a * gSite.ez + v * gSite.ex;
            }
        }
    }
}

// Escolhe o deslocamento: topo da rampa perto da origem (largada na superficie), caverna inteira dentro do mapa, e paridade que
// alinha as bordas do retangulo da rampa com a malha de 2 m do terreno.
void placeCaveSite() {
    gSite = CaveSite{};
    gHole.clear();
    gMoundV.clear();
    const cave::Layout& L = gCaveL;
    if (!L.ok) return;
    int minX = cave::kN, maxX = 0, minZ = cave::kN, maxZ = 0;
    for (int z = 0; z < cave::kN; ++z)
        for (int x = 0; x < cave::kN; ++x)
            if (L.cell[cave::idx(x, z)] != cave::kRock) { minX = std::min(minX, x); maxX = std::max(maxX, x + 1); minZ = std::min(minZ, z); maxZ = std::max(maxZ, z + 1); }
    auto pick = [](int want, int lo, int hi, int par) {
        int v = std::min(std::max(want, lo), hi);
        if (((v - par) & 1) != 0) v += (v + 1 <= hi) ? 1 : -1;
        return v;
    };
    const int lim = int(kWorldHalf) - 6;
    const int ox = pick(int(std::lround(-L.endX)), -lim - minX, lim - maxX, L.exitRect.x0);
    const int oz = pick(int(std::lround(-L.endZ)), -lim - minZ, lim - maxZ, L.exitRect.z0);
    gSite.on = true;
    gSite.ox = float(ox); gSite.oz = float(oz);
    gSite.rx0 = float(L.exitRect.x0 + ox); gSite.rx1 = float(L.exitRect.x1 + ox);
    gSite.rz0 = float(L.exitRect.z0 + oz); gSite.rz1 = float(L.exitRect.z1 + oz);
}

// Molda o relevo ao redor da caverna (chamada no fim de generateTerrain): platô na entrada, colina sobre os tetos, buraco da vala.
void shapeCaveSite() {
    if (!gSite.on) return;
    const int n = kGridVerts;
    auto V = [&](int i, int j) -> float& { return gHeight[size_t(j) * size_t(n) + size_t(i)]; };
    auto padDist = [&](float x, float z) {
        const float dx = std::max(std::max(gSite.rx0 - x, 0.0f), x - gSite.rx1), dz = std::max(std::max(gSite.rz0 - z, 0.0f), z - gSite.rz1);
        return std::sqrt(dx * dx + dz * dz);
    };
    // altura do platô = media do relevo sobre o retangulo da rampa
    double sum = 0.0; int cnt = 0;
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
            if (padDist(float(i - kGridHalf) * kTile, float(j - kGridHalf) * kTile) <= 2.0f) { sum += double(V(i, j)); ++cnt; }
    gSite.padY = cnt ? float(sum / double(cnt)) : 1.0f;
    gSite.oy = gSite.padY - cave::kRampRise;
    // R = teto (mundo) mais alto da caverna sob o vertice (e arredores de 2 m: a malha do terreno e bilinear)
    std::vector<float> R(size_t(n) * size_t(n), -1e9f);
    std::vector<uint8_t> nearC(size_t(n) * size_t(n), 0);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float x = float(i - kGridHalf) * kTile, z = float(j - kGridHalf) * kTile;
            float r = -1e9f;
            for (int dz = -2; dz <= 2; ++dz)
                for (int dx = -2; dx <= 2; ++dx) {
                    const int lx = int(std::lround(x)) + dx - int(gSite.ox), lz = int(std::lround(z)) + dz - int(gSite.oz);   // vertice da caverna
                    bool open = false;
                    for (int a = -1; a <= 0; ++a)
                        for (int b = -1; b <= 0; ++b)
                            if (cave::inGrid(lx + b, lz + a) && gCaveL.cell[cave::idx(lx + b, lz + a)] != cave::kRock) open = true;
                    if (open) r = std::max(r, gCaveL.cv[lz * cave::kV + lx] + gSite.oy);
                }
            R[size_t(j) * size_t(n) + size_t(i)] = r;
        }
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            bool nc = false;
            for (int dj = -3; dj <= 3 && !nc; ++dj)
                for (int di = -3; di <= 3; ++di) {
                    const int a = i + di, b = j + dj;
                    if (a >= 0 && b >= 0 && a < n && b < n && R[size_t(b) * size_t(n) + size_t(a)] > -1e8f) { nc = true; break; }
                }
            nearC[size_t(j) * size_t(n) + size_t(i)] = nc;
        }
    constexpr float kClear = 0.45f;   // folga do terreno sobre o teto
    auto enforce = [&]() {
        for (int j = 0; j < n; ++j)
            for (int i = 0; i < n; ++i) {
                const float x = float(i - kGridHalf) * kTile, z = float(j - kGridHalf) * kTile;
                if (padDist(x, z) <= 1.0f) continue;   // so a faixa colada na vala fica exatamente no plano (corredores logo abaixo podem erguer o platô alem disso)
                const float r = R[size_t(j) * size_t(n) + size_t(i)];
                if (r > -1e8f && V(i, j) < r + kClear) V(i, j) = r + kClear;
            }
    };
    enforce();
    for (int pass = 0; pass < 3; ++pass) {   // colina suave: borra so perto da caverna e reaplica a folga
        const std::vector<float> src = gHeight;
        for (int j = 1; j < n - 1; ++j)
            for (int i = 1; i < n - 1; ++i) {
                if (!nearC[size_t(j) * size_t(n) + size_t(i)]) continue;
                float sm = 0.0f;
                for (int dj = -1; dj <= 1; ++dj)
                    for (int di = -1; di <= 1; ++di) sm += src[size_t(j + dj) * size_t(n) + size_t(i + di)];
                V(i, j) = sm / 9.0f;
            }
        enforce();
    }
    for (int j = 0; j < n; ++j)   // transicao do platô para o relevo (4 m planos + 8 m de rampa suave)
        for (int i = 0; i < n; ++i) {
            const float d = padDist(float(i - kGridHalf) * kTile, float(j - kGridHalf) * kTile);
            if (d >= 12.0f) continue;
            V(i, j) = d <= 4.0f ? gSite.padY : lerp(gSite.padY, V(i, j), smooth(4.0f, 12.0f, d));
        }
    enforce();
    // buraco: celula 2x2 m inteiramente a ceu aberto (4 celulas da caverna sem teto)
    gHole.assign(size_t(n - 1) * size_t(n - 1), 0);
    float hx0 = 1e9f, hx1 = -1e9f, hz0 = 1e9f, hz1 = -1e9f;
    for (int j = 0; j < n - 1; ++j)
        for (int i = 0; i < n - 1; ++i) {
            const int lx = (i - kGridHalf) * int(kTile) - int(gSite.ox), lz = (j - kGridHalf) * int(kTile) - int(gSite.oz);
            bool all = true;
            for (int b = 0; b < 2 && all; ++b)
                for (int a = 0; a < 2; ++a) {
                    const int cx = lx + a, cz = lz + b;
                    if (!cave::inGrid(cx, cz) || gCaveL.region[cave::idx(cx, cz)] != cave::kRExit) { all = false; break; }
                    const float lo = std::fmin(std::fmin(gCaveL.cv[cz * cave::kV + cx], gCaveL.cv[cz * cave::kV + cx + 1]),
                                               std::fmin(gCaveL.cv[(cz + 1) * cave::kV + cx], gCaveL.cv[(cz + 1) * cave::kV + cx + 1]));
                    if (lo < gCaveL.surfY - 0.001f) { all = false; break; }
                }
            if (!all) continue;
            gHole[size_t(j) * size_t(n - 1) + size_t(i)] = 1;
            const float x0 = float(i - kGridHalf) * kTile, z0 = float(j - kGridHalf) * kTile;
            hx0 = std::min(hx0, x0); hx1 = std::max(hx1, x0 + kTile); hz0 = std::min(hz0, z0); hz1 = std::max(hz1, z0 + kTile);
        }
    if (hx0 > hx1) { gSite.on = false; gHole.clear(); gMoundV.clear(); return; }   // sem vala a ceu aberto: sem caverna no mapa
    gSite.hx0 = hx0; gSite.hx1 = hx1; gSite.hz0 = hz0; gSite.hz1 = hz1;
    // v0.18.3: entrada rochosa: calota de rocha no fundo e ombros do teto (o teto de pedra sobre a vala e a malha feita em buildGround)
    gSite.ex = gCaveL.exitDX; gSite.ez = gCaveL.exitDZ;
    gSite.hcx = 0.5f * (hx0 + hx1); gSite.hcz = 0.5f * (hz0 + hz1);
    gSite.hl = 0.5f * (std::fabs(gSite.ex) * (hx1 - hx0) + std::fabs(gSite.ez) * (hz1 - hz0));
    gSite.hw = 0.5f * (std::fabs(gSite.ez) * (hx1 - hx0) + std::fabs(gSite.ex) * (hz1 - hz0));
    gMoundV.assign(size_t(n) * size_t(n), 0.0f);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float d = roofD(float(i - kGridHalf) * kTile, float(j - kGridHalf) * kTile);
            gMoundV[size_t(j) * size_t(n) + size_t(i)] = d;
            if (d > 0.0f) V(i, j) = std::max(V(i, j), gSite.padY + d);
        }
}

float farProc(float x, float z);
// v0.22.6: malhas d'agua. Janela (+-200 m): a agua e uma malha plana por vertice (nivel local de rio/lago) cuja borda e a propria interseccao
// com o relevo esculpido (leito parabolico) => sempre alinhada ao leito, na largura do mapa. Blocos de 8 m inteiramente submersos viram 1 quadrado; a borda usa 4 m.
// Lagos fora da janela: quadrados de 64 m ate ~1 km (alem: malha distante achatada + pintura).
void buildWaterMesh(int part = 0) {   // v0.23.1: part 1 = janela, 2 = fitas distantes, 3 = lagos (0 = tudo); passos curtos
    if (part == 0 || part == 1) { gWaterRiv.clear(); gWaterLake.clear(); gWaterRivA.clear(); }
    if (!macro::gW.ok) return;
    const int n = kGridVerts;
    if (part == 0 || part == 1)
    {
        std::vector<float> lv(gWaterY);
        for (int pass = 0; pass < 2; ++pass) {   // dilata o nivel por 1 vertice: a malha cobre a encosta ate a interseccao
            std::vector<float> src = lv;
            for (int j = 0; j < n; ++j)
                for (int i = 0; i < n; ++i) {
                    if (src[size_t(j) * n + i] > -1e8f) continue;
                    float sum = 0.0f; int c = 0;
                    for (int dj = -1; dj <= 1; ++dj)
                        for (int di = -1; di <= 1; ++di) {
                            const int jj = j + dj, ii = i + di;
                            if (jj < 0 || jj >= n || ii < 0 || ii >= n) continue;
                            const float v = src[size_t(jj) * n + ii];
                            if (v > -1e8f) { sum += v; ++c; }
                        }
                    if (c) lv[size_t(j) * n + i] = sum / float(c);
                }
        }
        std::vector<float> fl(gWaterFl);   // dilata a correnteza ate cobrir o mesmo anel que o nivel
        for (int pass = 0; pass < 3; ++pass) {
            std::vector<float> src = fl;
            for (int j = 0; j < n; ++j)
                for (int i = 0; i < n; ++i) {
                    const size_t q = (size_t(j) * n + size_t(i)) * 3;
                    if (src[q] != 0.0f || src[q + 1] != 0.0f) continue;
                    float sx = 0.0f, sz = 0.0f, ss = 0.0f; int c = 0;
                    for (int dj = -1; dj <= 1; ++dj) for (int di = -1; di <= 1; ++di) {
                        const int jj = j + dj, ii = i + di; if (jj < 0 || jj >= n || ii < 0 || ii >= n) continue;
                        const size_t r = (size_t(jj) * n + size_t(ii)) * 3;
                        if (src[r] != 0.0f || src[r + 1] != 0.0f) { sx += src[r]; sz += src[r + 1]; ss += src[r + 2]; ++c; }
                    }
                    if (c) { const float m = std::sqrt(sx * sx + sz * sz); if (m > 1e-4f) { fl[q] = sx / m; fl[q + 1] = sz / m; fl[q + 2] = ss / float(c); } }
                }
        }
        auto L = [&](int i, int j) { return lv[size_t(j) * n + size_t(i)]; };
        auto Hh = [&](int i, int j) { return gHeight[size_t(j) * n + size_t(i)]; };
        auto quad = [&](int i0, int j0, int s) {
            const int ci[4] = {i0, i0 + s, i0, i0 + s}, cj[4] = {j0, j0, j0 + s, j0 + s};
            float y[4], mn = 1e9f, mxl = -1e9f;
            for (int k = 0; k < 4; ++k) { y[k] = L(ci[k], cj[k]); if (y[k] < -1e8f) return; mn = std::fmin(mn, Hh(ci[k], cj[k])); mxl = std::fmax(mxl, y[k]); }
            if (mn > mxl) return;   // todo o quadrado acima d'agua
            const int o[6] = {0, 2, 1, 1, 2, 3};
            for (int t = 0; t < 6; ++t) {
                const int k = o[t];
                gWaterRiv.push_back(float(ci[k] - kGridHalf) * kTile); gWaterRiv.push_back(y[k]); gWaterRiv.push_back(float(cj[k] - kGridHalf) * kTile);
                const float* f3 = &fl[(size_t(cj[k]) * n + size_t(ci[k])) * 3]; gWaterRivA.push_back(f3[0]); gWaterRivA.push_back(f3[1]); gWaterRivA.push_back(f3[2]); gWaterRivA.push_back(std::fmax(0.0f, y[k] - Hh(ci[k], cj[k])));
            }
        };
        for (int J = 0; J + 4 < n; J += 4)
            for (int I = 0; I + 4 < n; I += 4) {
                bool any = false, deep = true;
                for (int dj = 0; dj <= 4 && deep; ++dj)
                    for (int di = 0; di <= 4; ++di) {
                        const float l = L(I + di, J + dj);
                        if (l < -1e8f) { deep = false; break; }
                        any = true;
                        if (Hh(I + di, J + dj) > l - 0.15f) { deep = false; break; }
                    }
                (void)any;
                if (deep) { quad(I, J, 4); continue; }
                bool has = false;
                for (int dj = 0; dj <= 4 && !has; ++dj) for (int di = 0; di <= 4; ++di) if (L(I + di, J + dj) > -1e8f) { has = true; break; }
                if (!has) continue;
                for (int sj = 0; sj < 2; ++sj) for (int si = 0; si < 2; ++si) quad(I + si * 2, J + sj * 2, 2);
            }
    }
    if (part == 0 || part == 2)
    {   // rios alem da janela: fitas sobre a malha distante, no eixo EXATO do rio (inversa da deformacao de consulta), largura real (min. ~3,5 m por km para se ver de longe)
        const macro::WaterData& W = macro::gW;
        const double Rr = 24000.0, BS = macro::kWPix * macro::kRB;
        std::vector<uint32_t> segs;
        const int bi0 = int(std::floor((gOx - Rr) / BS)), bi1 = int(std::floor((gOx + Rr) / BS));
        const int bj0 = std::max(0, int(std::floor((gOz - Rr) / BS))), bj1 = std::min(macro::kRBY - 1, int(std::floor((gOz + Rr) / BS)));
        for (int bj = bj0; bj <= bj1; ++bj)
            for (int bi = bi0; bi <= bi1; ++bi) {
                const size_t bk = size_t(bj) * macro::kRBX + size_t(((bi % macro::kRBX) + macro::kRBX) % macro::kRBX);
                for (uint32_t k = W.start[bk]; k < W.start[bk + 1]; ++k) segs.push_back(W.list[k]);
            }
        std::sort(segs.begin(), segs.end()); segs.erase(std::unique(segs.begin(), segs.end()), segs.end());
        struct P3 { float x, z, y, h, nx, nz, tx, tz, sp; };
        std::vector<P3> pc;
        for (uint32_t si : segs) {
            const uint32_t a = W.segA[si];
            const double ax = W.vx[a], az = W.vz[a], bx = ax + macro::wrapD(double(W.vx[a + 1]) - ax), bz = W.vz[a + 1];
            const double dm = std::hypot(macro::wrapD(ax - gOx), az - gOz);
            if (dm > Rr * 1.1) continue;
            const double len = std::hypot(bx - ax, bz - az);
            if (len < 1.0) continue;
            const float hwa = W.vhw[a], hwb = W.vhw[a + 1];
            const double step = std::fmin(150.0, std::fmax(12.0, dm / 25.0));
            const int n = std::max(1, int(std::ceil(len / step)));
            const double te = std::fmin(20.0, 0.5 * double(std::fmax(hwa, hwb))) / len;   // sobreposicao nas juntas
            pc.clear();
            bool bad = false;
            for (int k = 0; k <= n; ++k) {
                const double t = -te + (1.0 + 2.0 * te) * double(k) / double(n);
                double px, pz; macro::riverUnwarp(ax + (bx - ax) * t, az + (bz - az) * t, px, pz);
                if (macro::dryFade(px, pz) < 0.5f) { bad = true; break; }
                P3 q{};
                q.x = float(macro::wrapD(px - gOx)); q.z = float(pz - gOz);
                const float dk = std::sqrt(q.x * q.x + q.z * q.z);
                q.h = std::fmax(std::fmin(hwa + (hwb - hwa) * float(std::fmax(0.0, std::fmin(1.0, t))), 1e4f), 0.0035f * dk) + 1.0f;
                const float lev = W.vlev[a] + (W.vlev[a + 1] - W.vlev[a]) * float(std::fmax(0.0, std::fmin(1.0, t)));
                const float m = std::fmax(std::fabs(q.x), std::fabs(q.z));
                const float tf = smooth(2500.0f, 6000.0f, m);   // v0.23.0: igual ao fator de escavacao do vale em farProc
                q.y = lev + gYoff + 0.15f;
                if (tf > 0.0f) q.y = lerp(q.y, farProc(q.x, q.z) + 0.4f + 0.02f * (m / 16.0f), tf);
                pc.push_back(q);
            }
            if (bad) continue;
            for (size_t k = 0; k < pc.size(); ++k) {
                const P3& p0 = pc[k > 0 ? k - 1 : k]; const P3& p1 = pc[k + 1 < pc.size() ? k + 1 : k];
                float dx = p1.x - p0.x, dz = p1.z - p0.z; const float dl = std::sqrt(dx * dx + dz * dz);
                if (dl > 1e-3f) { dx /= dl; dz /= dl; }
                pc[k].nx = -dz; pc[k].nz = dx; pc[k].tx = dx; pc[k].tz = dz; pc[k].sp = std::fmin(5.0f, std::fmax(0.8f, 0.7f + 9.0f / std::sqrt(std::fmax(pc[k].h, 4.0f))));
            }
            for (size_t k = 0; k + 1 < pc.size(); ++k) {
                const P3& A = pc[k]; const P3& B = pc[k + 1];
                const float ax2[4] = {A.x + A.nx * A.h, A.x - A.nx * A.h, B.x + B.nx * B.h, B.x - B.nx * B.h};
                const float az2[4] = {A.z + A.nz * A.h, A.z - A.nz * A.h, B.z + B.nz * B.h, B.z - B.nz * B.h};
                const float ay[4] = {A.y, A.y, B.y, B.y};
                bool inside = true;
                for (int q = 0; q < 4; ++q) if (std::fabs(ax2[q]) > kWorldHalf - 5.0f || std::fabs(az2[q]) > kWorldHalf - 5.0f) inside = false;   // v0.23.0: a fita invade 5 m a janela (sem fresta de rio na costura)
                if (inside) continue;   // coberto pela malha fina
                const int o[6] = {0, 2, 1, 1, 2, 3};
                for (int t = 0; t < 6; ++t) {
                    const int q = o[t]; gWaterRiv.push_back(ax2[q]); gWaterRiv.push_back(ay[q]); gWaterRiv.push_back(az2[q]);
                    const P3& Pq = q < 2 ? A : B; gWaterRivA.push_back(Pq.tx); gWaterRivA.push_back(Pq.tz); gWaterRivA.push_back(Pq.sp); gWaterRivA.push_back(std::fmin(4.0f, (0.5f + 0.55f * std::sqrt(std::fmax(Pq.h, 1.0f))) * 0.85f)   /* mesma secao do leito (applyWater): cor igual a da malha da janela */);
                }
            }
        }
    }
    const float lim = kWorldHalf;
    if (part == 0 || part == 3)
    {   // lagos: quadrados alinhados a grade global; fino perto, grosso longe
        const float far = 1000.0f;
        for (int pass = 1; pass < 2; ++pass) {
            const double S = pass == 0 ? 16.0 : 64.0;
            const double lo = pass == 0 ? -double(lim) : -double(far), hi = -lo;
            const long long i0 = (long long)std::floor((gOx + lo) / S), i1 = (long long)std::floor((gOx + hi) / S);
            const long long j0 = (long long)std::floor((gOz + lo) / S), j1 = (long long)std::floor((gOz + hi) / S);
            for (long long j = j0; j <= j1; ++j)
                for (long long i = i0; i <= i1; ++i) {
                    const double cxg = (double(i) + 0.5) * S, czg = (double(j) + 0.5) * S;
                    const float lx0 = float(double(i) * S - gOx), lz0 = float(double(j) * S - gOz);
                    if (pass == 1 && std::fabs(lx0 + float(S) * 0.5f) + float(S) * 0.5f <= lim && std::fabs(lz0 + float(S) * 0.5f) + float(S) * 0.5f <= lim) continue;   // o miolo ja e coberto pela malha fina
                    if (czg < 0.0) continue;
                    const macro::Water w = macro::water(cxg, czg);
                    if (!w.anyL || w.lc <= 0.5f || w.fade < 0.5f || w.lL <= 0.5f) continue;
                    const float y = w.lL + gYoff, x1 = lx0 + float(S), z1 = lz0 + float(S);
                    const float q[6][3] = {{lx0, y, lz0}, {lx0, y, z1}, {x1, y, lz0}, {x1, y, lz0}, {lx0, y, z1}, {x1, y, z1}};
                    for (const auto& p : q) gWaterLake.insert(gWaterLake.end(), p, p + 3);
                }
        }
    }
}

// mode: 0 = planicie, 1 = misto, 2 = montanhas
// v0.22.4: reentrante: cur = proxima linha (0..n); n = pos-processamento. Devolve true ao terminar.
bool generateTerrain(int& cur, bool all) {
    const int n = kGridVerts;
    static int tail = 0, tpass = 0, trow = 0; static std::vector<float> tsrc;   // v0.23.1: estado do fim da geracao (retomavel)
    // v0.22.3: relevo = funcao PURA das coordenadas globais (macro bicubico + micro-relevo posicional). A janela so escolhe o recorte.
    if (cur == 0) {
        tail = 0; tpass = 0; trow = 0;
        gYoff = 100.0f - std::floor(macro::height(gOx, gOz));
        gHeight.assign(size_t(n) * size_t(n), 0.0f);
        gSnow.assign(size_t(n) * size_t(n), 0.0f);
        gDry.assign(size_t(n) * size_t(n), 0.0f);
        gGroundCol.assign(size_t(n) * size_t(n) * 3, 0.0f);
        gInfraW.assign(size_t(n) * size_t(n) * 3, 0.0f);
        gInfraClr.assign(size_t(n) * size_t(n), 0.0f);
        gWaterY.assign(size_t(n) * size_t(n), -1e9f); gWaterFl.assign(size_t(n) * size_t(n) * 3, 0.0f);
    }
    while (cur < n) {
        const int jEnd = all ? n : std::min(n, cur + 1);   // v0.23.1: 1 linha por passo (o orcamento do quadro e verificado entre passos)
        for (int j = cur; j < jEnd; ++j) {
        for (int i = 0; i < n; ++i) {
            const float x = float(i - kGridHalf) * kTile, z = float(j - kGridHalf) * kTile;
            const double gx = gOx + double(x), gz = gOz + double(z);
            const macro::Local L = macro::sample(gx, gz);
            const float hm = macro::height(gx, gz);
            // perto da entrada de uma caverna fixa o relevo e plano (largada); fora disso, relevo cheio
            const float hillK = gWinCave >= 0 ? smooth(25.0f, 70.0f, std::hypot(x, z)) : 1.0f;
            const float bigK = gWinCave >= 0 ? smooth(40.0f, 900.0f, std::hypot(x, z)) : 1.0f;   // v0.22.5: montanhas: transicao larga (sem encosta abrupta ao redor da caverna)
            const macro::Infra I = macro::infra(gx, gz);   // v0.22.5: cidades (bloco plano) e estradas (escavadas, com queda suave)
            const macro::Water Wt = macro::water(gx, gz);   // v0.22.6: rios e lagos (vale / bacia sobre o relevo e a estrada: o vau fica na agua)
            const float h = macro::applyWater(macro::applyInfra(hm + macro::microHeight(gx, gz, hm, L.R, hillK, 0.0f, bigK), I), Wt);
            const float wk = (Wt.anyR || Wt.anyL) ? macro::bankK(Wt) : 0.0f;
            { const float ws = (Wt.anyR || Wt.anyL) ? macro::waterInfluence(Wt) : -1e9f; gWaterY[size_t(j) * size_t(n) + size_t(i)] = ws > -1e8f ? ws + gYoff : -1e9f; if (ws > -1e8f && Wt.anyR && Wt.rd < Wt.rhw + macro::bankW(Wt.rhw) + 5.0f) { float* f3 = &gWaterFl[(size_t(j) * size_t(n) + size_t(i)) * 3]; f3[0] = Wt.fx; f3[1] = Wt.fz; f3[2] = Wt.sp; }; }
            const size_t q = size_t(j) * size_t(n) + size_t(i);
            gInfraW[q * 3] = I.road * (1.0f - wk); gInfraW[q * 3 + 1] = I.plaza; gInfraW[q * 3 + 2] = I.stone; gInfraClr[q] = I.clear;
            gHeight[q] = h + gYoff;
            gSnow[q] = macro::snowOf(L, h, gx, gz) * (gWinCave >= 0 ? smooth(16.0f, 36.0f, std::hypot(x, z)) : 1.0f) * (1.0f - 0.9f * wk);
            gDry[q] = L.dry;
            const float vk = 0.6f * smooth(0.15f, 0.8f, L.volc);
            gGroundCol[q * 3 + 0] = lerp(L.ground[0], 0.11f, vk);
            gGroundCol[q * 3 + 1] = lerp(L.ground[1], 0.10f, vk);
            gGroundCol[q * 3 + 2] = lerp(L.ground[2], 0.10f, vk);
            if (wk > 0.0f) { gGroundCol[q * 3] = lerp(gGroundCol[q * 3], 0.27f, 0.8f * wk); gGroundCol[q * 3 + 1] = lerp(gGroundCol[q * 3 + 1], 0.23f, 0.8f * wk); gGroundCol[q * 3 + 2] = lerp(gGroundCol[q * 3 + 2], 0.15f, 0.8f * wk); }   // lama/areia da margem
        }
        }
        cur = jEnd;
        if (!all) return false;
    }
    // v0.23.1: o resto e uma maquina de estados retomavel (passos curtos; o orcamento do quadro e verificado entre eles)
    if (cur == n && tail == 0 && !all) { tpass = 0; trow = 0; tail = 1; }   // 1a vez: entra na maquina
    if (all) { tail = 1; tpass = 0; trow = 0; }
    // Suaviza o relevo (box 3x3, 2 passadas): tira quinas e degraus da crista, mantendo as montanhas escalaveis
    while (tail == 1) {
        if (tpass >= kTerrainBlur) { tail = 2; trow = 0; break; }
        if (trow == 0) tsrc = gHeight;
        const int rEnd = all ? n : std::min(n, trow + 16);
        for (int j = trow; j < rEnd; ++j)
            for (int i = 0; i < n; ++i) {
                float sum = 0.0f;
                for (int dj = -1; dj <= 1; ++dj)
                    for (int di = -1; di <= 1; ++di)
                        sum += tsrc[size_t(std::min(std::max(j + dj, 0), n - 1)) * size_t(n) + size_t(std::min(std::max(i + di, 0), n - 1))];
                gHeight[size_t(j) * size_t(n) + size_t(i)] = sum / 9.0f;
            }
        trow = rEnd;
        if (trow >= n) { ++tpass; trow = 0; }
        if (!all) return false;
    }
    if (tail == 2) { shapeCaveSite(); gEco.assign(size_t(kEcoN) * kEcoN, EcoNode{}); tail = 3; trow = 0; if (!all) return false; }   // v0.18: platô + buraco da entrada da caverna e colina sobre os saloes
    while (tail == 3) {
        const int rEnd = all ? kEcoN : std::min(kEcoN, trow + 8);
        for (int j = trow; j < rEnd; ++j)
            for (int i = 0; i < kEcoN; ++i) {
                const double gx = gOx + double(i * 16 - int(kWorldHalf)), gz = gOz + double(j * 16 - int(kWorldHalf));
                const macro::Local L = macro::sample(gx, gz);
                gEco[size_t(j) * kEcoN + size_t(i)] = {L.shrub * (0.6f + 0.8f * L.S), L.grass * (0.55f + 0.6f * L.G), L.dry};
            }
        trow = rEnd;
        if (trow >= kEcoN) { tail = 4; break; }
        if (!all) return false;
    }
    if (!all) {   // a malha d'agua em 3 passos
        if (tail >= 4 && tail <= 6) { buildWaterMesh(tail - 3); ++tail; if (tail <= 6) return false; }
    } else buildWaterMesh();
    tail = 0; tpass = 0; trow = 0; tsrc.clear(); tsrc.shrink_to_fit();
    return true;
}

// Malha do chao: normais suaves por vertice; cor por altitude e inclinacao (grama, rocha, neve)
// v0.22.4: reentrante (uma fatia por chamada quando all = false): estado em BGState; devolve true ao terminar
struct BGState { int stage = 0; std::vector<int> cellTex; std::vector<char> cellSnow; std::vector<uint8_t> cellRoad, cellMask, cellOv; std::vector<int> used; size_t ti = 0; int cj = 0; };
bool buildGround(BGState& S, bool all) {
    const int n = kGridVerts;
    std::vector<int>& cellTex = S.cellTex;
    std::vector<char>& cellSnow = S.cellSnow;
    std::vector<uint8_t>& cellRoad = S.cellRoad;   // 0 nada, 1 terra, 2 pedra (v0.22.5: tilemap bitmasking)
    std::vector<uint8_t>& cellOv = S.cellOv;
    std::vector<uint8_t>& cellMask = S.cellMask;   // mascara de 8 bits da vizinhanca de Moore (N NE E SE S SW W NW)
    std::vector<int>& used = S.used;
    auto H = [&](int i, int j) {
        i = std::min(std::max(i, 0), n - 1);
        j = std::min(std::max(j, 0), n - 1);
        return gHeight[size_t(j) * size_t(n) + size_t(i)];
    };
    auto vert = [&](int i, int j, float tu, float tv, bool snowy, int rt) {   // snowy = TEXTURA da celula (a cor mistura pelo bioma do vertice)
        const float h = H(i, j);
        float nx = H(i - 1, j) - H(i + 1, j);
        float ny = 2.0f * kTile;
        float nz = H(i, j - 1) - H(i, j + 1);
        const float il = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
        nx *= il; ny *= il; nz *= il;
        const float v = 0.90f + 0.20f * hashF(i, j, 99u);
        const float alt = h - gYoff;   // altitude global (m)
        const float rockF = std::fmax(smooth(0.85f, 0.65f, ny), 0.8f * smooth(250.0f, 380.0f, alt));
        const size_t gq = size_t(j) * size_t(n) + size_t(i);
        const float snv = snowAt(float(i - kGridHalf) * kTile, float(j - kGridHalf) * kTile);
        const float snowF = smooth(0.6f, 1.0f, snv) * (0.4f + 0.6f * ny);
        // Com textura, o chao (grama ou neve) e o PNG guardado como detalhe: a cor media do bioma (macro) vai no vertice, dividida pela
        // media do detalhe; rocha e pico sao compensados do mesmo modo. v0.22.3: a cor media vem do bioma (gGroundCol).
        const bool tx = gTexOn && gTexGround >= 0;
        const float sb = smooth(0.15f, 0.85f, snv);   // bioma de neve no vertice (continuo)
        const float* gm = &gGroundCol[gq * 3];
        const float mean[3] = {lerp(gm[0], kSnowMean[0], sb), lerp(gm[1], kSnowMean[1], sb), lerp(gm[2], kSnowMean[2], sb)};
        const float k = tx ? 1.0f / (snowy ? kSnowDetailMean : kGrassDetailMean) : 1.0f;
        static const float kPlain[2][3] = {{0.10f, 0.30f, 0.10f}, {0.80f, 0.82f, 0.86f}};   // sem textura: verde / branco
        const float rk[3] = {0.36f * v, 0.32f * v, 0.28f * v};
        const float sn[3] = {0.82f, 0.87f, 0.95f};   // v0.22.4: neve mais escura e azulada (antes 0,85/0,88/0,92): destaca-se da neblina e do ceu
        static const float sand[3] = {0.50f, 0.43f, 0.28f};
        const float beach = smooth(gYoff + 3.0f, gYoff + 0.2f, h) * (1.0f - sb);   // faixa de areia na beira da agua e fundo arenoso
        float c[3];
        for (int q = 0; q < 3; ++q) {
            const float gr = (tx ? lerp(mean[q], sand[q] * 0.80f, beach) : lerp(lerp(kPlain[0][q], kPlain[1][q], sb), sand[q] * 0.7f, beach)) * v;
            c[q] = std::fmin(1.0f, k * lerp(lerp(gr, rk[q], rockF), sn[q], snowF));
        }
        {   // v0.22.4: relevo legivel na neve/gelo: encostas e depressoes escurecem e esfriam (sombreado por inclinacao + variacao suave por vertice)
            const float rel = sb * (0.80f + 0.20f * smooth(0.78f, 0.97f, ny)) * (0.94f + 0.12f * hashF(i >> 2, j >> 2, 31u)) * lerp(1.0f, 0.86f, sb);
            c[0] = std::fmin(1.0f, c[0] * rel * 0.97f + c[0] * (1.0f - sb)); c[1] = std::fmin(1.0f, c[1] * rel + c[1] * (1.0f - sb)); c[2] = std::fmin(1.0f, c[2] * rel * 1.04f + c[2] * (1.0f - sb));
        }
        if (!gMoundV.empty()) {   // entrada rochosa: cor de rocha neutra (a textura da a cor)
            const float mw = smooth(0.05f, 0.6f, gMoundV[size_t(j) * size_t(n) + size_t(i)]);
            if (mw > 0.0f) { const float rc = (gTexOn && gTexMound >= 0 ? 0.92f : 0.34f) * v; for (int q = 0; q < 3; ++q) c[q] = lerp(c[q], rc, mw); }
        }
        {   // v0.22.5: estrada (terra batida; na neve, trilha de neve compactada, mais escura e azulada: o caminho continua visivel) e pavimento da cidade
            const float rw = gInfraW[gq * 3], pw = gInfraW[gq * 3 + 1], stw = gInfraW[gq * 3 + 2];
            if (rw > 0.0f || pw > 0.0f) {
                const float dv = 0.92f + 0.16f * hashF(i, j, 77u);
                for (int q = 0; q < 3; ++q) {
                    static const float kDirt[3] = {0.25f, 0.18f, 0.11f}, kRoadSt[3] = {0.40f, 0.39f, 0.37f}, kPack[3] = {0.47f, 0.53f, 0.64f}, kStone[3] = {0.50f, 0.48f, 0.44f};
                    const float dirt = lerp(lerp(kDirt[q], kRoadSt[q], stw), std::fmin(1.0f, gm[q] * 1.3f), 0.10f);
                    const float rc = lerp(dirt, kPack[q], sb) * dv;
                    c[q] = lerp(c[q], std::fmin(1.0f, k * rc), std::fmin(1.0f, rw * 1.25f));
                    c[q] = lerp(c[q], (gTexOn && gTexMound >= 0) ? 0.9f * dv : std::fmin(1.0f, k * kStone[q] * dv), pw);
                }
            }
        }
        if (rt) {   // v0.22.5: celula de estrada com textura propria: a cor vem da textura; nas bordas a mascara de vizinhos mistura com o chao (beira gramada/nevada)
            // v0.22.5: DEGRADE: o peso da pintura do VERTICE (suave, 2,2 -> 7,5 m) decide quanto da cor e da estrada; no resto a cor e a do chao,
            // reescalada pela media da textura da estrada, entao o padrao da textura some gradualmente em vez de acabar em linha reta.
            const float rw2 = gInfraW[gq * 3], pw2 = gInfraW[gq * 3 + 1];
            const float wv = std::fmax(smooth(0.10f, 0.80f, rw2), pw2);
            const float dv = 0.92f + 0.16f * hashF(i, j, 77u);
            const float kr = (rt == 2 ? 1.0f / 0.32f : 1.0f / 0.22f) / k;   // k = 1/media do detalhe do chao
            static const float kTS[3] = {0.97f, 0.97f, 0.99f}, kTD[3] = {0.98f, 0.93f, 0.88f}, kSnowT[3] = {0.80f, 0.86f, 0.98f};
            for (int q = 0; q < 3; ++q) {
                const float tint = (rt == 2 ? kTS[q] : kTD[q]) * lerp(1.0f, kSnowT[q] * 0.85f, 0.55f * sb) * dv;   // na neve: piso compactado azulado, ainda visivel
                const float cg = std::fmin(1.0f, c[q] / k * (rt == 2 ? 1.0f / 0.32f : 1.0f / 0.22f));
                c[q] = std::fmin(1.0f, lerp(cg, tint, wv));
            }
            (void)kr;
        }
        glColor3f(c[0], c[1], c[2]);
        glNormal3f(nx, ny, nz);
        glTexCoord2f(tu, tv);   // 1 repeticao por celula de 2 m
        glVertex3f(float(i - kGridHalf) * kTile, h, float(j - kGridHalf) * kTile);
    };
    // v0.22.5: vertice da CAMADA de estrada: cor = tinta da variante, alfa = peso suave da pintura (degrade 2,2 -> 7,5 m)
    auto vertOv = [&](int i, int j, float tu, float tv, int var) {
        const float h = H(i, j);
        float nx = H(i - 1, j) - H(i + 1, j), ny = 2.0f * kTile, nz = H(i, j - 1) - H(i, j + 1);
        const float il = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
        nx *= il; ny *= il; nz *= il;
        const size_t gq = size_t(j) * size_t(n) + size_t(i);
        const float rw = gInfraW[gq * 3], pw = gInfraW[gq * 3 + 1];
        const float a = std::fmax(smooth(0.02f, 0.80f, rw), smooth(0.25f, 0.6f, pw));
        const float dv = 0.92f + 0.16f * hashF(i, j, 77u);
        static const float kT[6][3] = {{1, 1, 1}, {0.98f, 0.93f, 0.88f}, {0.97f, 0.97f, 0.99f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}};
        glColor4f(std::fmin(1.0f, kT[var][0] * dv), std::fmin(1.0f, kT[var][1] * dv), std::fmin(1.0f, kT[var][2] * dv), a);
        glNormal3f(nx, ny, nz);
        glTexCoord2f(tu, tv);
        glVertex3f(float(i - kGridHalf) * kTile, h, float(j - kGridHalf) * kTile);
    };
    // textura de cada celula (determinística pela posicao); -1 = sem textura. Bioma de neve por celula, com a borda
    // irregular (ruido por celula) para a transicao grama/neve nao parecer uma linha reta.
    constexpr int kChunk = 10;
    if (S.stage == 0) {
    for (const GroundBatch& b : gGround) glDeleteLists(b.list, 1);
    gGround.clear();
    cellTex.assign(size_t(n - 1) * size_t(n - 1), -1);
    cellSnow.assign(size_t(n - 1) * size_t(n - 1), 0);
    cellRoad.assign(size_t(n - 1) * size_t(n - 1), 0);
    cellOv.assign(size_t(n - 1) * size_t(n - 1), 0);
    cellMask.assign(size_t(n - 1) * size_t(n - 1), 0);
    used.clear();
    for (int j = 0; j < n - 1; ++j) {
        for (int i = 0; i < n - 1; ++i) {
            const float cx = (float(i) + 0.5f - float(kGridHalf)) * kTile, cz = (float(j) + 0.5f - float(kGridHalf)) * kTile;
            // transicao: probabilidade de neve cresce suave com o bioma; o sorteio por celula espalha as duas texturas na faixa
            const bool snowy = hashF(i, j, 57u) < smooth(0.12f, 0.88f, snowAt(cx, cz));
            cellSnow[size_t(j) * size_t(n - 1) + size_t(i)] = snowy;
            const int grp = (snowy && gTexSnow >= 0) ? gTexSnow : gTexGround;
            int t = (gTexOn && gTexGround >= 0) ? gTex.resolve(grp, uint32_t(j * (n - 1) + i)) : -1;
            if (gTexOn && gTexMound >= 0 && !gMoundV.empty()) {   // celula da entrada rochosa: pedra com musgo
                const float* mv = gMoundV.data();
                const float mw = std::max(std::max(mv[size_t(j) * size_t(n) + size_t(i)], mv[size_t(j) * size_t(n) + size_t(i + 1)]),
                                          std::max(mv[size_t(j + 1) * size_t(n) + size_t(i)], mv[size_t(j + 1) * size_t(n) + size_t(i + 1)]));
                if (mw > 0.15f) t = gTex.resolve(gTexMound, 0);
            }
            if (gTexOn && gTexRoadStone >= 0 && gTexRoadDirt >= 0 && !gInfraW.empty()) {   // v0.22.5: estrada/praca = CAMADA por cima do chao (alfa suave), nao troca de textura da celula
                float r = 0.0f, st = 0.0f, pz = 0.0f, rmax = 0.0f;
                for (int q = 0; q < 4; ++q) {
                    const size_t g = (size_t(j + (q >> 1)) * size_t(n) + size_t(i + (q & 1))) * 3;
                    r += gInfraW[g]; pz += gInfraW[g + 1]; st += gInfraW[g + 2];
                    rmax = std::fmax(rmax, std::fmax(gInfraW[g], gInfraW[g + 1]));
                }
                r *= 0.25f; pz *= 0.25f; st *= 0.25f;
                cellRoad[size_t(j) * size_t(n - 1) + size_t(i)] = pz > 0.5f ? 2 : (r > 0.5f ? (st > 0.5f ? 2 : 1) : 0);   // so para a orientacao (autotile)
                if (rmax > 0.03f) {
                    const bool stone = pz > 0.3f || st > 0.5f;
                    const float sbc = smooth(0.15f, 0.85f, snowAt(cx, cz));
                    const float* gm = &gGroundCol[(size_t(j) * size_t(n) + size_t(i)) * 3];
                    const bool sandy = (gm[0] - gm[2] > 0.17f) && gm[0] > 0.36f && sbc < 0.3f;
                    // 1 terra, 2 pedra, 3 terra na neve, 4 pedra na neve, 5 terra na areia (variante por bioma/clima)
                    cellOv[size_t(j) * size_t(n - 1) + size_t(i)] = uint8_t(sbc > 0.5f ? (stone ? 4 : 3) : (stone ? 2 : (sandy ? 5 : 1)));
                }
            }
            cellTex[size_t(j) * size_t(n - 1) + size_t(i)] = t;
            if (std::find(used.begin(), used.end(), t) == used.end()) used.push_back(t);
        }
    }
    // v0.18: o chao e dividido em pedacos de 10x10 celulas (20 m) por textura, cada um com sua caixa: o frustum culling pula os pedacos
    // fora da tela. As celulas do buraco da vala (gHole) nao sao desenhadas.
    for (int j = 0; j < n - 1; ++j)   // v0.22.5: Tilemap Bitmasking: mascara de 8 bits (vizinhanca de Moore) de cada celula de estrada
        for (int i = 0; i < n - 1; ++i) {
            if (!cellOv[size_t(j) * size_t(n - 1) + size_t(i)]) continue;
            static const int kDx[8] = {0, 1, 1, 1, 0, -1, -1, -1}, kDz[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
            unsigned m = 0;
            for (int k = 0; k < 8; ++k) {
                const int ci = i + kDx[k], cj = j + kDz[k];
                if (ci >= 0 && cj >= 0 && ci < n - 1 && cj < n - 1 && cellRoad[size_t(cj) * size_t(n - 1) + size_t(ci)]) m |= 1u << k;
            }
            cellMask[size_t(j) * size_t(n - 1) + size_t(i)] = uint8_t(m);
        }
    {   // camadas de estrada presentes (codigo -100 - variante)
        bool has[6] = {false, false, false, false, false, false};
        for (uint8_t v : cellOv) has[v] = true;
        for (int v = 1; v <= 5; ++v) if (has[v]) used.push_back(-100 - v);
    }
    S.stage = 1;
    if (!all) return false;
    }
    if (S.stage == 1) {
    while (S.ti < used.size()) {
        const int t = used[S.ti];
        {
            const int cj = S.cj;
            for (int ci = 0; ci < n - 1; ci += kChunk) {
                const int j1 = std::min(cj + kChunk, n - 1), i1 = std::min(ci + kChunk, n - 1);
                const bool isOv = t <= -100;
                const int ovVar = isOv ? -100 - t : 0;
                bool any = false;
                for (int j = cj; j < j1 && !any; ++j)
                    for (int i = ci; i < i1; ++i) {
                        const size_t q0 = size_t(j) * size_t(n - 1) + size_t(i);
                        if ((isOv ? int(cellOv[q0]) == ovVar : cellTex[q0] == t) && !(gHole.size() && gHole[q0])) { any = true; break; }
                    }
                if (!any) continue;
                const GLuint list = glGenLists(1);
                glNewList(list, GL_COMPILE);
                glBegin(GL_QUADS);
                for (int j = cj; j < j1; ++j) {
                    for (int i = ci; i < i1; ++i) {
                        const size_t cq = size_t(j) * size_t(n - 1) + size_t(i);
                        if (isOv ? int(cellOv[cq]) != ovVar : cellTex[cq] != t) continue;
                        if (!gHole.empty() && gHole[cq]) continue;
                        const bool sw = cellSnow[cq] != 0;
                        const int rt = isOv ? 1 : 0;
                        static const float kUV[4][2] = {{0.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}};
                        int rot = 0, fl = 0;
                        if (rt) {   // autotile: tira desenha ao longo da estrada (so correndo em x ou z); variante espelhada por hash
                            const unsigned m = cellMask[cq];
                            const bool N = m & 1u, E = m & 4u, Sx = m & 16u, W = m & 64u;
                            rot = ((E && W) && !(N && Sx)) ? 1 : 0;
                            fl = hashF(i, j, 41u) < 0.5f ? 1 : 0;
                        }
                        float uv[4][2];
                        for (int k = 0; k < 4; ++k) { uv[k][0] = kUV[(k + rot) & 3][0]; uv[k][1] = kUV[(k + rot) & 3][1]; if (fl) uv[k][0] = 1.0f - uv[k][0]; }
                        if (isOv) { vertOv(i, j, uv[0][0], uv[0][1], ovVar); vertOv(i, j + 1, uv[1][0], uv[1][1], ovVar); vertOv(i + 1, j + 1, uv[2][0], uv[2][1], ovVar); vertOv(i + 1, j, uv[3][0], uv[3][1], ovVar); }
                        else { vert(i, j, uv[0][0], uv[0][1], sw, 0); vert(i, j + 1, uv[1][0], uv[1][1], sw, 0); vert(i + 1, j + 1, uv[2][0], uv[2][1], sw, 0); vert(i + 1, j, uv[3][0], uv[3][1], sw, 0); }
                    }
                }
                glEnd();
                glEndList();
                int texId = t;
                if (isOv) {
                    static const int* const kv[6] = {nullptr, &gTexRoadDirt, &gTexRoadStone, &gTexRoadSnow, &gTexRoadSnowStone, &gTexRoadSand};
                    texId = gTex.resolve(*kv[ovVar], 0);
                }
                GroundBatch gb{list, texId, {0, 0, 0}, {0, 0, 0}, isOv};
                float lo = 1e9f, hi = -1e9f;
                for (int j = cj; j <= j1; ++j) for (int i = ci; i <= i1; ++i) { lo = std::min(lo, H(i, j)); hi = std::max(hi, H(i, j)); }
                gb.lo[0] = float(ci - kGridHalf) * kTile; gb.hi[0] = float(i1 - kGridHalf) * kTile;
                gb.lo[2] = float(cj - kGridHalf) * kTile; gb.hi[2] = float(j1 - kGridHalf) * kTile;
                gb.lo[1] = lo - 0.5f; gb.hi[1] = hi + 0.5f;
                gGround.push_back(gb);
            }
        }
        S.cj += kChunk;
        if (S.cj >= n - 1) { S.cj = 0; ++S.ti; }
        if (!all) return false;
    }
    S.stage = 2;
    if (!all) return false;
    }

    // v0.18.3: teto de pedra sobre a vala (meia elipse extrudada ao longo da vala, pedra com musgo) e o aro de blocos da boca.
    // Passos de 0,5 m na largura: os mesmos vertices do arco interno que cave.h faz no teto do tunel (sem frestas na boca).
    if (!gHole.empty() && gTexOn && gTexMound >= 0 && gTexCaveBlocks >= 0) {
        const float hw = gSite.hw, hl = gSite.hl, ex = gSite.ex, ez = gSite.ez;
        const int ns = int(std::lround(hw * 2.0f)) * 2;   // segmentos na largura (passo de 0,5 m)
        auto W = [&](float a, float v, float y, float* o) {   // (a, v, altura acima de padY) -> mundo
            o[0] = gSite.hcx + a * ex - v * ez; o[1] = gSite.padY + y; o[2] = gSite.hcz + a * ez + v * ex;
        };
        auto arch = [&](float v) { const float q = std::fmin(std::fabs(v) / hw, 1.0f); return kHa * std::sqrt(1.0f - q * q); };
        auto outN = [&](float v, float* n) {   // normal externa (plano v-y) da elipse (v/hw)^2 + ((y-T0)/Ha)^2 = 1
            const float y = arch(v);
            float nv = v / (hw * hw), ny = y / (kHa * kHa);
            const float l = std::sqrt(nv * nv + ny * ny) + 1e-6f;
            nv /= l; ny /= l;
            n[0] = -nv * ez; n[1] = ny; n[2] = nv * ex;
        };
        auto arcS = [&](float v) {   // comprimento de arco da elipse do centro ate v (a textura nao estica nas laterais)
            float sacc = 0.0f, prev = kHa;
            for (float t = 0.05f; t < std::fabs(v) + 0.0001f; t += 0.05f) { const float y = arch(t); sacc += std::sqrt(0.0025f + (y - prev) * (y - prev)); prev = y; }
            return v < 0.0f ? -sacc : sacc;
        };
        float lo = 1e9f, hi = -1e9f;
        const GLuint L1 = glGenLists(1);   // topo (pedra com musgo)
        glNewList(L1, GL_COMPILE);
        glBegin(GL_QUADS);
        for (int k = 0; k < ns; ++k) {
            const float v0 = -hw + 0.5f * float(k), v1 = v0 + 0.5f;
            const float aa[2] = {-hl - 0.05f, hl - 0.02f};
            float p[4][3], nn[4][3];
            W(aa[0], v0, kT0 + arch(v0), p[0]); W(aa[1], v0, kT0 + arch(v0), p[1]); W(aa[1], v1, kT0 + arch(v1), p[2]); W(aa[0], v1, kT0 + arch(v1), p[3]);
            outN(v0, nn[0]); outN(v0, nn[1]); outN(v1, nn[2]); outN(v1, nn[3]);
            const float s0 = arcS(v0) * 0.5f, s1 = arcS(v1) * 0.5f;
            const float u[4][2] = {{aa[0] * 0.5f, s0}, {aa[1] * 0.5f, s0}, {aa[1] * 0.5f, s1}, {aa[0] * 0.5f, s1}};
            for (int q = 0; q < 4; ++q) {
                glColor3f(0.92f, 0.92f, 0.92f); glNormal3fv(nn[q]); glTexCoord2fv(u[q]); glVertex3fv(p[q]);
                lo = std::min(lo, p[q][1]); hi = std::max(hi, p[q][1]);
            }
        }
        // saias laterais: fecham a fresta entre a borda do teto (kT0) e o piso do platô, ao longo de toda a vala
        for (int sd = -1; sd <= 1; sd += 2) {
            const float vv = float(sd) * hw, a0 = -hl - 0.05f, a1 = hl - 0.02f;
            float p[4][3];
            W(a0, vv, 0.0f, p[0]); W(a1, vv, 0.0f, p[1]); W(a1, vv, kT0, p[2]); W(a0, vv, kT0, p[3]);
            const float u[4][2] = {{a0 * 0.5f, 0.0f}, {a1 * 0.5f, 0.0f}, {a1 * 0.5f, kT0 * 0.5f}, {a0 * 0.5f, kT0 * 0.5f}};
            glNormal3f(-ez * float(sd), 0.0f, ex * float(sd));
            for (int q = 0; q < 4; ++q) { glColor3f(0.85f, 0.85f, 0.85f); glTexCoord2fv(u[q]); glVertex3fv(p[q]); }
        }
        // v0.18.8: tampa traseira: fecha a extremidade oca da casca (vista por tras, na floresta, aparecia o interior)
        for (int k = 0; k < ns; ++k) {
            const float v0 = -hw + 0.5f * float(k), v1 = v0 + 0.5f, a0 = -hl - 0.05f;
            float p[4][3];
            W(a0, v0, std::fmax(0.0f, arch(v0) - 0.3f), p[0]); W(a0, v1, std::fmax(0.0f, arch(v1) - 0.3f), p[1]); W(a0, v1, kT0 + arch(v1), p[2]); W(a0, v0, kT0 + arch(v0), p[3]);
            const float u[4][2] = {{v0 * 0.5f, 0.0f}, {v1 * 0.5f, 0.0f}, {v1 * 0.5f, (kT0 + arch(v1)) * 0.5f}, {v0 * 0.5f, (kT0 + arch(v0)) * 0.5f}};
            glNormal3f(-ex, 0.0f, -ez);
            for (int q = 0; q < 4; ++q) { glColor3f(0.85f, 0.85f, 0.85f); glTexCoord2fv(u[q]); glVertex3fv(p[q]); }
        }
        glEnd();
        glEndList();
        const GLuint L2 = glGenLists(1);   // aro da boca (blocos): do arco interno ate o topo, plano em a = hl
        glNewList(L2, GL_COMPILE);
        glBegin(GL_QUADS);
        glNormal3f(ex, 0.0f, ez);
        for (int k = 0; k < ns; ++k) {
            const float v0 = -hw + 0.5f * float(k), v1 = v0 + 0.5f;
            float p[4][3];
            const float a = hl - 0.02f;
            W(a, v0, arch(v0), p[0]); W(a, v1, arch(v1), p[1]); W(a, v1, kT0 + arch(v1), p[2]); W(a, v0, kT0 + arch(v0), p[3]);
            const float u[4][2] = {{v0 * 0.5f, arch(v0) * 0.5f}, {v1 * 0.5f, arch(v1) * 0.5f}, {v1 * 0.5f, (kT0 + arch(v1)) * 0.5f}, {v0 * 0.5f, (kT0 + arch(v0)) * 0.5f}};
            for (int q = 0; q < 4; ++q) { glColor3f(0.85f, 0.85f, 0.85f); glTexCoord2fv(u[q]); glVertex3fv(p[q]); }
        }
        glEnd();
        glEndList();
        const float r = hl + hw + 1.0f;
        const GroundBatch g1{L1, gTex.resolve(gTexMound, 0), {gSite.hcx - r, lo - 0.1f, gSite.hcz - r}, {gSite.hcx + r, hi + 0.1f, gSite.hcz + r}};
        const GroundBatch g2{L2, gTex.resolve(gTexCaveBlocks, 0), {gSite.hcx - r, lo - 0.1f, gSite.hcz - r}, {gSite.hcx + r, hi + 0.1f, gSite.hcz + r}};
        gGround.push_back(g1);
        gGround.push_back(g2);
    }
    return true;
}

// Arvores por semente; so em terreno pouco inclinado e rareando perto dos picos
// v0.22.3: floresta POSICIONAL. A janela e coberta por celulas de 8 m alinhadas ao mundo (coordenadas globais); cada celula sorteia suas
// arvores com um hash da propria posicao e da ecologia local (bioma/vegetacao do macro). A mesma arvore aparece no mesmo lugar de
// qualquer janela. count = quantidade do modo (1250/2250/3500): so escala a densidade (2250 = a da tabela de biomas).
struct CellRng {
    uint32_t s;
    explicit CellRng(uint32_t seed) : s(seed ? seed : 0x9E3779B9u) {}
    float f() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s & 0xFFFFFFu) * (1.0f / 16777216.0f); }
};
constexpr double kTreeCell = 8.0;
bool gFFDirty = false;
float gForestK = 1.0f;   // v0.22.5: densidade escolhida (modo de arvores): 0 = sem arvores
void generateForest(unsigned seed, int count) {
    (void)seed;
    gTrees.clear();
    const float modeK = float(count) / 2250.0f;
    if (modeK != gForestK) gFFDirty = true;
    gForestK = modeK;
    const long long c0x = (long long)std::floor((gOx - kWorldHalf) / kTreeCell), c1x = (long long)std::floor((gOx + kWorldHalf) / kTreeCell);
    const long long c0z = (long long)std::floor((gOz - kWorldHalf) / kTreeCell), c1z = (long long)std::floor((gOz + kWorldHalf) / kTreeCell);
    for (long long cz = c0z; cz <= c1z; ++cz) {
        for (long long cx = c0x; cx <= c1x; ++cx) {
            const double gcx = (double(cx) + 0.5) * kTreeCell, gcz = (double(cz) + 0.5) * kTreeCell;
            const float lx = float(gcx - gOx), lz = float(gcz - gOz);
            if (std::fabs(lx) > kWorldHalf + 4.0f || std::fabs(lz) > kWorldHalf + 4.0f) continue;
            const float chH = heightAt(lx, lz);
            if (chH < gYoff + 0.3f) continue;   // agua
            const macro::Local L = macro::sample(gcx, gcz);
            if (L.tree <= 0.001f) continue;
            const float alt = chH - gYoff;
            const float patch = macro::fbmP(gcx, gcz, macro::kPPatch, 2, 31u);
            float lam = L.tree * (0.30f + 1.1f * L.T) * modeK * lerp(0.55f, 1.15f, patch) * (1.0f - smooth(240.0f, 340.0f, alt));
            lam = std::fmin(lam, 2.2f);
            if (lam <= 0.001f) continue;
            const int32_t hcx = int32_t(((cx % 423625LL) + 423625LL) % 423625LL), hcz = int32_t(cz);   // o mundo envolve em x: 3 389 000 m = 423 625 celulas de 8 m
            CellRng u(macro::hash2(hcx, hcz, 0x7EEu));
            const int nT = int(lam + u.f());
            for (int k = 0; k < nT; ++k) {
                Tree t{};
                t.x = float((double(cx) + double(u.f())) * kTreeCell - gOx);
                t.z = float((double(cz) + double(u.f())) * kTreeCell - gOz);
                const float rs = u.f(), rv = u.f(), rr = u.f(), rh = u.f(), rw = u.f(), rt = u.f();
                if (std::fabs(t.x) > kWorldHalf - 2.0f || std::fabs(t.z) > kWorldHalf - 2.0f) continue;
                if ((gWinCave >= 0 && std::hypot(t.x, t.z) < kSpawnClear) || nearCaveEntrance(t.x, t.z, 7.0f) || infraClear(t.x, t.z)) continue;   // entrada da caverna livre
                const float gh = heightAt(t.x, t.z);
                if (gh < gYoff + 0.4f || slopeAt(t.x, t.z) > 0.55f || macro::wetBelow(gOx + double(t.x), gOz + double(t.z), gh - gYoff)) continue;
                // Bioma e transicao: a neve cresce suave (snowAt 0..1); cada arvore sorteia especie e neve pela probabilidade local.
                const float sn = snowAt(t.x, t.z);
                if (rw < 0.30f * smooth(0.10f, 0.90f, sn)) continue;   // bioma de neve: floresta mais rala
                const float pc = std::fmin(1.0f, lerp(L.conif, 1.0f, 0.75f * smooth(0.05f, 0.55f, sn)) + 0.45f * smooth(120.0f, 260.0f, gh - gYoff));
                t.species = rs < pc ? kConifer : kBroad;
                t.snow = t.species == kConifer && rt < smooth(0.30f, 0.80f, sn);
                t.variant = uint8_t(uint32_t(rv * 1000.0f) % uint32_t(kCardVariants));
                t.rot = 360.0f * rr;
                t.y = gh - 0.3f;
                // v0.22.6: tipo de tronco pelo bioma (carvalho, acacia, baoba, sumauma, cipreste de brejo, arvore morta); 0 = arvore padrao
                const float ra = macro::hash2(hcx, hcz, 0x51u + uint32_t(k)) / 4294967296.0f;
                const float rk = macro::hash2(hcx, hcz, 0x77u + uint32_t(k)) / 4294967296.0f;
                t.kind = pickKind(L, rk);
                if (t.kind == kKindCypress) t.species = kConifer; else if (t.kind != kKindStd && t.kind != kKindDead) t.species = kBroad;
                if (t.kind != kKindStd) t.snow = false;
                const TreeDims D = treeDims(t.kind, t.species == kConifer, rh, ra, L.hscale);
                t.trunkR = D.trunkR; t.trunkH = D.trunkH; t.crownBase = D.crownBase; t.crownH = D.crownH; t.crownR = D.crownR;
                gTrees.push_back(t);
            }
        }
    }
}

// ------------------------------------------------------- montanhas distantes
// Fora do mapa jogavel (+-80 m) o relevo continua por uma funcao procedural (cadeias de montanhas
// em cristas, que crescem com a distancia). A malha e um "clipmap" de 6 aneis quadrados aninhados:
// cada anel dobra o raio e a celula, entao so ~20 mil triangulos cobrem 5 km. Saias verticais
// escondem as frestas entre aneis. Nenhum asset: tudo sai de ruido.
int      gFarMode = 1;
uint32_t gFarSeed = 1;
float    gSnowLine = 230.0f;

// ---------------------------------------------------------------------------------------------------------------------------------------------
// v0.23.2: CONTEXTO da malha distante. As funcoes de terreno distante (farProc/terrainH/farColor/estradas) leem origem, nivel do mar e a grade da
// janela por estes acessores: na thread principal vem dos globais; no trabalhador assincrono vem de um contexto IMUTAVEL copiado no inicio da tarefa
// (sem acesso a globais mutaveis, sem GL). A saida vai para OUT() (buffers proprios da tarefa).
struct FarCtx { double ox = 0, oz = 0; float yoff = 0; int wincave = -1; std::vector<float> hgrid; };
thread_local const FarCtx* tCtx = nullptr;
struct FarMesh;
inline double cOx() { return tCtx ? tCtx->ox : gOx; }
inline double cOz() { return tCtx ? tCtx->oz : gOz; }
inline float  cYoff() { return tCtx ? tCtx->yoff : gYoff; }
inline int    cWin() { return tCtx ? tCtx->wincave : gWinCave; }
inline float  cHeightAt(float x, float z) { return gridAt(tCtx ? tCtx->hgrid : gHeight, x, z); }
macro::Water waterC(double gx, double gz);   // v0.23.1: cache por thread
float farProc(float x, float z) {   // v0.22.3: o relevo distante e o mesmo do jogavel (macro + micro), em coordenadas globais
    const double gx = cOx() + double(x), gz = cOz() + double(z);
    const float hm = macro::height(gx, gz);
    // v0.22.5: a malha distante amostra espacado (celula ~ m/24); o micro-relevo (cristas de ~350 m) vira ruido alias alem disso: some com a distancia
    const float m = std::fmax(std::fabs(x), std::fabs(z));
    const float hh = hm + macro::microHeight(gx, gz, hm, macro::rugAt(gx, gz), 1.0f, m, cWin() >= 0 ? smooth(40.0f, 900.0f, std::hypot(x, z)) : 1.0f);   // v0.22.5: cada banda do relevo some quando a malha deixa de amostra-la (as largas ficam)
    float hf = macro::gI.ok ? macro::applyInfra(hh, macro::infra(gx, gz)) : hh;
    if (macro::gW.ok) {   // v0.22.6: o vale do rio so existe perto (a malha distante nao o resolve; la o rio e pintado em farColor); lagos: bacia sempre e, longe, o proprio espelho d'agua plano
        macro::Water Wt = waterC(gx, gz);
        if (Wt.anyR || Wt.anyL) {
            // v0.23.0 (Rel.03): o vale distante e escavado ate ~2,5-6 km e com largura >= ao lado da celula do anel (a malha nao resolve o canal:
            // sem isso um triangulo grande atravessa o rio e o esconde). Mesmo fator usado na fita d'agua (tf) para terreno e agua mudarem juntos.
            if (Wt.anyR && m > kWorldHalf) {
                float R = kWorldHalf; int kq = 0; while (kq < kRings - 1 && m >= R * 2.0f) { R *= 2.0f; ++kq; }
                Wt.rd = std::fmax(0.0f, Wt.rd - 1.45f * (R / float(kRingN[kq])));
            }
            hf = macro::applyWater(hf, Wt, 1.0f - smooth(2500.0f, 6000.0f, m), 1.0f);
            if (Wt.anyL && Wt.fade >= 0.5f && Wt.lc > 0.5f && Wt.lL > 0.5f) hf += (Wt.lL - hf) * smooth(700.0f, 1100.0f, m);
        }
    }
    return hf + cYoff();
}

// Altura "ideal": o mapa jogavel e continuado suavemente pela funcao distante.
float terrainH(float x, float z) {
    const float ex = std::max(std::fabs(x) - kWorldHalf, 0.0f);
    const float ez = std::max(std::fabs(z) - kWorldHalf, 0.0f);
    const float dE = std::sqrt(ex * ex + ez * ez);
    if (dE <= 0.0f) return cHeightAt(x, z);
    // v0.23.1: fora da janela a altura e SEMPRE a funcao distante (o terreno nunca e "estendido" a partir da borda: gridAt prende as coordenadas
    // e prolongava a altura da borda ate 300 m, enchendo vales e cobrindo rios). A continuidade vem de um desvio (janela - distante) medido no
    // ponto da BORDA mais proximo, que se dissolve com a distancia: em dE = 0 iguala a janela exatamente; em dE >= 150 m e so farProc.
    const float bx = std::fmax(-kWorldHalf, std::fmin(kWorldHalf, x)), bz = std::fmax(-kWorldHalf, std::fmin(kWorldHalf, z));
    const float fp = farProc(x, z);
    const float k = 1.0f - smooth(0.0f, 150.0f, dE);
    if (k <= 0.0f) return fp;
    return fp + (cHeightAt(bx, bz) - farProc(bx, bz)) * k;
}

// Altura da superficie REAL desenhada (a malha, nao a funcao). As cascatas de sombra usam esta,
// para o receptor e o bloqueador serem a mesma geometria (evita sombra errada nos picos).
float surfaceH(float x, float z) {
    const float m = std::max(std::fabs(x), std::fabs(z));
    if (m < kWorldHalf) return heightAt(x, z);
    int k = 0;
    float R = kWorldHalf;
    while (k < kRings - 1 && m >= R * 2.0f) { R *= 2.0f; ++k; }
    const float c = R / float(kRingN[k]);
    const float fx = x / c, fz = z / c;
    const float ix = std::floor(fx), iz = std::floor(fz);
    const float tx = fx - ix, tz = fz - iz;
    const float x0 = ix * c, z0 = iz * c;
    return lerp(lerp(terrainH(x0, z0), terrainH(x0 + c, z0), tx),
                lerp(terrainH(x0, z0 + c), terrainH(x0 + c, z0 + c), tx), tz);
}

struct FarBlock { size_t first, count; float cx, cy, cz, r; };   // v0.22.5: bloco (lado de anel) para descarte por frustum
struct FarMesh {
    std::vector<float> pos, nrm, col;
    std::vector<uint32_t> idx;
    std::vector<FarBlock> blocks;
    std::vector<float> rpos, rnrm, rcol;   // v0.23.1: faixas de estrada (geometria) nas distancias intermediarias
    std::vector<uint32_t> ridx;
} gFar;
thread_local bool gFarNoRoad = false;   // farColor sem a pintura da estrada (cor do terreno sob a faixa)
thread_local FarMesh* tOut = nullptr;
inline FarMesh& OUT() { return tOut ? *tOut : gFar; }
bool farBlockVisible(float cx, float cy, float cz, float r);   // definida junto de gFrustum

// ruido de valor suave em coordenadas globais (escala em metros): base da macro-textura do terreno distante
static float farNoise(double gx, double gz, double scale, uint32_t seed) {
    const double fx = (gx + 4.0e6) / scale, fz = (gz + 4.0e6) / scale;
    const int ix = int(std::floor(fx)), iz = int(std::floor(fz));
    const float tx = smooth(0.0f, 1.0f, float(fx - ix)), tz = smooth(0.0f, 1.0f, float(fz - iz));
    return lerp(lerp(hashF(ix, iz, seed), hashF(ix + 1, iz, seed), tx), lerp(hashF(ix, iz + 1, seed), hashF(ix + 1, iz + 1, seed), tx), tz);
}
void farColor(float h, float ny, float v, float out[3], float x, float z, float cell = 0.0f) {
    const double gx = cOx() + double(x), gz = cOz() + double(z);
    const macro::Local L = macro::sample(gx, gz);
    const float alt = h - cYoff();
    // v0.23.1: MACRO-TEXTURA procedural em 3 escalas (global, sem textura gigante): manchas de ~180 m (visiveis de 150 m a ~16 km),
    // ~1,1 km (600 m a ~48 km) e regional ~6 km. Sobrepoem-se com smoothstep; a identidade vem do bioma (abaixo).
    const float mdist = std::fmax(std::fabs(x), std::fabs(z));
    const float w1 = smooth(150.0f, 700.0f, mdist) * (1.0f - smooth(8000.0f, 20000.0f, mdist));
    const float w2 = smooth(600.0f, 3000.0f, mdist) * (1.0f - smooth(24000.0f, 48000.0f, mdist));
    const float w3 = smooth(3000.0f, 12000.0f, mdist);
    const float n1 = farNoise(gx, gz, 180.0, 11u), n2 = farNoise(gx, gz, 1100.0, 23u), n3 = farNoise(gx, gz, 6000.0, 37u);
    const float mk = (n1 - 0.5f) * w1 + 0.8f * (n2 - 0.5f) * w2 + 0.6f * (n3 - 0.5f) * w3;   // variacao combinada (~ -0.5..0.5)
    const float sn = macro::snowOf(L, alt, gx, gz);
    const float rockF = std::fmin(1.0f, std::fmax(std::fmax(smooth(0.80f, 0.55f, ny), 0.8f * smooth(250.0f, 380.0f, alt)) + 0.9f * mk * smooth(0.95f, 0.75f, ny), 0.0f));   // afloramentos conforme a inclinacao
    const float snowF = smooth(0.35f, 0.9f, sn + 0.5f * mk * smooth(0.2f, 0.6f, sn)) * (0.45f + 0.55f * ny);   // neve com falhas de rocha/solo exposto
    float treeD = smooth(0.12f, 0.8f, L.tree * (0.35f + L.T));            // 0 sem arvores .. 1 mata densa
    treeD = std::fmin(1.0f, std::fmax(0.0f, treeD * (1.0f + 1.6f * mk)));   // clareiras e adensamentos da mata (segue a distribuicao real, so a modula)
    const float farShade = 1.0f - 0.22f * treeD * (1.0f - smooth(0.35f, 0.9f, sn));   // v0.22.5: FAR SHADOWS: o chao sob mata densa fica sombreado (copas projetam sombra), menos na neve
    float fo[3];
    const float cf = L.conif;
    const float forest[2][3] = {{0.06f, 0.20f, 0.07f}, {0.04f, 0.13f, 0.07f}};
    float gcol[3] = {L.ground[0] * 1.15f, L.ground[1] * 1.15f, L.ground[2] * 1.15f};
    {   // identidade dos biomas secos / pantano: manchas de solo exposto, vegetacao e lama
        const float dry = L.dry;
        if (dry > 0.25f) {   // savana, estepe, caatinga, deserto: solo exposto x capim seco x vegetacao escura
            const float bare = smooth(0.52f, 0.78f, n1 * 0.6f + n2 * 0.4f) * smooth(0.25f, 0.7f, dry) * std::fmax(w1, w2) * 0.65f;
            const float veg = smooth(0.40f, 0.15f, n2) * smooth(0.25f, 0.6f, dry) * w2 * 0.35f;
            const float soil[3] = {0.50f, 0.37f, 0.21f}, scrub[3] = {0.30f, 0.32f, 0.14f};
            for (int q = 0; q < 3; ++q) gcol[q] = lerp(lerp(gcol[q], soil[q], bare), scrub[q], veg);
        }
        if (L.biome == 15) {   // pantano: verdes escuros, lama e areas alagadas escuras
            const float mud = smooth(0.50f, 0.74f, n1) * std::fmax(w1, 0.3f * w2) * 0.65f, wet = smooth(0.45f, 0.20f, n2) * w2 * 0.5f;
            const float mc[3] = {0.14f, 0.11f, 0.07f}, wc[3] = {0.05f, 0.11f, 0.09f};
            for (int q = 0; q < 3; ++q) gcol[q] = lerp(lerp(gcol[q], mc[q], mud), wc[q], wet);
        }
    }
    const float ftone = 1.0f + 0.55f * mk;   // tonalidade/densidade de copas varia em manchas
    for (int q = 0; q < 3; ++q) fo[q] = lerp(gcol[q], lerp(forest[0][q], forest[1][q], cf) * ftone, treeD) * v;
    const float rk[3] = {0.34f * v, 0.31f * v, 0.28f * v};
    const float sw[3] = {0.68f * (0.80f + 0.20f * ny), 0.73f * (0.80f + 0.20f * ny), 0.84f * (0.82f + 0.18f * ny)};   // v0.22.4: neve distante mais escura e azulada
    const float sand[3] = {0.40f, 0.36f, 0.24f};
    const float beach = smooth(cYoff() + 3.0f, cYoff() + 0.2f, h) * (1.0f - snowF);
    for (int q = 0; q < 3; ++q) out[q] = lerp(lerp(lerp(fo[q] * farShade, rk[q], rockF), sw[q], snowF), sand[q] * v, beach);
    if (macro::gI.ok) {   // v0.22.5: praca da cidade (pedra) e estrada distante (so as largas se enxergam: pedra clara / terra escura)
        const macro::Infra I = macro::infra(gx, gz);
        // v0.22.5: a faixa da estrada engorda com o tamanho da celula da malha (senao os vertices "perdem" a estrada e ela vira pontilhado a distancia)
        // v0.23.1: a faixa nao e mais "engordada" sem limite; o suporte espacial segue a celula (continuidade entre vertices), mas o CONTRASTE cai com a
        // cobertura (largura real / celula): estrada subpixel vira um traco fraco continuo, em vez de uma faixa larga. De perto (celula <= 12 m) e a pintura de sempre.
        const float wide = std::fmin(30.0f, std::fmax(macro::kRoadEdge, cell * 0.7f));
        const float cov = cell > 12.0f ? std::fmax(0.18f, std::fmin(1.0f, 12.0f / cell)) : 1.0f;
        const float rwf = I.dRoad < 1e8f ? (1.0f - smooth(macro::kRoadCore, wide, I.dRoad)) * cov : 0.0f;
        const float rpaint = gFarNoRoad ? 0.0f : std::fmax(I.road, rwf);
        if (I.plaza > 0.0f || rpaint > 0.0f) {   // (faixas geometricas cobrem 200 m-3 km: ver buildRoadRibbons)
            static const float kSt[3] = {0.36f, 0.35f, 0.33f}, kDt[3] = {0.22f, 0.16f, 0.10f}, kPk[3] = {0.44f, 0.50f, 0.60f}, kSd[3] = {0.52f, 0.44f, 0.30f};
            for (int q = 0; q < 3; ++q) {
                float rc = lerp(kDt[q], kSt[q], I.stone) * v;
                if (sn > 0.5f) rc = lerp(rc, kPk[q] * v, I.stone > 0.5f ? 0.5f : 0.9f);   // trilha na neve (variante sazonal tambem de longe)
                else if (L.dry > 0.6f && I.stone < 0.5f) rc = kSd[q] * v;               // areia batida
                out[q] = lerp(lerp(out[q], rc, std::fmin(1.0f, rpaint * 0.85f)), kSt[q] * v, I.plaza);
            }
        }
    }
    if (macro::gW.ok) {   // v0.22.6: rios e lagos distantes: pintados na malha (o rio engorda com a celula, como as estradas, e some aos poucos: so as vazoes grandes sobram ao longe)
        const macro::Water Wt = waterC(gx, gz);
        if (Wt.anyR || Wt.anyL) {
            float wk = 0.0f;
            if (Wt.anyL && Wt.lL > 0.5f) wk = smooth(0.44f, 0.56f, Wt.lc);
            // rios: fitas de geometria (buildWaterMesh), nao pintura
            wk *= smooth(0.0f, 0.5f, Wt.fade);
            if (wk > 0.0f) {
                const float wc[3] = {0.045f, 0.15f, 0.21f};
                for (int q = 0; q < 3; ++q) out[q] = lerp(out[q], wc[q] * (0.8f + 0.5f * v), std::fmin(1.0f, wk * 0.97f));
            }
        }
    }
}

// v0.23.0 (Rel.03): variacao de brilho do chao distante por ruido SUAVE em coordenadas globais (antes: hash por celula = "quadriculado" que
// muda de escala a cada anel). Amplitude some com a distancia, entao nao ha degrau de cor entre aneis nem na borda da janela.
float farVar(float x, float z) {
    const double gx = cOx() + double(x) + 4.0e6, gz = cOz() + double(z) + 4.0e6;
    const double fx = gx / 48.0, fz = gz / 48.0;
    const int ix = int(std::floor(fx)), iz = int(std::floor(fz));
    const float tx = smooth(0.0f, 1.0f, float(fx - ix)), tz = smooth(0.0f, 1.0f, float(fz - iz));
    const float n = lerp(lerp(hashF(ix, iz, 77u), hashF(ix + 1, iz, 77u), tx), lerp(hashF(ix, iz + 1, 77u), hashF(ix + 1, iz + 1, 77u), tx), tz);
    const float m = std::fmax(std::fabs(x), std::fabs(z));
    return 1.0f + (n - 0.5f) * 0.20f * (1.0f - smooth(600.0f, 6000.0f, m));
}

// ---------------------------------------------------------------------------------------------------------------------------------------------
// v0.23.1: geracao da malha distante INCREMENTAL e retomavel. Um bloco (lado de anel) vira um "job" com etapas (alturas -> vertices -> niveis de LOD
// -> celulas -> saias); o relogio e consultado DENTRO dos loops (por linha / por celula), entao uma chamada nunca passa muito do orcamento.
// Alturas base calculadas uma vez e reutilizadas (normais por diferencas dos vizinhos: antes eram 4 terrainH extras por vertice).
thread_local Uint64 gFarDeadline = 0;   // 0 = sem limite (geracao bloqueante)
thread_local const std::atomic<bool>* tAbort = nullptr;   // v0.23.2: cancelamento cooperativo da tarefa assincrona
inline bool farTimeUp() {
    if (tAbort && tAbort->load(std::memory_order_relaxed)) return true;
    return gFarDeadline != 0 && SDL_GetPerformanceCounter() >= gFarDeadline;
}

// cache de hidrografia por coordenada (direto-mapeado, por thread): farProc/farColor/teste de LOD consultam os mesmos pontos
macro::Water waterC(double gx, double gz) {
    struct E { double x, z; macro::Water w; bool ok; };
    static thread_local std::vector<E> tab(2048);
    uint64_t kx, kz; std::memcpy(&kx, &gx, 8); std::memcpy(&kz, &gz, 8);
    uint64_t h = kx * 0x9E3779B97F4A7C15ull ^ (kz + 0x7F4A7C15ull) * 0xC2B2AE3D27D4EB4Full; h ^= h >> 29;
    E& e = tab[size_t(h & 2047u)];
    if (e.ok && e.x == gx && e.z == gz) return e.w;
    e.x = gx; e.z = gz; e.w = macro::water(gx, gz); e.ok = true;
    return e.w;
}

struct FarJob {
    bool active = false;
    int stage = 0, row = 0, col = 0;
    float x0 = 0, z0 = 0, x1 = 0, z1 = 0, c = 0, sx = 0, sz = 0, ymin = 1e9f, ymax = -1e9f;
    int nx = 0, nz = 0, vx = 0, ringK = 0;
    uint32_t base = 0; size_t idx0 = 0;
    std::vector<float> hv;
    std::vector<uint8_t> lv;
};
thread_local FarJob gFJ;

void farPush(float x, float z, float h, float gx, float gy, float gz, float cellC, FarJob& J) {
    const float il = 1.0f / std::sqrt(gx * gx + gy * gy + gz * gz);
    gx *= il; gy *= il; gz *= il;
    float rgb[3];
    farColor(h, gy, farVar(x, z), rgb, x, z, cellC);
    J.ymin = std::fmin(J.ymin, h); J.ymax = std::fmax(J.ymax, h);
    OUT().pos.insert(OUT().pos.end(), {x, h, z});
    OUT().nrm.insert(OUT().nrm.end(), {gx, gy, gz});
    OUT().col.insert(OUT().col.end(), {rgb[0], rgb[1], rgb[2]});
}
// vertice solto (celulas refinadas): normal por terrainH vizinhos
void addFarVertex(float x, float z, float hOverride, float c, FarJob& J) {
    const float h = hOverride > -1e8f ? hOverride : terrainH(x, z);
    farPush(x, z, h, terrainH(x - c, z) - terrainH(x + c, z), 2.0f * c, terrainH(x, z - c) - terrainH(x, z + c), c, J);
}

void farGridBegin(float x0, float z0, float x1, float z1, int nx, int nz, float c) {
    FarJob& J = gFJ;
    J = FarJob();
    J.active = true; J.x0 = x0; J.z0 = z0; J.x1 = x1; J.z1 = z1; J.nx = nx; J.nz = nz; J.c = c; J.vx = nx + 1;
    J.sx = (x1 - x0) / float(nx); J.sz = (z1 - z0) / float(nz);
    J.base = uint32_t(OUT().pos.size() / 3); J.idx0 = OUT().idx.size();
    J.hv.assign(size_t(J.vx) * size_t(nz + 1), 0.0f);
    J.lv.assign(size_t(nx) * size_t(nz), 0);
    float Rr = float(nx > nz ? nz : nx) * c; int k = 0; while (Rr > kWorldHalf * 1.5f) { Rr *= 0.5f; ++k; }   // raio interno do anel
    J.ringK = k;
}

// avanca o job ate acabar (true) ou o orcamento esgotar (false)
bool farGridStep() {
    FarJob& J = gFJ;
    const int nx = J.nx, nz = J.nz, vx = J.vx; const float c = J.c;
    if (J.stage == 0) {   // alturas base
        for (; J.row <= nz; ++J.row) {
            for (int i = 0; i <= nx; ++i) J.hv[size_t(J.row) * vx + i] = terrainH(J.x0 + J.sx * float(i), J.z0 + J.sz * float(J.row));
            if (farTimeUp()) { ++J.row; if (J.row > nz) { J.stage = 1; J.row = 0; } return false; }
        }
        J.stage = 1; J.row = 0;
    }
    if (J.stage == 1) {   // vertices base (normal pelas alturas vizinhas, cor)
        for (; J.row <= nz; ++J.row) {
            const int j = J.row;
            for (int i = 0; i <= nx; ++i) {
                const int il = std::max(i - 1, 0), ir = std::min(i + 1, nx), jl = std::max(j - 1, 0), jr = std::min(j + 1, nz);
                const float h = J.hv[size_t(j) * vx + i];
                farPush(J.x0 + J.sx * float(i), J.z0 + J.sz * float(j), h, J.hv[size_t(j) * vx + il] - J.hv[size_t(j) * vx + ir], c * float(ir - il),
                        J.hv[size_t(jl) * vx + i] - J.hv[size_t(jr) * vx + i], c, J);
            }
            if (farTimeUp()) { ++J.row; if (J.row > nz) { J.stage = 2; J.row = 0; } return false; }
        }
        J.stage = 2; J.row = 0;
    }
    if (J.stage == 2) {   // nivel de LOD por celula (erro geometrico projetado)
        if (std::getenv("FL_NOLOD")) { J.stage = 4; J.row = 0; J.col = 0; }
        else {
            for (; J.row < nz; ++J.row) {
                const int j = J.row;
                if (j >= 1 && j < nz - 1)
                    for (int i = 1; i < nx - 1; ++i) {
                        const float h00 = J.hv[size_t(j) * vx + i], h10 = J.hv[size_t(j) * vx + i + 1], h01 = J.hv[size_t(j + 1) * vx + i], h11 = J.hv[size_t(j + 1) * vx + i + 1];
                        const float cx = J.x0 + J.sx * (float(i) + 0.5f), cz = J.z0 + J.sz * (float(j) + 0.5f);
                        const float mn = std::fmin(std::fmin(h00, h10), std::fmin(h01, h11)), mx = std::fmax(std::fmax(h00, h10), std::fmax(h01, h11));
                        const float rel = mx - mn;
                        // erro (m) da celula grossa contra o centro real; projetado: px = erro / distancia * ~700 (foco tipico em 720p)
                        const float hc = terrainH(cx, cz);
                        const float curv = std::fabs(hc - 0.25f * (h00 + h10 + h01 + h11));
                        const float dist = std::fmax(std::fmax(std::fabs(cx), std::fabs(cz)), 100.0f);
                        const float px = curv / dist * 700.0f;
                        int L = 0;
                        if (px > 3.5f) L = 1;
                        if (px > 9.0f && J.ringK <= 4) L = 2;
                        // agua/costa: so refina onde ha mudanca REAL de superficie (planos de brejo quase ao nivel do mar nao contam)
                        if (L < 2 && rel > 0.015f * c + 0.25f) {
                            bool wet = std::fmin(mn, hc) < cYoff() - 0.05f && std::fmax(mx, hc) > cYoff() + 0.05f;   // cruza a linha d'agua
                            if (!wet && macro::gW.ok && J.ringK <= 5) {
                                const macro::Water w = waterC(cOx() + double(cx), cOz() + double(cz));
                                if (w.fade >= 0.5f && ((w.anyR && w.rd < w.rhw + macro::bankW(w.rhw) + 1.0f * c) || (w.anyL && w.lc > 0.05f))) wet = true;
                            }
                            if (wet) L = std::max(L, J.ringK == 0 ? 2 : 1);
                        }
                        J.lv[size_t(j) * nx + i] = uint8_t(L);
                    }
                if (farTimeUp()) { ++J.row; if (J.row >= nz) { J.stage = 3; J.row = 0; } return false; }
            }
            J.stage = 3; J.row = 0;
        }
    }
    if (J.stage == 3) {   // suaviza: no maximo 1 nivel de diferenca entre vizinhas; perimetro sempre no nivel base
        for (int pass = 0; pass < 2; ++pass)
            for (int j = 1; j < nz - 1; ++j)
                for (int i = 1; i < nx - 1; ++i) {
                    int m = J.lv[size_t(j) * nx + i];
                    m = std::max(m, int(J.lv[size_t(j) * nx + i - 1]) - 1); m = std::max(m, int(J.lv[size_t(j) * nx + i + 1]) - 1);
                    m = std::max(m, int(J.lv[size_t(j - 1) * nx + i]) - 1); m = std::max(m, int(J.lv[size_t(j + 1) * nx + i]) - 1);
                    if (i == 1 || j == 1 || i == nx - 2 || j == nz - 2) { if (m > 0) m = 0; }
                    J.lv[size_t(j) * nx + i] = uint8_t(m);
                }
        J.stage = 4; J.row = 0; J.col = 0;
    }
    if (J.stage == 4) {   // celulas (triangulos); as refinadas geram vertices proprios, costurados nas arestas com vizinha mais grossa
        for (; J.row < nz; ++J.row) {
            for (; J.col < nx; ++J.col) {
                const int i = J.col, j = J.row;
                const int L = J.lv[size_t(j) * nx + i];
                const uint32_t a = J.base + uint32_t(j * vx + i), b = a + 1, d = a + uint32_t(vx), e = d + 1;
                if (L == 0) { OUT().idx.insert(OUT().idx.end(), {a, d, b, b, d, e}); continue; }
                const int n = 1 << L; const float cl = c / float(n);
                const float cxa = J.x0 + J.sx * float(i), cza = J.z0 + J.sz * float(j);
                const uint32_t fb = uint32_t(OUT().pos.size() / 3);
                const int nbL[4] = {int(J.lv[size_t(j) * nx + i - 1]), int(J.lv[size_t(j) * nx + i + 1]), int(J.lv[size_t(j - 1) * nx + i]), int(J.lv[size_t(j + 1) * nx + i])};
                for (int bb = 0; bb <= n; ++bb)
                    for (int aa = 0; aa <= n; ++aa) {
                        const float tu = float(aa) / float(n), tv = float(bb) / float(n);
                        float hO = -1e9f; int edge = -1; float t = 0.0f;
                        if (aa == 0 && nbL[0] < L) { edge = 0; t = tv; } else if (aa == n && nbL[1] < L) { edge = 1; t = tv; }
                        else if (bb == 0 && nbL[2] < L) { edge = 2; t = tu; } else if (bb == n && nbL[3] < L) { edge = 3; t = tu; }
                        if (edge >= 0) {
                            const int nn = 1 << nbL[edge]; const float ts = t * float(nn); const int sg = std::min(nn - 1, int(ts)); const float u = ts - float(sg);
                            const float qa = float(sg) / float(nn), qb = float(sg + 1) / float(nn);
                            auto P = [&](float q, float& px, float& pz) { if (edge < 2) { px = cxa + (edge == 1 ? J.sx : 0.0f); pz = cza + J.sz * q; } else { px = cxa + J.sx * q; pz = cza + (edge == 3 ? J.sz : 0.0f); } };
                            float ax, az, bx, bz; P(qa, ax, az); P(qb, bx, bz);
                            // pontos coincidentes com vertices base reaproveitam a altura ja calculada
                            hO = lerp(terrainH(ax, az), terrainH(bx, bz), u);
                        }
                        addFarVertex(cxa + J.sx * tu, cza + J.sz * tv, hO, cl, J);
                    }
                for (int bb = 0; bb < n; ++bb)
                    for (int aa = 0; aa < n; ++aa) {
                        const uint32_t q0 = fb + uint32_t(bb * (n + 1) + aa), q1 = q0 + 1, q2 = q0 + uint32_t(n + 1), q3 = q2 + 1;
                        OUT().idx.insert(OUT().idx.end(), {q0, q2, q1, q1, q2, q3});
                    }
                if (farTimeUp()) { ++J.col; if (J.col >= nx) { J.col = 0; ++J.row; } if (J.row >= nz) break; return false; }
            }
            J.col = 0;
        }
        J.stage = 5;
    }
    // saias: duplicam o perimetro mais embaixo para tapar as frestas entre aneis de resolucao diferente
    const uint32_t base = J.base;
    const float drop = c * 1.2f + 4.0f;
    auto skirt = [&](uint32_t p, uint32_t q) {
        const uint32_t n = uint32_t(OUT().pos.size() / 3);
        for (uint32_t s : {p, q}) {
            OUT().pos.insert(OUT().pos.end(), {OUT().pos[s * 3], OUT().pos[s * 3 + 1] - drop, OUT().pos[s * 3 + 2]});
            OUT().nrm.insert(OUT().nrm.end(), {OUT().nrm[s * 3], OUT().nrm[s * 3 + 1], OUT().nrm[s * 3 + 2]});
            OUT().col.insert(OUT().col.end(), {OUT().col[s * 3], OUT().col[s * 3 + 1], OUT().col[s * 3 + 2]});
        }
        OUT().idx.insert(OUT().idx.end(), {p, q, n + 1, p, n + 1, n});
    };
    for (int i = 0; i < nx; ++i) { skirt(base + uint32_t(i), base + uint32_t(i + 1)); skirt(base + uint32_t(nz * vx + i), base + uint32_t(nz * vx + i + 1)); }
    for (int j = 0; j < nz; ++j) { skirt(base + uint32_t(j * vx), base + uint32_t((j + 1) * vx)); skirt(base + uint32_t(j * vx + nx), base + uint32_t((j + 1) * vx + nx)); }
    const float hx = 0.5f * std::fabs(J.x1 - J.x0), hz = 0.5f * std::fabs(J.z1 - J.z0), hy = 0.5f * (J.ymax - J.ymin) + c * 1.2f + 4.0f;
    OUT().blocks.push_back({J.idx0, OUT().idx.size() - J.idx0, 0.5f * (J.x0 + J.x1), 0.5f * (J.ymin + J.ymax), 0.5f * (J.z0 + J.z1), std::sqrt(hx * hx + hz * hz + hy * hy)});
    J.active = false;
    return true;
}


// ---------------------------------------------------------------------------------------------------------------------------------------------
// v0.23.1: FAIXAS DE ESTRADA (geometria) nas distancias intermediarias (~190 m a 3,2 km): seguem o eixo vetorial real (macro::gI.seg), com altura
// da superficie efetivamente desenhada (triangulos do anel) + pequena folga proporcional a celula, desenhadas com polygon offset (sem z-fighting).
// A cor mistura a do terreno sob a faixa (sem pintura de estrada) com a cor da estrada: some aos poucos (1,8 -> 3,2 km) e a pintura dos vertices
// (contraste proporcional a cobertura) assume alem disso; perto da janela (190-300 m) a faixa entra gradualmente. Coordenadas globais estaveis.
struct RoadJob { bool active = false; size_t seg = 0; };
thread_local RoadJob gRJ;

// altura da malha distante (triangulos do anel; a mesma divisao em dois triangulos que addFarGrid usa)
float farSurfaceH(float x, float z, float& cellOut) {
    float R = kWorldHalf; int k = 0;
    const float m = std::max(std::fabs(x), std::fabs(z));
    while (k < kRings - 1 && m >= R * 2.0f) { R *= 2.0f; ++k; }
    const float c = R / float(kRingN[k]); cellOut = c;
    const float fx = x / c, fz = z / c;
    const float ix = std::floor(fx), iz = std::floor(fz), u = fx - ix, v = fz - iz;
    const float x0 = ix * c, z0 = iz * c;
    const float ha = terrainH(x0, z0), hb = terrainH(x0 + c, z0), hd = terrainH(x0, z0 + c), he = terrainH(x0 + c, z0 + c);
    return (u + v <= 1.0f) ? ha + (hb - ha) * u + (hd - ha) * v : he + (hd - he) * (1.0f - u) + (hb - he) * (1.0f - v);
}

bool buildRoadRibbons() {
    RoadJob& J = gRJ;
    if (!macro::gI.ok || std::getenv("FL_NOROADRIB")) return true;
    const size_t nseg = macro::gI.seg.size();
    for (; J.seg < nseg; ++J.seg) {
        if ((J.seg & 15) == 15 && farTimeUp()) return false;
        const macro::Seg& g = macro::gI.seg[J.seg];
        const float px0 = float(macro::wrapD(double(g.x0) - cOx())), pz0 = g.z0 - float(cOz());
        const float px1 = px0 + g.dx, pz1 = pz0 + g.dz;
        const float m0 = std::fmax(std::fabs(px0), std::fabs(pz0)), m1 = std::fmax(std::fabs(px1), std::fabs(pz1));
        const float len = std::sqrt(g.dx * g.dx + g.dz * g.dz);
        if (len < 0.5f) continue;
        if (std::fmin(m0, m1) > 3400.0f + len || std::fmax(m0, m1) < kWorldHalf - 8.0f - len) continue;   // fora da faixa de distancias (conservador)
        const float mm = 0.5f * (m0 + m1);
        const float step = std::fmin(70.0f, std::fmax(6.0f, mm / 25.0f));
        const int n = std::max(1, int(std::ceil(len / step)));
        const float ux = g.dx / len, uz = g.dz / len, nxp = -uz, nzp = ux;
        uint32_t prev[2] = {0, 0}; bool havePrev = false;
        for (int k = 0; k <= n; ++k) {
            const float t = float(k) / float(n);
            const float x = px0 + g.dx * t, z = pz0 + g.dz * t;
            const float m = std::fmax(std::fabs(x), std::fabs(z));
            if (m < kWorldHalf - 8.0f || m > 3400.0f) { havePrev = false; continue; }
            float c; const float hs = farSurfaceH(x, z, c);
            const float fadeIn = smooth(kWorldHalf - 8.0f, kWorldHalf + 100.0f, m), fadeOut = 1.0f - smooth(1800.0f, 3200.0f, m);
            const float a = fadeIn * fadeOut;
            const float hw = std::fmax(4.2f, m * 0.0011f);
            const float lift = 0.12f + 0.012f * c + 0.0002f * m;
            const double gx = cOx() + double(x), gz = cOz() + double(z);
            // cor: terreno sem estrada x estrada (terra batida / pedra / areia / trilha na neve)
            float tc[3]; gFarNoRoad = true; farColor(hs, 1.0f, farVar(x, z), tc, x, z, c); gFarNoRoad = false;
            const macro::Local L = macro::sample(gx, gz);
            const float sn = macro::snowOf(L, hs - cYoff(), gx, gz);
            static const float kSt[3] = {0.36f, 0.35f, 0.33f}, kDt[3] = {0.22f, 0.16f, 0.10f}, kPk[3] = {0.44f, 0.50f, 0.60f}, kSd[3] = {0.52f, 0.44f, 0.30f};
            float rc[3];
            for (int q = 0; q < 3; ++q) {
                rc[q] = lerp(kDt[q], kSt[q], g.stone);
                if (sn > 0.5f) rc[q] = lerp(rc[q], kPk[q], g.stone > 0.5f ? 0.5f : 0.9f);
                else if (L.dry > 0.6f && g.stone < 0.5f) rc[q] = kSd[q];
            }
            const float uvv = std::fmax(0.9f, farVar(x, z));
            const uint32_t b = uint32_t(OUT().rpos.size() / 3);
            for (int sd = 0; sd < 2; ++sd) {
                const float sgn = sd == 0 ? 1.0f : -1.0f;
                OUT().rpos.insert(OUT().rpos.end(), {x + nxp * hw * sgn, hs + lift, z + nzp * hw * sgn});
                OUT().rnrm.insert(OUT().rnrm.end(), {0.0f, 1.0f, 0.0f});
                for (int q = 0; q < 3; ++q) OUT().rcol.push_back(lerp(tc[q], rc[q] * uvv, a * 0.92f));
            }
            if (havePrev) OUT().ridx.insert(OUT().ridx.end(), {prev[0], prev[1], b, b, prev[1], b + 1});
            prev[0] = b; prev[1] = b + 1; havePrev = true;
        }
    }
    return true;
}

// v0.22.4: reentrante: cur = anel*4 + lado; devolve true ao terminar. v0.23.1: retomavel DENTRO do bloco (orcamento em gFarDeadline).
bool buildFarMesh(int& cur, bool all) {
    if (cur == 0 && !gFJ.active && !gRJ.active) { OUT().pos.clear(); OUT().nrm.clear(); OUT().col.clear(); OUT().idx.clear(); OUT().blocks.clear(); OUT().rpos.clear(); OUT().rnrm.clear(); OUT().rcol.clear(); OUT().ridx.clear(); gRJ = RoadJob(); }
    const Uint64 saveDl = gFarDeadline;
    if (all) gFarDeadline = 0;
    bool finished = true;
    for (; cur < kRings * 4; ++cur) {
        if (!gFJ.active) {
            if (!all && farTimeUp()) { finished = false; break; }
            const int k = cur >> 2, side = cur & 3;
            float R = kWorldHalf;
            for (int q = 0; q < k; ++q) R *= 2.0f;
            const int N = kRingN[k];
            const float a = R, b = 2.0f * R, c = a / float(N);
            const int nl = int(2.0f * b / c + 0.5f);   // 4N celulas no lado longo
            const int ns = int(2.0f * a / c + 0.5f);   // 2N celulas no lado curto
            if (side == 0) farGridBegin(-b,  a,  b,  b, nl, N, c);   // +Z
            else if (side == 1) farGridBegin(-b, -b,  b, -a, nl, N, c);   // -Z
            else if (side == 2) farGridBegin( a, -a,  b,  a, N, ns, c);   // +X
            else farGridBegin(-b, -a, -a,  a, N, ns, c);   // -X
        }
        if (!farGridStep()) { finished = false; break; }
    }
    if (finished) { gRJ.active = true; if (!buildRoadRibbons()) finished = false; else gRJ.active = false; }
    gFarDeadline = saveDl;
    if (!finished) return false;
    if (std::getenv("FL_LODDBG")) std::fprintf(stderr, "FARMESH: %zu triangulos, %zu vertices\n", OUT().idx.size() / 3, OUT().pos.size() / 3);
    return true;
}


// ---------------------------------------------------------------------------------------------------------------------------------------------
// v0.23.2: TRABALHADOR ASSINCRONO da malha distante (clipmap de aneis + faixas de estrada). Uma thread persistente (criada sob demanda, nunca recriada)
// recebe um contexto IMUTAVEL (origem, nivel do mar, copia da grade de alturas da janela) e devolve buffers proprios; a thread principal so
// copia o contexto (160 KB) e, depois, move os vetores prontos (sem GL na thread auxiliar; o upload/desenho continua no contexto GL principal).
// Identificadores de geracao + flag de cancelamento impedem que um resultado antigo seja aplicado a um mundo novo.
struct FarAsync {
    std::mutex m; std::condition_variable cv; std::thread th;
    bool quit = false, haveJob = false, ready = false;
    FarCtx ctx; std::shared_ptr<std::atomic<bool>> abort, curAbort;
    unsigned counter = 0, jobGen = 0, readyGen = 0;
    FarMesh out;
    double lastMs = 0.0;
};
FarAsync gFA;
void farWorker() {
    for (;;) {
        FarCtx ctx; std::shared_ptr<std::atomic<bool>> ab; unsigned gen;
        {
            std::unique_lock<std::mutex> l(gFA.m);
            gFA.cv.wait(l, [] { return gFA.quit || gFA.haveJob; });
            if (gFA.quit) return;
            ctx = std::move(gFA.ctx); ab = gFA.abort; gen = gFA.jobGen; gFA.haveJob = false;
        }
        const Uint64 t0 = SDL_GetPerformanceCounter();
        FarMesh out;
        tCtx = &ctx; tOut = &out; tAbort = ab.get(); gFJ = FarJob(); gRJ = RoadJob(); gFarDeadline = 0;
        int cur = 0;
        const bool ok = buildFarMesh(cur, true);
        tCtx = nullptr; tOut = nullptr; tAbort = nullptr; gFJ = FarJob(); gRJ = RoadJob();
        std::lock_guard<std::mutex> l(gFA.m);
        if (ok && !ab->load() && gen == gFA.jobGen) {
            gFA.out = std::move(out); gFA.ready = true; gFA.readyGen = gen;
            gFA.lastMs = double(SDL_GetPerformanceCounter() - t0) * 1000.0 / double(SDL_GetPerformanceFrequency());
        }
    }
}
bool farAsyncEnabled() { static const bool on = !std::getenv("FL_NOASYNC"); return on; }
// chamada na thread principal com os globais do mundo NOVO ja no lugar
unsigned farAsyncStart() {
    FarCtx c; c.ox = gOx; c.oz = gOz; c.yoff = gYoff; c.wincave = gWinCave; c.hgrid = gHeight;
    std::lock_guard<std::mutex> l(gFA.m);
    if (gFA.curAbort) gFA.curAbort->store(true);
    gFA.ctx = std::move(c);
    gFA.abort = std::make_shared<std::atomic<bool>>(false); gFA.curAbort = gFA.abort;
    gFA.jobGen = ++gFA.counter; gFA.haveJob = true; gFA.ready = false;
    if (!gFA.th.joinable()) gFA.th = std::thread(farWorker);
    gFA.cv.notify_one();
    return gFA.jobGen;
}
bool farAsyncPoll(unsigned gen, FarMesh& dst) {   // nunca bloqueia
    std::unique_lock<std::mutex> l(gFA.m, std::try_to_lock);
    if (!l.owns_lock() || !gFA.ready || gFA.readyGen != gen) return false;
    dst = std::move(gFA.out); gFA.ready = false;
    return true;
}
void farAsyncCancel() {
    std::lock_guard<std::mutex> l(gFA.m);
    if (gFA.curAbort) gFA.curAbort->store(true);
    ++gFA.counter; gFA.jobGen = gFA.counter; gFA.haveJob = false; gFA.ready = false;
}
void farAsyncShutdown() {
    {
        std::lock_guard<std::mutex> l(gFA.m);
        gFA.quit = true; if (gFA.curAbort) gFA.curAbort->store(true);
    }
    gFA.cv.notify_all();
    if (gFA.th.joinable()) gFA.th.join();
}
struct FarAsyncGuard { ~FarAsyncGuard() { farAsyncShutdown(); } } gFarAsyncGuard;

// full = false: so posicoes (silhueta chapada do nivel Baixo)
void drawFarMesh(bool full) {
    if (gFar.idx.empty()) return;
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, gFar.pos.data());
    if (full) {
        glEnableClientState(GL_NORMAL_ARRAY);
        glNormalPointer(GL_FLOAT, 0, gFar.nrm.data());
        glEnableClientState(GL_COLOR_ARRAY);
        glColorPointer(3, GL_FLOAT, 0, gFar.col.data());
    }
    // v0.22.5: descarte por frustum de cada bloco (lado de anel); os blocos vizinhos que se tocam nao deixam frestas (saias)
    for (const FarBlock& b : gFar.blocks)
        if (!full || farBlockVisible(b.cx, b.cy, b.cz, b.r)) glDrawElements(GL_TRIANGLES, GLsizei(b.count), GL_UNSIGNED_INT, gFar.idx.data() + b.first);
    if (full && !gFar.ridx.empty()) {   // v0.23.1: faixas de estrada (opacas; polygon offset contra z-fighting)
        glVertexPointer(3, GL_FLOAT, 0, gFar.rpos.data());
        glNormalPointer(GL_FLOAT, 0, gFar.rnrm.data());
        glColorPointer(3, GL_FLOAT, 0, gFar.rcol.data());
        glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(-2.0f, -4.0f);
        glDrawElements(GL_TRIANGLES, GLsizei(gFar.ridx.size()), GL_UNSIGNED_INT, gFar.ridx.data());
        glDisable(GL_POLYGON_OFFSET_FILL);
    }
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
}

// ------------------------------------------------------------------ colisao
// v0.21.6: grade espacial das arvores (celulas de 16 m, formato CSR): colisao, geracao e visibilidade so olham as celulas vizinhas
constexpr float kTGCell = 16.0f;
constexpr int   kTGN = int(2.0f * kWorldHalf / kTGCell) + 1;
std::vector<int> gTGStart, gTGIdx;
inline int tgCell(float v) { return std::min(kTGN - 1, std::max(0, int((v + kWorldHalf) / kTGCell))); }
void buildTreeGrid() {
    std::vector<int> cnt(size_t(kTGN) * kTGN + 1, 0);
    for (const Tree& t : gTrees) ++cnt[size_t(tgCell(t.z)) * kTGN + size_t(tgCell(t.x)) + 1];
    for (size_t i = 1; i < cnt.size(); ++i) cnt[i] += cnt[i - 1];
    gTGStart = cnt;
    gTGIdx.assign(gTrees.size(), 0);
    std::vector<int> fill(cnt.begin(), cnt.end() - 1);
    for (size_t i = 0; i < gTrees.size(); ++i) gTGIdx[size_t(fill[size_t(tgCell(gTrees[i].z)) * kTGN + size_t(tgCell(gTrees[i].x))]++)] = int(i);
}
template <class F> void forTreesNear(float x, float z, float r, F f) {   // f(const Tree&) para cada arvore nas celulas que tocam o circulo
    if (gTGStart.empty()) { for (const Tree& t : gTrees) f(t); return; }
    const int x0 = tgCell(x - r), x1 = tgCell(x + r), z0 = tgCell(z - r), z1 = tgCell(z + r);
    for (int cz = z0; cz <= z1; ++cz)
        for (int cx = x0; cx <= x1; ++cx)
            for (int k = gTGStart[size_t(cz) * kTGN + size_t(cx)]; k < gTGStart[size_t(cz) * kTGN + size_t(cx) + 1]; ++k) f(gTrees[size_t(gTGIdx[size_t(k)])]);
}
void resolveCollisions(float& px, float& pz, float radius = gPlayerR) {
    for (int iter = 0; iter < 3; ++iter) {
        forTreesNear(px, pz, 4.0f, [&](const Tree& t) {
            float dx = px - t.x, dz = pz - t.z;
            float minD = t.trunkR + radius;
            float d2 = dx * dx + dz * dz;
            if (d2 >= minD * minD) return;
            float d = std::sqrt(d2);
            if (d < 1e-5f) { dx = 1.0f; dz = 0.0f; d = 1.0f; }
            float push = (minD - d) / d;
            px += dx * push;
            pz += dz * push;
        });
    }
    resolveMouth(px, pz, radius);
    const float lim = kWorldHalf - 1.0f;
    if (px < -lim) px = -lim;
    if (px >  lim) px =  lim;
    if (pz < -lim) pz = -lim;
    if (pz >  lim) pz =  lim;
}

// ============================================================ GI + SOMBRAS
// Tres cascatas, todas SEM shadow map de GPU (so CPU + texturas pequenas):
//
//  Cascata 0 (arvores, 0,625 m/texel, +-80 m)   lightmap RGBA 256x256, 256 KB
//     R = AO sob as copas, B = luz verde refletida      (PRE-CALCULADO na largada)
//     G = visibilidade do SOL, A = da LUA (sombra das arvores)  (TEMPO REAL, incremental)
//  Cascata A (terreno, 1,25 m/texel, +-160 m)   RGBA8 256x256: R = teto de sombra do sol, G = da lua
//  Cascata B (terreno, 40 m/texel, +-5,12 km)   idem  (montanhas distantes, sombras de ate dezenas de km)
//
// "Teto de sombra" c(p) = altura do plano de sombra que chega em p vindo das montanhas a montante.
// Calculado por VARREDURA em O(N) por luz: c(p) = max(H(p), c(p a montante) - passo*tan(elevacao)).
// Um ponto a altura y esta ao sol se y >= c(p). Como o teto e uma ALTURA (nao um bit), o mesmo dado
// serve ao chao, as arvores (sombra do relevo em copas e troncos) e ao AR (raios volumetricos).
std::vector<uint8_t> gLmRGBA;
GLuint gLmTex = 0;
bool gDeferGL = false;   // v0.22.4: durante a construcao em segundo plano nao se sobe textura (so na troca atomica)

void bakeStatic() {
    // v0.22.4: por ARVORE (caixa de texels ao redor da copa) em vez de por texel x todas as arvores: o resultado e o mesmo (produtos comutam), ~30x mais barato
    const size_t nT = size_t(kLM) * kLM;
    std::vector<float> aoA(nT, 1.0f), bnA(nT, 0.0f);
    for (const Tree& t : gTrees) {
        const float crR = t.kind == kKindDead ? t.trunkR * 4.0f : t.crownR;
        const float lim = crR * 3.0f;
        const int x0 = std::max(0, int(std::floor((t.x - lim + kWorldHalf) / kTexel - 0.5f))), x1 = std::min(kLM - 1, int(std::ceil((t.x + lim + kWorldHalf) / kTexel - 0.5f)));
        const int z0 = std::max(0, int(std::floor((t.z - lim + kWorldHalf) / kTexel - 0.5f))), z1 = std::min(kLM - 1, int(std::ceil((t.z + lim + kWorldHalf) / kTexel - 0.5f)));
        for (int z = z0; z <= z1; ++z) {
            const float wz = -kWorldHalf + (z + 0.5f) * kTexel, dz = wz - t.z;
            if (dz > lim || dz < -lim) continue;
            for (int x = x0; x <= x1; ++x) {
                const float wx = -kWorldHalf + (x + 0.5f) * kTexel, dx = wx - t.x;
                if (dx > lim || dx < -lim) continue;
                const float d = std::sqrt(dx * dx + dz * dz);
                const size_t q = size_t(z) * kLM + size_t(x);
                aoA[q] *= (1.0f - 0.55f * smooth(crR * 1.5f, crR * 0.35f, d)) * (1.0f - 0.30f * smooth(t.trunkR * 5.0f, t.trunkR, d));
                bnA[q] += 0.35f * smooth(crR * 3.0f, crR * 0.5f, d);
            }
        }
    }
    gLmRGBA.assign(nT * 4, 255);
    for (size_t q = 0; q < nT; ++q) {
        gLmRGBA[q * 4 + 0] = uint8_t(std::max(0.2f, clamp01(aoA[q])) * 255.0f);
        gLmRGBA[q * 4 + 2] = uint8_t(clamp01(bnA[q]) * 255.0f);
    }
}

void stampShadow(std::vector<uint8_t>& vis, float cx, float cz, float r, float minLight) {
    int x0 = int(std::floor((cx - r + kWorldHalf) / kTexel));
    int x1 = int(std::ceil((cx + r + kWorldHalf) / kTexel));
    int z0 = int(std::floor((cz - r + kWorldHalf) / kTexel));
    int z1 = int(std::ceil((cz + r + kWorldHalf) / kTexel));
    x0 = std::max(x0, 0); z0 = std::max(z0, 0);
    x1 = std::min(x1, kLM - 1); z1 = std::min(z1, kLM - 1);
    for (int z = z0; z <= z1; ++z) {
        for (int x = x0; x <= x1; ++x) {
            float wx = -kWorldHalf + (x + 0.5f) * kTexel;
            float wz = -kWorldHalf + (z + 0.5f) * kTexel;
            float d = std::sqrt((wx - cx) * (wx - cx) + (wz - cz) * (wz - cz));
            float s = minLight + (1.0f - minLight) * smooth(r * 0.65f, r, d);
            uint8_t v = uint8_t(s * 255.0f);
            uint8_t& dst = vis[size_t(z) * kLM + x];
            if (v < dst) dst = v;
        }
    }
}

void createLightmapTexture() {
    const unsigned kClamp = 0x812F;  // GL_CLAMP_TO_EDGE
    glGenTextures(1, &gLmTex);
    glBindTexture(GL_TEXTURE_2D, gLmTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kClamp);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kClamp);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kLM, kLM, 0, GL_RGBA, GL_UNSIGNED_BYTE, gLmRGBA.data());
}

// ---------------------------------------------- sombra de TERRENO (cascatas A e B)
std::vector<float>   gHA, gHB;           // altura da superficie em cada texel
std::vector<float>   gCf[2][2];          // [0=A,1=B][0=sol,1=lua]: teto de sombra (m), float
std::vector<uint8_t> gCb[2];             // RGBA8 enviados a GPU (A e B)
GLuint gCeilTex[2] = {0, 0};

float sampleGrid(const std::vector<float>& g, float half, float x, float z) {
    float fx = (x + half) / (2.0f * half) * float(kCN) - 0.5f;
    float fz = (z + half) / (2.0f * half) * float(kCN) - 0.5f;
    fx = std::min(std::max(fx, 0.0f), float(kCN - 1) - 0.001f);
    fz = std::min(std::max(fz, 0.0f), float(kCN - 1) - 0.001f);
    const int ix = int(fx), iz = int(fz);
    const float tx = fx - float(ix), tz = fz - float(iz);
    const float* p = g.data();
    return lerp(lerp(p[iz * kCN + ix], p[iz * kCN + ix + 1], tx),
                lerp(p[(iz + 1) * kCN + ix], p[(iz + 1) * kCN + ix + 1], tx), tz);
}

bool buildHeightGrids(int& cur, bool all) {   // v0.22.4: reentrante (linhas)
    if (cur == 0) {
        gHA.assign(size_t(kCN) * kCN, 0.0f);
        gHB.assign(size_t(kCN) * kCN, 0.0f);
    }
    while (cur < kCN) {
        const int jEnd = all ? kCN : std::min(kCN, cur + 1);
        for (int j = cur; j < jEnd; ++j) {
        for (int i = 0; i < kCN; ++i) {
            gHA[size_t(j) * kCN + i] = surfaceH(-kCAHalf + (float(i) + 0.5f) * kCACell, -kCAHalf + (float(j) + 0.5f) * kCACell);
            gHB[size_t(j) * kCN + i] = surfaceH(-kCBHalf + (float(i) + 0.5f) * kCBCell, -kCBHalf + (float(j) + 0.5f) * kCBCell);
        }
        }
        cur = jEnd;
        if (!all) return false;
    }
    for (int c = 0; c < 2; ++c)
        for (int k = 0; k < 2; ++k) gCf[c][k].assign(size_t(kCN) * kCN, 0.0f);
    for (int c = 0; c < 2; ++c) gCb[c].assign(size_t(kCN) * kCN * 4, 0);
    return true;
}

// Varredura do teto de sombra. (lx, lz, tanEl): direcao horizontal PARA a luz e tangente da elevacao.
// edge(i, j): teto assumido fora da grade (a montante). Processa a partir do lado da luz, assim
// a celula a montante ja esta pronta. Custo: 65 mil texels, ~1 ms. A interpolacao lateral borra
// levemente a sombra com a distancia = penumbra natural.
template <class Edge>
void sweepCeiling(const std::vector<float>& H, float cell, float lx, float lz, float tanEl,
                  std::vector<float>& c, Edge edge) {
    const int n = kCN;
    const float hl = std::sqrt(lx * lx + lz * lz);
    const float hx = hl > 1e-4f ? lx / hl : 1.0f, hz = hl > 1e-4f ? lz / hl : 0.0f;
    const bool xMajor = std::fabs(hx) >= std::fabs(hz);
    const float major = xMajor ? hx : hz, minor = xMajor ? hz : hx;
    const int sm = major >= 0.0f ? 1 : -1;
    const float slide = minor / std::fabs(major);                 // deslocamento lateral por passo
    const float drop = (cell / std::fabs(major)) * tanEl;         // queda do teto por passo
    auto at = [&](int a, int b) -> float {                        // a = eixo principal, b = lateral
        if (a < 0 || a >= n) return xMajor ? edge(a, b) : edge(b, a);
        b = std::min(std::max(b, 0), n - 1);
        return c[xMajor ? size_t(b) * n + a : size_t(a) * n + b];
    };
    for (int a = (sm > 0 ? n - 1 : 0); a >= 0 && a < n; a -= sm) {
        for (int b = 0; b < n; ++b) {
            const float bf = float(b) + slide;
            const int b0 = int(std::floor(bf));
            const float t = bf - float(b0);
            const float up = lerp(at(a + sm, b0), at(a + sm, b0 + 1), t);
            const size_t idx = xMajor ? size_t(b) * n + a : size_t(a) * n + b;
            c[idx] = std::max(H[idx], up - drop);
        }
    }
}

struct TerrainShadow {
    bool active = false;
    int stage = 0;
    float since = 0.0f;
    bool need[2] = {false, false};
    float L[2][3] = {{0, 1, 0}, {0, 1, 0}};
} gTS;

void startTerrainShadows(const Env& e) {
    const float* cols[2] = {e.sun, e.moon};
    const GLfloat* dirs[2] = {e.sunDir, e.moonDir};
    for (int k = 0; k < 2; ++k) {
        gTS.need[k] = cols[k][0] + cols[k][1] + cols[k][2] > 0.002f && dirs[k][1] > 0.0f;
        for (int q = 0; q < 3; ++q) gTS.L[k][q] = dirs[k][q];
    }
    gTS.stage = 0;
    gTS.since = 0.0f;
    gTS.active = true;
}

// Etapas 0..3 = (B sol, A sol, B lua, A lua), ~1 ms cada, uma por quadro; etapa 4 = envia as texturas.
void stepTerrainShadows() {
    if (gTS.stage < 4) {
        const int k = gTS.stage >> 1;
        const bool isB = (gTS.stage & 1) == 0;
        ++gTS.stage;
        if (!gTS.need[k]) {
            std::fill(gCf[isB ? 1 : 0][k].begin(), gCf[isB ? 1 : 0][k].end(), 0.0f);
            return;
        }
        const float* L = gTS.L[k];
        const float hl = std::sqrt(L[0] * L[0] + L[2] * L[2]);
        const float tanEl = std::max(L[1] / std::max(hl, 1e-4f), 0.02f);   // >= ~1 grau
        if (isB) {
            sweepCeiling(gHB, kCBCell, L[0], L[2], tanEl, gCf[1][k], [](int, int) { return -1.0e9f; });
        } else {
            // a cascata A herda como condicao de contorno o teto da cascata B (montanhas alem de 160 m)
            sweepCeiling(gHA, kCACell, L[0], L[2], tanEl, gCf[0][k], [k](int i, int j) {
                return sampleGrid(gCf[1][k], kCBHalf, -kCAHalf + (float(i) + 0.5f) * kCACell,
                                  -kCAHalf + (float(j) + 0.5f) * kCACell);
            });
        }
        return;
    }
    const size_t n = size_t(kCN) * kCN;
    for (size_t i = 0; i < n; ++i) {
        for (int k = 0; k < 2; ++k) {
            gCb[0][i * 4 + size_t(k)] = uint8_t(std::min(std::max(gCf[0][k][i], 0.0f), 255.0f) + 0.5f);
            gCb[1][i * 4 + size_t(k)] = uint8_t(std::min(std::max(gCf[1][k][i] * (255.0f / 1024.0f), 0.0f), 255.0f) + 0.5f);
        }
    }
    if (!gDeferGL) {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        for (int c = 0; c < 2; ++c) {
            glBindTexture(GL_TEXTURE_2D, gCeilTex[c]);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kCN, kCN, GL_RGBA, GL_UNSIGNED_BYTE, gCb[c].data());
        }
    }
    gTS.active = false;
}

void createCeilTextures() {
    const unsigned kClamp = 0x812F;
    std::vector<uint8_t> zero(size_t(kCN) * kCN * 4, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int c = 0; c < 2; ++c) {
        glGenTextures(1, &gCeilTex[c]);
        glBindTexture(GL_TEXTURE_2D, gCeilTex[c]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kClamp);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kClamp);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kCN, kCN, 0, GL_RGBA, GL_UNSIGNED_BYTE, zero.data());
    }
}

void updateTerrainShadows(const Env& e, float dt, bool jumping) {
    gTS.since += dt;
    if (!gTS.active) {
        if (gTS.since < (jumping ? 0.0f : 0.5f)) return;   // ~2x por segundo (continuo ao pular a hora)
        startTerrainShadows(e);
    }
    stepTerrainShadows();
}

// A arvore esta ENCOBERTA do astro k pelo relevo? (topo da copa abaixo do teto de sombra)
bool treeInTerrainShadow(int k, const Tree& t) {
    if (gCf[0][k].empty()) return false;
    const float c = sampleGrid(gCf[0][k], kCAHalf, t.x, t.z);
    return t.y + t.crownBase + t.crownH < c - 1.0f;
}

// ---------------------------------------------- sombra das ARVORES (cascata 0)
// Tarefa incremental: so calcula a mascara da luz que esta acesa.
//  * arvore encoberta pelo relevo NAO projeta sombra (ja esta na sombra da montanha)
//  * a sombra pousa na ALTURA do terreno (2 iteracoes), nao num plano a y = 0
//  * LOD: so arvores a < 75 m; copas com 16 discos (< 35 m), 6 (< 60 m), 3 (mais longe);
//    arvores pequenas a > 48 m nao projetam sombra nenhuma
struct ShadowJob {
    std::vector<uint8_t> pend[2];  // [0] = sol, [1] = lua
    float kx[2] = {0, 0}, kz[2] = {0, 0};
    float cx = 0.0f, cz = 0.0f;
    bool need[2] = {false, false};
    bool active = false;
    size_t next = 0;
    float since = 0.0f;
} gJob;

void startShadowJob(const Env& e, float hour, float cx, float cz) {
    const float* cols[2] = {e.sun, e.moon};
    const size_t n = size_t(kLM) * kLM;
    for (int k = 0; k < 2; ++k) {
        gJob.need[k] = cols[k][0] + cols[k][1] + cols[k][2] > 0.002f;
        if (!gJob.need[k]) continue;
        float L[3];
        shadowDir(k == 1, hour, L);
        gJob.kx[k] = L[0] / L[1];
        gJob.kz[k] = L[2] / L[1];
        gJob.pend[k].assign(n, 255);
    }
    gJob.cx = cx; gJob.cz = cz;
    gJob.next = 0;
    gJob.since = 0.0f;
    gJob.active = true;
}

// Ponto do chao onde cai a sombra do ponto a altura y (acima da base da arvore)
void shadowLanding(const Tree& t, float y, float kx, float kz, float& sx, float& sz) {
    sx = t.x - kx * y;
    sz = t.z - kz * y;
    for (int it = 0; it < 2; ++it) {
        const float h = std::max(t.y + y - heightAt(sx, sz), 0.0f);
        sx = t.x - kx * h;
        sz = t.z - kz * h;
    }
}

// Processa ate maxTrees arvores; ao terminar, publica o resultado e sobe a textura.
bool stepShadowJob(size_t maxTrees) {
    constexpr float kShadowR2 = 75.0f * 75.0f;
    size_t end = std::min(gJob.next + maxTrees, gTrees.size());
    for (size_t i = gJob.next; i < end; ++i) {
        const Tree& t = gTrees[i];
        const float ddx = t.x - gJob.cx, ddz = t.z - gJob.cz;
        const float d2 = ddx * ddx + ddz * ddz;
        if (d2 > kShadowR2) continue;
        const bool small = t.crownR < 1.7f;
        if (small && d2 > 48.0f * 48.0f) continue;
        const int discs = d2 < 35.0f * 35.0f ? 16 : (d2 < 60.0f * 60.0f ? 6 : 3);
        const float baseY = t.crownBase;
        for (int k = 0; k < 2; ++k) {
            if (!gJob.need[k] || treeInTerrainShadow(k, t)) continue;
            for (int sIdx = 0; sIdx < (t.kind == kKindDead ? 0 : discs); ++sIdx) {  // copa = pilha de discos projetados
                float f = float(sIdx) / float(discs - 1);
                float y = baseY + f * t.crownH * 0.95f;
                float r = t.species == kConifer ? t.crownR * (1.0f - f * 0.95f)
                                                : t.crownR * (0.30f + 0.70f * std::sin(kPi * (0.08f + 0.84f * f)));   // folhosa: redonda
                float sx, sz;
                shadowLanding(t, y, gJob.kx[k], gJob.kz[k], sx, sz);
                stampShadow(gJob.pend[k], sx, sz, r, 0.12f);
            }
            if (d2 > 60.0f * 60.0f) continue;
            // tronco: faixa de discos pequenos do chao ate o topo (passo ~0,35 m, sem buracos)
            float len = t.trunkH * std::sqrt(gJob.kx[k] * gJob.kx[k] + gJob.kz[k] * gJob.kz[k]);
            int steps = std::min(40, std::max(3, int(len / 0.35f) + 2));
            float tr = std::max(t.trunkR * 2.0f, 0.70f);  // ~1 texel: sombra visivel e suave
            for (int sIdx = 0; sIdx < steps; ++sIdx) {
                float y = t.trunkH * float(sIdx) / float(steps - 1);
                float sx, sz;
                shadowLanding(t, y, gJob.kx[k], gJob.kz[k], sx, sz);
                stampShadow(gJob.pend[k], sx, sz, tr, 0.22f);
            }
        }
    }
    gJob.next = end;
    if (end < gTrees.size()) return false;

    const size_t n = size_t(kLM) * kLM;
    for (size_t i = 0; i < n; ++i) {
        gLmRGBA[i * 4 + 1] = gJob.need[0] ? gJob.pend[0][i] : 255;
        gLmRGBA[i * 4 + 3] = gJob.need[1] ? gJob.pend[1][i] : 255;
    }
    if (!gDeferGL) {
        glBindTexture(GL_TEXTURE_2D, gLmTex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kLM, kLM, GL_RGBA, GL_UNSIGNED_BYTE, gLmRGBA.data());
    }
    gJob.active = false;
    return true;
}

void updateShadows(const Env& e, float hour, float dt, bool jumping, float cx, float cz) {
    gJob.since += dt;
    if (!gJob.active) {
        if (gJob.since < (jumping ? 0.0f : 0.25f)) return;
        startShadowJob(e, hour, cx, cz);
    }
    stepShadowJob(700);
}

// ============================================================ SHADERS (PBR + volumetrico)
struct GLX {
    GLuint (*CreateShader)(GLenum);
    void   (*ShaderSource)(GLuint, GLsizei, const char* const*, const GLint*);
    void   (*CompileShader)(GLuint);
    void   (*GetShaderiv)(GLuint, GLenum, GLint*);
    void   (*GetShaderInfoLog)(GLuint, GLsizei, GLsizei*, char*);
    GLuint (*CreateProgram)();
    void   (*AttachShader)(GLuint, GLuint);
    void   (*LinkProgram)(GLuint);
    void   (*GetProgramiv)(GLuint, GLenum, GLint*);
    void   (*GetProgramInfoLog)(GLuint, GLsizei, GLsizei*, char*);
    void   (*UseProgram)(GLuint);
    GLint  (*GetUniformLocation)(GLuint, const char*);
    void   (*Uniform1i)(GLint, GLint);
    void   (*Uniform1f)(GLint, GLfloat);
    void   (*Uniform2f)(GLint, GLfloat, GLfloat);
    void   (*Uniform3f)(GLint, GLfloat, GLfloat, GLfloat);
    void   (*Uniform4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
    void   (*UniformMatrix3fv)(GLint, GLsizei, unsigned char, const GLfloat*);
    void   (*ActiveTexture)(GLenum);
    void   (*TexImage3D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);   // v0.22.5: GL 1.2 (nuvens 3D)
    // framebuffer objects (EXT_framebuffer_object, presente em qualquer Mesa/Intel desde ~2008)
    void   (*GenFramebuffers)(GLsizei, GLuint*);
    void   (*BindFramebuffer)(GLenum, GLuint);
    void   (*FramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
    GLenum (*CheckFramebufferStatus)(GLenum);
} gx;

constexpr GLenum kGLRGB = 0x1907;   // GL_RGB
constexpr GLenum kTex0 = 0x84C0;  // GL_TEXTURE0

struct Uniforms {
    GLint wet;
    GLint ray, camPos, sunDir, moonDir, sunCol, moonCol, ambSky, ambGround, fogCol, fog, baseH, volOn, terrSh,
          flashPos, flashDir, flashCol, mat, ground, bounce, worldFromEye,
          texOn, cut, soft, liquid, amp, time, dith;
} gU;

struct Uniforms2 { GLint shOn, lR, lU, lF, lTan, lNF, shTexel, pl[3], pc[3]; } gU2;
GLuint gProg = 0, gProgVol = 0, gProgComp = 0;
bool   gShaderOK = false, gVolOK = false;
int    gTierNow = 0;   // v0.23.0: nivel de qualidade atual (o oceano de ondas so existe na Media/Alta)

// v0.22.5-android: CENA EM FBO. No celular a cena 3D e desenhada numa textura (cor + profundidade) em resolucao reduzida
// e depois esticada para a tela; HUD e menus continuam em resolucao cheia. Dois ganhos: menos pixels para os shaders PBR
// e a luz volumetrica / sombras de contato leem a profundidade direto da textura (no GLES o glCopyTexSubImage2D da
// profundidade virava glReadPixels pela CPU no gl4es, e travava o nivel Alto).
GLuint gMainFbo = 0;   // framebuffer "da tela" para os passes que trocam de FBO (0 = janela)
struct SceneFbo {
    bool enabled = false, failed = false;
    float scale = 1.0f;          // fracao da resolucao da janela
    GLuint fbo = 0, color = 0, depth = 0;
    int w = 0, h = 0;
} gScene;
inline bool sceneDepthOn() { return gMainFbo != 0 && gMainFbo == gScene.fbo; }

const char* kVertSrc = R"GLSL(#version 120
uniform vec3 uCamPos;
uniform mat3 uWorldFromEye;
varying vec3 vWorld;
varying vec3 vNormal;
varying vec3 vColor;
varying float vAlpha;
varying float vAO;
varying vec2 vUV;
void main() {
    vec4 pe = gl_ModelViewMatrix * gl_Vertex;
    vWorld  = uCamPos + uWorldFromEye * pe.xyz;
    vNormal = uWorldFromEye * (gl_NormalMatrix * gl_Normal);
    vColor  = gl_Color.rgb;
    vAlpha  = gl_Color.a;
    vAO     = gl_MultiTexCoord1.x;   // AO baked
    vUV     = gl_MultiTexCoord0.xy;  // UV da textura
    gl_Position = gl_ProjectionMatrix * pe;
}
)GLSL";

// v0.21.10: mapa de sombras dinamico da tocha (1 mapa em perspectiva 110 graus, voltado para onde a camera olha, so troncos e personagens proximos).
// Mesmo trecho nos shaders da cena e do passe volumetrico (marcador //SHADOWFN). Profundidade linearizada para o bias em metros; PCF de 4 amostras.
const char* kShadowGLSL = R"GLSL(
uniform float uShOn;
uniform vec3  uLR;
uniform vec3  uLU;
uniform vec3  uLF;
uniform float uLTan;
uniform vec2  uLNF;
uniform float uShTexel;
uniform sampler2D uShadow;
float torchVis(vec3 p, vec3 lp, vec3 nrm) {
    if (uShOn < 0.5) return 1.0;
    vec3 r = p - lp + nrm * 0.05;
    float d = dot(r, uLF);
    if (d < uLNF.x * 1.5) return 1.0;
    vec2 q = vec2(dot(r, uLR), dot(r, uLU)) / (d * uLTan);
    float edge = 1.0 - smoothstep(0.82, 0.98, max(abs(q.x), abs(q.y)));
    if (edge <= 0.0) return 1.0;
    vec2 uv = q * 0.5 + 0.5;
    float bias = 0.05 + 0.015 * d;
    float n = uLNF.x, f = uLNF.y, vis = 0.0;
    vec2 o0 = vec2(-0.7, -1.4) * uShTexel, o1 = vec2(1.4, -0.7) * uShTexel, o2 = vec2(0.7, 1.4) * uShTexel, o3 = vec2(-1.4, 0.7) * uShTexel;
    float s0 = texture2D(uShadow, uv + o0).r, s1 = texture2D(uShadow, uv + o1).r, s2 = texture2D(uShadow, uv + o2).r, s3 = texture2D(uShadow, uv + o3).r;
    vec4 s = vec4(s0, s1, s2, s3);
    vec4 dl = 2.0 * n * f / ((f + n) - (s * 2.0 - 1.0) * (f - n));
    vis = dot(vec4(1.0) - step(dl + bias, vec4(d)) , vec4(0.25));
    return mix(1.0, vis, edge);
}
)GLSL";

std::string withShadow(const char* src) {
    std::string s(src);
    const size_t k = s.find("//SHADOWFN");
    if (k != std::string::npos) s.replace(k, 10, kShadowGLSL);
    return s;
}

const char* kFragSrc = R"GLSL(#version 120
const float PI = 3.14159265;
uniform vec2  uDith;
uniform float uWet;       // v0.22.5: umidade PBR (0 seco .. 1 encharcado)
uniform vec3  uCamPos;
uniform vec3  uSunDir;
uniform vec3  uMoonDir;
uniform vec3  uSunCol;
uniform vec3  uMoonCol;
uniform vec3  uAmbSky;
uniform vec3  uAmbGround;
uniform vec3  uFogCol;
uniform vec3  uRay;        // v0.22.5: coeficientes de Rayleigh por canal (1/m)
uniform vec4  uFog;        // x,y = camada baixa (densidade, 1/escala)  z,w = bruma fina (idem)
uniform float uBaseH;      // altura do chao sob a camera (a nevoa e relativa a ele)
uniform float uVolOn;      // 1 = o brilho da nevoa vem do pass volumetrico
uniform float uTerrSh;     // 1 = sombra de terreno (cascatas A e B)
uniform vec3  uFlashPos;
uniform vec3  uFlashDir;   // (sem uso desde a v0.19.0: a luz da tocha e omni)
uniform vec3  uFlashCol;
uniform vec2  uMat;        // x = rugosidade, y = metalico
uniform float uGround;     // 0 = arvore, 1 = chao proximo (lightmap), 2 = montanha distante
uniform float uBounce;
uniform sampler2D uLightmap;  // cascata 0: AO + sombra de arvores
uniform sampler2D uCeilA;     // cascata A: teto de sombra do terreno, +-160 m (R sol, G lua), 1 m/unidade
uniform sampler2D uCeilB;     // cascata B: idem, +-5,12 km, 4 m/unidade
uniform sampler2D uAlbedo;    // textura 8-bit do tex_core (unidade 3)
uniform float uTexOn;         // 1 = usar uAlbedo
uniform float uCut;           // 1 = recorte (descarta alpha < 0,5)
uniform float uSoft;          // 1 = folhagem: normal de iluminacao fixa nos dois lados (sem inverter pelo lado visto)
uniform float uLiquid;        // 1 = ondular UV
uniform float uAmp;           // amplitude da ondulacao (fracao de tile)
uniform float uTime;          // 0..20*pi, laco sem emenda
varying vec3 vWorld;
varying vec3 vNormal;
varying float vAlpha;
varying vec3 vColor;
varying float vAO;
varying vec2 vUV;
uniform vec3 uPL0; uniform vec3 uPL1; uniform vec3 uPL2;   // luzes pontuais extras (braseiros proximos)
uniform vec3 uPC0; uniform vec3 uPC1; uniform vec3 uPC2;
//SHADOWFN

// Fase de Henyey-Greenstein, g = 0,6: 0,30 isotropico + lobo frontal
float phaseF(float c) {
    const float g = 0.6;
    float hg = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * c, 1.5);
    return 0.30 + 0.07 * hg;
}

// Profundidade optica da camada exp(-b*h) ao longo do raio camera -> fragmento (forma fechada)
float layerDepth(float k, float b, float y0, float y1, float d) {
    float a0 = b * max(y0 - uBaseH, -4.0);
    float a1 = b * max(y1 - uBaseH, -4.0);
    float da = a1 - a0;
    float avg = abs(da) > 1e-3 ? (exp(-a0) - exp(-a1)) / da : exp(-a0);
    return k * d * avg;
}

// Visibilidade do sol (x) e da lua (y) pelo RELEVO, no ponto p (chao, tronco, copa, qualquer coisa).
// Ao sol se y >= teto de sombra; a rampa de 1 "bias" evita acne e da penumbra.
vec2 terrainVis(vec3 p) {
    vec4 a = texture2D(uCeilA, (p.xz + 160.0) / 320.0) * 255.0;
    vec4 b = texture2D(uCeilB, (p.xz + 5120.0) / 10240.0) * 1024.0;
    vec2 va = smoothstep(0.0, 1.0, (p.y - a.rg) / 1.5 + 1.0);
    vec2 vb = smoothstep(0.0, 1.0, (p.y - b.rg) / 24.0 + 1.0);
    float wa = 1.0 - smoothstep(130.0, 156.0, max(abs(p.x), abs(p.z)));
    return mix(vb, va, wa);
}

// Cook-Torrance: GGX + Smith-Schlick + Fresnel-Schlick (metalico/rugosidade)
vec3 brdf(vec3 L, vec3 N, vec3 V, vec3 diffC, vec3 F0, float rough) {
    float NoL = dot(N, L);
    if (NoL <= 0.0) return vec3(0.0);
    vec3 H = normalize(L + V);
    float NoV = max(dot(N, V), 0.001);
    float NoH = max(dot(N, H), 0.0);
    float VoH = max(dot(V, H), 0.0);
    float a = rough * rough;
    float a2 = a * a;
    float d = NoH * NoH * (a2 - 1.0) + 1.0;
    float D = a2 / (PI * d * d);
    float k = a * 0.5;
    float Vis = 0.25 / ((NoV * (1.0 - k) + k) * (NoL * (1.0 - k) + k));
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - VoH, 5.0);
    return ((1.0 - F) * diffC / PI + D * Vis * F) * NoL;
}

// Folhagem (uSoft = 1): so difuso, com luz "envolvente" (folha fina deixa passar um pouco de luz) e sem especular/Fresnel:
// o Cook-Torrance dava brilho branco de metal em angulo rasante (contraluz). Resto do mundo: brdf() normal.
vec3 shade(vec3 L, vec3 N, vec3 V, vec3 diffC, vec3 F0, float rough) {
    if (uSoft > 0.5) return diffC * (clamp((dot(N, L) + 0.35) / 1.35, 0.0, 1.0) / PI);
    return brdf(L, N, V, diffC, F0, rough);
}

void main() {
    vec3 toCam = uCamPos - vWorld;
    float dist = length(toCam);
    if (uDith.y > uDith.x && uDith.x > 0.5) {   // v0.22.5: arvores reais somem por dither perto de viewDist (os impostores entram complementares)
        float t = smoothstep(uDith.x, uDith.y, dist);
        if (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) < t) discard;
    }
    vec3 V = toCam / dist;
    vec3 N = normalize(vNormal);
    if (uSoft < 0.5 && dot(N, V) < 0.0) N = -N;

    vec3 base = vColor;
    if (uTexOn > 0.5) {                                     // textura = detalhe sobre a cor de vertice
        vec2 uv = vUV;
        if (uLiquid > 0.5) {
            float wa = sin(uv.y * 12.56637 + uTime * 1.6) + 0.5 * sin(uv.y * 25.13274 - uTime * 2.1);
            float wb = sin(uv.x * 12.56637 + uTime * 1.3 + 1.7) + 0.5 * sin(uv.x * 25.13274 + uTime * 1.9);
            uv += vec2(wa, wb) * (uAmp * 0.6667);
        }
        vec4 tc = texture2D(uAlbedo, uv);
        if (uCut > 0.5 && tc.a < 0.5) discard;
        base *= tc.rgb;
    }
    vec3 albedo = pow(base, vec3(2.2));
    float rough = clamp(uMat.x, 0.3, 1.0);
    float metal = uMat.y;
    if (uWet > 0.01 && uSoft < 0.5) {   // PBR molhado: albedo escurece, rugosidade cai (especular do ceu), poças nas partes planas do chao
        float pd = 0.5 + 0.5 * sin(vWorld.x * 0.37 + 2.0 * sin(vWorld.z * 0.23)) * sin(vWorld.z * 0.41 + 1.7 * sin(vWorld.x * 0.19));
        float pud = (uGround > 0.5 ? 1.0 : 0.0) * smoothstep(0.55, 0.80, pd) * smoothstep(0.90, 0.98, N.y) * smoothstep(0.35, 0.9, uWet);
        float w = clamp(uWet * (0.55 + 0.45 * N.y), 0.0, 1.0);
        albedo *= 1.0 - 0.42 * w - 0.25 * pud;
        rough = mix(rough, 0.24, w);
        rough = mix(rough, 0.06, pud);
    }
    vec3 F0 = mix(vec3(0.04), albedo, metal);
    vec3 diffC = albedo * (1.0 - metal);

    float ao = vAO, visSun = 1.0, visMoon = 1.0, bounce = 0.0;
    if (uGround > 1.5) {
        ao = 1.0;                                           // montanha distante
    } else if (uGround > 0.5) {
        vec4 lm = texture2D(uLightmap, (vWorld.xz + 200.0) / 400.0);
        ao = lm.r; visSun = lm.g; bounce = lm.b; visMoon = lm.a;
    }
    if (uTerrSh > 0.5) {                                    // relevo bloqueando sol/lua (chao E arvores)
        vec2 tv = terrainVis(vWorld);
        visSun *= tv.x;
        visMoon *= tv.y;
    }

    vec3 col = vec3(0.0);
    if (dot(uSunCol, vec3(1.0)) > 0.002)
        col += shade(normalize(uSunDir), N, V, diffC, F0, rough) * uSunCol * PI * visSun;
    if (dot(uMoonCol, vec3(1.0)) > 0.002)
        col += shade(normalize(uMoonDir), N, V, diffC, F0, rough) * uMoonCol * PI * visMoon;

    if (dot(uFlashCol, vec3(1.0)) > 0.002) {   // lanterna (spot)
        vec3 tl = uFlashPos - vWorld;
        float d = length(tl);
        vec3 Lf = tl / d;
        float att = 1.0 / (1.0 + 0.10 * d + 0.022 * d * d);   // tocha: omni, alcance curto
        float tv = torchVis(vWorld, uFlashPos, N);              // v0.21.10: sombra dinamica da tocha
        col += shade(Lf, N, V, diffC, F0 * 0.25, max(rough, 0.85)) * uFlashCol * PI * att * tv;   // v0.22.0: tocha so difusa (sem brilho de espelho em personagens/arvores)
    }
    if (uSoft > 0.5 && dot(uSunCol, vec3(1.0)) > 0.002) {   // v0.22.2: SSS de folhagem (translucencia por contraluz em ESCALA DE COPA): a luz atravessa a camada de folhas
        vec3 Ls = normalize(uSunDir);                        // e sai tingida de amarelo-esverdeado; espessura ~ oclusao assada (copa densa por dentro = mais luz difusa, menos passagem)
        float back = clamp(dot(V, -Ls), 0.0, 1.0);
        float lobe = pow(back, 2.2) * 0.75 + pow(back, 8.0) * 0.55;            // lobo largo + brilho forte olhando contra o sol
        float thick = mix(0.55, 1.0, 1.0 - ao);
        vec3 leafTint = normalize(diffC + vec3(0.06, 0.05, 0.01)) * vec3(1.18, 1.10, 0.52);
        col += leafTint * diffC.g * 1.5 * uSunCol * PI * lobe * thick * visSun * (0.45 + 0.55 * max(dot(N, -Ls) * 0.5 + 0.5, 0.0));
    }
    {   // v0.21.10: lista de luzes pontuais extras (ate 3 braseiros proximos), acumuladas no mesmo passe, sem sombra
        vec3 pp[3]; vec3 pc[3];
        pp[0] = uPL0; pp[1] = uPL1; pp[2] = uPL2; pc[0] = uPC0; pc[1] = uPC1; pc[2] = uPC2;
        for (int i = 0; i < 3; i++) {
            if (dot(pc[i], vec3(1.0)) < 0.002) continue;
            vec3 tl = pp[i] - vWorld;
            float d = length(tl);
            float att = 1.0 / (1.0 + 0.12 * d + 0.03 * d * d) * (1.0 - smoothstep(14.0, 24.0, d));
            col += shade(tl / d, N, V, diffC, F0 * 0.25, max(rough, 0.85)) * pc[i] * PI * att;
        }
    }

    // Indireta: hemisferio ceu/chao * AO baked + bounce verde das copas + brilho de ceu
    vec3 amb = mix(uAmbGround, uAmbSky, N.y * 0.5 + 0.5);
    col += diffC * amb * ao;
    col += diffC * vec3(0.22, 0.50, 0.18) * (bounce * uBounce);
    float NoV = max(dot(N, V), 0.0);
    vec3 Fa = F0 + (1.0 - F0) * pow(1.0 - NoV, 5.0);
    if (uSoft < 0.5) col += uAmbSky * Fa * (1.0 - rough) * 0.5 * ao;   // brilho de ceu (nao na folhagem)

    col = vec3(1.0) - exp(-col * 1.6);       // tonemap
    col = pow(col, vec3(1.0 / 2.2));         // gamma

    // Nevoa por altura (camada baixa + bruma). O brilho do sol/lua na nevoa vem do pass
    // volumetrico (com sombras do relevo) quando uVolOn = 1; senao, brilho analitico sem sombra.
    float tau = layerDepth(uFog.x, uFog.y, uCamPos.y, vWorld.y, dist)
              + layerDepth(uFog.z, uFog.w, uCamPos.y, vWorld.y, dist);
    // v0.22.5: PERSPECTIVA AEREA: extincao de Mie (cinza, camada baixa + bruma) + Rayleigh por canal (escala ~8 km, o azul some primeiro); a luz espalhada
    // de volta e azulada: montanhas distantes perdem contraste e tendem ao azul
    vec3 tauRGB = vec3(tau) + uRay * layerDepth(1.0, 1.0 / 8000.0, uCamPos.y, vWorld.y, dist);
    vec3 Tc = exp(-tauRGB);
    vec3 fogc = uFogCol * mix(vec3(1.0), vec3(0.74, 0.88, 1.14), clamp(1.0 - exp(-(tauRGB.b - tau)), 0.0, 1.0));
    if (uVolOn < 0.5)
        fogc += (uSunCol * phaseF(dot(-V, uSunDir)) + uMoonCol * phaseF(dot(-V, uMoonDir))) * 0.45;
    gl_FragColor = vec4(fogc * (vec3(1.0) - Tc) + col * Tc, vAlpha);
}
)GLSL";

// ---- v0.22.2: sombras DINAMICAS da tocha dentro da caverna. A caverna continua em luz assada + lanterna do pipeline fixo; este passe redesenha a mesma
// geometria e escurece (alfa sobre preto) a parcela da luz da tocha que o mapa de sombras diz estar ocluida (rocha, itens, NPCs).
const char* kCaveShVS = R"GLSL(#version 120
uniform mat3 uWorldFromEye;
uniform vec3 uCamPos;
varying vec3 vWorld; varying vec3 vN; varying vec3 vCol;
void main() {
    vec4 e = gl_ModelViewMatrix * gl_Vertex;
    vWorld = uCamPos + uWorldFromEye * e.xyz;
    vN = uWorldFromEye * (gl_NormalMatrix * gl_Normal);
    vCol = gl_Color.rgb;
    gl_Position = ftransform();
}
)GLSL";
const char* kCaveShFS = R"GLSL(#version 120
uniform vec3 uTPos; uniform vec3 uTCol; uniform vec3 uAmb; uniform vec3 uCamPos; uniform float uFogD; uniform float uDbg;
varying vec3 vWorld; varying vec3 vN; varying vec3 vCol;
//SHADOWFN
void main() {
    vec3 N = normalize(vN);
    vec3 tl = uTPos - vWorld; float d = length(tl);
    float ndl = max(dot(N, tl / max(d, 0.01)), 0.0);
    float att = 1.0 / (1.0 + 0.10 * d + 0.022 * d * d);
    const vec3 W = vec3(0.30, 0.50, 0.20);
    float t = dot(uTCol * (att * ndl), W);
    float b = dot(vCol * uAmb, W);
    float vis = torchVis(vWorld, uTPos, N);
    float fd = distance(vWorld, uCamPos) * uFogD;
    float a = (1.0 - vis) * t / (t + b + 0.002) * exp(-fd * fd);
    gl_FragColor = uDbg > 0.5 ? vec4(1.0, 0.0, 0.0, (1.0 - vis) * 0.8) : vec4(0.0, 0.0, 0.0, a * 0.92);
}
)GLSL";

// ---- v0.22.2: SOMBRAS NO ESPACO DA TELA (contato): marcha curta no buffer de profundidade, do pixel em direcao a tocha. Pega o que o mapa de sombras
// (768^2, 110 graus) nao resolve: contato de pes, dobras do relevo, frestas entre itens. So no nivel Alto; multiplica o quadro (blend ZERO, SRC_COLOR).
const char* kSssFragSrc = R"GLSL(#version 120
uniform sampler2D uDepth;
uniform vec2  uInvRes;
uniform vec2  uTan;
uniform vec2  uZ;
uniform vec3  uTE;       // tocha no espaco da camera (x direita, y cima, z = -frente)
uniform float uStr;
float lin(float d) { return 2.0 * uZ.x * uZ.y / (uZ.y + uZ.x - (d * 2.0 - 1.0) * (uZ.y - uZ.x)); }
void main() {
    vec2 uv = gl_FragCoord.xy * uInvRes;
    float d0 = texture2D(uDepth, uv).r;
    if (d0 > 0.99999) { gl_FragColor = vec4(1.0); return; }
    float z0 = lin(d0);
    vec2 nd = uv * 2.0 - 1.0;
    vec3 P = vec3(nd.x * uTan.x * z0, nd.y * uTan.y * z0, -z0);
    vec3 dl = uTE - P;
    float dist = length(dl);
    if (dist > 9.0 || dist < 0.7) { gl_FragColor = vec4(1.0); return; }
    float jit = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    float occ = 0.0;
    float stepLen = min(dist, 2.2) / 8.0;
    vec3 dir = dl / dist;
    for (int i = 1; i <= 8; i++) {
        vec3 q = P + dir * (stepLen * (float(i) - 1.0 + jit) + 0.04);
        float zq = -q.z;
        if (zq < uZ.x) break;
        vec2 suv = vec2(q.x / (uTan.x * zq), q.y / (uTan.y * zq)) * 0.5 + 0.5;
        if (suv.x < 0.0 || suv.y < 0.0 || suv.x > 1.0 || suv.y > 1.0) break;
        float zs = lin(texture2D(uDepth, suv).r);
        float dz = zq - zs;             // > 0: a superficie esta na frente do ponto do raio
        if (dz > 0.03 + 0.04 * zq && dz < 0.45) occ = 1.0;
    }
    float att = 1.0 - smoothstep(4.0, 9.0, dist);
    float f = 1.0 - uStr * occ * att;
    gl_FragColor = vec4(f, f, f, 1.0);
}
)GLSL";

// ---- Pass volumetrico (meia resolucao): ray-march camera -> superficie (ou 4,5 km no ceu)
const char* kFullVertSrc = R"GLSL(#version 120
void main() { gl_Position = gl_Vertex; }
)GLSL";

const char* kVolFragSrc = R"GLSL(#version 120
uniform vec3  uCam;
uniform vec3  uFwd;
uniform vec3  uRight;
uniform vec3  uUp;
uniform vec2  uTan;        // tan(fov/2) em x e y
uniform vec2  uInvRes;     // 1 / tamanho do buffer volumetrico
uniform vec2  uZ;          // near, far
uniform vec4  uFog;
uniform float uBaseH;
uniform vec3  uSunDir;
uniform vec3  uMoonDir;
uniform vec3  uSunCol;
uniform vec3  uMoonCol;
uniform vec3  uDomDir;     // luz dominante (sombra de arvores)
uniform float uDomMoon;
uniform float uFrame;
uniform float uHistOn;
uniform float uMaxD;
uniform vec3  uPCam;       // camera do quadro anterior (reprojecao temporal)
uniform vec3  uPFwd;
uniform vec3  uPRight;
uniform vec3  uPUp;
uniform sampler2D uDepth;
uniform sampler2D uLightmap;
uniform sampler2D uCeilA;
uniform sampler2D uCeilB;
uniform sampler2D uHist;
uniform sampler3D uNoise3;     // v0.22.5: ruido 3D (Perlin-Worley / Worley FBM) das nuvens
uniform vec3 uLightn;           // v0.22.5: clarao do relampago (cor x intensidade)
uniform sampler2D uNoise;      // v0.22.2: ruido tileavel 128^2 (R/G/B = 3 oitavas, A = ruido branco)
uniform float uTime;           // segundos (vento)
uniform vec3  uCloudAmb;       // luz do ceu nas nuvens
uniform float uCloudCover;     // 0..1
uniform float uCloudSteps;     // 0 = sem nuvens

const int STEPS = 10;
uniform float uTOn;
uniform vec3  uTPos;
uniform vec3  uTCol;
//SHADOWFN

float phaseV(float c) {
    const float g = 0.6;
    float hg = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * c, 1.5);
    return 0.30 + 0.07 * hg;
}

float density(float y) {
    float r = max(y - uBaseH, -4.0);
    return uFog.x * exp(-uFog.y * r) + uFog.z * exp(-uFog.w * r);
}

// v0.22.2: neblina em manchas que derivam com o vento (modula a camada baixa; 1 leitura do ruido por passo)
float fogPatch(vec3 p) {
    vec2 q = p.xz * 0.0065 + vec2(uTime * 0.0021, uTime * 0.0013);
    float n = texture2D(uNoise, q).g * 0.65 + texture2D(uNoise, q * 2.9 + 0.37).b * 0.35;
    return 0.45 + 1.1 * n;
}

// v0.22.2: NUVENS volumetricas (ray-march numa laje entre 900 e 1500 m). Densidade = ruido de 3 oitavas x perfil vertical; a luz vem da dominante (sol/lua).
const float CLO = 1000.0, CHI = 1280.0;   // v0.22.5: laje fina (era 900-1500): o ruido 2D 'extrudado' vertical borrava as nuvens em riscos radiais (listras azuis) nos raios obliquos
float cloudDens(vec3 p) {
    // mapa de clima 2D (escala ~25 km): modula a cobertura local; forma = Perlin-Worley 3D; erosao = Worley fino 3D
    vec2 wq = p.xz * 0.00004 + vec2(uTime * 0.00012, uTime * 0.00005);
    float cover = clamp(uCloudCover + (texture2D(uNoise, wq).r - 0.5) * 0.75, 0.0, 1.0);
    vec3 q = vec3(p.x * 0.00060 + uTime * 0.0006, p.y * 0.0011, p.z * 0.00060 + uTime * 0.0002);
    vec4 s = texture3D(uNoise3, q);
    float shape = s.r * 0.60 + s.g * 0.40;
    float base = clamp((shape - (1.0 - cover)) * 3.2, 0.0, 1.0);
    vec4 e = texture3D(uNoise3, q * 3.9 + 0.37);
    float erode = e.b * 0.7 + e.a * 0.3;
    float h = (p.y - CLO) / (CHI - CLO);
    float prof = smoothstep(0.0, 0.18, h) * smoothstep(1.0, 0.55, h);
    return clamp(base - (1.0 - base) * erode * 0.45, 0.0, 1.0) * prof;
}
vec4 clouds(vec3 ro, vec3 rd, float jit) {      // rgb premultiplicado, a = opacidade
    if (rd.y < 0.015) return vec4(0.0);
    float t0 = (CLO - ro.y) / rd.y, t1 = (CHI - ro.y) / rd.y;
    float dt = (t1 - t0) / uCloudSteps;
    float T = 1.0; vec3 acc = vec3(0.0);
    vec3 L = normalize(uDomDir);
    float cs = dot(rd, L);
    float hg = (1.0 - 0.36) / pow(1.0 + 0.36 - 1.2 * cs, 1.5);     // g = 0,6 (brilho na borda voltada ao sol)
    float phase = 0.35 + 0.18 * hg;
    vec3 Ldiff = uSunCol + uMoonCol;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= uCloudSteps) break;
        vec3 p = ro + rd * (t0 + dt * (float(i) + jit));
        float d = cloudDens(p);
        if (d < 0.01) continue;
        float ld = cloudDens(p + L * 140.0) + cloudDens(p + L * 420.0) * 0.8;      // profundidade optica ate a luz (2 amostras)
        float tr = exp(-ld * 1.5);
        vec3 lum = Ldiff * (tr * phase * 2.4) + uCloudAmb * (0.75 + 0.25 * (1.0 - d)) + uLightn * (1.2 + 1.5 * d);
        float ext = 1.0 - exp(-d * dt * 0.0125);
        acc += T * ext * lum;
        T *= 1.0 - ext;
        if (T < 0.03) break;
    }
    float fade = smoothstep(0.015, 0.16, rd.y);       // some no horizonte (nevoa)
    return vec4(acc * fade, (1.0 - T) * fade);
}

// Ar iluminado? x = sol, y = lua. Relevo (cascatas A/B) x copas das arvores (cascata 0).
vec2 litAt(vec3 p) {
    float m = max(abs(p.x), abs(p.z));
    vec2 v;
    if (m < 150.0) {
        vec4 a = texture2D(uCeilA, (p.xz + 160.0) / 320.0) * 255.0;
        v = smoothstep(0.0, 1.0, (p.y - a.rg) / 1.5 + 1.0);
        if (m < 78.0) {
            float hr = p.y - uBaseH;
            float open = smoothstep(4.0, 8.0, hr);                 // acima da copa nao ha sombra de arvore
            vec2 g = p.xz - uDomDir.xz * (max(hr, 0.0) / max(uDomDir.y, 0.14));
            vec4 lm = texture2D(uLightmap, (g + 200.0) / 400.0);
            float tv = mix(mix(lm.g, lm.a, uDomMoon), 1.0, open);
            v *= mix(vec2(tv, 1.0), vec2(1.0, tv), uDomMoon);
        }
    } else {
        vec4 b = texture2D(uCeilB, (p.xz + 5120.0) / 10240.0) * 1024.0;
        v = smoothstep(0.0, 1.0, (p.y - b.rg) / 24.0 + 1.0);
    }
    return v;
}

void main() {
    vec2 uv = gl_FragCoord.xy * uInvRes;
    vec2 nd = uv * 2.0 - 1.0;
    vec3 rdU = uFwd + uRight * (nd.x * uTan.x) + uUp * (nd.y * uTan.y);   // componente frontal = 1
    float rl = length(rdU);
    vec3 rd = rdU / rl;

    float dpt = texture2D(uDepth, uv).r;
    float zv = 2.0 * uZ.x * uZ.y / (uZ.y + uZ.x - (dpt * 2.0 - 1.0) * (uZ.y - uZ.x));
    float tEnd = dpt > 0.99999 ? uMaxD : min(zv * rl, uMaxD);

    // jitter por pixel e por quadro: a reprojecao temporal "soma" os quadros (equivale a ~60 passos)
    float jit = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))) + uFrame * 0.61803398);

    float T = 1.0, aS = 0.0, aM = 0.0, aT = 0.0;
    for (int i = 0; i < STEPS; i++) {
        float f0 = float(i) / float(STEPS), f1 = float(i + 1) / float(STEPS);
        float t0 = tEnd * f0 * f0, t1 = tEnd * f1 * f1;       // passos quadraticos: densos perto, largos longe
        vec3 p = uCam + rd * mix(t0, t1, jit);
        float tau = density(p.y) * fogPatch(p) * (t1 - t0);
        float w = T * (1.0 - exp(-tau));                       // luz espalhada neste trecho (soma = 1 - T)
        vec2 v = litAt(p);
        aS += w * v.x;
        aM += w * v.y;
        if (uTOn > 0.5) {   // v0.21.10: luz volumetrica da tocha: espalhamento ao longo do raio, atenuado e ocluido pelo mapa de sombras
            vec3 dl = p - uTPos;
            float dd = length(dl);
            if (dd < 14.0) {
                float att = (1.0 / (1.0 + 0.30 * dd + 0.18 * dd * dd)) * (1.0 - smoothstep(6.0, 14.0, dd));
                float cs = dot(-rd, dl / max(dd, 0.05));
                float hg = (1.0 - 0.16) / pow(1.0 + 0.16 - 0.8 * cs, 1.5);
                float wT = T * (1.0 - exp(-(tau + 0.012 * (t1 - t0))));
                aT += wT * att * torchVis(p, uTPos, vec3(0.0)) * (0.30 + 0.12 * hg);
            }
        }
        T *= exp(-tau);
    }
    vec3 glow = (uSunCol * (phaseV(dot(rd, uSunDir)) * aS) + uMoonCol * (phaseV(dot(rd, uMoonDir)) * aM)) * 0.45 + uLightn * (1.0 - T) * 0.7;   // v0.22.5: o clarao se espalha na nevoa volumetrica
    if (uTOn > 0.5) glow += uTCol * (aT * 0.9);
    float curA = 0.0;
    if (dpt > 0.99999 && uCloudSteps > 0.5) {                  // ceu: nuvens por ray-march (premultiplicadas)
        vec4 cl = clouds(uCam, rd, jit);
        glow += cl.rgb * 0.9;
        curA = cl.a;
    }
    vec3 cur = sqrt(clamp(glow, 0.0, 1.0));                    // guarda em gamma 2 (8 bits sao poucos no escuro)

    // reprojecao temporal: onde este ponto estava no quadro anterior?
    float tRe = min(tEnd, 300.0);
    vec3 pv = uCam + rd * tRe - uPCam;
    float ze = dot(pv, uPFwd);
    float zs = max(ze, 0.01);
    vec2 uvp = vec2(dot(pv, uPRight) / (zs * uTan.x), dot(pv, uPUp) / (zs * uTan.y)) * 0.5 + 0.5;
    float ok = uHistOn * step(0.01, ze) * step(0.0, min(uvp.x, uvp.y)) * step(max(uvp.x, uvp.y), 1.0);
    vec4 hist4 = texture2D(uHist, clamp(uvp, 0.0, 1.0));
    vec3 hist = hist4.rgb;
    float diff = max(max(max(abs(hist.r - cur.r), abs(hist.g - cur.g)), abs(hist.b - cur.b)), abs(hist4.a - curA));
    float thr = dpt > 0.99999 ? 0.30 : 0.10;                           // ceu: o ruido das nuvens varia mais entre quadros
    float a = ok * 0.88 * (1.0 - smoothstep(thr, thr + 0.25, diff));   // historico divergente => descarta
    gl_FragColor = vec4(mix(cur, hist, a), mix(curA, hist4.a, a));
}
)GLSL";

// ---- Composicao: sobe o buffer de meia resolucao (filtro bilinear) e soma ao quadro
const char* kCompFragSrc = R"GLSL(#version 120
uniform sampler2D uVol;
uniform vec2 uInvRes;      // 1 / tamanho da tela
void main() {
    vec4 v4 = texture2D(uVol, gl_FragCoord.xy * uInvRes);
    vec3 v = v4.rgb;
    v *= v;
    float n = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    v += (n - 0.5) / 255.0;                                    // dithering: sem faixas nos degrades escuros
    gl_FragColor = vec4(max(v, 0.0), v4.a);                    // alfa = opacidade das nuvens (premultiplicado)
}
)GLSL";

template <class F>
bool loadFn(F& f, const char* name) {
    f = reinterpret_cast<F>(SDL_GL_GetProcAddress(name));
    return f != nullptr;
}

GLuint compileShader(GLenum type, const char* src) {
    GLuint s = gx.CreateShader(type);
    gx.ShaderSource(s, 1, &src, nullptr);
    gx.CompileShader(s);
    GLint ok = 0;
    gx.GetShaderiv(s, 0x8B81 /*COMPILE_STATUS*/, &ok);
    if (!ok) {
        char log[1024] = {0};
        gx.GetShaderInfoLog(s, sizeof log, nullptr, log);
        std::fprintf(stderr, "Erro no shader:\n%s\n", log);
        return 0;
    }
    return s;
}

GLuint buildProgram(const char* vsSrc, const char* fsSrc) {
    GLuint vs = compileShader(0x8B31 /*VERTEX_SHADER*/, vsSrc);
    GLuint fs = compileShader(0x8B30 /*FRAGMENT_SHADER*/, fsSrc);
    if (!vs || !fs) return 0;
    GLuint p = gx.CreateProgram();
    gx.AttachShader(p, vs);
    gx.AttachShader(p, fs);
    gx.LinkProgram(p);
    GLint linked = 0;
    gx.GetProgramiv(p, 0x8B82 /*LINK_STATUS*/, &linked);
    if (!linked) {
        char log[1024] = {0};
        gx.GetProgramInfoLog(p, sizeof log, nullptr, log);
        std::fprintf(stderr, "Erro ao linkar shader:\n%s\n", log);
        return 0;
    }
    return p;
}

bool initShaders() {
    bool ok = true;
    if (!loadFn(gx.TexImage3D, "glTexImage3D")) gx.TexImage3D = nullptr;
    ok &= loadFn(gx.CreateShader, "glCreateShader");
    ok &= loadFn(gx.ShaderSource, "glShaderSource");
    ok &= loadFn(gx.CompileShader, "glCompileShader");
    ok &= loadFn(gx.GetShaderiv, "glGetShaderiv");
    ok &= loadFn(gx.GetShaderInfoLog, "glGetShaderInfoLog");
    ok &= loadFn(gx.CreateProgram, "glCreateProgram");
    ok &= loadFn(gx.AttachShader, "glAttachShader");
    ok &= loadFn(gx.LinkProgram, "glLinkProgram");
    ok &= loadFn(gx.GetProgramiv, "glGetProgramiv");
    ok &= loadFn(gx.GetProgramInfoLog, "glGetProgramInfoLog");
    ok &= loadFn(gx.UseProgram, "glUseProgram");
    ok &= loadFn(gx.GetUniformLocation, "glGetUniformLocation");
    ok &= loadFn(gx.Uniform1i, "glUniform1i");
    ok &= loadFn(gx.Uniform1f, "glUniform1f");
    ok &= loadFn(gx.Uniform2f, "glUniform2f");
    ok &= loadFn(gx.Uniform3f, "glUniform3f");
    ok &= loadFn(gx.Uniform4f, "glUniform4f");
    ok &= loadFn(gx.UniformMatrix3fv, "glUniformMatrix3fv");
    ok &= loadFn(gx.ActiveTexture, "glActiveTexture");
    ok &= loadFn(gMultiTexCoord2f, "glMultiTexCoord2f");
    if (!ok) return false;

    gProg = buildProgram(kVertSrc, withShadow(kFragSrc).c_str());
    if (!gProg) return false;
    auto L = [](const char* n) { return gx.GetUniformLocation(gProg, n); };
    gU.camPos = L("uCamPos");       gU.sunDir = L("uSunDir");     gU.moonDir = L("uMoonDir");
    gU.sunCol = L("uSunCol");       gU.moonCol = L("uMoonCol");   gU.ambSky = L("uAmbSky");
    gU.ambGround = L("uAmbGround"); gU.fogCol = L("uFogCol"); gU.ray = L("uRay");     gU.fog = L("uFog");
    gU.baseH = L("uBaseH");         gU.volOn = L("uVolOn");       gU.terrSh = L("uTerrSh");
    gU.flashPos = L("uFlashPos");   gU.flashDir = L("uFlashDir"); gU.flashCol = L("uFlashCol");
    gU.mat = L("uMat");             gU.ground = L("uGround");     gU.bounce = L("uBounce");
    gU.worldFromEye = L("uWorldFromEye");
    gU.texOn = L("uTexOn"); gU.cut = L("uCut"); gU.soft = L("uSoft"); gU.liquid = L("uLiquid"); gU.amp = L("uAmp"); gU.time = L("uTime"); gU.dith = L("uDith"); gU.wet = L("uWet");
    gx.UseProgram(gProg);
    gx.Uniform1i(L("uLightmap"), 0);
    gx.Uniform1i(L("uCeilA"), 1);
    gx.Uniform1i(L("uCeilB"), 2);
    gx.Uniform1i(L("uAlbedo"), 3);
    gx.Uniform1i(L("uShadow"), 5);
    gU2.shOn = L("uShOn"); gU2.lR = L("uLR"); gU2.lU = L("uLU"); gU2.lF = L("uLF"); gU2.lTan = L("uLTan"); gU2.lNF = L("uLNF"); gU2.shTexel = L("uShTexel");
    gU2.pl[0] = L("uPL0"); gU2.pl[1] = L("uPL1"); gU2.pl[2] = L("uPL2"); gU2.pc[0] = L("uPC0"); gU2.pc[1] = L("uPC1"); gU2.pc[2] = L("uPC2");
    gx.Uniform1f(gU.texOn, 0.0f);
    gx.UseProgram(0);
    return true;
}

// ---- Recursos do pass volumetrico: textura de profundidade (copia do quadro) + 2 texturas
// de meia resolucao (atual / historico) e um FBO.
struct VolRes {
    GLuint fbo = 0, depth = 0, tex[2] = {0, 0};
    int w = 0, h = 0, hw = 0, hh = 0, cur = 0;
    bool histValid = false;
} gVol;

// v0.21.10: mapa de sombras da tocha (FBO so com profundidade)
GLuint gProgCaveSh = 0, gProgSss = 0, gNoiseTex = 0, gNoise3Tex = 0;
float gCloudCover = 0.62f, gCloudSteps = 8.0f;   // v0.22.2: nuvens (passos do ray-march no Alto)
struct ShadowRes { GLuint fbo = 0, tex = 0; int size = 768; bool ok = false, on = false; float pos[3] = {0, 0, 0}, right[3] = {1, 0, 0}, up[3] = {0, 1, 0}, fwd[3] = {0, 0, -1}; float tan = 1.43f, nearZ = 0.25f, farZ = 24.0f; } gSh;

bool initShadow() {
    glGenTextures(1, &gSh.tex);
    glBindTexture(GL_TEXTURE_2D, gSh.tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, gSh.size, gSh.size, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    gx.GenFramebuffers(1, &gSh.fbo);
    gx.BindFramebuffer(0x8D40, gSh.fbo);
    gx.FramebufferTexture2D(0x8D40, 0x8D00 /*DEPTH_ATTACHMENT*/, GL_TEXTURE_2D, gSh.tex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    const bool ok = gx.CheckFramebufferStatus(0x8D40) == 0x8CD5;
    gx.BindFramebuffer(0x8D40, 0);
    gSh.ok = ok && gSh.fbo != 0;
    return gSh.ok;
}

bool initVolumetric() {
    bool ok = true;
    if (!loadFn(gx.GenFramebuffers, "glGenFramebuffersEXT")) ok &= loadFn(gx.GenFramebuffers, "glGenFramebuffers");
    if (!loadFn(gx.BindFramebuffer, "glBindFramebufferEXT")) ok &= loadFn(gx.BindFramebuffer, "glBindFramebuffer");
    if (!loadFn(gx.FramebufferTexture2D, "glFramebufferTexture2DEXT")) ok &= loadFn(gx.FramebufferTexture2D, "glFramebufferTexture2D");
    if (!loadFn(gx.CheckFramebufferStatus, "glCheckFramebufferStatusEXT")) ok &= loadFn(gx.CheckFramebufferStatus, "glCheckFramebufferStatus");
    if (!ok) return false;
    {
        std::string volSrc = withShadow(kVolFragSrc);
#ifdef __ANDROID__
        // v0.22.5-android: celular: 6 passos de ray-march na luz volumetrica (no PC sao 10; a reprojecao temporal esconde a diferenca)
        const std::string k10 = "const int STEPS = 10;";
        const size_t at = volSrc.find(k10);
        if (at != std::string::npos) volSrc.replace(at, k10.size(), "const int STEPS = 6;");
#endif
        gProgVol = buildProgram(kFullVertSrc, volSrc.c_str());
    }
    gProgComp = buildProgram(kFullVertSrc, kCompFragSrc);
    if (!gProgVol || !gProgComp) return false;
    {   // v0.22.2: ruido tileavel 128^2 (value noise em 3 escalas + branco) para nuvens e neblina
        const int N = 128;
        std::vector<uint8_t> px(size_t(N) * N * 4);
        auto lat = [&](int oct, int x, int y, int period) {
            x = ((x % period) + period) % period; y = ((y % period) + period) % period;
            uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(oct) * 2246822519u + 0x9E3779B9u;
            h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
            return float(h & 0xFFFFu) / 65535.0f;
        };
        auto vn = [&](int oct, float u, float v, int period) {
            const float fx = u * float(period), fy = v * float(period);
            const int ix = int(std::floor(fx)), iy = int(std::floor(fy));
            float tx = fx - float(ix), ty = fy - float(iy);
            tx = tx * tx * (3.0f - 2.0f * tx); ty = ty * ty * (3.0f - 2.0f * ty);
            const float a = lat(oct, ix, iy, period), b = lat(oct, ix + 1, iy, period), c = lat(oct, ix, iy + 1, period), d = lat(oct, ix + 1, iy + 1, period);
            return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
        };
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                const float u = float(x) / float(N), v = float(y) / float(N);
                float chan[3];
                for (int o = 0; o < 3; ++o) {   // cada canal = fbm de 4 oitavas (periodos inteiros: sem emenda)
                    float f = 0.0f, amp = 0.5f, sum = 0.0f; int per = 4 << o;
                    for (int k = 0; k < 4; ++k) { f += amp * vn(o * 4 + k, u, v, per); sum += amp; amp *= 0.5f; per *= 2; }
                    chan[o] = f / sum;
                }
                uint8_t* q = &px[(size_t(y) * N + size_t(x)) * 4];
                for (int o = 0; o < 3; ++o) q[o] = uint8_t(std::fmin(255.0f, std::fmax(0.0f, (chan[o] - 0.5f) * 1.9f + 0.5f) * 255.0f));
                q[3] = uint8_t(lat(99, x, y, N) * 255.0f);
            }
        glGenTextures(1, &gNoiseTex);
        glBindTexture(GL_TEXTURE_2D, gNoiseTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    }
    if (gx.TexImage3D) {   // v0.22.5: ruido 3D tileavel 32^3 para as nuvens: R = Perlin-Worley, G = Worley FBM, B/A = Worley fino / Perlin fino
        const int N = 32;
        std::vector<uint8_t> px(size_t(N) * N * N * 4);
        auto hs = [](int x, int y, int z, int per, uint32_t sd) {
            x = ((x % per) + per) % per; y = ((y % per) + per) % per; z = ((z % per) + per) % per;
            uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 3266489917u + sd * 2246822519u + 0x9E3779B9u;
            h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
            return h;
        };
        auto fr = [](uint32_t h, int k) { return float((h >> (k * 8)) & 0xFFu) / 255.0f; };
        auto worley = [&](float u, float v, float w, int per, uint32_t sd) {   // 1 - distancia ao ponto de feature mais proximo (celulas periodicas)
            const float fx = u * float(per), fy = v * float(per), fz = w * float(per);
            const int ix = int(std::floor(fx)), iy = int(std::floor(fy)), iz = int(std::floor(fz));
            float best = 9.0f;
            for (int dz = -1; dz <= 1; ++dz) for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                const uint32_t h = hs(ix + dx, iy + dy, iz + dz, per, sd);
                const float ex = float(ix + dx) + fr(h, 0) - fx, ey = float(iy + dy) + fr(h, 1) - fy, ez = float(iz + dz) + fr(h, 2) - fz;
                best = std::fmin(best, ex * ex + ey * ey + ez * ez);
            }
            return 1.0f - std::fmin(1.0f, std::sqrt(best));
        };
        auto perlinV = [&](float u, float v, float w, int per, uint32_t sd) {   // value noise trilinear suave
            const float fx = u * float(per), fy = v * float(per), fz = w * float(per);
            const int ix = int(std::floor(fx)), iy = int(std::floor(fy)), iz = int(std::floor(fz));
            float tx = fx - float(ix), ty = fy - float(iy), tz = fz - float(iz);
            tx = tx * tx * (3.0f - 2.0f * tx); ty = ty * ty * (3.0f - 2.0f * ty); tz = tz * tz * (3.0f - 2.0f * tz);
            float c[2][2][2];
            for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) for (int d = 0; d < 2; ++d) c[a][b][d] = fr(hs(ix + d, iy + b, iz + a, per, sd), 0);
            auto L = [](float a, float b, float t) { return a + (b - a) * t; };
            return L(L(L(c[0][0][0], c[0][0][1], tx), L(c[0][1][0], c[0][1][1], tx), ty), L(L(c[1][0][0], c[1][0][1], tx), L(c[1][1][0], c[1][1][1], tx), ty), tz);
        };
        for (int z = 0; z < N; ++z) for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
            const float u = float(x) / float(N), v = float(y) / float(N), w = float(z) / float(N);
            const float pf = 0.55f * perlinV(u, v, w, 2, 1u) + 0.30f * perlinV(u, v, w, 4, 2u) + 0.15f * perlinV(u, v, w, 8, 3u);
            const float w1 = worley(u, v, w, 4, 11u), w2 = worley(u, v, w, 8, 12u), w3 = worley(u, v, w, 16, 13u);
            const float wf = 0.625f * w1 + 0.25f * w2 + 0.125f * w3;
            const float pw = std::fmax(0.0f, std::fmin(1.0f, (pf - (1.0f - wf)) / std::fmax(0.01f, wf) * 0.5f + 0.55f));   // Perlin-Worley: o Perlin "remapeado" pelo Worley
            const float fineW = 0.6f * w2 + 0.4f * w3;
            uint8_t* q = &px[(size_t(z) * N * N + size_t(y) * N + size_t(x)) * 4];
            q[0] = uint8_t(255.0f * pw); q[1] = uint8_t(255.0f * wf); q[2] = uint8_t(255.0f * fineW); q[3] = uint8_t(255.0f * pf);
        }
        glGenTextures(1, &gNoise3Tex);
        glBindTexture(0x806F, gNoise3Tex);   // GL_TEXTURE_3D
        glTexParameteri(0x806F, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(0x806F, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(0x806F, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(0x806F, GL_TEXTURE_WRAP_T, GL_REPEAT); glTexParameteri(0x806F, 0x8072, GL_REPEAT);
        gx.TexImage3D(0x806F, 0, GL_RGBA, N, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        glBindTexture(0x806F, 0);
    }
    gx.UseProgram(gProgVol);
    gx.Uniform1i(gx.GetUniformLocation(gProgVol, "uNoise3"), 7);
    gx.Uniform1i(gx.GetUniformLocation(gProgVol, "uNoise"), 6);
    gx.Uniform1i(gx.GetUniformLocation(gProgVol, "uLightmap"), 0);
    gx.Uniform1i(gx.GetUniformLocation(gProgVol, "uCeilA"), 1);
    gx.Uniform1i(gx.GetUniformLocation(gProgVol, "uCeilB"), 2);
    gx.Uniform1i(gx.GetUniformLocation(gProgVol, "uDepth"), 3);
    gx.Uniform1i(gx.GetUniformLocation(gProgVol, "uHist"), 4);
    gx.Uniform1i(gx.GetUniformLocation(gProgVol, "uShadow"), 5);
    gx.UseProgram(gProgComp);
    gx.Uniform1i(gx.GetUniformLocation(gProgComp, "uVol"), 4);
    gx.UseProgram(0);
    gx.GenFramebuffers(1, &gVol.fbo);
    initShadow();
    if (gSh.ok) gProgCaveSh = buildProgram(kCaveShVS, withShadow(kCaveShFS).c_str());   // v0.22.2: sombras da tocha na caverna
    gProgSss = buildProgram(kFullVertSrc, kSssFragSrc);
    if (gProgSss) { gx.UseProgram(gProgSss); gx.Uniform1i(gx.GetUniformLocation(gProgSss, "uDepth"), 3); gx.UseProgram(0); }
    if (gProgCaveSh) { gx.UseProgram(gProgCaveSh); gx.Uniform1i(gx.GetUniformLocation(gProgCaveSh, "uShadow"), 5); gx.UseProgram(0); }
    return gVol.fbo != 0;
}

// (Re)cria os buffers quando o tamanho da janela muda. Meia resolucao = 1/4 dos pixels.
void ensureVolBuffers(int w, int h) {
    if (gVol.w == w && gVol.h == h && gVol.depth) return;
    const unsigned kClamp = 0x812F;
    if (!gVol.depth) {
        glGenTextures(1, &gVol.depth);
        glGenTextures(2, gVol.tex);
    }
    gVol.w = w; gVol.h = h;
    gVol.hw = std::max(1, (w + 1) / 2);
    gVol.hh = std::max(1, (h + 1) / 2);
    auto setup = [&](GLuint t, GLint filter) {
        glBindTexture(GL_TEXTURE_2D, t);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kClamp);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kClamp);
    };
    setup(gVol.depth, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, w, h, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    for (int i = 0; i < 2; ++i) {
        setup(gVol.tex[i], GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, gVol.hw, gVol.hh, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    }
    gVol.cur = 0;
    gVol.histValid = false;
}

// Cor de vertice das arvores: com textura a cor vem do PNG (branco; a copa varia so o brilho por arvore).
void barkColor() {
    if (gTexOn && gTexBark >= 0) glColor3f(1.0f, 1.0f, 1.0f);
    else glColor3f(0.30f, 0.18f, 0.08f);
}

// ------------------------------------------------------------------- camera
struct Camera {
    float pos[3], right[3], up[3], back[3], fwd[3];
};

Camera makeCamera(float px, float py, float pz, float yawDeg, float pitchDeg) {
    float y = yawDeg * kDeg2Rad, p = pitchDeg * kDeg2Rad;
    float sy = std::sin(y), cy = std::cos(y), sp = std::sin(p), cp = std::cos(p);
    Camera c{};
    c.pos[0] = px; c.pos[1] = py; c.pos[2] = pz;
    c.right[0] = cy;      c.right[1] = 0.0f;  c.right[2] = -sy;
    c.up[0]    = sp * sy; c.up[1]    = cp;    c.up[2]    = sp * cy;
    c.back[0]  = sy * cp; c.back[1]  = -sp;   c.back[2]  = cy * cp;
    for (int i = 0; i < 3; ++i) c.fwd[i] = -c.back[i];
    return c;
}

// ------------------------------------------------------------------- render
void setupGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glHint(GL_FOG_HINT, GL_FASTEST);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    const GLfloat zero[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    const GLenum lights[3] = {GL_LIGHT0, GL_LIGHT1, GL_LIGHT2};
    for (GLenum l : lights) {
        glLightfv(l, GL_AMBIENT, zero);
        glLightfv(l, GL_SPECULAR, zero);
    }
    glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, 180.0f);   // v0.19.0: a tocha ilumina em todas as direcoes (antes: feixe da lanterna, 30 graus)
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.10f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.022f);
}

float gTanY = 0.0f, gTanX = 0.0f;  // tan(fov/2): o pass volumetrico reconstroi os raios com eles

void setProjection(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const float fovY = 70.0f * kDeg2Rad;
    gTanY = std::tan(fovY * 0.5f);
    gTanX = gTanY * (float(w) / float(h > 0 ? h : 1));
    glFrustum(-kZNear * gTanX, kZNear * gTanX, -kZNear * gTanY, kZNear * gTanY, kZNear, kZFar);
    glMatrixMode(GL_MODELVIEW);
}

void setLightEnabled(GLenum light, bool on) {
    if (on) glEnable(light); else glDisable(light);
}

// --- ceu: cupula com gradiente + disco do sol e da lua (todos os niveis)
void skyColorDir(const Env& e, const float d[3], float glow, float out[3]) {
    float ps = 0.0f, pm = 0.0f;
    if (glow > 0.0f) {
        ps = phaseCPU(d[0] * e.sunDir[0] + d[1] * e.sunDir[1] + d[2] * e.sunDir[2]);
        pm = phaseCPU(d[0] * e.moonDir[0] + d[1] * e.moonDir[1] + d[2] * e.moonDir[2]);
    }
    float t = std::pow(clamp01(d[1]), 0.45f);
    for (int c = 0; c < 3; ++c) {
        float fogc = e.sky[c] + (e.sun[c] * ps + e.moon[c] * pm) * 0.45f * glow;
        out[c] = lerp(fogc, e.zenith[c], t);
    }
}

void drawDisc(const float dir[3], float radius, const float col[3],
              float aCenter, float aEdge, float scale) {
    const float dist = 58.0f;
    float up0[3] = {0.0f, 1.0f, 0.0f};
    if (std::fabs(dir[1]) > 0.98f) { up0[0] = 1.0f; up0[1] = 0.0f; }
    float r[3] = {up0[1] * dir[2] - up0[2] * dir[1],
                  up0[2] * dir[0] - up0[0] * dir[2],
                  up0[0] * dir[1] - up0[1] * dir[0]};
    float rl = std::sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
    for (float& v : r) v /= rl;
    float u[3] = {dir[1] * r[2] - dir[2] * r[1],
                  dir[2] * r[0] - dir[0] * r[2],
                  dir[0] * r[1] - dir[1] * r[0]};
    const int N = 28;
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(col[0], col[1], col[2], aCenter);
    glVertex3f(dir[0] * dist, dir[1] * dist, dir[2] * dist);
    for (int i = 0; i <= N; ++i) {
        float a = 2.0f * kPi * i / N, c = std::cos(a), s = std::sin(a);
        float rr = radius * scale;
        glColor4f(col[0], col[1], col[2], aEdge);
        glVertex3f(dir[0] * dist + (r[0] * c + u[0] * s) * rr,
                   dir[1] * dist + (r[1] * c + u[1] * s) * rr,
                   dir[2] * dist + (r[2] * c + u[2] * s) * rr);
    }
    glEnd();
}

// Estrelas: catalogo extraido da foto (stars_tex.h), desenhado como pontos aditivos; so a cor/alfa muda por quadro.
struct StarField {
    std::vector<float> pos, col;   // 3 e 4 floats por estrela; as brilhantes (b >= 70) vem primeiro
    int nBright = 0, n = 0;
    float lastVis = -1.0f;
    void build() {
        constexpr float kR = 55.0f;
        for (int pass = 0; pass < 2; ++pass) {
            for (const StarRec& s : kStars) {
                if ((s.b >= 70) != (pass == 0)) continue;
                const float az = float(s.x) / 65535.0f * 2.0f * kPi;
                const float el = (kStarElTop - kStarElSpan * float(s.y) / 65535.0f) * kDeg2Rad;
                pos.insert(pos.end(), {std::cos(el) * std::cos(az) * kR, std::sin(el) * kR, std::cos(el) * std::sin(az) * kR});
                col.insert(col.end(), {float(s.r) / 255.0f, float(s.g) / 255.0f, float(s.bl) / 255.0f,
                                       clamp01(0.30f + 0.70f * float(s.b) / 130.0f)});
            }
            if (pass == 0) nBright = int(pos.size() / 3);
        }
        n = int(pos.size() / 3);
        base = col;
    }
    void draw(float vis, float angDeg) {
        if (n == 0) build();
        if (std::fabs(vis - lastVis) > 0.004f) {   // recalcula o alfa so quando a visibilidade muda
            for (int i = 0; i < n; ++i) col[size_t(i) * 4 + 3] = base[size_t(i) * 4 + 3] * vis;
            lastVis = vis;
        }
        glPushMatrix();
        glRotatef(angDeg, 0.0f, 0.0f, 1.0f);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);
        glVertexPointer(3, GL_FLOAT, 0, pos.data());
        glColorPointer(4, GL_FLOAT, 0, col.data());
        glPointSize(2.2f);
        glDrawArrays(GL_POINTS, 0, nBright);
        glPointSize(1.2f);
        glDrawArrays(GL_POINTS, nBright, n - nBright);
        glDisableClientState(GL_COLOR_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
        glPopMatrix();
    }
private:
    std::vector<float> base;
};
StarField gStars;

void drawSky(const Env& e, float yaw, float pitch, float glow) {
    glLoadIdentity();
    glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_BLEND);

    const int R = 9, N = 24;
    const float elevDeg[R] = {-12.0f, 0.0f, 6.0f, 14.0f, 25.0f, 40.0f, 58.0f, 75.0f, 90.0f};
    float dirs[R][N + 1][3], cols[R][N + 1][3];
    for (int r = 0; r < R; ++r) {
        float el = elevDeg[r] * kDeg2Rad;
        for (int i = 0; i <= N; ++i) {
            float a = 2.0f * kPi * i / N;
            dirs[r][i][0] = std::cos(el) * std::cos(a);
            dirs[r][i][1] = std::sin(el);
            dirs[r][i][2] = std::cos(el) * std::sin(a);
            skyColorDir(e, dirs[r][i], glow, cols[r][i]);
        }
    }
    const float rad = 60.0f;
    for (int r = 0; r + 1 < R; ++r) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= N; ++i) {
            for (int k = 0; k < 2; ++k) {
                const float* d = dirs[r + k][i];
                const float* c = cols[r + k][i];
                glColor3f(c[0], c[1], c[2]);
                glVertex3f(d[0] * rad, d[1] * rad, d[2] * rad);
            }
        }
        glEnd();
    }

    if (e.starVis > 0.01f) gStars.draw(e.starVis, e.starAng);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    if (e.sunVis > 0.01f) {  // sol: halo + nucleo
        float dir[3] = {e.sunDir[0], e.sunDir[1], e.sunDir[2]};
        drawDisc(dir, 3.2f, e.sunDisc, 0.45f * e.sunVis, 0.0f, 5.0f);
        drawDisc(dir, 3.2f, e.sunDisc, e.sunVis, e.sunVis, 1.0f);
    }
    if (e.moonVis > 0.01f) {  // lua: halo suave + disco palido
        const float moonCol[3] = {0.80f, 0.88f, 1.00f};
        float dir[3] = {e.moonDir[0], e.moonDir[1], e.moonDir[2]};
        drawDisc(dir, 2.4f, moonCol, 0.22f * e.moonVis, 0.0f, 3.5f);
        drawDisc(dir, 2.4f, moonCol, 0.95f * e.moonVis, 0.95f * e.moonVis, 1.0f);
    }
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}


// --- cena, caminho fixo (nivel Baixo)
// ---------------------------------------------------------------- View Frustum Culling (v0.18)
// 6 planos (esq., dir., baixo, cima, perto, longe) tirados da camera e do campo de visao atual (gTanX/gTanY). Normais para DENTRO:
// ponto dentro <=> n.p + d >= 0. Esferas (arvores, plantas) e caixas (pedacos do chao e da caverna) fora do volume nao sao enviadas a GPU.
// Custo: 6 produtos escalares por objeto; economiza chamadas de desenho e triangulos fora da tela (metade do mundo, em media).
struct Frustum {
    float n[6][3] = {};
    float d[6] = {};
    bool valid = false;
};
Frustum gFrustum;
bool farBlockVisible(float cx, float cy, float cz, float r) {
    if (!gFrustum.valid) return true;
    for (int k = 0; k < 6; ++k)
        if (gFrustum.n[k][0] * cx + gFrustum.n[k][1] * cy + gFrustum.n[k][2] * cz + gFrustum.d[k] < -r) return false;
    return true;
}

void setFrustum(const Camera& cam) {
    auto plane = [&](int k, const float* a, const float* b, float ta) {   // n = a * s + b * ta (normalizado)
        float v[3] = {a[0] + b[0] * ta, a[1] + b[1] * ta, a[2] + b[2] * ta};
        const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        for (int i = 0; i < 3; ++i) gFrustum.n[k][i] = v[i] / l;
        gFrustum.d[k] = -(gFrustum.n[k][0] * cam.pos[0] + gFrustum.n[k][1] * cam.pos[1] + gFrustum.n[k][2] * cam.pos[2]);
    };
    const float mr[3] = {-cam.right[0], -cam.right[1], -cam.right[2]}, mu[3] = {-cam.up[0], -cam.up[1], -cam.up[2]};
    plane(0, cam.right, cam.fwd, gTanX);   // esquerda:  x + z*tanX >= 0
    plane(1, mr, cam.fwd, gTanX);          // direita
    plane(2, cam.up, cam.fwd, gTanY);      // baixo
    plane(3, mu, cam.fwd, gTanY);          // cima
    for (int i = 0; i < 3; ++i) { gFrustum.n[4][i] = cam.fwd[i]; gFrustum.n[5][i] = -cam.fwd[i]; }
    gFrustum.d[4] = -(cam.fwd[0] * cam.pos[0] + cam.fwd[1] * cam.pos[1] + cam.fwd[2] * cam.pos[2]) - kZNear;
    gFrustum.d[5] = (cam.fwd[0] * cam.pos[0] + cam.fwd[1] * cam.pos[1] + cam.fwd[2] * cam.pos[2]) + kZFar;
    gFrustum.valid = true;
}
inline bool frustumSphere(float x, float y, float z, float r) {
    if (!gFrustum.valid) return true;
    for (int k = 0; k < 6; ++k)
        if (gFrustum.n[k][0] * x + gFrustum.n[k][1] * y + gFrustum.n[k][2] * z + gFrustum.d[k] < -r) return false;
    return true;
}
inline bool frustumBox(const float* lo, const float* hi) {
    if (!gFrustum.valid) return true;
    for (int k = 0; k < 6; ++k) {
        const float* n = gFrustum.n[k];
        const float px = n[0] >= 0.0f ? hi[0] : lo[0], py = n[1] >= 0.0f ? hi[1] : lo[1], pz = n[2] >= 0.0f ? hi[2] : lo[2];
        if (n[0] * px + n[1] * py + n[2] * pz + gFrustum.d[k] < 0.0f) return false;
    }
    return true;
}
int gCullTrees = 0, gCullTotal = 0;   // estatistica (arvores fora do campo de visao no ultimo quadro)

void collectVisible(const Env& env, const Camera& cam, std::vector<int>& vis) {
    vis.clear();
    gLodX = cam.pos[0]; gLodZ = cam.pos[2];
    if (gTGStart.empty()) return;
    const float maxD2 = env.viewDist * env.viewDist;
    int inRange = 0;
    const float rr = env.viewDist + 12.0f;
    const int x0 = tgCell(cam.pos[0] - rr), x1 = tgCell(cam.pos[0] + rr), z0 = tgCell(cam.pos[2] - rr), z1 = tgCell(cam.pos[2] + rr);
    for (int cz = z0; cz <= z1; ++cz)   // v0.21.6: so as celulas da grade ao redor da camera (o resto do mapa nem e visitado)
        for (int cx = x0; cx <= x1; ++cx)
            for (int k = gTGStart[size_t(cz) * kTGN + size_t(cx)]; k < gTGStart[size_t(cz) * kTGN + size_t(cx) + 1]; ++k) {
                const int i = gTGIdx[size_t(k)];
                const Tree& t = gTrees[size_t(i)];
                float dx = t.x - cam.pos[0], dz = t.z - cam.pos[2];
                if (dx * dx + dz * dz > maxD2) continue;
                ++inRange;
                const float hh = 0.5f * (t.crownBase + t.crownH);
                if (!frustumSphere(t.x, t.y + hh, t.z, std::sqrt(t.crownR * t.crownR + hh * hh) + 0.3f)) continue;   // fora do campo de visao
                vis.push_back(i);
            }
    gCullTrees = inRange - int(vis.size());
    gCullTotal = inRange;
}

// Liga a textura (id ja resolvido; -1 = nenhuma). shader: caminho PBR (unidade 3) ou pipeline fixo (unidade 0).
void useTex(int id, bool shader, bool force = false) {
    if ((!gTexOn && !force) || id < 0 || id >= gTex.size()) {
        if (shader) gx.Uniform1f(gU.texOn, 0.0f); else { glDisable(GL_TEXTURE_2D); glDisable(GL_ALPHA_TEST); }
        return;
    }
    if (!shader) { glEnable(GL_TEXTURE_2D); gTexGL.bind(gTex, id); return; }
    gx.ActiveTexture(kTex0 + 3);
    gTexGL.bind(gTex, id);                 // upload preguicoso na 1a vez
    gx.ActiveTexture(kTex0 + 0);
    const tex::Kind k = gTex.get(id).info.kind;
    gx.Uniform1f(gU.texOn, 1.0f);
    gx.Uniform1f(gU.cut, k == tex::Kind::Cutout ? 1.0f : 0.0f);
    gx.Uniform1f(gU.liquid, k == tex::Kind::Liquid ? 1.0f : 0.0f);
    gx.Uniform1f(gU.amp, 2.0f / float(gTex.get(id).w));
}

int gCullGround = 0;   // pedacos do chao pulados pelo frustum culling no ultimo quadro

void drawGround(bool shader) {
    int lastTex = -2, culled = 0;
    for (const GroundBatch& b : gGround) {
        if (b.ov) continue;
        if (!frustumBox(b.lo, b.hi)) { ++culled; continue; }
        if (b.tex != lastTex) { useTex(b.tex, shader); lastTex = b.tex; }
        glCallList(b.list);
    }
    bool ovOn = false;   // v0.22.5: estradas = camada com alfa (degrade nas bordas), sem escrever profundidade
    for (const GroundBatch& b : gGround) {
        if (!b.ov) continue;
        if (!frustumBox(b.lo, b.hi)) continue;
        if (!ovOn) { ovOn = true; glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(-2.0f, -2.0f); lastTex = -2; }
        if (b.tex != lastTex) { useTex(b.tex, shader); lastTex = b.tex; }
        glCallList(b.list);
    }
    if (ovOn) { glDisable(GL_POLYGON_OFFSET_FILL); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
    gCullGround = culled;
    useTex(-1, shader);
}

void drawTrunk(const Tree& t) {
    if (t.kind) {   // v0.22.6: tronco com galhos (malha propria por tipo); tinta sobre a casca comum
        static const float kTint[kKinds][3] = {{1, 1, 1}, {0.80f, 0.76f, 0.72f}, {0.92f, 0.90f, 0.86f}, {1.0f, 0.90f, 0.72f}, {1.0f, 0.94f, 0.86f}, {0.92f, 0.70f, 0.56f}, {1.0f, 0.96f, 0.90f}};
        const float ddx2 = t.x - gLodX, ddz2 = t.z - gLodZ;
        glColor3fv(kTint[t.kind]);
        glPushMatrix();
        glTranslatef(t.x, t.y, t.z);
        glRotatef(t.rot, 0.0f, 1.0f, 0.0f);
        glScalef(t.trunkH, t.trunkH, t.trunkH);
        glCallList(gListKind[t.kind][t.variant % 3][ddx2 * ddx2 + ddz2 * ddz2 > 45.0f * 45.0f ? 1 : 0]);
        glPopMatrix();
        barkColor();
        return;
    }
    glPushMatrix();
    glTranslatef(t.x, t.y, t.z);
    glScalef(t.trunkR, t.trunkH, t.trunkR);
    const float ddx = t.x - gLodX, ddz = t.z - gLodZ;
    const bool lo = ddx * ddx + ddz * ddz > 45.0f * 45.0f;   // v0.21.6: LOD do tronco
    glCallList(t.species == kConifer ? (lo ? gListTaperLo : gListTaper) : (lo ? gListCylinderLo : gListCylinder));
    glPopMatrix();
}

// LOD pela distancia ao quadrado: 0 (< 28 m) muitos planos, 1 (< 50 m) medio, 2 so 3 planos
void drawCrown(const Tree& t, float d2) {
    const int lod = d2 < 28.0f * 28.0f ? 0 : (d2 < 50.0f * 50.0f ? 1 : 2);
    glPushMatrix();
    glTranslatef(t.x, t.y + t.crownBase, t.z);
    glRotatef(t.rot, 0.0f, 1.0f, 0.0f);
    glScalef(t.crownR, t.crownH, t.crownR);
    glCallList(gListCrown[t.species][lod][t.variant]);
    glPopMatrix();
}

std::vector<int> gVisible;

// v0.20.0: pele/cabelo por personagem. A textura-base do sexo (CORPO_M/F, paleta de 11 cores) vira uma textura propria do personagem so trocando
// a paleta (e poucos pixels): pele = tabela de cor de pele (Boreanos: pelagem salpicada com a cor do cabelo), cabelo = tabela de cor, e a faixa etaria
// acrescenta fios grisalhos / grisalho / branco. Um "slot" por personagem em cena (PC_PLAYER, PC_BOT0.., PC_PREVIEW): so refaz se mudou.
// Pele em camadas (v0.20.1/0.20.2). A textura-base do sexo (128x256: a metade de cima e a pele original, a de baixo guarda a UV propria da nuca e
// do alto da cabeca, que antes dividia texels com as costas) e recolorida por personagem trocando a paleta: pele (cor + sombreamento da base),
// cabelo (faixa da testa na base + nuca/laterais/alto da cabeca = linhas 128..156 a direita), olhos (branco + pupila grande na cor sorteada) e
// grisalho pela idade. Boreanos: pelagem em fios (24 tons da cor do cabelo, fios verticais + salpico), sem nada de cabelo a parte.
// Um "slot" por personagem em cena (PC_PLAYER, PC_BOT0.., PC_PREVIEW): so refaz se mudou.
int skinTexId(const chr::Character& c, const char* slot) {
    if (!gTexOn) return -1;
    static std::map<std::string, uint32_t> done;
    const uint32_t sig = 1u + uint32_t(c.sex == chr::Sex::Male) + 2u * uint32_t(c.skin) + 32u * uint32_t(c.hairColor) + 512u * uint32_t(c.hair) + 4096u * uint32_t(c.race) + 32768u * uint32_t(c.eye) + 262144u * uint32_t(c.hairBald) + 524288u * uint32_t(c.hairLen) + 4194304u * uint32_t(c.hairCurl) + 33554432u * uint32_t(c.hairOily);
    auto it = done.find(slot);
    if (it != done.end() && it->second == sig) return gTex.find(slot);
    const bool male = c.sex == chr::Sex::Male;
    const int W = kMaleSize, H = kMaleTexH;
    const uint8_t* px0 = male ? kMalePx : kFemalePx;
    uint8_t pal[768];
    std::memcpy(pal, male ? kMalePal : kFemalePal, 768);
    std::vector<uint8_t> px(px0, px0 + size_t(W) * size_t(H));
    auto setc = [&](int i, float r, float g, float b) {
        auto q = [](float v) { return uint8_t(std::fmin(255.0f, std::fmax(0.0f, v * 255.0f))); };
        pal[i * 3] = q(r); pal[i * 3 + 1] = q(g); pal[i * 3 + 2] = q(b);
    };
    auto hsh = [](int x, int y, uint32_t k) { uint32_t h = uint32_t(x) * 374761393u ^ uint32_t(y) * 668265263u ^ k * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); };
    const float ref[3] = {241.0f / 255.0f, 198.0f / 255.0f, 151.0f / 255.0f};
    const bool fur = c.skin == 8;
    float basePal[11][3];
    for (int i = 0; i < 11; ++i) for (int q = 0; q < 3; ++q) basePal[i][q] = float(pal[i * 3 + q]) / 255.0f;
    if (!fur)
        for (int i = 3; i <= 10; ++i) setc(i, basePal[i][0] * c.skinRGB[0] / ref[0], basePal[i][1] * c.skinRGB[1] / ref[1], basePal[i][2] * c.skinRGB[2] / ref[2]);
    float Hc[3] = {chr::kHairRGB[c.hairColor][0], chr::kHairRGB[c.hairColor][1], chr::kHairRGB[c.hairColor][2]};
    if (c.hair == 2) { Hc[0] = 0.62f; Hc[1] = 0.62f; Hc[2] = 0.64f; }          // grisalho
    else if (c.hair == 3) { Hc[0] = 0.93f; Hc[1] = 0.93f; Hc[2] = 0.95f; }     // branco
    setc(2, Hc[0], Hc[1], Hc[2]); setc(1, Hc[0] * 0.72f, Hc[1] * 0.72f, Hc[2] * 0.72f);
    setc(11, 0.62f, 0.62f, 0.64f);   // fios grisalhos
    // cabelo da nuca, laterais e alto da cabeca (area propria na metade de baixo da textura)
    // v0.21.9: cabelo = so textura. 8 tons de cabelo (indices 130..137, escuros -> claros) escolhidos pelo mapa de detalhe do tipo (liso..muito crespo,
    // derivado das fotos de referencia). Cobre a cabeca e, conforme o comprimento sorteado, as costas (torax/pernas) - ver mais abaixo.
    const bool paintHair = !fur && !c.hairBald;
    auto hairIdx = [&](int x, int y) -> uint8_t {
        const float lum = float(kHairTex[c.hairCurl][size_t(y & 127) * 128u + size_t(x & 127)]) / 255.0f;
        return uint8_t(130 + std::min(7, std::max(0, int((lum - 0.34f) / 0.66f * 8.0f))));
    };
    if (!fur) for (int k = 0; k < 8; ++k) { const float f = (0.62f + 0.080f * float(k)) * (c.hairOily ? 0.80f : 1.0f); setc(130 + k, std::fmin(1.0f, Hc[0] * f), std::fmin(1.0f, Hc[1] * f), std::fmin(1.0f, Hc[2] * f)); }
    for (int y = 128; y < 157; ++y)
        for (int x = 64; x < W; ++x)
            px[size_t(y) * size_t(W) + size_t(x)] = c.hairBald ? uint8_t(fur ? 6 : (hsh(x, y, 5u) % 9u == 0u ? 5 : 6)) : (fur ? uint8_t((hsh(x, y, 5u) % 5u == 0u) ? 1 : 2) : hairIdx(x, y));   // calvo: pele
    if (!fur) for (size_t i = 0; i < px.size(); ++i) if (px[i] == 1 || px[i] == 2) px[i] = c.hairBald ? uint8_t(6) : hairIdx(int(i % size_t(W)), int(i / size_t(W)));   // cabelo em qualquer parte da textura (topo da cabeca etc.): mesma cor/textura do resto
    // olhos: dois discos escuros da base viram branco (esclera/iris) com a pupila grande na cor sorteada
    for (int side = 0; side < 2; ++side) {
        float sx = 0.0f, sy = 0.0f, n = 0.0f;
        const int xa = side ? 32 : 8, xb = side ? 56 : 32;
        for (int y = 28; y <= 42; ++y) for (int x = xa; x < xb; ++x) if (px[size_t(y) * size_t(W) + size_t(x)] == 0) { sx += float(x); sy += float(y); n += 1.0f; }
        if (n < 1.0f) continue;
        sx /= n; sy /= n;
        for (int y = 28; y <= 42; ++y)
            for (int x = xa; x < xb; ++x)
                if (px[size_t(y) * size_t(W) + size_t(x)] == 0) {
                    const float dx = float(x) + 0.5f - sx - 0.5f, dy = float(y) + 0.5f - sy - 0.5f;
                    px[size_t(y) * size_t(W) + size_t(x)] = (dx * dx + dy * dy <= 9.5f) ? 16 : 17;   // pupila (raio ~3 px) / branco
                }
    }
    setc(16, chr::kEyeRGB[c.eye][0], chr::kEyeRGB[c.eye][1], chr::kEyeRGB[c.eye][2]);
    setc(17, 0.94f, 0.94f, 0.95f);
    // v0.21.9: costas = sombreamento continuo (sem granulado): 21 tons interpolados da pele (indices 100..120) a partir de um valor 0..1 suave
    // (gradientes + gaussianas: coluna, omoplatas, trapezio, lombar, covinhas + ruido de baixa frequencia); depois o cabelo comprido por cima.
    if (!fur) for (int i = 0; i <= 20; ++i) {
        const float t = float(i) / 20.0f * 7.0f; const int i0 = std::min(6, int(t)); const float f = t - float(i0);
        for (int q = 0; q < 3; ++q) pal[(100 + i) * 3 + q] = uint8_t(float(pal[(3 + i0) * 3 + q]) * (1.0f - f) + float(pal[(4 + i0) * 3 + q]) * f + 0.5f);
    }
    {
        const float* geo = male ? kMaleGeo : kFemaleGeo;
        static const float kHairBottom[7] = {1.62f, 1.50f, 1.37f, 1.20f, 1.03f, 0.90f, 0.66f};   // y (modelo) do fim do cabelo por categoria
        auto vnoise = [&](float x, float y, uint32_t k) {   // ruido de valor suave (celulas ~6 px)
            const float fx = std::floor(x), fy = std::floor(y), tx = x - fx, ty = y - fy;
            auto h = [&](int ix, int iy) { return float(hsh(ix, iy, k) % 1000u) / 1000.0f; };
            const float sx = tx * tx * (3.0f - 2.0f * tx), sy = ty * ty * (3.0f - 2.0f * ty);
            const float a0 = h(int(fx), int(fy)), a1 = h(int(fx) + 1, int(fy)), b0 = h(int(fx), int(fy) + 1), b1 = h(int(fx) + 1, int(fy) + 1);
            return (a0 + (a1 - a0) * sx) * (1.0f - sy) + (b0 + (b1 - b0) * sx) * sy;
        };
        auto gauss = [](float d2) { return std::exp(-d2); };
        for (int t = 0; t < kBodyTris; ++t) {
            const float* g = geo + t * 18;
            if (g[2] > -0.5f) continue;
            float X[3], Y[3], U[3], V[3];
            for (int k = 0; k < 3; ++k) { X[k] = g[3 + k * 5]; Y[k] = g[4 + k * 5]; U[k] = g[6 + k * 5] * float(W); V[k] = g[7 + k * 5] * float(H); }
            const float den = (V[1] - V[2]) * (U[0] - U[2]) + (U[2] - U[1]) * (V[0] - V[2]);
            if (std::fabs(den) < 1e-6f) continue;
            const int x0 = int(std::floor(std::fmin(U[0], std::fmin(U[1], U[2])))), x1 = int(std::ceil(std::fmax(U[0], std::fmax(U[1], U[2]))));
            const int y0 = int(std::floor(std::fmin(V[0], std::fmin(V[1], V[2])))), y1 = int(std::ceil(std::fmax(V[0], std::fmax(V[1], V[2]))));
            for (int py = std::max(0, y0); py <= std::min(H - 1, y1); ++py)
                for (int pxl = std::max(0, x0); pxl <= std::min(W - 1, x1); ++pxl) {
                    const float fx = float(pxl) + 0.5f, fy = float(py) + 0.5f;
                    const float l0 = ((V[1] - V[2]) * (fx - U[2]) + (U[2] - U[1]) * (fy - V[2])) / den;
                    const float l1 = ((V[2] - V[0]) * (fx - U[2]) + (U[0] - U[2]) * (fy - V[2])) / den;
                    const float l2 = 1.0f - l0 - l1;
                    if (l0 < -0.02f || l1 < -0.02f || l2 < -0.02f) continue;
                    uint8_t& p = px[size_t(py) * size_t(W) + size_t(pxl)];
                    if (p != 6) continue;
                    const float mx = l0 * X[0] + l1 * X[1] + l2 * X[2], my = l0 * Y[0] + l1 * Y[1] + l2 * Y[2];
                    const float ax = std::fabs(mx);
                    // cabelo comprido nas costas
                    if (false && paintHair && c.race != chr::Race::Boreano && c.hairLen >= 1) {
                        const float yb = kHairBottom[c.hairLen] + 0.035f * (vnoise(mx * 40.0f, 3.0f, 71u) - 0.5f) * 2.0f;
                        const float hw = (my > 1.66f ? 0.27f : 0.23f - 0.03f * std::fmin(1.0f, (1.66f - my) / 0.9f)) + (c.hairCurl >= 3 ? 0.03f : 0.0f);
                        if (my > yb && ax < hw) { p = hairIdx(pxl, py); continue; }
                    }
                    if (fur) { p = 6; continue; }
                    float v = 0.43f;
                    v += 0.14f * std::fmin(1.0f, std::fmax(0.0f, (my - 1.45f) / 0.15f));                       // trapezio
                    v -= 0.07f * std::fmin(1.0f, std::fmax(0.0f, (1.45f - my) / 0.5f));                        // escurece para baixo
                    v -= 0.10f * std::fmin(1.0f, std::fmax(0.0f, (ax - 0.17f) / 0.10f));                       // curva das laterais
                    { const float ex = (ax - 0.115f) / 0.085f, ey = (my - 1.37f) / 0.11f; v += 0.11f * gauss(ex * ex + ey * ey) - 0.06f * gauss(ex * ex + (ey + 1.1f) * (ey + 1.1f) * 1.5f); }   // omoplatas
                    if (my > 0.98f && my < 1.52f) v -= 0.17f * gauss((ax / 0.014f) * (ax / 0.014f)) - 0.05f * gauss(((ax - 0.045f) / 0.02f) * ((ax - 0.045f) / 0.02f));   // sulco da coluna e musculos ao lado
                    if (my > 1.02f && my < 1.30f) v += 0.05f * gauss(((ax - 0.075f) / 0.03f) * ((ax - 0.075f) / 0.03f));   // lombar
                    { const float ex = (ax - 0.068f) / 0.022f, ey = (my - 0.99f) / 0.022f; v -= 0.12f * gauss(ex * ex + ey * ey); }   // covinhas
                    v += 0.07f * (vnoise(fx / 6.0f, fy / 6.0f, 33u) - 0.5f) * 2.0f;
                    p = uint8_t(100 + std::min(20, std::max(0, int(v * 20.0f + 0.5f))));
                }
        }
    }
    if (c.hair == 1)   // alguns fios grisalhos no cabelo
        for (size_t i = 0; i < px.size(); ++i) if (px[i] >= 130 && px[i] <= 137 && (hsh(int(i % size_t(W)), int(i / size_t(W)), 9u) % 7u) == 0u) px[i] = 11;
    if (fur) {   // pelagem: 24 tons (indices 20..43) da cor do cabelo
        for (int k = 0; k < 24; ++k) { const float t = 0.50f + 0.032f * float(k); setc(20 + k, Hc[0] * t, Hc[1] * t, Hc[2] * t); }
        const float refL = 0.2126f * ref[0] + 0.7152f * ref[1] + 0.0722f * ref[2];
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                uint8_t& p = px[size_t(y) * size_t(W) + size_t(x)];
                float shade;
                if (p >= 3 && p <= 10) shade = (0.2126f * basePal[p][0] + 0.7152f * basePal[p][1] + 0.0722f * basePal[p][2]) / refL;   // relevo da pele-base
                else if (p == 1 || p == 2 || p == 11) shade = p == 1 ? 0.62f : 0.80f;   // juba (cabelo): um pouco mais escura
                else continue;
                const int off = int(hsh(x, 0, 3u) % 4u);
                const float strand = float(hsh(x, (y + off) / 3, 11u) % 1000u) / 1000.0f;   // fios verticais de ~3 px
                const float fine = float(hsh(x, y, 17u) % 1000u) / 1000.0f;
                const float lighter = (p >= 8 && p <= 10) ? 1.0f : 0.94f;                // frente/peito um pouco mais claros
                float t = shade * lighter * (0.80f + 0.34f * strand + 0.12f * (fine - 0.5f));
                t = std::fmin(1.0f, std::fmax(0.0f, (t - 0.50f) / (0.50f + 0.032f * 23.0f - 0.50f)));
                p = uint8_t(20 + int(t * 23.0f + 0.5f));
            }
    }
    std::string err;
    const int id = gTex.add(slot, W, H, px.data(), pal, 256, tex::TexLib::Policy::Reject, &err);
    if (id < 0) { std::fprintf(stderr, "textura: %s\n", err.c_str()); return -1; }
    gTexGL.invalidate(id);   // (re)envia a nova pele na proxima vez que for ligada
    if (!fur && !c.hairBald && c.hairLen >= 1) {   // v0.21.10: textura propria do cabelo comprido (128x128, 64 tons continuos da mesma cor/rampa da cabeca): sem pixelizacao
        uint8_t hp[768] = {0};
        const float ok = c.hairOily ? 0.80f : 1.0f;
        for (int k = 0; k < 64; ++k) {
            const float f = (0.62f + 0.64f * float(k) / 63.0f) * ok;
            for (int q = 0; q < 3; ++q) hp[k * 3 + q] = uint8_t(255.0f * std::fmin(1.0f, Hc[q] * f));
        }
        for (int q = 0; q < 3; ++q) hp[64 * 3 + q] = pal[11 * 3 + q];   // fio grisalho
        std::vector<uint8_t> hx(128 * 128);
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x) {
                const float lum = float(kHairTex[c.hairCurl][size_t(y) * 128u + size_t(x)]) / 255.0f;
                uint8_t v = uint8_t(std::min(63, std::max(0, int((lum - 0.34f) / 0.66f * 63.0f + 0.5f))));
                if (c.hair == 1 && (hsh(x, y, 9u) % 7u) == 0u) v = 64;
                hx[size_t(y) * 128u + size_t(x)] = v;
            }
        std::string herr;
        const int hid = gTex.add((std::string(slot) + "_H").c_str(), 128, 128, hx.data(), hp, 65, tex::TexLib::Policy::Reject, &herr);
        if (hid >= 0) gTexGL.invalidate(hid);
    }
    done[slot] = sig;
    return id;
}
const float* skinColor(int texId, const chr::Character& c) {
    static const float kWhite[3] = {1.0f, 1.0f, 1.0f};
    return texId >= 0 ? kWhite : c.skinRGB;
}
// Ganchos da previa (pipeline fixo): liga/desliga a textura de pele.
const char* gPreviewSlot = "PC_PREVIEW";   // um slot por avatar na mesma tela (painel de grupo)
const float* skinBeginFixed(const chr::Character& c) {
    const int id = skinTexId(c, gPreviewSlot);
    gTexGL.begin(gTex);
    useTex(id, false);
    return skinColor(id, c);
}
void skinEndFixed() { useTex(-1, false); gTexGL.end(); }
const chr::SkinHooks kSkinHooks = {skinBeginFixed, skinEndFixed};


// ------------------------------------------------------------------ bots
// Personagens sorteados (mesma tabela do jogador) gerados com a semente do mundo. Cada um anda ate um ponto aleatorio,
// para um pouco e repete; desvia de troncos e evita ladeiras ingremes. Sem IA alem disso (so ~8 modelos de 220 triangulos por quadro).
constexpr int kBotCount = 20;
constexpr int kCaveNeanderthals = 3;   // v0.21.9
constexpr float kBotSpeed = 1.3f;   // m/s
struct Bot {
    chr::Character c;
    chr::Body b{1.78f, 0.21f};
    float x = 0, y = 0, z = 0, yaw = 0;   // pes e giro (graus)
    float tx = 0, tz = 0, wait = 0;        // destino e pausa restante (s)
    float hand[2][3] = {};
    // v0.21.0: vida, grupo, empurrao
    float hp = 1, hpMax = 1;                // Vida = Forca
    bool inGroup = false, dead = false;
    int gslot = 0;                          // posicao no anel de seguidores
    bool robe = false;                      // v0.21.6: ocultista (usa o roupao)
    bool cave = false;                      // v0.21.9: Neanderthal da caverna (so anda sobre o piso da caverna)
    float stuckT = 0;                       // v0.21.6: tempo preso tentando seguir o jogador
    float downT = 0;                        // > 0: caido (derrubado), s restantes
    float kx = 0, kz = 0, kt = 0;           // deslize do empurrao (m/s, s restantes)
    anim::Gait gait;                        // v0.21.3: andar procedural (IK)
    float radius() const { return std::max(0.25f, b.radius + 0.12f); }
};
constexpr float kDownTime = 3.5f;
inv::Inventory gInv;                       // v0.21.2: inventario do jogador
struct WorldItem { inv::Stack s; float x, y, z, rot; };
std::vector<WorldItem> gItems;             // objetos no cenario
void drawWorldItems(const Env& env, const Camera& cam, float yaw, float pitch);
void drawWater(const Env& env, const Camera& cam);   // v0.22.3

std::vector<Bot> gBots;
std::mt19937 gBotRng;

float plYawDeg = 0.0f, gPlayerFeetY = 0.0f;   // v0.21.6: giro e pes do jogador (NPCs do grupo reaparecem atras dele)
float botRand() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(gBotRng); }

void releaseBots() {
    gBots.clear();
}

void pickBotTarget(Bot& b) {
    const float ang = botRand() * 2.0f * kPi, d = 6.0f + 20.0f * botRand(), lim = kWorldHalf - 3.0f;
    b.tx = std::fmax(-lim, std::fmin(lim, b.x + std::cos(ang) * d));
    b.tz = std::fmax(-lim, std::fmin(lim, b.z + std::sin(ang) * d));
}

void spawnBots(unsigned seed) {
    releaseBots();
    gBotRng.seed(macro::hash2(int32_t(gOx / 2.0), int32_t(gOz / 2.0), seed * 2246822519u + 99u));
    for (int n = 0, tries = 0; n < kBotCount && tries < kBotCount * 80; ++tries) {
        const float x = (botRand() * 2.0f - 1.0f) * (kWorldHalf - 6.0f), z = (botRand() * 2.0f - 1.0f) * (kWorldHalf - 6.0f);
        if ((gWinCave >= 0 && std::hypot(x, z) < 12.0f) || slopeAt(x, z) > 0.5f || heightAt(x, z) < gYoff + 0.6f || nearCaveEntrance(x, z, 8.0f) || infraClear(x, z)) continue;   // longe da largada/entrada, em terra firme e plana
        chr::Dice d(seed * 7919u + uint32_t(n) * 104729u + 17u);
        gBots.emplace_back();
        Bot& b = gBots.back();
        b.c = chr::generate(d);
        for (int rr = 1; rr <= 40 && b.c.race == chr::Race::Neanderthal; ++rr) { chr::Dice d2(seed * 7919u + uint32_t(n) * 104729u + 17u + uint32_t(rr) * 3571u); b.c = chr::generate(d2); }   // v0.21.9: Neanderthals (com capa) so nascem nas cavernas
        if (b.c.race == chr::Race::Neanderthal) { gBots.pop_back(); continue; }
        b.b = chr::toBody(b.c);
        b.hp = b.hpMax = float(b.c.force);
        b.x = x; b.z = z;
        resolveCollisions(b.x, b.z, b.radius());
        b.y = heightAt(b.x, b.z);
        b.yaw = botRand() * 360.0f;
        b.wait = botRand() * 3.0f;
        pickBotTarget(b);
        ply::handOffsets(b.b, b.yaw, b.hand);
        ++n;
    }
    // v0.21.9: Neanderthais da caverna: kCaveNeanderthals no piso das salas (longe do braseiro grande e da saida)
    if (gSite.on && gCaveL.ok) {
        for (int n = 0, tries = 0; n < kCaveNeanderthals && tries < 400; ++tries) {
            const int cx = int(botRand() * float(cave::kN)), cz = int(botRand() * float(cave::kN));
            if (!cave::inGrid(cx, cz) || gCaveL.cell[cave::idx(cx, cz)] != cave::kFloor || gCaveL.region[cave::idx(cx, cz)] == cave::kRExit || gCaveL.region[cave::idx(cx, cz)] == cave::kRRitual) continue;
            if (std::hypot(float(cx) + 0.5f - gCaveL.fireX, float(cz) + 0.5f - gCaveL.fireZ) < 4.0f) continue;
            chr::Character cc; bool ok = false;
            for (int rr = 0; rr < 80 && !ok; ++rr) { chr::Dice d3(seed * 9973u + uint32_t(n) * 7717u + uint32_t(rr) * 131u + 5u); cc = chr::generate(d3); ok = cc.race == chr::Race::Neanderthal; }
            if (!ok) break;
            gBots.emplace_back();
            Bot& b = gBots.back();
            b.c = cc; b.b = chr::toBody(cc); b.hp = b.hpMax = float(cc.force);
            b.cave = true; b.robe = true;   // ocultistas da caverna
            b.x = float(cx) + 0.5f + gSite.ox; b.z = float(cz) + 0.5f + gSite.oz; b.y = caveFloorW(b.x, b.z);
            b.yaw = botRand() * 360.0f; b.wait = botRand() * 3.0f; b.tx = b.x; b.tz = b.z;
            ply::handOffsets(b.b, b.yaw, b.hand);
            ++n;
        }
    }
}

float gAnimFeet = 0.0f;   // v0.21.6: pes de quem anima (escolhe entre relevo e piso da caverna)
float animGround(float x, float z) {
    // v0.21.8: sob a rocha (parede ao lado) groundFor cai no relevo da colina por cima da caverna e o pe subia: nunca mais de 0,8 m acima do corpo
    const float g = groundFor(x, z, gAnimFeet + 0.3f);
    return g > gAnimFeet + 0.8f ? gAnimFeet : g;
}
// v0.21.6: caminhavel para um NPC: sob o teto vale so a grade da caverna; fora, a inclinacao (a vala e a boca contam como chao)
bool botWalkable(float x, float z, float feet) {
    if (underRoof(x, z, feet + 0.5f)) return true;
    if (holeAt(x, z) || holeAt(x + 1.5f, z) || holeAt(x - 1.5f, z) || holeAt(x, z + 1.5f) || holeAt(x, z - 1.5f)) return true;
    return slopeAt(x, z) <= kMaxSlope;
}
void botCollide(float& x, float& z, float r, float feet) {
    if (!underRoof(x, z, feet + 0.5f)) resolveCollisions(x, z, r);
    collideCaveWorld(x, z, r, feet);
}
void updateBots(float dt, float plx, float plz) {
    for (Bot& b : gBots) {
        if (b.dead) continue;
        if (b.kt > 0.0f) {   // deslize do empurrao
            b.kt -= dt;
            float cx = b.x + b.kx * dt, cz = b.z + b.kz * dt;
            resolveCollisions(cx, cz, b.radius());
            b.x = cx; b.z = cz; b.y = heightAt(b.x, b.z);
            ply::handOffsets(b.b, b.yaw, b.hand);
        }
        if (b.downT > 0.0f) { b.downT -= dt; continue; }
        if (b.inGroup) {   // segue o jogador (v0.21.6: tambem para dentro da caverna)
            const float ang = 2.0f * kPi * float(b.gslot) / float(grp::kMaxGroup);
            const float tx = plx + std::cos(ang) * 2.4f, tz = plz + std::sin(ang) * 2.4f;
            const float dx = tx - b.x, dz = tz - b.z, d = std::hypot(dx, dz);
            const bool plUnder = gInCave;
            if (d > (plUnder ? 16.0f : 40.0f) || b.stuckT > 2.5f) {   // longe demais ou preso: reaparece junto do jogador
                float ax = plx - std::sin(plYawDeg * kDeg2Rad) * -1.6f + std::cos(ang) * 0.8f, az = plz - std::cos(plYawDeg * kDeg2Rad) * -1.6f + std::sin(ang) * 0.8f;
                botCollide(ax, az, b.radius(), gPlayerFeetY);
                b.x = ax; b.z = az; b.y = groundFor(b.x, b.z, gPlayerFeetY + 0.3f); b.stuckT = 0.0f; b.gait.init = false;
                ply::handOffsets(b.b, b.yaw, b.hand);
                continue;
            }
            if (d > 0.8f) {
                b.yaw = std::atan2(-dx, -dz) / kDeg2Rad;
                const float step = std::fmin(d, 2.2f * dt);
                float cx = b.x + dx / d * step, cz = b.z + dz / d * step;
                botCollide(cx, cz, b.radius(), b.y);
                if (botWalkable(cx, cz, b.y) && std::hypot(cx - b.x, cz - b.z) > step * 0.3f) { b.x = cx; b.z = cz; b.stuckT = 0.0f; }
                else if (d > 5.0f) b.stuckT += dt;
            } else {
                b.yaw = std::atan2(-(plx - b.x), -(plz - b.z)) / kDeg2Rad;   // parado: olha o jogador
                b.stuckT = 0.0f;
            }
            b.y = groundFor(b.x, b.z, b.y + 0.3f);
            ply::handOffsets(b.b, b.yaw, b.hand);
            continue;
        }
        if (b.cave && !caveOpenAt(b.x, b.z)) b.cave = false;
        if (b.cave) {   // v0.21.9: anda so sobre o piso da caverna
            if (b.wait > 0.0f) { b.wait -= dt; continue; }
            const float cdx = b.tx - b.x, cdz = b.tz - b.z, cd = std::hypot(cdx, cdz);
            if (cd < 0.5f) {
                b.wait = 1.0f + 4.0f * botRand();
                for (int k = 0; k < 30; ++k) {
                    const int cx = int(std::floor(b.x - gSite.ox)) + int(botRand() * 17.0f) - 8, cz = int(std::floor(b.z - gSite.oz)) + int(botRand() * 17.0f) - 8;
                    if (cave::inGrid(cx, cz) && gCaveL.cell[cave::idx(cx, cz)] == cave::kFloor && gCaveL.region[cave::idx(cx, cz)] != cave::kRExit && gCaveL.region[cave::idx(cx, cz)] != cave::kRRitual) { b.tx = float(cx) + 0.5f + gSite.ox; b.tz = float(cz) + 0.5f + gSite.oz; break; }
                }
                continue;
            }
            b.yaw = std::atan2(-cdx, -cdz) / kDeg2Rad;
            const float st = std::fmin(cd, kBotSpeed * dt);
            float nx = b.x + cdx / cd * st, nz = b.z + cdz / cd * st;
            collideCaveWorld(nx, nz, b.radius(), b.y);
            if (!caveFloorCellAt(nx, nz) || std::hypot(nx - b.x, nz - b.z) < st * 0.3f) { b.wait = 0.5f; b.tx = b.x; b.tz = b.z; }
            else { b.x = nx; b.z = nz; }
            b.y = caveFloorW(b.x, b.z);
            ply::handOffsets(b.b, b.yaw, b.hand);
            continue;
        }
        if (b.wait > 0.0f) { b.wait -= dt; continue; }
        const float dx = b.tx - b.x, dz = b.tz - b.z, d = std::hypot(dx, dz);
        if (d < 0.5f) { b.wait = 1.0f + 4.0f * botRand(); pickBotTarget(b); continue; }
        b.yaw = std::atan2(-dx, -dz) / kDeg2Rad;   // frente do corpo = (-sin yaw, -cos yaw)
        const float step = std::fmin(d, kBotSpeed * dt);
        float cx = b.x + dx / d * step, cz = b.z + dz / d * step;
        resolveCollisions(cx, cz, b.radius());
        if (slopeAt(cx, cz) > kMaxSlope || heightAt(cx, cz) < gYoff - 0.2f || nearCaveEntrance(cx, cz, 2.0f) || std::hypot(cx - b.x, cz - b.z) < step * 0.3f) {   // bloqueado (ladeira / vala): outro rumo
            b.wait = 0.5f + 1.5f * botRand();
            pickBotTarget(b);
        } else {
            b.x = cx; b.z = cz;
        }
        b.y = heightAt(b.x, b.z);
        ply::handOffsets(b.b, b.yaw, b.hand);
    }
}

void animateBots(float dt) {   // v0.21.3: pes plantados + IK das pernas; chamado todo quadro (parado, os pes se juntam)
    for (Bot& b : gBots) {
        if (b.dead || b.downT > 0.0f) { b.gait.init = false; continue; }
        const chr::ModelScale k = chr::toModelScale(b.b);
        gAnimFeet = b.y;
        anim::update(b.gait, dt, b.x, b.y, b.z, b.yaw, k.xz, k.y, animGround);
    }
}

// v0.21.0: forca coletiva = jogador + integrantes do grupo vivos, em pe e proximos (group.h). Nao altera os atributos de ninguem.
grp::Totals groupTotals(const chr::Character& pcc, float plx, float ply_, float plz, int skip = -1) {
    float f[1 + grp::kMaxGroup];
    int n = 0;
    f[n++] = float(pcc.force);
    for (size_t i = 0; i < gBots.size(); ++i) {
        const Bot& b = gBots[i];
        if (int(i) != skip && b.inGroup && !b.dead && b.downT <= 0.0f && n < 1 + grp::kMaxGroup && std::hypot(b.x - plx, b.z - plz) <= grp::kRange && std::fabs(b.y - ply_) < 8.0f)
            f[n++] = float(b.c.force);
    }
    return grp::combine(f, n);
}

// Personagem na mira (olho + direcao do olhar): o mais proximo dentro do alcance; -1 se nenhum.
int aimedBot(float ox, float oy, float oz, float yawDeg, float pitchDeg) {
    const float y = yawDeg * kDeg2Rad, p = pitchDeg * kDeg2Rad;
    const float dx = -std::sin(y) * std::cos(p), dy = std::sin(p), dz = -std::cos(y) * std::cos(p);
    int best = -1;
    float bestT = 1e9f;
    for (size_t i = 0; i < gBots.size(); ++i) {
        const Bot& b = gBots[i];
        if (b.dead) continue;
        const float vx = b.x - ox, vy = b.y + 0.55f * b.b.height - oy, vz = b.z - oz;
        const float t = vx * dx + vy * dy + vz * dz;
        if (t < 0.2f || t > grp::kReach) continue;
        const float qx = vx - dx * t, qy = vy - dy * t, qz = vz - dz * t;
        if (std::sqrt(qx * qx + qy * qy + qz * qz) < b.radius() + 0.45f + 0.18f * b.b.height && t < bestT) { bestT = t; best = int(i); }
    }
    return best;
}

// Os bots sao solidos para o jogador (empurram so ele; nao ha dano nem IA de perseguicao).
void pushOutOfBots(float& px, float& pz) {
    for (const Bot& b : gBots) {
        if (b.dead) continue;
        float dx = px - b.x, dz = pz - b.z;
        const float minD = gPlayerR + b.radius(), d2 = dx * dx + dz * dz;
        if (d2 >= minD * minD) continue;
        float d = std::sqrt(d2);
        if (d < 1e-5f) { dx = 1.0f; dz = 0.0f; d = 1.0f; }
        px += dx * ((minD - d) / d);
        pz += dz * ((minD - d) / d);
    }
}

// Um personagem: modelo-padrao do sexo (escalado por altura/grossura) com a pele + 2 maos provisorias (cor lisa, sem a
// textura do corpo). pos = pes (ou a origem recuada, na 1a pessoa); yaw em graus (convencao do jogo).
// Maos acompanham o corpo: balancam em oposicao as pernas, sobem com o quadril e vao junto com a inclinacao do tronco (gira em torno do quadril).
void armPose(const chr::Body& body, float yaw, const anim::Gait& g, float hand[2][3]) {
    const chr::ModelScale ms = chr::toModelScale(body);
    const float yr = yaw * kDeg2Rad, fx = -std::sin(yr), fz = -std::cos(yr), lr = g.lean * kDeg2Rad;
    const float hipY = chr::kHipY * ms.y;
    for (int i = 0; i < 2; ++i) {
        const float dy = hand[i][1] - hipY;
        const float af = g.arm[i] + g.armDrag[i] + dy * std::sin(lr);
        hand[i][0] += fx * af + (-std::cos(yr)) * g.armSide; hand[i][2] += fz * af + std::sin(yr) * g.armSide;   // v0.21.7: arrasto (frente-tras e lateral)
        hand[i][1] = hipY + g.pelvis * ms.y + dy * std::cos(lr);
    }
}
// v0.21.9: capa dos Neanderthals e cabelo comprido = fios 1D de Verlet (strands.h), desacoplados e leves: 5 fios x 6 pontos (capa) e
// 5 fios x 5 pontos (cabelo) por personagem, so simulados/desenhados a menos de 45 m do jogador. Preso aos ombros / a nuca;
// o plano "atras do corpo" impede de atravessar costas e pernas. Estado por personagem (slot), recomecado se ficou muito tempo sem desenhar.
struct HairSim { strand::Joints lock[9]; float prev[2] = {0, 0}, sv[2] = {0, 0}, prevYaw = 0, sYawRate = 0, t = 0; bool init = false; Uint32 last = 0; };
struct FigStrands { strand::Chain cape[5], hair[1]; Uint32 last = 0; float acc = 0.0f; HairSim hs; };
std::map<std::string, FigStrands> gStrands;
inline uint32_t strandHash(uint32_t a) { a ^= a >> 16; a *= 0x7feb352dU; a ^= a >> 15; a *= 0x846ca68bU; return a ^ (a >> 16); }
// Faixa de pano entre fios vizinhos: cor c0 (topo) -> c1 (barra), ultima linha em cHem; spread alarga a barra (pano aberto).
void drawClothStrips(const strand::Chain* ch, int nch, int rows, const float* c0, const float* c1, const float* cHem, float spread, const float nrm[3]) {
    glNormal3f(nrm[0], nrm[1], nrm[2]);
    const strand::Chain& mid = ch[nch / 2];
    for (int k = 0; k + 1 < nch; ++k)
        for (int i = 0; i + 1 < rows; ++i) {
            const float t0 = float(i) / float(rows - 1), t1 = float(i + 1) / float(rows - 1);
            const float* pts[4] = {ch[k].p[i], ch[k + 1].p[i], ch[k + 1].p[i + 1], ch[k].p[i + 1]};
            const float tt[4] = {t0, t0, t1, t1};
            const float* cen[4] = {mid.p[i], mid.p[i], mid.p[i + 1], mid.p[i + 1]};
            const bool hem = cHem && i + 2 == rows;
            for (int q = 0; q < 4; ++q) {
                const float sp = 1.0f + spread * tt[q];
                const float fold = ((k + (q == 1 || q == 2 ? 1 : 0)) & 1) ? 0.10f : -0.06f;   // pregas
                const float* c = hem ? cHem : nullptr;
                float col[3];
                for (int d = 0; d < 3; ++d) col[d] = (c ? c[d] : c0[d] + (c1[d] - c0[d]) * tt[q]) * (1.0f + fold);
                glColor3f(col[0], col[1], col[2]);
                glVertex3f(cen[q][0] + (pts[q][0] - cen[q][0]) * sp, pts[q][1], cen[q][2] + (pts[q][2] - cen[q][2]) * sp);
                (void)cen;
            }
        }
}
// v0.21.9 (3): cabelo comprido = MECHAS afuniladas (ponta fina), cada uma uma cadeia de 7 juntas (strand::Joints) com atraso (follow-through):
// a inercia do corpo (aceleracao local, giro do corpo) vira um impulso na raiz e cada junta segue a anterior com mola amortecida. As posicoes
// vem de matrizes: R = Rz(soma a_lat) * Rx(soma a_fb) aplicada ao segmento de repouso e acumulada da raiz a ponta; depois a mesma cadeia
// de poses do corpo (cabeca/tronco, skinning rigido por altura). Colisao simples: a mecha nunca entra no corpo (z <= repouso).
// Textura = a area do cabelo da propria pele (mesma cor da cabeca). Brilho: rugosidade menor no modo shader.
void drawHairLocks(const chr::Body& body, const chr::Character& c, const char* slot, float yaw, const float pos[3], const chr::Pose* pose, int skinId, bool shader) {
    const int hl = c.race == chr::Race::Boreano ? 0 : c.hairLen;
    if (hl < 1 || c.hairBald) return;
    const float pdx = pos[0] - gBody.pos[0], pdz = pos[2] - gBody.pos[2];
    if (pdx * pdx + pdz * pdz > 60.0f * 60.0f) return;
    const chr::ModelScale ms = chr::toModelScale(body);
    const float yr = yaw * kDeg2Rad;
    const float F[2] = {-std::sin(yr), -std::cos(yr)}, Lf[2] = {-std::cos(yr), std::sin(yr)};
    auto W = [&](float mx, float my, float mz, float* o, float headW) {
        if (pose) {
            const float ra = 0.017453292f;
            float x = mx, y = my - chr::kNeckY, z = mz;
            float a = -pose->headPitch * ra * headW, ca = std::cos(a), sa = std::sin(a);
            float y1 = y * ca - z * sa, z1 = y * sa + z * ca; y = y1; z = z1;
            a = pose->headYaw * ra * headW; ca = std::cos(a); sa = std::sin(a);
            float x1 = x * ca + z * sa; z1 = -x * sa + z * ca; x = x1; z = z1;
            y += chr::kNeckY - chr::kHipY;
            a = pose->lean * ra; ca = std::cos(a); sa = std::sin(a);
            y1 = y * ca - z * sa; z1 = y * sa + z * ca; y = y1; z = z1;
            a = -pose->roll * ra; ca = std::cos(a); sa = std::sin(a);
            x1 = x * ca - y * sa; y1 = x * sa + y * ca; x = x1; y = y1;
            mx = x; my = y + chr::kHipY + pose->pelvis; mz = z;
        }
        o[0] = pos[0] + (Lf[0] * mx + F[0] * mz) * ms.xz; o[1] = pos[1] + my * ms.y; o[2] = pos[2] + (Lf[1] * mx + F[1] * mz) * ms.xz; };
    auto sstep = [](float t) { t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); return t * t * (3.0f - 2.0f * t); };
    static const float kLen[7] = {0.0f, 0.15f, 0.32f, 0.50f, 0.67f, 0.88f, 1.13f};
    static const float kShrink[5] = {1.0f, 0.95f, 0.80f, 0.55f, 0.42f}, kAmp[5] = {0.0f, 0.022f, 0.050f, 0.060f, 0.070f}, kWaves[5] = {0.0f, 1.2f, 2.2f, 3.0f, 3.5f}, kPuff[5] = {0.0f, 0.0f, 0.02f, 0.05f, 0.075f};
    static const float kThickK[3] = {0.80f, 1.0f, 1.25f}, kCurlK[5] = {1.0f, 1.05f, 1.2f, 1.45f, 1.7f};
    // superficie das costas do modelo (z do centro por altura, medida nos 220 triangulos) e meia-largura efetiva; z(x) segue a curvatura (superelipse n=2.5)
    auto surfZ = [](float y, float x) {
        static const float Y[] = {0.90f, 1.00f, 1.10f, 1.20f, 1.30f, 1.40f, 1.50f, 1.60f, 1.66f, 1.70f, 1.80f, 1.90f, 2.00f, 2.10f, 2.20f, 2.28f};
        static const float Z[] = {-0.173f, -0.181f, -0.197f, -0.182f, -0.166f, -0.176f, -0.185f, -0.166f, -0.162f, -0.189f, -0.227f, -0.238f, -0.249f, -0.237f, -0.225f, -0.165f};
        constexpr int N = 16;
        float zc = Z[0];
        if (y >= Y[N - 1]) zc = Z[N - 1]; else if (y > Y[0]) { int k = 0; while (k < N - 2 && y > Y[k + 1]) ++k; zc = Z[k] + (Z[k + 1] - Z[k]) * (y - Y[k]) / (Y[k + 1] - Y[k]); }
        const float hw = y > 1.78f ? 0.285f : (y > 1.60f ? 0.285f + 0.045f * (1.78f - y) / 0.18f : 0.33f);
        const float r = std::fmin(0.985f, std::fabs(x) / hw);
        return zc * std::pow(1.0f - std::pow(r, 2.5f), 0.4f);
    };
    const int curl = c.hairCurl;
    const float L = (0.28f * ms.y + kLen[hl] * (body.height / 1.78f)) * kShrink[curl] / ms.y;   // comprimento em unidades do modelo
    const float widthK = (c.hairThick == chr::kFino ? 0.86f : c.hairThick == chr::kGrosso ? 1.10f : 1.0f) * (1.0f + 0.5f * kPuff[curl]);
    const float hwid = 0.046f * kThickK[c.hairThick] * kCurlK[curl];   // meia-largura na raiz
    constexpr int NC = 9, NR = 8;   // mechas x pontos (7 juntas)

    // ---- inercia: impulso na raiz a partir do movimento do personagem (filtro passa-alta = o que o corpo "deixou para tras")
    HairSim& hs = gStrands[slot].hs;
    const Uint32 now = SDL_GetTicks();
    float dtS = hs.init ? float(now - hs.last) * 0.001f : 0.0f;
    const bool stale = hs.init && dtS > 0.5f;
    if (!hs.init || stale) {
        for (int k = 0; k < NC; ++k) strand::jointsReset(hs.lock[k]);
        hs.prev[0] = pos[0]; hs.prev[1] = pos[2]; hs.sv[0] = hs.sv[1] = 0.0f; hs.prevYaw = yaw; hs.sYawRate = 0.0f; hs.init = true; hs.last = now; dtS = 0.0f;
    }
    if (dtS >= 0.004f) {
        hs.last = now;
        float dyaw = yaw - hs.prevYaw; while (dyaw > 180.0f) dyaw -= 360.0f; while (dyaw < -180.0f) dyaw += 360.0f;
        const float dtc = std::fmin(dtS, 0.066f);
        const float vx = (pos[0] - hs.prev[0]) / dtS, vz = (pos[2] - hs.prev[1]) / dtS;
        float vF = vx * F[0] + vz * F[1], vL = vx * Lf[0] + vz * Lf[1];
        vF = std::fmax(-8.0f, std::fmin(8.0f, vF)); vL = std::fmax(-8.0f, std::fmin(8.0f, vL));
        const float yawRate = std::fmax(-8.0f, std::fmin(8.0f, dyaw * kDeg2Rad / dtS));
        hs.prev[0] = pos[0]; hs.prev[1] = pos[2]; hs.prevYaw = yaw;
        const int nSub = int(std::ceil(dtc / (1.0f / 60.0f)));
        const float sdt = dtc / float(nSub);
        for (int s2 = 0; s2 < nSub; ++s2) {
            const float al = 1.0f - std::exp(-sdt / 0.16f);
            const float hpF = vF - hs.sv[1], hpL = vL - hs.sv[0], hpY = yawRate - hs.sYawRate;
            hs.sv[1] += (vF - hs.sv[1]) * al; hs.sv[0] += (vL - hs.sv[0]) * al; hs.sYawRate += (yawRate - hs.sYawRate) * al;
            hs.t += sdt;
            for (int k = 0; k < NC; ++k) {
                const float ph = hs.t * 1.3f + 0.9f * float(k);
                float drive[2];
                drive[0] = -0.07f * hpL - 0.10f * hpY + 0.012f * std::sin(ph);                       // lateral: aceleracao lateral e giro do corpo
                drive[1] = 0.10f * hpF + 0.010f * std::sin(ph * 0.8f + 1.0f);   // frente/tras: acelerar joga para tras; andar sopra um pouco
                for (int q = 0; q < 2; ++q) drive[q] = std::fmax(-0.5f, std::fmin(0.5f, drive[q]));
                const float vary = 0.85f + 0.30f * float(strandHash(uint32_t(k) * 31u + 7u) % 100u) / 100.0f;
                strand::jointsStep(hs.lock[k], drive, sdt, 70.0f * vary, 9.5f, 14.0f, 0.55f);
            }
        }
    }

    float P[NC][NR][2][3], Ax[NC][NR][3], Az[NC][NR][3];   // P[..][0/1] = ponta esquerda/direita?; usamos o eixo e1/e2 por ponto
    float Cc[NC][NR][3], E1[NC][NR][3], E2[NC][NR][3];
    for (int k = 0; k < NC; ++k) {
        const float u = (float(k) - 0.5f * float(NC - 1)) / (0.5f * float(NC - 1));
        const float mx = 0.185f * u * widthK;
        const float vary = 0.90f + 0.18f * float(strandHash(uint32_t(k) * 977u + 13u) % 100u) / 100.0f;
        const float segM = L * vary / float(NR - 1);
        float rest[NR][3];
        for (int i = 0; i < NR; ++i) {
            const float y = 2.02f - segM * float(i), s = float(i) / float(NR - 1);
            const float wv = 0.8f * kAmp[curl] * std::sin(6.2831853f * kWaves[curl] * s + 1.7f * float(k)) * s;
            rest[i][0] = mx * (1.0f + (0.03f + 0.6f * kPuff[curl]) * s) + wv;
            rest[i][2] = surfZ(y, rest[i][0]) - 0.008f - 0.3f * kPuff[curl] - 0.25f * std::fabs(wv);
            rest[i][1] = y;
        }
        const strand::Joints& J = hs.lock[k];
        float cx = rest[0][0], cy = rest[0][1], cz = rest[0][2], sl = 0.0f, sf = 0.0f;
        for (int i = 0; i < NR; ++i) {
            if (i > 0) {
                sl += J.a[i - 1][0] * 0.16f; sf += J.a[i - 1][1] * 0.12f;   // matrizes acumuladas da raiz a ponta (pequenas: o cabelo fica sempre rente a cabeca/costas)
                sl = std::fmax(-0.40f, std::fmin(0.40f, sl)); sf = std::fmax(-0.10f, std::fmin(0.14f, sf));
                const float sx = rest[i][0] - rest[i - 1][0], sy = rest[i][1] - rest[i - 1][1], sz = rest[i][2] - rest[i - 1][2];
                const float cf = std::cos(sf), sfn = std::sin(sf), cl = std::cos(sl), sln = std::sin(sl);
                float y1 = sy * cf - sz * sfn, z1 = sy * sfn + sz * cf;     // Rx
                const float x2 = sx * cl - y1 * sln, y2 = sx * sln + y1 * cl;   // Rz
                cx += x2; cy += y2; cz += z1;
                if (cz > rest[i][2]) cz = rest[i][2];                      // nao entra no corpo
                if (cz < rest[i][2] - 0.045f) cz = rest[i][2] - 0.045f;    // nem se afasta mais de ~3 cm da superficie
                if (cy > 2.05f) cy = 2.05f;
            }
            Cc[k][i][0] = cx; Cc[k][i][1] = cy; Cc[k][i][2] = cz;
            const float cl = std::cos(sl), sln = std::sin(sl), cf = std::cos(sf), sfn = std::sin(sf);
            E1[k][i][0] = cl; E1[k][i][1] = sln; E1[k][i][2] = 0.0f;                 // eixo lateral (Rz*Rx*(1,0,0) ~ (cl, sln, 0))
            E2[k][i][0] = 0.0f; E2[k][i][1] = sfn * 1.0f; E2[k][i][2] = -cf;         // eixo "para tras" (0, sin, -cos)
        }
    }
    (void)P; (void)Ax; (void)Az;
    const GLboolean cullWas = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_CULL_FACE);
    const int hairId = gTex.find((std::string(slot) + "_H").c_str());
    useTex(hairId >= 0 ? hairId : skinId, shader);
    const bool ownTex = hairId >= 0;
    if (shader) gx.Uniform2f(gU.mat, 0.85f, 0.0f);
    glBegin(GL_QUADS);
    // secao triangular (prisma): A (lado +x), B (lado -x), T (apice para tras); afunila ate a ponta
    auto vtx = [&](int k, int i, int corner, float sh, float nx, float nz) {
        const float t = float(i) / float(NR - 1);
        const float w = hwid * std::pow(1.0f - t, 0.85f) * (1.0f + 0.25f * (1.0f - t)), th = w * 0.35f;
        float x = Cc[k][i][0], y = Cc[k][i][1], z = Cc[k][i][2];
        const float x0 = x, y0 = y;
        if (corner == 0) { x += E1[k][i][0] * w; y += E1[k][i][1] * w; z += surfZ(y0, x) - surfZ(y0, x0); }
        else if (corner == 1) { x -= E1[k][i][0] * w; y -= E1[k][i][1] * w; z += surfZ(y0, x) - surfZ(y0, x0); }
        else { y += E2[k][i][1] * th; z += E2[k][i][2] * th; }
        float o[3]; W(x, y, z, o, sstep((y - 1.52f) / 0.22f));
        const float g = sh * (0.96f + 0.04f * (1.0f - t));
        glColor3f(g, g, g);
        glNormal3f(F[0] * (-nz) * 0.7f + Lf[0] * nx * 0.6f, 0.5f, F[1] * (-nz) * 0.7f + Lf[1] * nx * 0.6f);
        if (ownTex) glTexCoord2f((float(k) + (corner == 0 ? 0.0f : corner == 1 ? 1.0f : 0.5f)) / float(NC), 0.04f + 0.92f * t);
        else glTexCoord2f(0.53f + 0.44f * float(k) / float(NC - 1), 0.515f + 0.085f * t * 0.95f);
        glVertex3fv(o);
    };
    for (int k = 0; k < NC; ++k) {
        const float sh = (k & 1) ? 1.0f : 0.97f;
        for (int i = 0; i + 1 < NR; ++i) {
            // face esquerda (A-T) e direita (T-B), com normais inclinadas para cada lado
            vtx(k, i, 0, sh * 0.95f, 0.55f, 0.8f); vtx(k, i, 2, sh * 0.95f, 0.55f, 0.8f); vtx(k, i + 1, 2, sh * 0.95f, 0.55f, 0.8f); vtx(k, i + 1, 0, sh * 0.95f, 0.55f, 0.8f);
            vtx(k, i, 2, sh, -0.55f, 0.8f); vtx(k, i, 1, sh, -0.55f, 0.8f); vtx(k, i + 1, 1, sh, -0.55f, 0.8f); vtx(k, i + 1, 2, sh, -0.55f, 0.8f);
        }
    }
    glEnd();
    if (shader) gx.Uniform2f(gU.mat, 0.80f, 0.0f);
    useTex(-1, shader);
    if (cullWas) glEnable(GL_CULL_FACE);
}
void drawFigureStrands(const chr::Body& body, const chr::Character& c, const char* slot, float yaw, const float pos[3], bool robe, const chr::Pose* pose, int skinId, bool shader) {
    // v0.21.9: "capa" = o manto do ocultista (so com o roupao); cabelo comprido so sem o capuz
    const bool cape = robe;
    if (!cape) return;   // v0.21.9: o cabelo agora e so textura da pele (sem fisica); a simulacao de fios fica apenas no manto do ocultista
    const float pdx = pos[0] - gBody.pos[0], pdz = pos[2] - gBody.pos[2];
    if (pdx * pdx + pdz * pdz > 45.0f * 45.0f) return;
    const chr::ModelScale ms = chr::toModelScale(body);
    const float yr = yaw * kDeg2Rad;
    const float F[2] = {-std::sin(yr), -std::cos(yr)}, Lf[2] = {-std::cos(yr), std::sin(yr)}, back[2] = {-F[0], -F[1]};
    // ponto do modelo -> mundo, com a mesma cadeia de transformacoes do corpo (cabeca em torno do pescoco, tronco em torno do quadril)
    auto W = [&](float mx, float my, float mz, float* o, float headW = 1.0f) {
        if (pose) {
            const float ra = 0.017453292f;
            float x = mx, y = my - chr::kNeckY, z = mz;
            float a = -pose->headPitch * ra * headW, ca = std::cos(a), sa = std::sin(a);
            float y1 = y * ca - z * sa, z1 = y * sa + z * ca; y = y1; z = z1;
            a = pose->headYaw * ra * headW; ca = std::cos(a); sa = std::sin(a);
            float x1 = x * ca + z * sa; z1 = -x * sa + z * ca; x = x1; z = z1;
            y += chr::kNeckY - chr::kHipY;
            a = pose->lean * ra; ca = std::cos(a); sa = std::sin(a);
            y1 = y * ca - z * sa; z1 = y * sa + z * ca; y = y1; z = z1;
            a = -pose->roll * ra; ca = std::cos(a); sa = std::sin(a);
            x1 = x * ca - y * sa; y1 = x * sa + y * ca; x = x1; y = y1;
            mx = x; my = y + chr::kHipY + pose->pelvis; mz = z;
        }
        o[0] = pos[0] + (Lf[0] * mx + F[0] * mz) * ms.xz; o[1] = pos[1] + my * ms.y; o[2] = pos[2] + (Lf[1] * mx + F[1] * mz) * ms.xz; };
    FigStrands& fs = gStrands[slot];
    const Uint32 now = SDL_GetTicks();
    const bool fresh = !fs.cape[0].init;
    const float dtS = fresh ? 0.0f : float(now - fs.last) * 0.001f;
    const bool stale = !fresh && dtS > 0.5f;
    fs.last = now;
    const float fig[2] = {pos[0], pos[2]};
    // passo variavel (dt real do quadro, ate 1/15 s, dividido em subpassos <= 1/30 s): o amortecimento/rigidez sao exponenciais (estaveis)
    // e nao ha "ajuste de fase" entre a simulacao e o quadro (o passo fixo de 1/60 s dava tremor quando o FPS nao era multiplo).
    float simDt = (fresh || stale) ? 0.0f : std::fmin(dtS, 0.066f);
    int nSub = simDt < 0.0005f ? 0 : int(std::ceil(simDt / (1.0f / 30.0f)));
    const float sdt = nSub ? simDt / float(nSub) : 0.0f;
    if (simDt < 0.0005f && !(fresh || stale)) fs.last = now - Uint32(dtS * 1000.0f);   // quadros muito curtos (2a passada) acumulam tempo
    auto sstep = [](float t) { t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); return t * t * (3.0f - 2.0f * t); };
    const float cx[5] = {-0.27f, -0.135f, 0.0f, 0.135f, 0.27f};
    if (cape) {   // manto: 5 fios dos ombros ate perto dos joelhos; repouso = pendurado atras do corpo, alargando para baixo
        const float seg = (1.56f - 0.30f) * ms.y / 5.0f, segM = (1.56f - 0.30f) / 5.0f;
        for (int k = 0; k < 5; ++k) {
            float r[3]; W(cx[k], 1.56f, -0.20f, r, 0.0f);
            strand::Chain& ch = fs.cape[k];
            float rest[6][3];
            for (int i = 0; i < 6; ++i) { const float t = float(i) / 5.0f; W(cx[k] * (1.0f + 0.30f * t), 1.56f - segM * float(i), -(0.215f + 0.17f * t), rest[i], 0.0f); }
            if (!ch.init || stale) strand::reset(ch, r, 6, seg);
            for (int s2 = 0; s2 < nSub; ++s2) {
                strand::stepShaped(ch, r, rest, sdt, 16.0f, 3.0f, 3.5f, 3.0f);
                for (int i = 1; i < ch.n; ++i) if (ch.p[i][1] < pos[1] + 0.02f) { ch.p[i][1] = pos[1] + 0.02f; ch.o[i][1] = ch.p[i][1]; }
            }
        }
    }
    const GLboolean cullWas = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_CULL_FACE);
    const float nrm[3] = {back[0] * 0.8f, 0.5f, back[1] * 0.8f};
    glBegin(GL_QUADS);
    if (cape) {
        const float c0[3] = {0.075f, 0.055f, 0.105f}, c1[3] = {0.045f, 0.035f, 0.075f}, ch[3] = {0.34f, 0.12f, 0.55f};
        drawClothStrips(fs.cape, 5, 6, c0, c1, ch, 0.28f, nrm);
    }
    glEnd();
    if (cullWas) glEnable(GL_CULL_FACE);
}
// v0.21.9: sombra do personagem: mancha macia (leque radial com alfa 0.42 no centro -> 0 na borda) colada ao chao, vertice a vertice (acompanha a ladeira/piso da caverna).
void drawBlobShadow(const chr::Body& body, const float pos[3], bool shader) {
    const float r = std::max(0.55f, body.radius * 3.0f);
    const GLboolean fogWas = glIsEnabled(GL_FOG), litWas = glIsEnabled(GL_LIGHTING);
    const float ddx = pos[0] - gBody.pos[0], ddz = pos[2] - gBody.pos[2];
    const float fade = std::fmax(0.0f, 1.0f - std::sqrt(ddx * ddx + ddz * ddz) / 70.0f);   // some com a distancia (nevoa)
    if (fade <= 0.01f) return;
    if (shader) gx.UseProgram(0);   // o programa de cena grava alfa 1: a mancha usa o pipeline fixo (sem luz, sem nevoa)
    glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    const int N = 16;
    float gx0[N + 1], gz0[N + 1];
    for (int i = 0; i <= N; ++i) { const float a = 6.2831853f * float(i) / float(N); gx0[i] = std::cos(a); gz0[i] = std::sin(a); }
    auto V = [&](float k, int i, float al) {
        const float x = pos[0] + gx0[i] * r * k, z = pos[2] + gz0[i] * r * k;
        float g = groundFor(x, z, pos[1] + 0.4f);
        if (g > pos[1] + 0.5f || g < pos[1] - 1.2f) g = pos[1];   // sob a rocha (caverna) groundFor cairia no relevo da colina: sem "linha" ate a superficie
        glColor4f(0.0f, 0.0f, 0.0f, al * fade);
        glVertex3f(x, g + 0.035f, z);
    };
    glBegin(GL_TRIANGLES);   // miolo: leque ate 55% do raio
    for (int i = 0; i < N; ++i) { V(0.0f, i, 0.50f); V(0.55f, i, 0.36f); V(0.55f, i + 1, 0.36f); }
    glEnd();
    glBegin(GL_QUADS);       // anel externo: 55% -> 100% (alfa 0)
    for (int i = 0; i < N; ++i) { V(0.55f, i, 0.36f); V(1.0f, i, 0.0f); V(1.0f, i + 1, 0.0f); V(0.55f, i + 1, 0.36f); }
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    if (litWas) glEnable(GL_LIGHTING);
    if (fogWas) glEnable(GL_FOG);
    if (shader) gx.UseProgram(gProg);
}
void drawFigure(const chr::Body& body, const chr::Character& c, const char* slot, float yaw, const float pos[3], const float hand[2][3], bool shader, float tilt = 0.0f, const anim::Gait* gait = nullptr, const PlayerBody::Extra* fe = nullptr, bool robe = false) {
    const chr::Sex sex = c.sex;
    const int skinId = skinTexId(c, slot);
    if (!shader) gTexGL.begin(gTex);
    useTex(skinId, shader);
    if (shader) { gx.Uniform1f(gU.ground, 0.0f); gx.Uniform2f(gU.mat, 0.80f, 0.0f); }
    aoCoord(1.0f);   // sem oclusao baked (texcoord1.x)
    glPushMatrix();
    glTranslatef(pos[0], pos[1], pos[2]);
    if (tilt > 0.5f) {   // caido: tomba para tras em torno do eixo dos ombros (pes no chao)
        const float yr = yaw * kDeg2Rad;
        glTranslatef(0.0f, body.radius * 0.9f * std::fmin(1.0f, tilt / 90.0f), 0.0f);
        glRotatef(tilt, std::cos(yr), 0.0f, -std::sin(yr));
    }
    chr::Pose pose;
    float h2[2][3] = {{hand[0][0], hand[0][1], hand[0][2]}, {hand[1][0], hand[1][1], hand[1][2]}};
    if (gait && gait->init && tilt <= 0.5f) {   // v0.21.3: pernas por IK, tronco inclinado, maos balancando em oposicao
        for (int i = 0; i < 2; ++i) { pose.thigh[i] = gait->leg[i].thigh; pose.flex[i] = gait->leg[i].flex; }
        pose.pelvis = gait->pelvis; pose.lean = (fe && fe->noLean) ? 0.0f : gait->lean;
        pose.roll = (fe && fe->noLean) ? 0.0f : gait->bank; pose.skirt = gait->skirt;   // v0.21.7: banking e balanco da saia
        pose.headYaw = gait->headLagYaw; pose.headPitch = gait->headLagPitch;          // v0.21.7: a cabeca atrasa em aceleracao/giro
        if (fe) { pose.headYaw += fe->headYaw; pose.headPitch += fe->headPitch; }
        if (!(fe && fe->armsDone)) armPose(body, yaw, *gait, h2);
    }
    gPreview.drawBody(body, sex, skinColor(skinId, c), yaw, (gait && gait->init && tilt <= 0.5f) ? &pose : nullptr);
    if (robe && gTexRobe >= 0) {   // v0.21.6: roupao de ocultista por cima
        useTex(gTexOn ? gTex.resolve(gTexRobe, 0) : -1, shader);
        gPreview.drawRobe(body, yaw, (gait && gait->init && tilt <= 0.5f) ? &pose : nullptr);
    }
    useTex(-1, shader);
    gPreview.drawHands(body, c.skinRGB, h2);
    glPopMatrix();
    if (tilt <= 0.5f) { useTex(-1, shader); drawBlobShadow(body, pos, shader); }   // v0.21.9: sombra do personagem no chao
    if (tilt <= 0.5f) { if (!robe) drawHairLocks(body, c, slot, yaw, pos, (gait && gait->init) ? &pose : nullptr, skinId, shader); useTex(-1, shader); drawFigureStrands(body, c, slot, yaw, pos, robe && gTexRobe >= 0, (gait && gait->init) ? &pose : nullptr, skinId, shader); }   // v0.21.9: capa (Neanderthal) e cabelo comprido
    if (!shader) gTexGL.end();
}

void drawFigures(const Env& env, const Camera& cam, bool shader) {
    const float maxD2 = env.viewDist * env.viewDist;
    for (size_t bi = 0; bi < gBots.size(); ++bi) {
        Bot& b = gBots[bi];
        const float dx = b.x - cam.pos[0], dz = b.z - cam.pos[2];
        if (dx * dx + dz * dz > maxD2) continue;   // alem da nevoa
        if (underRoof(b.x, b.z, b.y + 0.5f)) continue;   // v0.21.6: sob o teto: desenhado no passe da caverna
        const float pos[3] = {b.x, b.y, b.z};
        char slot[16];
        std::snprintf(slot, sizeof slot, "PC_BOT%d", int(bi));
        float tilt = b.dead ? 90.0f : 0.0f;
        if (!b.dead && b.downT > 0.0f) tilt = 90.0f * std::fmin(1.0f, std::fmin((kDownTime - b.downT) / 0.25f, b.downT / 0.45f));
        drawFigure(b.b, b.c, slot, b.yaw, pos, b.hand, shader, tilt, &b.gait, nullptr, b.robe);
    }
    if (gBody.on && !gInCave) drawFigure(gBody.b, gBody.ch, "PC_PLAYER", gBody.yaw, gBody.pos, gBody.hand, shader, 0.0f, gBody.gait, &gBody.fe, gRobePlayer);   // v0.19.1: dentro da caverna o corpo e desenhado no passe da caverna (luz unica; antes alternava branco/preto)
}

// Copas visiveis (gVisible): Foliage Cards, 3 passadas por textura (folhosa, conifera, conifera nevada).
// Material: Double-Sided (sem culling) + Alpha Test binario (limiar 0,5; shader: discard, fixo: glAlphaFunc). Sem blend,
// sem ordenacao: o z-buffer resolve tudo. Cor/sombreamento interno: por vertice (dentro das display lists).
void drawCrowns(bool shader, const Camera& cam) {
    if (shader) {   // folhagem fosca (sem brilho de metal), sem lightmap do chao, normal fixa nos dois lados
        gx.Uniform1f(gU.ground, 0.0f);
        gx.Uniform2f(gU.mat, 1.0f, 0.0f);
        gx.Uniform1f(gU.soft, 1.0f);
    }
    const int texId[3] = {gTexBroad, gTexConifer, gTexConiferSnow >= 0 ? gTexConiferSnow : gTexConifer};
    for (int pass = 0; pass < 3; ++pass) {
        if (texId[pass] < 0) continue;
        useTex(gTex.resolve(texId[pass], 0), shader, true);
        for (int i : gVisible) {
            const Tree& t = gTrees[i];
            const int m = t.species == kBroad ? 0 : (t.snow ? 2 : 1);
            if (m != pass || t.kind == kKindDead) continue;
            const float dx = t.x - cam.pos[0], dz = t.z - cam.pos[2];
            drawCrown(t, dx * dx + dz * dz);
        }
    }
    if (shader) gx.Uniform1f(gU.soft, 0.0f);
    useTex(-1, shader);
}

// ------------------------------------------------------- arbustos e grama
// PLANOS CRUZADOS (crossed planes / foliage cards) com ALPHA TEST: 2 quadrados verticais a 90 graus (3 a 60 graus de perto)
// que se atravessam no eixo, Double-Sided (sem culling), textura recortada ({BUSH, {SHRUB, {GRASSTUFT, {GRASSDRY): o canal
// alfa da a forma e o z-buffer resolve tudo (sem blend, sem ordenar). Visto de qualquer lado ha sempre um plano de frente,
// e o cruzamento simula volume sem billboard por quadro (a geometria e fixa, em display lists; a CPU so posiciona cada um).
// Arbusto: sem colisao. Grama: touceiras pequenas e muitas, so perto (somem encolhendo na borda, sem "pipoco").
// Iluminacao: normal "arredondada" (levemente para fora, mais para cima), igual dos dois lados; sombra de arvores/AO pelo
// lightmap do chao (uGround = 1), entao arbusto e grama escurecem sob as copas como o terreno.
struct Shrub { float x, y, z, w; bool snow; uint8_t variant; uint8_t sp = 0; };   // sp: especie (0 comum, 1 nevado, 2 flores, 3 outonal, 4 samambaia)   // base no chao, largura (m), tipo, variante da lista
std::vector<Shrub> gShrubs;
constexpr int kShrubCount = 2400;
constexpr int kShrubVariants = 6;
constexpr int kGrassVariants = 8;
constexpr int kCardNear = 2;   // 2 listas por forma: 0 = de perto (3 planos), 1 = longe (2 planos)
GLuint gListShrub[5][kCardNear][kShrubVariants] = {};   // por especie (ver Shrub::sp)
GLuint gListGrass[kCardNear][kGrassVariants] = {};

// `planes` quadrados verticais de largura 1 e altura `height`, girados de rot0 + k*pi/planes em torno do eixo Y.
// colBase/shade: cor por vertice (base -> topo); aoBase: AO baked na base (so no caminho shader).
void emitCrossedCards(int planes, float rot0, float height, float shade, float colBase, float aoBase) {
    glBegin(GL_QUADS);
    for (int k = 0; k < planes; ++k) {
        const float a = rot0 + float(k) * kPi / float(planes), ca = std::cos(a), sa = std::sin(a);
        const float ax = 0.5f * ca, az = 0.5f * sa;
        for (int v = 0; v < 4; ++v) {
            const bool right = v == 1 || v == 2, top = v >= 2;
            const float sg = right ? 1.0f : -1.0f;
            glNormal3f(sg * ca * 0.35f, 0.94f, sg * sa * 0.35f);
            const float c = top ? shade : shade * colBase;
            glColor3f(c, c, c);
            aoCoord(top ? 1.0f : aoBase);
            glTexCoord2f(right ? 1.0f : 0.0f, top ? 0.0f : 1.0f);   // v = 1 na base, 0 no topo
            glVertex3f(sg * ax, top ? height : 0.0f, sg * az);
        }
    }
    glEnd();
}

void buildFoliageCards() {   // depois de initShaders (usa glMultiTexCoord para o AO)
    const float kSpAsp[5] = {kBushAspect, kShrubAspect, kFlowerAspect, kAutumnAspect, kFernAspect};
    for (int ty = 0; ty < 5; ++ty)
        for (int lod = 0; lod < kCardNear; ++lod)
            for (int v = 0; v < kShrubVariants; ++v) {
                GLuint& L = gListShrub[ty][lod][v];
                if (L) glDeleteLists(L, 1);
                L = glGenLists(1);
                glNewList(L, GL_COMPILE);
                emitCrossedCards(lod == 0 ? 3 : 2, 0.52f * float(v) + 0.2f * float(ty), 1.0f / kSpAsp[ty], 1.0f, 1.0f, 0.55f);
                glEndList();
            }
    for (int lod = 0; lod < kCardNear; ++lod)
        for (int v = 0; v < kGrassVariants; ++v) {
            GLuint& L = gListGrass[lod][v];
            if (L) glDeleteLists(L, 1);
            L = glGenLists(1);
            glNewList(L, GL_COMPILE);
            // brilho por variante (0,78..1,0): quebra a uniformidade; base mais escura (encosta no chao)
            emitCrossedCards(lod == 0 ? 3 : 2, 0.41f * float(v), 1.0f / kGrassTuftAspect, 0.78f + 0.22f * float(v) / float(kGrassVariants - 1), 0.62f, 0.70f);
            glEndList();
        }
}

// Transicao: o tipo de cada arbusto e sorteado pela neve local (snowAt), entao arbustos comuns e nevados se misturam na faixa
// entre os biomas: so comuns na floresta, so nevados na neve, mistos no meio.
void generateShrubs(unsigned seed) {
    // v0.22.4: POSICIONAL (como as arvores): celulas de 8 m alinhadas ao mundo, 2 tentativas por celula, sorteio pelo hash da celula;
    // o mesmo arbusto aparece no mesmo lugar em qualquer janela (sem "reembaralhar" ao trocar de janela)
    (void)seed;
    gShrubs.clear();
    constexpr double kC = 8.0;
    const long long c0x = (long long)std::floor((gOx - kWorldHalf) / kC), c1x = (long long)std::floor((gOx + kWorldHalf) / kC);
    const long long c0z = (long long)std::floor((gOz - kWorldHalf) / kC), c1z = (long long)std::floor((gOz + kWorldHalf) / kC);
    for (long long cz = c0z; cz <= c1z; ++cz)
        for (long long cx = c0x; cx <= c1x; ++cx) {
            CellRng u(macro::hash2(int32_t(((cx % 423625LL) + 423625LL) % 423625LL), int32_t(cz), 0x5B1u));
            for (int k = 0; k < 2; ++k) {
                const float rx = u.f(), rz = u.f(), r1 = u.f(), r2 = u.f(), r3 = u.f(), rw = u.f(), rv = u.f();
                if (int(gShrubs.size()) >= 3200) return;
                const float x = float((double(cx) + double(rx)) * kC - gOx), z = float((double(cz) + double(rz)) * kC - gOz);
                if (std::fabs(x) > kWorldHalf - 2.0f || std::fabs(z) > kWorldHalf - 2.0f) continue;
                if (slopeAt(x, z) > 0.6f || (gWinCave >= 0 && std::hypot(x, z) < kSpawnClear) || nearCaveEntrance(x, z, 6.0f) || infraClear(x, z)) continue;
                if (heightAt(x, z) < gYoff + 0.4f || wetLocal(x, z) || r1 > std::fmin(1.0f, ecoAt(x, z).shrub)) continue;   // agua / bioma sem arbustos
                const float sn = snowAt(x, z);
                if (sn > 0.15f && r2 > 0.55f + 0.45f * (1.0f - sn)) continue;   // neve: um pouco mais rala que a floresta
                bool blocked = false;
                forTreesNear(x, z, 3.0f, [&](const Tree& t) { if (std::hypot(x - t.x, z - t.z) < t.trunkR + 0.7f) blocked = true; });
                if (blocked) continue;
                const bool snowy = r3 < smooth(0.25f, 0.75f, sn);
                // v0.22.6: especie pelo bioma (flores roxas / arbusto outonal / samambaia substituem parte dos arbustos comuns)
                uint8_t sp = snowy ? 1 : 0;
                float w = snowy ? 1.1f + 1.0f * rw : 2.2f + 1.8f * rw;
                if (!snowy) {
                    const macro::Local Lb = macro::sample(gOx + double(x), gOz + double(z));
                    float pf = 0.0f, pa = 0.0f, pn = 0.0f;   // prob. de flores, outonal, samambaia
                    switch (Lb.biome) {
                        case 3:  pa = 0.10f; pn = 0.20f; break;
                        case 4:  pf = 0.05f; pa = 0.10f; pn = 0.30f; break;
                        case 5:  pf = 0.10f; pa = 0.25f; pn = 0.20f; break;
                        case 6:  pf = 0.05f; pa = 0.15f; pn = 0.55f; break;
                        case 7:  pf = 0.15f; pn = 0.50f; break;
                        case 8:  pf = 0.10f; pn = 0.70f; break;
                        case 9:  pf = 0.55f; pa = 0.10f; break;
                        case 10: pf = 0.40f; break;
                        case 11: pf = 0.50f; pa = 0.15f; break;
                        case 12: pf = 0.15f; break;
                        case 15: pf = 0.05f; pn = 0.60f; break;
                        default: break;
                    }
                    const float rp = macro::hash2(int32_t(((cx % 423625LL) + 423625LL) % 423625LL), int32_t(cz), 0x5C7u + uint32_t(k)) / 4294967296.0f;
                    if (rp < pf) { sp = 2; w = 1.5f + 0.9f * rw; }
                    else if (rp < pf + pa) { sp = 3; w = 1.7f + 1.2f * rw; }
                    else if (rp < pf + pa + pn) { sp = 4; w = 1.3f + 1.1f * rw; }
                }
                Shrub sh{x, heightAt(x, z) - 0.05f, z, w, snowy, uint8_t(uint32_t(rv * 1000.0f) % uint32_t(kShrubVariants))};
                sh.sp = sp;
                gShrubs.push_back(sh);
            }
        }
}

// Grama: touceiras em manchas (ruido de baixa frequencia = clareiras e trechos ralos), longe de troncos, so em terreno
// caminhavel e abaixo da zona de pico; no bioma de neve vira capim seco/palido e rareia na neve funda.
struct Grass { float x, y, z, w, h; uint8_t variant; };
std::vector<Grass> gGrass[2];   // [0] verde ({GRASSTUFT), [1] seco do bioma de neve ({GRASSDRY)
constexpr int   kGrassCount = 48000;
constexpr float kGrassFar   = 34.0f;    // alem disso nao desenha
constexpr float kGrassFull  = 26.0f;    // tamanho cheio ate aqui; entre 26 e 34 m encolhe ate sumir
constexpr float kGrassNear  = 10.0f;    // abaixo disso: 3 planos
constexpr int   kGrassMaxDraw = 2200;   // teto por quadro (protege a CPU/GPU fracas)

bool generateGrass(unsigned seed, int& cur, bool all) {   // v0.22.4: reentrante (cur = linha de celulas)
    // v0.22.4: POSICIONAL: celulas de 4 m alinhadas ao mundo, 8 tentativas por celula (hash da celula); mancha por ruido periodico global
    (void)seed;
    if (cur == 0) for (auto& v : gGrass) v.clear();
    constexpr double kC = 4.0;
    constexpr int kPGrass = 308090;   // celulas de ruido por mundo (~11 m)
    const long long c0x = (long long)std::floor((gOx - kWorldHalf) / kC), c1x = (long long)std::floor((gOx + kWorldHalf) / kC);
    const long long c0z = (long long)std::floor((gOz - kWorldHalf) / kC), c1z = (long long)std::floor((gOz + kWorldHalf) / kC);
    int placed = int(gGrass[0].size() + gGrass[1].size());
    const long long zEnd = all ? c1z : std::min(c1z, c0z + cur + 11);
    for (long long cz = c0z + cur; cz <= zEnd; ++cz)
        for (long long cx = c0x; cx <= c1x; ++cx) {
            const double gcx = (double(cx) + 0.5) * kC, gcz = (double(cz) + 0.5) * kC;
            const float lcx = float(gcx - gOx), lcz = float(gcz - gOz);
            if (std::fabs(lcx) > kWorldHalf + 2.0f || std::fabs(lcz) > kWorldHalf + 2.0f) continue;
            const EcoNode eco = ecoAt(lcx, lcz);
            if (eco.grass <= 0.001f) continue;                             // bioma sem grama (deserto, gelo): a celula inteira e pulada
            const float patch = macro::fbmP(gcx, gcz, kPGrass, 2, 41u);   // ~0..1, manchas de ~10 m
            const float pk = smooth(0.30f, 0.62f, patch) * 0.9f + 0.10f;
            CellRng u(macro::hash2(int32_t(((cx % 847250LL) + 847250LL) % 847250LL), int32_t(cz), 0x6A5u));
            for (int k = 0; k < 8; ++k) {
                const float rx = u.f(), rz = u.f(), r1 = u.f(), r2 = u.f(), r3 = u.f(), r4 = u.f(), rw = u.f(), rh = u.f(), rv = u.f(), rd = u.f();
                if (placed >= kGrassCount) return true;
                const float x = float((double(cx) + double(rx)) * kC - gOx), z = float((double(cz) + double(rz)) * kC - gOz);
                if (std::fabs(x) > kWorldHalf - 1.0f || std::fabs(z) > kWorldHalf - 1.0f) continue;
                const float gh = heightAt(x, z);
                if (slopeAt(x, z) > 0.65f || (gWinCave >= 0 && std::hypot(x, z) < 4.0f) || nearCaveEntrance(x, z, 1.0f) || infraClear(x, z)) continue;   // sem grama sobre a vala
                if (gh < gYoff + 0.4f || wetLocal(x, z) || r1 < smooth(300.0f, 400.0f, gh - gYoff)) continue;   // agua; picos: rocha/neve, sem grama
                if (r2 > std::fmin(1.0f, eco.grass)) continue;
                const float sn = snowAt(x, z);
                if (r3 < 0.65f * smooth(0.55f, 1.0f, sn)) continue;           // neve funda: bem mais rala
                if (r4 > pk) continue;
                bool blocked = false;
                forTreesNear(x, z, 3.0f, [&](const Tree& t) { if (std::hypot(x - t.x, z - t.z) < t.trunkR + 0.25f) blocked = true; });
                if (blocked) continue;
                const bool dry = rd < std::fmax(smooth(0.25f, 0.75f, sn), eco.dry);
                const float w = 0.85f + 0.70f * rw;   // touceira larga (aspecto ~2,3:1)
                gGrass[dry ? 1 : 0].push_back({x, gh - 0.03f, z, w, w * (0.75f + 0.50f * rh), uint8_t(uint32_t(rv * 1000.0f) % uint32_t(kGrassVariants))});
                ++placed;
            }
        }
    cur = int(zEnd - c0z) + 1;
    return zEnd >= c1z;
}

void drawShrubs(const Env& env, const Camera& cam, bool shader) {
    if (gShrubs.empty() || !gTexOn) return;
    const float maxD2 = env.viewDist * env.viewDist;
    for (int pass = 0; pass < 5; ++pass) {
        const int tx = gTexSp[pass];
        if (tx < 0) continue;
        useTex(gTex.resolve(tx, 0), shader);
        if (shader) { gx.Uniform1f(gU.ground, 1.0f); gx.Uniform2f(gU.mat, 0.90f, 0.0f); gx.Uniform1f(gU.soft, 1.0f); }
        for (const Shrub& s : gShrubs) {
            if (s.sp != pass) continue;
            const float dx = cam.pos[0] - s.x, dz = cam.pos[2] - s.z, d2 = dx * dx + dz * dz;
            if (d2 > maxD2 || d2 < 0.04f) continue;
            if (!frustumSphere(s.x, s.y + 0.5f * s.w, s.z, 0.9f * s.w)) continue;   // fora do campo de visao
            glPushMatrix();
            glTranslatef(s.x, s.y, s.z);
            glScalef(s.w, s.w, s.w);
            glCallList(gListShrub[pass][d2 < 22.0f * 22.0f ? 0 : 1][s.variant]);
            glPopMatrix();
        }
    }
    if (shader) { gx.Uniform1f(gU.ground, 0.0f); gx.Uniform1f(gU.soft, 0.0f); }
    useTex(-1, shader);
}

void drawGrass(const Env& env, const Camera& cam, bool shader) {
    if (!gTexOn) return;
    (void)env;
    int budget = kGrassMaxDraw;
    for (int pass = 0; pass < 2 && budget > 0; ++pass) {
        const int tx = pass == 0 ? gTexGrass : gTexGrassDry;
        if (tx < 0 || gGrass[pass].empty()) continue;
        useTex(gTex.resolve(tx, 0), shader);
        if (shader) { gx.Uniform1f(gU.ground, 1.0f); gx.Uniform2f(gU.mat, 0.95f, 0.0f); gx.Uniform1f(gU.soft, 1.0f); }
        glColor3f(1.0f, 1.0f, 1.0f);
        for (const Grass& g : gGrass[pass]) {
            const float dx = g.x - cam.pos[0], dz = g.z - cam.pos[2], d2 = dx * dx + dz * dz;
            if (d2 > kGrassFar * kGrassFar) continue;
            if (!frustumSphere(g.x, g.y + 0.5f * g.h, g.z, 0.8f * g.w + 0.5f * g.h)) continue;   // fora do campo de visao
            if (--budget < 0) break;
            const float sc = d2 > kGrassFull * kGrassFull ? smooth(kGrassFar, kGrassFull, std::sqrt(d2)) : 1.0f;
            glPushMatrix();
            glTranslatef(g.x, g.y, g.z);
            glScalef(g.w * sc, g.h * sc, g.w * sc);
            glCallList(gListGrass[d2 < kGrassNear * kGrassNear ? 0 : 1][g.variant]);
            glPopMatrix();
        }
    }
    if (shader) { gx.Uniform1f(gU.ground, 0.0f); gx.Uniform1f(gU.soft, 0.0f); }
    useTex(-1, shader);
}

// ================================================================== CAVERNA (v0.17)
// A partida comeca dentro da caverna (cave.h: BSP + salas e conectores). A boca da caverna fica na floresta, perto da origem:
// andar para dentro dela leva a caverna (e subir a rampa da caverna leva de volta a boca). Dentro da caverna so ela e
// desenhada (pipeline fixo, luz assada na malha + lanterna + fogueira): custo baixo, sem ceu, sombras nem volumetrico.
GLuint gListBox = 0;   // cubo unitario centrado na origem (boca da caverna)

void buildBox() {
    if (gListBox) glDeleteLists(gListBox, 1);
    gListBox = glGenLists(1);
    glNewList(gListBox, GL_COMPILE);
    glBegin(GL_QUADS);
    for (int k = 0; k < 3; ++k) {
        for (int s = -1; s <= 1; s += 2) {
            const int u = (k + 1) % 3, v = (k + 2) % 3;
            float n[3] = {0, 0, 0};
            n[k] = float(s);
            const float cu[4] = {-0.5f, 0.5f, 0.5f, -0.5f}, cv[4] = {-0.5f, -0.5f, 0.5f, 0.5f};
            for (int i = 0; i < 4; ++i) {
                float p[3];
                p[k] = 0.5f * float(s); p[u] = cu[i]; p[v] = cv[i];
                glNormal3fv(n);
                aoCoord(1.0f);
                glTexCoord2f(cu[i] + 0.5f, cv[i] + 0.5f);
                glVertex3fv(p);
            }
        }
    }
    glEnd();
    glEndList();
}

// Dolmen: dois pilares, verga e um macico escuro atras (caixas de cor lisa, como as demais formas do jogo).
void drawMouth(bool shader) {
    if (!gMouth.on || gInCave) return;
    useTex(-1, shader);
    if (shader) { gx.Uniform1f(gU.ground, 0.0f); gx.Uniform2f(gU.mat, 0.90f, 0.0f); }
    aoCoord(1.0f);
    glPushMatrix();
    glTranslatef(gMouth.x, gMouth.y, gMouth.z);
    glRotatef(gMouth.rot, 0.0f, 1.0f, 0.0f);
    auto box = [&](float cx, float cy, float cz, float sx, float sy, float sz, float g) {
        glColor3f(g, g * 0.97f, g * 0.93f);
        glPushMatrix();
        glTranslatef(cx, cy, cz);
        glScalef(sx, sy, sz);
        glCallList(gListBox);
        glPopMatrix();
    };
    box(0.0f, 1.2f, -1.6f, 7.0f, 4.8f, 3.0f, 0.30f);    // macico (y -1,2 .. 3,6: afunda no relevo)
    box(-1.9f, 0.9f, 0.0f, 1.0f, 4.2f, 1.0f, 0.37f);    // pilar esquerdo
    box(1.9f, 0.9f, 0.0f, 1.0f, 4.2f, 1.0f, 0.37f);     // pilar direito
    box(0.0f, 3.35f, 0.0f, 5.1f, 0.7f, 1.2f, 0.34f);    // verga
    glColor3f(0.008f, 0.008f, 0.010f);                   // a porta: face escura
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
    aoCoord(1.0f); glVertex3f(-1.4f, 0.0f, -0.06f);
    aoCoord(1.0f); glVertex3f(1.4f, 0.0f, -0.06f);
    aoCoord(1.0f); glVertex3f(1.4f, 3.0f, -0.06f);
    aoCoord(1.0f); glVertex3f(-1.4f, 3.0f, -0.06f);
    glEnd();
    glPopMatrix();
}

// Malha da caverna em PEDACOS (12 x 12 celulas) por material, cada um com sua caixa em coordenadas de MUNDO: o frustum culling
// desenha so os pedacos que aparecem (a caverna inteira tem ~18 mil triangulos; numa tela costuma aparecer uma fracao).
struct CaveChunk { GLuint list[2][2] = {{0, 0}, {0, 0}}; float lo[3] = {}, hi[3] = {}; bool daylit = false; };   // list[material][aberta a ceu?]
std::vector<CaveChunk> gCaveChunks;
GLuint gCaveSil = 0;           // silhuetas da parede das sombras
float gSilLo[3] = {}, gSilHi[3] = {};
int gCaveDrawn = 0, gCaveCulled = 0;   // pedacos desenhados / pulados no ultimo quadro

void releaseCave() {
    for (CaveChunk& c : gCaveChunks) for (auto& row : c.list) for (GLuint& l : row) if (l) { glDeleteLists(l, 1); l = 0; }
    gCaveChunks.clear();
    if (gCaveSil) { glDeleteLists(gCaveSil, 1); gCaveSil = 0; }
}

// 1) Layout da caverna (sem GL) e posicao no mapa. Vem ANTES do terreno: o relevo se molda a ela.
void genCaveLayout(unsigned seed, bool want = true) {
    releaseCave();
    gMouth.on = false;
    gSite = CaveSite{};
    gHole.clear();
    gMoundV.clear();
    gCaveL.ok = false;
    if (!want) return;   // v0.22.3: janela livre (sem caverna)
    if (!cave::generate(gCaveL, seed)) {
        std::fprintf(stderr, "Caverna: geracao falhou (semente %u): o jogo comeca na floresta.\\n", seed);
        return;
    }
    placeCaveSite();
}

// 2) Malha e display lists (depois que o terreno definiu a altura do platô: oy so existe apos shapeCaveSite).
// v0.22.4: reentrante (fatias): estagio 0 = malha + agrupamento, 1 = listas por pedaco (4 por chamada), 2 = silhueta
constexpr int kCaveCh = 12, kCaveCn = (cave::kN + kCaveCh - 1) / kCaveCh;
struct BCState {
    int stage = 0, c = 0;
    std::unique_ptr<cave::Mesh> M;
    std::vector<size_t> tris[2][2][kCaveCn * kCaveCn];
    float lo[kCaveCn * kCaveCn][3], hi[kCaveCn * kCaveCn][3];
    size_t total = 0;
};
bool buildCave(BCState& S, bool all) {
    if (S.stage == 0) releaseCave();
    if (!gSite.on) return true;
    constexpr int kCh = kCaveCh, kCn = kCaveCn;
    const float offs[3] = {gSite.ox, gSite.oy, gSite.oz};
    cave::Mesh* M = S.M.get();
    if (S.stage == 0) {
    // celulas da caverna sob o buraco do terreno (so ali a vala fica sem teto; onde o terreno cobre, uma tampa de rocha)
    std::vector<uint8_t> skyHole(size_t(cave::kN) * size_t(cave::kN), 0);
    for (int cz = 0; cz < cave::kN; ++cz)
        for (int cx = 0; cx < cave::kN; ++cx)
            skyHole[size_t(cave::idx(cx, cz))] = holeAt(float(cx) + 0.5f + gSite.ox, float(cz) + 0.5f + gSite.oz) ? 1 : 0;
    S.M.reset(new cave::Mesh()); M = S.M.get();
    cave::buildMesh(gCaveL, *M, skyHole.data());
    // retangulo (local) da parte a ceu aberto: a geometria dentro dele recebe a luz DINAMICA da floresta
    float ox0 = 1e9f, ox1 = -1e9f, oz0 = 1e9f, oz1 = -1e9f;
    for (int cz = gCaveL.exitRect.z0; cz < gCaveL.exitRect.z1; ++cz)
        for (int cx = gCaveL.exitRect.x0; cx < gCaveL.exitRect.x1; ++cx) {
            const int a = cz * cave::kV + cx;
            if (std::fmin(std::fmin(gCaveL.cv[a], gCaveL.cv[a + 1]), std::fmin(gCaveL.cv[a + cave::kV], gCaveL.cv[a + cave::kV + 1])) < gCaveL.surfY - 0.001f) continue;
            ox0 = std::min(ox0, float(cx)); ox1 = std::max(ox1, float(cx + 1)); oz0 = std::min(oz0, float(cz)); oz1 = std::max(oz1, float(cz + 1));
        }
    auto inOpen = [&](const cave::Vtx& v) { return v.p[0] >= ox0 - 0.7f && v.p[0] <= ox1 + 0.7f && v.p[2] >= oz0 - 0.7f && v.p[2] <= oz1 + 0.7f; };
    auto& tris = S.tris;   // [material][aberta][pedaco] -> indice do 1o vertice de cada triangulo
    auto& lo = S.lo; auto& hi = S.hi;
    for (int c = 0; c < kCn * kCn; ++c) { for (int k = 0; k < 3; ++k) { lo[c][k] = 1e9f; hi[c][k] = -1e9f; } }
    for (int mt = 0; mt < 2; ++mt)
        for (size_t t = 0; t + 2 < M->v[mt].size(); t += 3) {
            const float cx = (M->v[mt][t].p[0] + M->v[mt][t + 1].p[0] + M->v[mt][t + 2].p[0]) / 3.0f;
            const float cz = (M->v[mt][t].p[2] + M->v[mt][t + 1].p[2] + M->v[mt][t + 2].p[2]) / 3.0f;
            const int ci = std::min(std::max(int(cx) / kCh, 0), kCn - 1), cj = std::min(std::max(int(cz) / kCh, 0), kCn - 1), c = cj * kCn + ci;
            const int open = 0;   // v0.18.3: a vala tem teto de pedra: toda a caverna usa a luz assada (nada fica a ceu aberto)
            tris[mt][open][c].push_back(t);
            for (int v = 0; v < 3; ++v)
                for (int k = 0; k < 3; ++k) { lo[c][k] = std::min(lo[c][k], M->v[mt][t + size_t(v)].p[k]); hi[c][k] = std::max(hi[c][k], M->v[mt][t + size_t(v)].p[k]); }
        }
    S.stage = 1;
    if (!all) return false;
    }
    auto& tris = S.tris;
    auto& lo = S.lo; auto& hi = S.hi;
    size_t& total = S.total;
    if (S.stage == 1) {
    int budget = 4;
    for (int c = S.c; c < kCn * kCn; ++c) {
        if (!all && budget <= 0) { S.c = c; return false; }
        bool any = false;
        for (int mt = 0; mt < 2; ++mt) for (int o = 0; o < 2; ++o) any = any || !tris[mt][o][c].empty();
        if (!any) continue;
        --budget;
        CaveChunk ck;
        for (int mt = 0; mt < 2; ++mt)
            for (int o = 0; o < 2; ++o) {
                if (tris[mt][o][c].empty()) continue;
                ck.list[mt][o] = glGenLists(1);
                glNewList(ck.list[mt][o], GL_COMPILE);
                glBegin(GL_TRIANGLES);
                for (size_t t : tris[mt][o][c])
                    for (size_t v = 0; v < 3; ++v) {
                        const cave::Vtx& x = M->v[mt][t + v];
                        if (o) glColor3f(0.92f, 0.92f, 0.92f); else glColor3fv(x.c);   // aberta: cor neutra (luz vem do sol/ambiente); fechada: luz assada
                        glNormal3fv(x.n); glTexCoord2fv(x.uv); glVertex3fv(x.p);
                    }
                glEnd();
                glEndList();
                total += tris[mt][o][c].size();
            }
        for (int k = 0; k < 3; ++k) { ck.lo[k] = lo[c][k] + offs[k] - 0.6f; ck.hi[k] = hi[c][k] + offs[k] + 0.6f; }
        const float ex0 = gSite.rx0 - 14.0f, ex1 = gSite.rx1 + 14.0f, ez0 = gSite.rz0 - 14.0f, ez1 = gSite.rz1 + 14.0f;
        ck.daylit = !(ck.hi[0] < ex0 || ck.lo[0] > ex1 || ck.hi[2] < ez0 || ck.lo[2] > ez1);
        gCaveChunks.push_back(ck);
    }
    S.stage = 2; S.c = 0;
    if (!all) return false;
    }
    gCaveSil = glGenLists(1);
    glNewList(gCaveSil, GL_COMPILE);
    glBegin(GL_TRIANGLES);
    for (int k = 0; k < 3; ++k) { gSilLo[k] = 1e9f; gSilHi[k] = -1e9f; }
    for (size_t i = 0; i + 2 < M->sil.size(); i += 3) {
        glVertex3f(M->sil[i], M->sil[i + 1], M->sil[i + 2]);
        for (int k = 0; k < 3; ++k) { gSilLo[k] = std::min(gSilLo[k], M->sil[i + size_t(k)] + offs[k]); gSilHi[k] = std::max(gSilHi[k], M->sil[i + size_t(k)] + offs[k]); }
    }
    glEnd();
    glEndList();
    std::printf("Caverna no mapa: %zu salas, %zu triangulos em %zu pedacos, tentativa %d, deslocamento (%.0f, %.1f, %.0f), platô y=%.2f; rampa x[%.0f..%.0f] z[%.0f..%.0f], subindo para (%.0f, %.0f)\n", gCaveL.rooms.size(), total,
                gCaveChunks.size(), gCaveL.attempt, double(gSite.ox), double(gSite.oy), double(gSite.oz), double(gSite.padY),
                double(gSite.rx0), double(gSite.rx1), double(gSite.rz0), double(gSite.rz1), double(gCaveL.exitDX), double(gCaveL.exitDZ));
    return true;
}

void drawCaveFire(const Camera& cam, float t) {
    const float bx = gCaveL.fireX, bz = gCaveL.fireZ, by = cave::floorAt(gCaveL, bx, bz) + cave::kFireTop + 1.10f * cave::kBigBrazScale;   // v0.20.0: no alto do braseiro grande
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    for (int k = 0; k < 3; ++k) {
        const float ph = t * (7.0f + 2.3f * float(k)) + 1.7f * float(k);
        const float h = (0.85f + 0.12f * float(k)) * (1.0f + 0.18f * std::sin(ph) + 0.10f * std::sin(ph * 2.7f));
        const float w = 0.34f - 0.06f * float(k);
        const float sway = 0.08f * std::sin(ph * 1.3f);
        const float ox = float(k - 1) * 0.22f, oz = k == 1 ? 0.0f : 0.12f * float(k - 1);
        auto V = [&](float u, float v, float r, float g, float b, float a) {
            glColor4f(r, g, b, a);
            glVertex3f(bx + ox + cam.right[0] * u + cam.up[0] * v, by + cam.right[1] * u + cam.up[1] * v, bz + oz + cam.right[2] * u + cam.up[2] * v);
        };
        glBegin(GL_TRIANGLE_FAN);
        V(0.0f, h * 0.35f, 1.0f, 0.85f, 0.45f, 0.80f);
        V(-w, 0.0f, 1.0f, 0.45f, 0.10f, 0.55f);
        V(w, 0.0f, 1.0f, 0.45f, 0.10f, 0.55f);
        V(0.75f * w + sway, 0.55f * h, 1.0f, 0.55f, 0.12f, 0.35f);
        V(sway * 2.0f, h, 1.0f, 0.35f, 0.05f, 0.0f);
        V(-0.75f * w + sway, 0.55f * h, 1.0f, 0.55f, 0.12f, 0.35f);
        V(-w, 0.0f, 1.0f, 0.45f, 0.10f, 0.55f);
        glEnd();
    }
    const float gl = 0.16f + 0.03f * std::sin(t * 11.0f);   // brilho ao redor
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 0.55f, 0.2f, gl);
    glVertex3f(bx, by + 0.6f, bz);
    for (int i = 0; i <= 14; ++i) {
        const float a = 2.0f * kPi * float(i) / 14.0f, c = std::cos(a), s = std::sin(a);
        glColor4f(1.0f, 0.5f, 0.15f, 0.0f);
        glVertex3f(bx + (cam.right[0] * c + cam.up[0] * s) * 2.6f, by + 0.6f + (cam.right[1] * c + cam.up[1] * s) * 2.6f, bz + (cam.right[2] * c + cam.up[2] * s) * 2.6f);
    }
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// Passada da caverna (v0.18): desenhada NO MESMO quadro da floresta, em coordenadas de mundo (so um glTranslatef leva a grade local ate
// o lugar dela, embaixo do mapa). Pipeline fixo: a luz da fogueira e da luz do dia ja vem assada nas cores de vertice (material =
// AMBIENT, entao a lanterna nao e multiplicada pela cor escura do vertice); LIGHT_MODEL_AMBIENT = brilho (a fogueira tremula).
// Os pedacos perto da rampa de saida (daylit) escalam essa luz pela luz do dia: a vala a ceu aberto escurece a noite.
// Frustum culling: so os pedacos dentro do campo de visao vao para a GPU. clear: caverna sozinha (a floresta nao foi desenhada).
float dayLightK(const Env& env) {
    return std::fmin(std::fmax(((env.ambient[0] + env.ambient[1] + env.ambient[2]) / 3.0f - 0.02f) / 0.12f, 0.0f), 1.0f);
}

void drawBrazModel() {
    if (!gListBraz) {
        gListBraz = glGenLists(1);
        glNewList(gListBraz, GL_COMPILE);
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < kBraseiroTris * 3; ++i) {
            const float* q = &kBraseiroVtx[size_t(i) * 5];
            glTexCoord2f(q[3], q[4]);
            glVertex3f(q[0], q[1], q[2]);
        }
        glEnd();
        glEndList();
    }
    glCallList(gListBraz);
}

// v0.22.1: objetos da sala de rituais (0 altar, 1 mesa, 2 busto, 3 livro), em lista de exibicao
void ritualModel(int kind, const float*& v, int& n) {
    switch (kind) {
        case 0: v = kAltarVtx; n = kAltarTris; break;
        case 1: v = kMesaVtx; n = kMesaTris; break;
        case 2: v = kBustoVtx; n = kBustoTris; break;
        default: v = kLivroVtx; n = kLivroTris; break;
    }
}
void drawRitualModel(int kind) {   // sem luz (cor do glColor); so usada de fallback: o jogo usa as listas assadas de buildPropLit()
    if (!gListRit[kind]) {
        const float* v; int n;
        ritualModel(kind, v, n);
        gListRit[kind] = glGenLists(1);
        glNewList(gListRit[kind], GL_COMPILE);
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < n * 3; ++i) { const float* q = &v[size_t(i) * 5]; glTexCoord2f(q[3], q[4]); glVertex3f(q[0], q[1], q[2]); }
        glEnd();
        glEndList();
    }
    glCallList(gListRit[kind]);
}

// v0.22.2: itens da sala de rituais com LUZ ASSADA POR VERTICE: luz direta dos braseiros (com a sombra assada dos outros itens, cave.h), sonda de luz
// ambiente (media da luz assada em volta do item, mais forte nas faces voltadas para cima) e oclusao ambiente por raios contra a malha do proprio
// item e o piso (no lugar de SSAO por quadro, que seria pesado demais; os itens nao se movem). Uma display list por item, montada uma vez por caverna.
GLuint gListPropLit[16] = {};
uint32_t gPropLitSig = 0;
float propAO(const float* tri, int ntri, const float* p, const float* nrm, float groundY, float maxD) {
    // 16 direcoes (espiral de Fibonacci no hemisferio da normal), ponderadas por cos
    float tx, ty, tz;   // base ortonormal
    if (std::fabs(nrm[1]) < 0.9f) { tx = nrm[2]; ty = 0.0f; tz = -nrm[0]; } else { tx = 1.0f; ty = 0.0f; tz = 0.0f; }
    float tl = std::sqrt(tx * tx + ty * ty + tz * tz); tx /= tl; ty /= tl; tz /= tl;
    const float bx = nrm[1] * tz - nrm[2] * ty, by = nrm[2] * tx - nrm[0] * tz, bz = nrm[0] * ty - nrm[1] * tx;
    float occ = 0.0f, wsum = 0.0f;
    const float o[3] = {p[0] + nrm[0] * 0.01f, p[1] + nrm[1] * 0.01f, p[2] + nrm[2] * 0.01f};
    for (int k = 0; k < 16; ++k) {
        const float u = (float(k) + 0.5f) / 16.0f, ph = float(k) * 2.39996323f, r = std::sqrt(u), z = std::sqrt(1.0f - u);
        const float lx = r * std::cos(ph), lz = r * std::sin(ph);
        const float d[3] = {tx * lx + bx * lz + nrm[0] * z, ty * lx + by * lz + nrm[1] * z, tz * lx + bz * lz + nrm[2] * z};
        float tmin = maxD;
        if (d[1] < -1e-4f) { const float t = (groundY - o[1]) / d[1]; if (t > 0.0f && t < tmin) tmin = t; }
        bool hit = tmin < maxD;
        for (int i = 0; i < ntri && !hit; ++i) {
            const float* a = &tri[size_t(i) * 15], *b = a + 5, *c = a + 10;
            const float e1[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, e2[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
            const float pv[3] = {d[1] * e2[2] - d[2] * e2[1], d[2] * e2[0] - d[0] * e2[2], d[0] * e2[1] - d[1] * e2[0]};
            const float det = e1[0] * pv[0] + e1[1] * pv[1] + e1[2] * pv[2];
            if (std::fabs(det) < 1e-7f) continue;
            const float inv = 1.0f / det, tv[3] = {o[0] - a[0], o[1] - a[1], o[2] - a[2]};
            const float uu = (tv[0] * pv[0] + tv[1] * pv[1] + tv[2] * pv[2]) * inv;
            if (uu < 0.0f || uu > 1.0f) continue;
            const float qv[3] = {tv[1] * e1[2] - tv[2] * e1[1], tv[2] * e1[0] - tv[0] * e1[2], tv[0] * e1[1] - tv[1] * e1[0]};
            const float vv = (d[0] * qv[0] + d[1] * qv[1] + d[2] * qv[2]) * inv;
            if (vv < 0.0f || uu + vv > 1.0f) continue;
            const float t = (e2[0] * qv[0] + e2[1] * qv[1] + e2[2] * qv[2]) * inv;
            if (t > 0.002f && t < maxD) hit = true;
        }
        const float w = z;
        occ += hit ? w : 0.0f; wsum += w;
    }
    return 1.0f - 0.6f * occ / std::fmax(wsum, 1e-4f);
}

void buildPropLit() {
    const cave::Layout& L = gCaveL;
    for (GLuint& l : gListPropLit) { if (l) glDeleteLists(l, 1); l = 0; }
    gPropLitSig = L.seed * 131u + uint32_t(L.attempt) + 1u;
    const std::vector<cave::Light> lights = cave::makeLights(L);
    for (size_t pi = 0; pi < L.props.size() && pi < 16; ++pi) {
        const cave::RitualProp& pr = L.props[pi];
        const float* v; int nt;
        ritualModel(pr.kind, v, nt);
        const float fy = cave::floorAt(L, pr.x, pr.z), cy = std::cos(pr.yaw * 0.0174532925f), sy = std::sin(pr.yaw * 0.0174532925f), sc = pr.scale;
        auto toWorld = [&](const float* q, float* w) {
            w[0] = pr.x + sc * (cy * q[0] + sy * q[2]); w[1] = fy + pr.y + sc * q[1]; w[2] = pr.z + sc * (-sy * q[0] + cy * q[2]);
        };
        // sonda ambiente: media da luz assada em 5 pontos em volta do item (acima e nos 4 lados a ~1,5 m)
        float probe[3] = {0, 0, 0};
        {
            const float ext = 1.0f + 0.5f * sc;
            const float pts[5][3] = {{pr.x, fy + 2.0f * sc, pr.z}, {pr.x + ext, fy + 1.0f, pr.z}, {pr.x - ext, fy + 1.0f, pr.z}, {pr.x, fy + 1.0f, pr.z + ext}, {pr.x, fy + 1.0f, pr.z - ext}};
            for (const auto& q : pts) { float la[3]; cave::lightAt(L, q[0], q[1], q[2], la); for (int k = 0; k < 3; ++k) probe[k] += la[k] * 0.2f; }
        }
        const GLuint list = glGenLists(1);
        gListPropLit[pi] = list;
        glNewList(list, GL_COMPILE);
        glBegin(GL_TRIANGLES);
        for (int t = 0; t < nt; ++t) {
            const float* a = &v[size_t(t) * 15], *b = a + 5, *c = a + 10;
            float e1[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, e2[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
            float n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
            const float nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
            if (nl > 1e-9f) { n[0] /= nl; n[1] /= nl; n[2] /= nl; } else { n[0] = 0; n[1] = 1; n[2] = 0; }
            // a malha pode vir com a orientacao invertida: a normal aponta para longe do centro do item
            const float cen[3] = {(a[0] + b[0] + c[0]) / 3.0f, (a[1] + b[1] + c[1]) / 3.0f, (a[2] + b[2] + c[2]) / 3.0f};
            { const float mid[3] = {0.0f, 0.5f * (pr.kind == 2 ? 1.74f : (pr.kind == 0 ? 1.12f : 1.0f)), 0.0f}; if (n[0] * (cen[0] - mid[0]) + n[1] * (cen[1] - mid[1]) + n[2] * (cen[2] - mid[2]) < 0.0f && pr.kind != 3) { n[0] = -n[0]; n[1] = -n[1]; n[2] = -n[2]; } }
            const float nw[3] = {cy * n[0] + sy * n[2], n[1], -sy * n[0] + cy * n[2]};
            for (int k = 0; k < 3; ++k) {
                const float* q = k == 0 ? a : (k == 1 ? b : c);
                float w[3]; toWorld(q, w);
                const float ao = propAO(v, nt, q, n, -pr.y / sc, 0.7f / sc);
                float col[3] = {0.07f, 0.076f, 0.092f};
                for (const cave::Light& l : lights) {
                    const float dx = l.x - w[0], dy = l.y - w[1], dz = l.z - w[2], d = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (d > l.range || d < 1e-4f) continue;
                    const float ndl = (nw[0] * dx + nw[1] * dy + nw[2] * dz) / d, wrap = std::fmin(std::fmax(ndl * 0.5f + 0.5f, 0.0f), 1.0f);
                    if (wrap <= 0.0f) continue;
                    const float qd = d / l.k, att = (1.0f / (1.0f + qd * qd)) * (1.0f - cave::sstep(l.range * 0.55f, l.range, d));
                    if (att < 0.003f) continue;
                    const float occ = cave::propOcclusion(L, l.x, l.y, l.z, w[0] + nw[0] * 0.05f, w[1] + nw[1] * 0.05f, w[2] + nw[2] * 0.05f, int(pi));
                    const float kk = wrap * att * (1.0f - 0.85f * occ);
                    col[0] += l.r * kk; col[1] += l.g * kk; col[2] += l.b * kk;
                }
                const float up = 0.80f + 0.20f * (nw[1] * 0.5f + 0.5f);
                for (int j = 0; j < 3; ++j) {
                    float cj = std::fmax(col[j], probe[j] * up);   // sonda: piso de luz ambiente do local
                    cj = std::fmin(1.0f, cj * (j == 0 ? 1.15f : (j == 1 ? 1.10f : 1.05f)) + 0.08f) * ao;
                    col[j] = cj;
                }
                glColor3f(col[0], col[1], col[2]);
                glNormal3f(nw[0], nw[1], nw[2]);
                glTexCoord2f(q[3], q[4]);
                glVertex3f(q[0], q[1], q[2]);
            }
        }
        glEnd();
        glEndList();
    }
}

// v0.19.0: malha da tocha (torch_data.h), sem iluminacao do GL: quem chama escolhe a cor
void drawTorchModel() {
    if (!gListTorch) {
        gListTorch = glGenLists(1);
        glNewList(gListTorch, GL_COMPILE);
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < kTorchTris * 3; ++i) {
            const float* q = &kTorchVtx[size_t(i) * 5];
            glTexCoord2f(q[3], q[4]);
            glVertex3f(q[0], q[1], q[2]);
        }
        glEnd();
        glEndList();
    }
    glCallList(gListTorch);
}

// Chama da tocha: 3 camadas aditivas (laranja, ambar, miolo claro) + halo, voltadas para a camera. Origem = ponta da tocha (view space).
void drawTorchFlame(float x, float y, float z, float scale, float t) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    const float f = 1.0f + 0.10f * std::sin(t * 13.0f) + 0.07f * std::sin(t * 29.1f + 1.1f);
    struct Layer { float r, h, cr, cg, cb, a; };
    const Layer L[4] = {{0.30f, 0.30f, 1.0f, 0.45f, 0.12f, 0.10f}, {0.075f, 0.20f, 1.0f, 0.38f, 0.06f, 0.55f},
                        {0.055f, 0.155f, 1.0f, 0.64f, 0.14f, 0.75f}, {0.030f, 0.105f, 1.0f, 0.93f, 0.60f, 0.90f}};
    for (int k = 0; k < 4; ++k) {
        const float r = L[k].r * scale, h = L[k].h * scale * f;
        const float sway = (k == 0 ? 0.0f : std::sin(t * 7.0f + float(k) * 1.7f) * 0.015f * scale);
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(L[k].cr, L[k].cg, L[k].cb, L[k].a);
        glVertex3f(0.0f, h * (k == 0 ? 0.0f : 0.35f), 0.0f);
        for (int i = 0; i <= 14; ++i) {
            const float ang = 6.2831853f * float(i) / 14.0f, c = std::cos(ang), s = std::sin(ang);
            const float ry = k == 0 ? r : (s > 0.0f ? h * 0.75f : h * 0.25f);
            glColor4f(L[k].cr, L[k].cg, L[k].cb, 0.0f);
            glVertex3f(c * r + (s > 0.0f ? sway * s : 0.0f), h * (k == 0 ? 0.0f : 0.35f) + s * ry, 0.0f);
        }
        glEnd();
    }
    glPopMatrix();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// v0.21.9: tocha na cintura (3a pessoa/camera de frente) quando esta no inventario mas nao na mao. Encaixe (socket) no quadril oposto a mao
// que segura; pendulo simples (mola amortecida 2D, mundo xz) movido pela aceleracao do corpo; a transicao sacar/guardar mistura
// (pose blending) cintura -> mao com o mesmo gHoldK que ja sobe a mao por IK. Custo: 1 mola 2D + 1 modelo.
struct WaistTorch { float tx = 0, tz = 0, vx = 0, vz = 0, lvx = 0, lvz = 0; Uint32 last = 0; } gWaist;
bool waistTorchPose(float* base, float* dir) {   // origem do modelo (mundo) e direcao da ponta
    if (!gBody.on || !gThirdView || !gInv.has(inv::kTorch)) return false;
    const Uint32 now = SDL_GetTicks();
    float dtw = gWaist.last ? std::fmin(0.05f, float(now - gWaist.last) * 0.001f) : 0.0f;
    gWaist.last = now;
    float rest[2][3]; ply::handOffsets(gBody.b, gBodyYaw, rest);
    const int other = 1 - gHoldHand;
    const float Lx = -std::cos(gBodyYaw * kDeg2Rad), Lz = std::sin(gBodyYaw * kDeg2Rad);
    const float side = (rest[other][0] * Lx + rest[other][2] * Lz) >= 0.0f ? 1.0f : -1.0f;
    const float vx = gPlayerGait.evx, vz = gPlayerGait.evz;
    if (dtw > 1e-4f) {
        const float ax = (vx - gWaist.lvx) / dtw, az = (vz - gWaist.lvz) / dtw;
        gWaist.lvx = vx; gWaist.lvz = vz;
        const float yr = gBodyYaw * kDeg2Rad;
        const float outX = side * Lx * 0.12f, outZ = side * Lz * 0.12f;   // a ponta inclina um pouco para fora do quadril e para tras
        const float bx = -std::sin(yr) * -0.06f + outX, bz = -std::cos(yr) * -0.06f + outZ;
        const float fx = -0.03f * std::fmax(-12.0f, std::fmin(12.0f, ax)), fz = -0.03f * std::fmax(-12.0f, std::fmin(12.0f, az));   // inercia: a ponta fica para tras da aceleracao
        const float sp = 70.0f, dp = 9.0f;
        gWaist.vx += (-sp * (gWaist.tx - bx - fx) - dp * gWaist.vx) * dtw;
        gWaist.vz += (-sp * (gWaist.tz - bz - fz) - dp * gWaist.vz) * dtw;
        gWaist.tx += gWaist.vx * dtw; gWaist.tz += gWaist.vz * dtw;
        const float l = std::hypot(gWaist.tx, gWaist.tz);
        if (l > 0.5f) { gWaist.tx *= 0.5f / l; gWaist.tz *= 0.5f / l; }
    }
    // encaixe no quadril (superficie do corpo, na altura da cintura), do lado oposto a mao que segura
    const chr::ModelScale ms = chr::toModelScale(gBody.b);
    const float yr = gBodyYaw * kDeg2Rad;
    const float hx = side * 0.30f * ms.xz, hy = (0.99f - 0.12f * gPlayerGait.crouch) * ms.y + gPlayerGait.pelvis * ms.y;
    const float fx = -std::sin(yr) * -0.02f * ms.xz, fz = -std::cos(yr) * -0.02f * ms.xz;
    const float sock[3] = {gBody.pos[0] + Lx * hx + fx, gBody.pos[1] + hy, gBody.pos[2] + Lz * hx + fz};
    float d[3] = {gWaist.tx, 1.0f, gWaist.tz};
    const float dl = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    for (float& v : d) v /= dl;
    const float len = 0.87f * kTorchScale;
    for (int k = 0; k < 3; ++k) { dir[k] = d[k]; base[k] = sock[k] - d[k] * len * 0.30f; }
    return true;
}

// Tocha na mao: 1a pessoa = canto direito da visao (o modelo e desenhado por cima de tudo); 3a pessoa = ao lado do personagem.
void drawHeldTorch(const Env& e, const Camera& cam, float yaw, float pitch) {
    float wBase[3], wDir[3];
    const bool waist = !gTorchEquipped || gHoldK < 0.995f ? waistTorchPose(wBase, wDir) : false;
    if (!gTorchEquipped && !waist) return;
    const float t = float(SDL_GetTicks()) * 0.001f;
    glMatrixMode(GL_MODELVIEW);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    const float amb = (e.ambient[0] + e.ambient[1] + e.ambient[2]) / 3.0f;
    const float k = std::fmin(1.0f, (gInCave ? 0.80f : 0.30f + 1.5f * amb));
    glColor3f(k, k * 0.96f, k * 0.90f);
    gTexGL.begin(gTex);
    useTex(gTexTorch, false);
    glLoadIdentity();
    if (!gThirdView) {
        glClear(GL_DEPTH_BUFFER_BIT);
        float d[3] = {-0.10f, 0.88f, -0.46f};
        const float dl = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        for (float& v : d) v /= dl;
        float X[3] = {d[1], -d[0], 0.0f};
        const float xl = std::sqrt(X[0] * X[0] + X[1] * X[1]);
        X[0] /= xl; X[1] /= xl;
        const float Z[3] = {X[1] * d[2] - X[2] * d[1], X[2] * d[0] - X[0] * d[2], X[0] * d[1] - X[1] * d[0]};
        const float len = 0.87f * kTorchScale;
        const GLfloat m[16] = {X[0], X[1], X[2], 0.0f, d[0], d[1], d[2], 0.0f, Z[0], Z[1], Z[2], 0.0f,
                               kTorchTip1[0] - d[0] * len, kTorchTip1[1] - d[1] * len, kTorchTip1[2] - d[2] * len, 1.0f};
        glMultMatrixf(m);
        glScalef(kTorchScale, kTorchScale, kTorchScale);
        drawTorchModel();
    } else {
        glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
        glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
        glTranslatef(-cam.pos[0], -cam.pos[1], -cam.pos[2]);
        if (waist) {   // cintura (ou a meio caminho da mao): origem e direcao misturadas por gHoldK (suavizado)
            const float k = gHoldK * gHoldK * (3.0f - 2.0f * gHoldK);
            const float hb[3] = {gFlashWorld[0], gFlashWorld[1] - 0.87f * kTorchScale, gFlashWorld[2]};
            float d[3] = {wDir[0] * (1.0f - k), wDir[1] * (1.0f - k) + k, wDir[2] * (1.0f - k)};
            const float dl = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            for (float& v : d) v /= dl;
            float X[3] = {d[1], -d[0], 0.0f};
            const float xl = std::sqrt(X[0] * X[0] + X[1] * X[1]);
            X[0] /= xl; X[1] /= xl;
            const float Z[3] = {X[1] * d[2] - X[2] * d[1], X[2] * d[0] - X[0] * d[2], X[0] * d[1] - X[1] * d[0]};
            float o3[3]; for (int q = 0; q < 3; ++q) o3[q] = wBase[q] + (hb[q] - wBase[q]) * k;
            const GLfloat mm[16] = {X[0], X[1], X[2], 0.0f, d[0], d[1], d[2], 0.0f, Z[0], Z[1], Z[2], 0.0f, o3[0], o3[1], o3[2], 1.0f};
            glMultMatrixf(mm);
            glScalef(kTorchScale, kTorchScale, kTorchScale);
            drawTorchModel();
            if (gTorchLit && gHoldK < 0.5f) { glLoadIdentity(); drawTorchFlame(o3[0] + d[0] * 0.87f * kTorchScale, o3[1] + d[1] * 0.87f * kTorchScale + 0.02f, o3[2] + d[2] * 0.87f * kTorchScale, 0.9f, t); useTex(-1, false); gTexGL.end(); glLoadIdentity(); return; }
        } else {
        glTranslatef(gFlashWorld[0], gFlashWorld[1] - 0.87f * kTorchScale, gFlashWorld[2]);
        glScalef(kTorchScale, kTorchScale, kTorchScale);
        drawTorchModel();
        }
    }
    useTex(-1, false);
    gTexGL.end();
    glLoadIdentity();
    if (gTorchLit) drawTorchFlame(gFlashEye[0], gFlashEye[1] + 0.02f, gFlashEye[2], gThirdView ? 1.4f : 1.0f, t);
}

void renderCavePass(const Env& env, const Camera& cam, float yaw, float pitch, bool clear) {
    const float t = float(SDL_GetTicks()) * 0.001f;
    if (clear) {
        glClearColor(0.008f, 0.009f, 0.012f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
    const GLfloat fogc[4] = {0.008f, 0.009f, 0.012f, 1.0f};
    glFogfv(GL_FOG_COLOR, fogc);
    glFogf(GL_FOG_DENSITY, 0.026f);
    const float fl = 1.0f + 0.045f * std::sin(t * 9.0f) + 0.030f * std::sin(t * 23.0f + 1.3f);
    const float dk = 0.30f + 0.70f * dayLightK(env);   // luz do dia na vala (a noite sobra 30%)
    const GLfloat amb[4] = {fl, fl * 0.97f, fl * 0.92f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    // a lanterna vale a qualquer hora dentro da caverna; na vala a ceu aberto vale a regra normal do dia
    glLightfv(GL_LIGHT0, GL_DIFFUSE, env.flash);
    setLightEnabled(GL_LIGHT0, env.flashLevel > 0.01f);
    setLightEnabled(GL_LIGHT1, false);
    setLightEnabled(GL_LIGHT2, false);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT);
    const GLfloat white[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, white);
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    const GLfloat lightPos[4] = {gFlashEye[0], gFlashEye[1], gFlashEye[2], 1.0f};
    const GLfloat lightDir[3] = {0.0f, 0.0f, -1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, lightDir);
    glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
    glLightfv(GL_LIGHT1, GL_POSITION, env.sunDir);    // sol e lua (direcionais) para a vala a ceu aberto
    glLightfv(GL_LIGHT2, GL_POSITION, env.moonDir);
    glTranslatef(-cam.pos[0], -cam.pos[1], -cam.pos[2]);

    gTexGL.begin(gTex);
    int drawn = 0, culled = 0;
    glPushMatrix();
    glTranslatef(gSite.ox, gSite.oy, gSite.oz);   // grade local da caverna -> mundo
    auto chunkOk = [&](const CaveChunk& c) { return !((!gInCave && !c.daylit) || !frustumBox(c.lo, c.hi)); };
    auto rockTex = [&](int mt) { return mt == 0 ? (gTexCaveRock >= 0 ? gTex.resolve(gTexCaveRock, 0) : -1) : (gTexCaveBlocks >= 0 ? gTex.resolve(gTexCaveBlocks, 0) : -1); };
    // (1) Vala a ceu aberto: MESMA iluminacao dinamica da floresta (ambiente, sol, lua, lanterna) e a mesma nevoa/cor de horizonte.
    {
        glFogfv(GL_FOG_COLOR, env.sky);
        glFogf(GL_FOG_DENSITY, env.fogDensity);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, env.ambient);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, env.sun);
        glLightfv(GL_LIGHT2, GL_DIFFUSE, env.moon);
        setLightEnabled(GL_LIGHT1, env.sun[0] + env.sun[1] + env.sun[2] > 0.01f);
        setLightEnabled(GL_LIGHT2, env.moon[0] + env.moon[1] + env.moon[2] > 0.01f);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        for (int mt = 0; mt < 2; ++mt) {
            useTex(rockTex(mt), false);
            for (const CaveChunk& c : gCaveChunks)
                if (c.list[mt][1] && chunkOk(c)) glCallList(c.list[mt][1]);
        }
        setLightEnabled(GL_LIGHT1, false);
        setLightEnabled(GL_LIGHT2, false);
        glFogfv(GL_FOG_COLOR, fogc);
        glFogf(GL_FOG_DENSITY, 0.026f);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT);
    }
    // (2) Tuneis e saloes: luz assada (fogueira + luz do dia na entrada) e lanterna
    for (int mt = 0; mt < 2; ++mt) {
        useTex(rockTex(mt), false);
        for (const CaveChunk& c : gCaveChunks) {
            if (!c.list[mt][0]) continue;
            if (!chunkOk(c)) { if (mt == 0) ++culled; continue; }
            if (mt == 0) ++drawn;
            const float k = c.daylit ? dk : 1.0f;
            const GLfloat a[4] = {amb[0] * k, amb[1] * k, amb[2] * k, 1.0f};
            glLightModelfv(GL_LIGHT_MODEL_AMBIENT, a);
            const bool outView = c.daylit && !gInCave;   // v0.19.0: visto de fora, a boca recebe a nevoa e a cor do horizonte da floresta
            if (outView) { glFogfv(GL_FOG_COLOR, env.sky); glFogf(GL_FOG_DENSITY, env.fogDensity); }
            glCallList(c.list[mt][0]);
            if (outView) { glFogfv(GL_FOG_COLOR, fogc); glFogf(GL_FOG_DENSITY, 0.026f); }
        }
    }
    gCaveDrawn = drawn; gCaveCulled = culled;
    {   // v0.20.0: braseiros (pequenos pelas salas + o grande das sombras) e a tocha apagada do chao (luz assada em cave.h; aqui os modelos, as chamas e os halos)
        glDisable(GL_LIGHTING);
        useTex(gTexBraz, false);
        auto drawBraz = [&](float lx, float ly, float lz, float sc) {
            float la[3];
            cave::lightAt(gCaveL, lx + 0.6f, ly + 0.8f * sc, lz, la);
            glColor3f(std::fmin(1.0f, la[0] * 1.15f + 0.12f), std::fmin(1.0f, la[1] * 1.10f + 0.12f), std::fmin(1.0f, la[2] * 1.05f + 0.12f));
            glPushMatrix();
            glTranslatef(lx, ly, lz);
            glScalef(sc, sc, sc);
            drawBrazModel();
            glPopMatrix();
        };
        for (const TorchPick& tp : gTorches)
            if (frustumSphere(tp.x, tp.y + 0.5f, tp.z, 1.3f)) drawBraz(tp.x - gSite.ox, tp.y - gSite.oy, tp.z - gSite.oz, cave::kBrazScale);
        {   // o grande: sobre a base de pedra da antiga fogueira
            const float bx = gCaveL.fireX, bz = gCaveL.fireZ, by = cave::floorAt(gCaveL, bx, bz) + cave::kFireTop;
            if (frustumSphere(bx + gSite.ox, by + gSite.oy + 0.8f, bz + gSite.oz, 3.0f)) drawBraz(bx, by, bz, cave::kBigBrazScale);
        }
        if (gCaveL.hasRitual && gPropLitSig != gCaveL.seed * 131u + uint32_t(gCaveL.attempt) + 1u) buildPropLit();
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
        glEnable(GL_LIGHTING);   // v0.22.2: os itens agora recebem a lanterna (normais nas listas); a cor assada entra como ambiente, como na rocha
        for (size_t pi = 0; pi < gCaveL.props.size() && pi < 16; ++pi) {   // v0.22.1/0.22.2: sala de rituais (luz assada por vertice + AO + sonda)
            const cave::RitualProp& p = gCaveL.props[pi];
            const float py = cave::floorAt(gCaveL, p.x, p.z) + p.y;
            if (!frustumSphere(p.x + gSite.ox, py + gSite.oy + 0.8f, p.z + gSite.oz, 1.6f * p.scale)) continue;
            useTex(gTexRit[p.kind], false);
            glPushMatrix();
            glTranslatef(p.x, py, p.z);
            glRotatef(p.yaw, 0.0f, 1.0f, 0.0f);
            glScalef(p.scale, p.scale, p.scale);
            glCallList(gListPropLit[pi]);
            glPopMatrix();
        }
        glDisable(GL_LIGHTING);
        useTex(gTexBraz, false);
        if (gHallTorch.valid && !gHallTorch.taken && frustumSphere(gHallTorch.x, gHallTorch.y + 0.2f, gHallTorch.z, 1.0f)) {   // tocha apagada no chao
            const float lx = gHallTorch.x - gSite.ox, ly = gHallTorch.y - gSite.oy, lz = gHallTorch.z - gSite.oz;
            float la[3];
            cave::lightAt(gCaveL, lx, ly + 0.5f, lz, la);
            useTex(gTexTorch, false);
            glColor3f(std::fmin(1.0f, la[0] * 1.2f + 0.34f), std::fmin(1.0f, la[1] * 1.2f + 0.32f), std::fmin(1.0f, la[2] * 1.2f + 0.30f));
            glPushMatrix();
            glTranslatef(lx, ly + 0.06f, lz);
            glRotatef(70.0f, 0.0f, 1.0f, 0.0f);
            glRotatef(84.0f, 1.0f, 0.0f, 0.0f);   // deitada no piso
            glScalef(1.1f, 1.1f, 1.1f);
            drawTorchModel();
            glPopMatrix();
        }
        useTex(-1, false);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        glDisable(GL_FOG);
        for (const TorchPick& tp : gTorches) {
            if (!frustumSphere(tp.x, tp.y + 0.4f, tp.z, 1.0f)) continue;
            float fx, fy, fz;
            { const cave::WallTorch wt = {tp.x - gSite.ox, tp.y - gSite.oy, tp.z - gSite.oz, tp.nx, tp.nz}; cave::torchTip(wt, fx, fy, fz); }
            const float fk = 1.0f + 0.10f * std::sin(t * 13.0f + tp.x) + 0.07f * std::sin(t * 29.0f + tp.z * 1.7f);
            struct Lay { float r, h, cr, cg, cb, a; };
            const Lay LY[4] = {{0.34f, 0.34f, 1.0f, 0.45f, 0.12f, 0.16f}, {0.085f, 0.26f, 1.0f, 0.38f, 0.06f, 0.55f},
                               {0.062f, 0.20f, 1.0f, 0.64f, 0.14f, 0.75f}, {0.034f, 0.13f, 1.0f, 0.93f, 0.60f, 0.90f}};
            for (int k = 0; k < 4; ++k) {   // chama em 4 camadas aditivas voltadas para a camera
                const float r = LY[k].r * 1.65f, h = LY[k].h * 1.65f * fk, oy = k == 0 ? 0.0f : h * 0.35f;
                glBegin(GL_TRIANGLE_FAN);
                glColor4f(LY[k].cr, LY[k].cg, LY[k].cb, LY[k].a);
                glVertex3f(fx + cam.up[0] * oy, fy + cam.up[1] * oy, fz + cam.up[2] * oy);
                for (int i = 0; i <= 14; ++i) {
                    const float ang = 6.2831853f * float(i) / 14.0f, c = std::cos(ang), sg = std::sin(ang);
                    const float ry = k == 0 ? r : (sg > 0.0f ? h * 0.75f : h * 0.25f), ox = c * r, oyy = oy + sg * ry;
                    glColor4f(LY[k].cr, LY[k].cg, LY[k].cb, 0.0f);
                    glVertex3f(fx + cam.right[0] * ox + cam.up[0] * oyy, fy + cam.right[1] * ox + cam.up[1] * oyy, fz + cam.right[2] * ox + cam.up[2] * oyy);
                }
                glEnd();
            }
        }
        glEnable(GL_FOG);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    useTex(-1, false);
    if (gSh.on && gProgCaveSh && gInCave) {   // v0.22.2: escurece onde a tocha esta ocluida (mesma geometria, alfa sobre preto, sem escrever profundidade)
        const float m[9] = {cam.right[0], cam.right[1], cam.right[2], cam.up[0], cam.up[1], cam.up[2], cam.back[0], cam.back[1], cam.back[2]};
        gx.UseProgram(gProgCaveSh);
        auto U = [](const char* n) { return gx.GetUniformLocation(gProgCaveSh, n); };
        gx.UniformMatrix3fv(U("uWorldFromEye"), 1, 0, m);
        gx.Uniform3f(U("uCamPos"), cam.pos[0], cam.pos[1], cam.pos[2]);
        gx.Uniform3f(U("uTPos"), gFlashWorld[0], gFlashWorld[1], gFlashWorld[2]);
        gx.Uniform3f(U("uTCol"), env.flash[0], env.flash[1], env.flash[2]);
        gx.Uniform1f(U("uFogD"), 0.026f);
        gx.Uniform1f(U("uDbg"), std::getenv("FLORESTA_SHDBG") ? 1.0f : 0.0f);   // depuracao: mostra a ocluida em vermelho
        gx.ActiveTexture(kTex0 + 5); glBindTexture(GL_TEXTURE_2D, gSh.tex); gx.ActiveTexture(kTex0 + 0);
        {   // uniformes do mapa de sombras neste programa
            auto S3 = [&](const char* n, const float* v) { gx.Uniform3f(U(n), v[0], v[1], v[2]); };
            gx.Uniform1f(U("uShOn"), 1.0f);
            S3("uLR", gSh.right); S3("uLU", gSh.up); S3("uLF", gSh.fwd);
            gx.Uniform1f(U("uLTan"), gSh.tan); gx.Uniform2f(U("uLNF"), gSh.nearZ, gSh.farZ); gx.Uniform1f(U("uShTexel"), 1.0f / float(gSh.size));
        }
        glDisable(GL_FOG); glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glDisable(GL_ALPHA_TEST);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE); glDepthFunc(GL_LEQUAL);
        glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(-1.0f, -1.0f);
        for (int mt = 0; mt < 2; ++mt)
            for (const CaveChunk& c : gCaveChunks) {
                if (!c.list[mt][0] || !chunkOk(c)) continue;
                const float k = c.daylit ? dk : 1.0f;
                gx.Uniform3f(U("uAmb"), amb[0] * k, amb[1] * k, amb[2] * k);
                glCallList(c.list[mt][0]);
            }
        gx.Uniform3f(U("uAmb"), amb[0], amb[1], amb[2]);
        for (size_t pi = 0; pi < gCaveL.props.size() && pi < 16; ++pi) {
            const cave::RitualProp& pr = gCaveL.props[pi];
            const float py = cave::floorAt(gCaveL, pr.x, pr.z) + pr.y;
            if (!gListPropLit[pi] || !frustumSphere(pr.x + gSite.ox, py + gSite.oy + 0.8f, pr.z + gSite.oz, 1.6f * pr.scale)) continue;
            glPushMatrix();
            glTranslatef(pr.x, py, pr.z);
            glRotatef(pr.yaw, 0.0f, 1.0f, 0.0f);
            glScalef(pr.scale, pr.scale, pr.scale);
            glCallList(gListPropLit[pi]);
            glPopMatrix();
        }
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDepthMask(GL_TRUE); glDepthFunc(GL_LESS); glDisable(GL_BLEND);
        gx.UseProgram(0);
        glEnable(GL_FOG); glEnable(GL_LIGHTING);
    }
    gTexGL.end();
    glPopMatrix();

    if (gInCave && gBody.on) {   // v0.19.1: dentro da caverna o corpo e sempre desenhado aqui, com a luz assada do ponto onde esta (antes: so em quadros so-caverna, e o passe da floresta o pintava com luz do dia -> branco/preto)
        float la[3];
        cave::lightAt(gCaveL, gBody.pos[0] - gSite.ox, gBody.pos[1] - gSite.oy + 0.5f * gBody.b.height, gBody.pos[2] - gSite.oz, la);
        const GLfloat bamb[4] = {std::fmin(1.0f, la[0] + 0.10f), std::fmin(1.0f, la[1] + 0.10f), std::fmin(1.0f, la[2] + 0.11f), 1.0f};
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, bamb);
        drawFigure(gBody.b, gBody.ch, "PC_PLAYER", gBody.yaw, gBody.pos, gBody.hand, false, 0.0f, gBody.gait, &gBody.fe, gRobePlayer);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    }
    for (size_t bi = 0; bi < gBots.size(); ++bi) {   // v0.21.6: NPCs dentro da caverna (luz assada do ponto onde estao)
        Bot& b = gBots[bi];
        if (!underRoof(b.x, b.z, b.y + 0.5f) || !frustumSphere(b.x, b.y + 0.9f, b.z, 1.6f)) continue;
        float la[3];
        cave::lightAt(gCaveL, b.x - gSite.ox, b.y - gSite.oy + 0.5f * b.b.height, b.z - gSite.oz, la);
        const GLfloat bamb[4] = {std::fmin(1.0f, la[0] + 0.10f), std::fmin(1.0f, la[1] + 0.10f), std::fmin(1.0f, la[2] + 0.11f), 1.0f};
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, bamb);
        const float pos[3] = {b.x, b.y, b.z};
        char slot[16];
        std::snprintf(slot, sizeof slot, "PC_BOT%d", int(bi));
        float tilt = b.dead ? 90.0f : 0.0f;
        if (!b.dead && b.downT > 0.0f) tilt = 90.0f * std::fmin(1.0f, std::fmin((kDownTime - b.downT) / 0.25f, b.downT / 0.45f));
        drawFigure(b.b, b.c, slot, b.yaw, pos, b.hand, false, tilt, &b.gait, nullptr, b.robe);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    }
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    if (gCaveSil && frustumBox(gSilLo, gSilHi)) {   // sombras na parede
        glColor3f(0.012f, 0.010f, 0.010f);
        glPushMatrix();
        glTranslatef(gSite.ox, gSite.oy, gSite.oz);
        glCallList(gCaveSil);
        glPopMatrix();
    }
    {
        const float fx = gCaveL.fireX + gSite.ox, fz = gCaveL.fireZ + gSite.oz, fy = cave::floorAt(gCaveL, gCaveL.fireX, gCaveL.fireZ) + gSite.oy;
        if (frustumSphere(fx, fy + 1.0f, fz, 4.0f)) {
            glPushMatrix();
            glTranslatef(gSite.ox, gSite.oy, gSite.oz);
            drawCaveFire(cam, t);
            glPopMatrix();
        }
    }
    glDisable(GL_FOG);
}

void renderSceneFixed(const Env& env, const Camera& cam, float yaw, float pitch) {
    glClearColor(env.sky[0], env.sky[1], env.sky[2], 1.0f);
    // Baixo: montanhas distantes como silhueta chapada, sem luz nem nevoa (custo minimo)
    {
        glDisable(GL_LIGHTING);
        glDisable(GL_FOG);
        glLoadIdentity();
        glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
        glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
        glTranslatef(-cam.pos[0], -cam.pos[1], -cam.pos[2]);
        glColor3f(lerp(env.sky[0], env.zenith[0] * 0.7f, 0.35f),
                  lerp(env.sky[1], env.zenith[1] * 0.7f, 0.35f),
                  lerp(env.sky[2], env.zenith[2] * 0.7f, 0.35f));
        drawFarMesh(false);
    }
    glFogfv(GL_FOG_COLOR, env.sky);
    glFogf(GL_FOG_DENSITY, env.fogDensity);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, env.ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, env.flash);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, env.sun);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, env.moon);
    setLightEnabled(GL_LIGHT0, env.flashLevel > 0.01f);
    setLightEnabled(GL_LIGHT1, env.sun[0] + env.sun[1] + env.sun[2] > 0.01f);
    setLightEnabled(GL_LIGHT2, env.moon[0] + env.moon[1] + env.moon[2] > 0.01f);
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);

    glLoadIdentity();
    const GLfloat lightPos[4] = {gFlashEye[0], gFlashEye[1], gFlashEye[2], 1.0f};
    const GLfloat lightDir[3] = {0.0f, 0.0f, -1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, lightDir);
    glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
    glLightfv(GL_LIGHT1, GL_POSITION, env.sunDir);
    glLightfv(GL_LIGHT2, GL_POSITION, env.moonDir);
    glTranslatef(-cam.pos[0], -cam.pos[1], -cam.pos[2]);

    gTexGL.begin(gTex);
    drawGround(false);
    collectVisible(env, cam, gVisible);
    useTex(gTexOn ? gTex.resolve(gTexBark, 0) : -1, false);
    barkColor();
    for (int i : gVisible) drawTrunk(gTrees[i]);
    drawMouth(false);
    drawCrowns(false, cam);
    drawShrubs(env, cam, false);
    drawGrass(env, cam, false);
    useTex(-1, false);
    gTexGL.end();
    drawFigures(env, cam, false);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    drawWater(env, cam);
}

// v0.21.10: passe de sombra da tocha: profundidade (so troncos proximos + caixas dos NPCs) vista da tocha, na direcao em que a camera olha.
bool renderTorchShadow(const Env& env, const Camera& cam) {
    gSh.on = false;
    if (!gSh.ok || env.flashLevel < 0.03f || (gInCave && !gProgCaveSh)) return false;
    constexpr GLenum kFB = 0x8D40;
    GLint vp[4]; glGetIntegerv(GL_VIEWPORT, vp);
    for (int k = 0; k < 3; ++k) { gSh.pos[k] = gFlashWorld[k]; gSh.right[k] = cam.right[k]; gSh.up[k] = cam.up[k]; gSh.fwd[k] = cam.fwd[k]; }
    const float* r = gSh.right; const float* u = gSh.up; const float* f = gSh.fwd; const float* p = gSh.pos;
    const GLfloat mv[16] = {r[0], u[0], -f[0], 0, r[1], u[1], -f[1], 0, r[2], u[2], -f[2], 0,
                            -(r[0] * p[0] + r[1] * p[1] + r[2] * p[2]), -(u[0] * p[0] + u[1] * p[1] + u[2] * p[2]), f[0] * p[0] + f[1] * p[1] + f[2] * p[2], 1};
    gx.UseProgram(0);
    gx.BindFramebuffer(kFB, gSh.fbo);
    glViewport(0, 0, gSh.size, gSh.size);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    const float nz = gSh.nearZ, hw = nz * gSh.tan;
    glFrustum(-hw, hw, -hw, hw, nz, gSh.farZ);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadMatrixf(mv);
    const GLboolean cullWas = glIsEnabled(GL_CULL_FACE), texWas = glIsEnabled(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D); glDisable(GL_ALPHA_TEST);
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(2.0f, 4.0f);
    if (gInCave) {   // v0.22.2: na caverna fazem sombra a rocha (pedacos perto da tocha), os itens da sala de rituais e os NPCs
        glPushMatrix();
        glTranslatef(gSite.ox, gSite.oy, gSite.oz);
        for (int mt = 0; mt < 2; ++mt)
            for (const CaveChunk& c : gCaveChunks) {
                if (!c.list[mt][0]) continue;
                const float qx = std::fmax(c.lo[0] - p[0], std::fmax(0.0f, p[0] - c.hi[0])), qy = std::fmax(c.lo[1] - p[1], std::fmax(0.0f, p[1] - c.hi[1])), qz = std::fmax(c.lo[2] - p[2], std::fmax(0.0f, p[2] - c.hi[2]));
                if (qx * qx + qy * qy + qz * qz > gSh.farZ * gSh.farZ) continue;
                glCallList(c.list[mt][0]);
            }
        for (size_t pi = 0; pi < gCaveL.props.size() && pi < 16; ++pi) {
            const cave::RitualProp& pr = gCaveL.props[pi];
            if (!gListPropLit[pi] || pr.kind == 3) continue;
            const float dx = pr.x + gSite.ox - p[0], dz = pr.z + gSite.oz - p[2];
            if (dx * dx + dz * dz > (gSh.farZ + 3.0f) * (gSh.farZ + 3.0f)) continue;
            glPushMatrix();
            glTranslatef(pr.x, cave::floorAt(gCaveL, pr.x, pr.z) + pr.y, pr.z);
            glRotatef(pr.yaw, 0.0f, 1.0f, 0.0f);
            glScalef(pr.scale, pr.scale, pr.scale);
            glCallList(gListPropLit[pi]);
            glPopMatrix();
        }
        glPopMatrix();
    } else
    for (int i : gVisible) {
        const Tree& t = gTrees[size_t(i)];
        const float dx = t.x - p[0], dz = t.z - p[2];
        if (dx * dx + dz * dz > gSh.farZ * gSh.farZ) continue;
        drawTrunk(t);
    }
    glBegin(GL_QUADS);
    for (const Bot& b : gBots) {   // NPCs: caixa vertical (so quem esta a mais de 1,2 m da tocha)
        if (b.dead) continue;
        const float dx = b.x - p[0], dz = b.z - p[2];
        if (dx * dx + dz * dz > gSh.farZ * gSh.farZ || dx * dx + dz * dz < 1.2f * 1.2f) continue;
        const float x0 = b.x - 0.22f, x1 = b.x + 0.22f, z0 = b.z - 0.22f, z1 = b.z + 0.22f, y0 = b.y, y1 = b.y + b.b.height;
        glVertex3f(x0, y0, z0); glVertex3f(x1, y0, z0); glVertex3f(x1, y1, z0); glVertex3f(x0, y1, z0);
        glVertex3f(x0, y0, z1); glVertex3f(x1, y0, z1); glVertex3f(x1, y1, z1); glVertex3f(x0, y1, z1);
        glVertex3f(x0, y0, z0); glVertex3f(x0, y0, z1); glVertex3f(x0, y1, z1); glVertex3f(x0, y1, z0);
        glVertex3f(x1, y0, z0); glVertex3f(x1, y0, z1); glVertex3f(x1, y1, z1); glVertex3f(x1, y1, z0);
    }
    glEnd();
    glDisable(GL_POLYGON_OFFSET_FILL);
    if (cullWas) glEnable(GL_CULL_FACE);
    if (texWas) glEnable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gx.BindFramebuffer(kFB, gMainFbo);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
    gSh.on = true;
    return true;
}

// uniformes de sombra/luzes extras (programa da cena em uso)
void setShadowUniforms(bool vol) {
    auto S3 = [&](GLint l, const float* v) { gx.Uniform3f(l, v[0], v[1], v[2]); };
    if (vol) {
        GLint g = gx.GetUniformLocation(gProgVol, "uShOn");
        auto U = [&](const char* n) { return gx.GetUniformLocation(gProgVol, n); };
        gx.Uniform1f(g, gSh.on ? 1.0f : 0.0f);
        S3(U("uLR"), gSh.right); S3(U("uLU"), gSh.up); S3(U("uLF"), gSh.fwd);
        gx.Uniform1f(U("uLTan"), gSh.tan); gx.Uniform2f(U("uLNF"), gSh.nearZ, gSh.farZ); gx.Uniform1f(U("uShTexel"), 1.0f / float(gSh.size));
        return;
    }
    gx.Uniform1f(gU2.shOn, gSh.on ? 1.0f : 0.0f);
    S3(gU2.lR, gSh.right); S3(gU2.lU, gSh.up); S3(gU2.lF, gSh.fwd);
    gx.Uniform1f(gU2.lTan, gSh.tan); gx.Uniform2f(gU2.lNF, gSh.nearZ, gSh.farZ); gx.Uniform1f(gU2.shTexel, 1.0f / float(gSh.size));
}

// ================================================================== v0.22.2: IMPOSTORS + STREAMING POR GRADE + THREAD
// Alem de viewDist (arvores reais) ate kImpFar, cada arvore vira um IMPOSTOR: 2 planos cruzados (copa) + 2 finos (tronco) com sprite pintado em codigo.
// A grade de arvores (celulas de 16 m) e o plano de streaming: uma THREAD separada monta os vertices das celulas que entram no raio (ordem de
// proximidade, no maximo 3 por quadro viram display list na thread do GL); celulas que saem do raio sao descartadas. Celulas que cruzam viewDist
// sao desenhadas direto (so as arvores alem do limite), as demais saem da display list. So niveis Medio e Alto (programa proprio, com a mesma nevoa).
constexpr float kImpFar = 175.0f;
GLuint gImpTex = 0, gProgImp = 0;
GLuint gImpList[kTGN * kTGN] = {};
double gImpO[kTGN * kTGN][3] = {};   // v0.22.5: origem (gOx,gOz,gYoff) em que a lista foi gerada: a lista sobrevive a troca de janela e e deslocada ao desenhar
uint8_t gImpState[kTGN * kTGN] = {};   // 0 vazia, 1 pedida a thread, 2 pronta (lista criada)
std::mutex gWorldMx;                   // protege gTrees/grade contra a regeracao do mundo enquanto a thread le
std::mutex gImpMx;
std::condition_variable gImpCv;
std::deque<int> gImpReq;
struct ImpDone { int cell; unsigned gen; int tris; std::vector<float> v; };
std::vector<ImpDone> gImpDone;
unsigned gImpGen = 1;
bool gImpQuit = false;
std::thread gImpThread;
int gImpLive = 0, gImpDrawnList = 0, gImpDrawnImm = 0;

// v0.22.5: cor dos impostores/manchas por CLIMA e BIOMA (seco = oliva/amarelado, frio = azulado escuro; base um pouco dessaturada): 3 canais de 4 bits embutidos
// no float de brilho (brilho*64 nos 7 bits baixos, canais acima). Desempacotado na hora de emitir a cor do vertice.
inline int tintCode(const macro::Local& L) {
    float t[3] = {0.86f, 0.91f, 0.80f};
    const float dk = smooth(0.12f, 0.65f, L.dry) * 0.90f, ck = smooth(0.3f, 0.9f, L.snow) * 0.6f;
    const float dry[3] = {1.10f, 0.98f, 0.55f}, cold[3] = {0.78f, 0.90f, 1.0f};
    const float gl = std::fmax(0.05f, 0.30f * L.ground[0] + 0.59f * L.ground[1] + 0.11f * L.ground[2]), wsp = (1.0f - smooth(0.3f, 1.0f, L.tree)) * 0.6f;   // bioma ralo: a copa toma o tom do chao (savana dourada, estepe palida)
    int code = 0;
    for (int q = 0; q < 3; ++q) {
        t[q] = lerp(t[q], std::fmax(0.5f, std::fmin(1.25f, L.ground[q] / gl * 0.95f)), wsp);
        t[q] = lerp(lerp(t[q], dry[q], dk), cold[q], ck);
        const int c = std::max(0, std::min(15, int((t[q] - 0.5f) / 0.06f + 0.5f)));
        code |= c << (4 * q);
    }
    return code;
}
inline float impPack(float sh, int code) { return float(int(sh * 64.0f + 0.5f) + 128 * code); }
inline void impColor(float p) {
    const int q = int(p + 0.5f), c = q >> 7;
    const float sh = float(q & 127) / 64.0f * 0.85f;
    glColor3f(std::fmin(1.0f, sh * (0.5f + 0.06f * float(c & 15))), std::fmin(1.0f, sh * (0.5f + 0.06f * float((c >> 4) & 15))), std::fmin(1.0f, sh * (0.5f + 0.06f * float((c >> 8) & 15))));
}
inline int cellTintCode(int cell) {
    if (gTGStart[size_t(cell)] >= gTGStart[size_t(cell) + 1]) return 0;
    const Tree& t = gTrees[size_t(gTGIdx[size_t(gTGStart[size_t(cell)])])];
    return tintCode(macro::sample(gOx + double(t.x), gOz + double(t.z)));
}
inline float impHash(float x, float z) { float h = std::sin(x * 12.9898f + z * 78.233f) * 43758.5453f; return h - std::floor(h); }
void impostorTree(const Tree& t, std::vector<float>& v, int tcode) {   // x y z u v shade (6 floats por vertice, quads)
    // v0.22.5: menos artificial: 3 variantes de copa folhosa e 2 de conifera (copas feitas de varias bolhas com sombreado esferico), espelhamento e
    // proporcao sorteados por arvore, 3 planos cruzados na copa (menos "papelao" visto de frente) e brilho por arvore
    const float h1 = impHash(t.x, t.z), h2 = impHash(t.z * 1.7f + 3.1f, t.x * 0.9f - 5.3f), h3 = impHash(t.x * 0.37f - 1.9f, t.z * 2.3f + 7.7f);
    const float sh = 0.82f + 0.30f * h1;
    auto PK = [&](float s) { return impPack(s, tcode); };
    int tile;
    if (t.species == kConifer) tile = (t.snow ? 5 : 3) + (h2 > 0.5f ? 1 : 0); else tile = int(h2 * 2.999f);
    float u0 = float(tile) * 0.125f + 0.002f, u1 = float(tile) * 0.125f + 0.123f;
    if (h3 > 0.5f) std::swap(u0, u1);   // espelhada
    const float ang = t.rot * 0.0174532925f;
    const float wk = 0.88f + 0.26f * h3, hk = 0.92f + 0.16f * h2;
    for (int k = 0; k < 3; ++k) {
        const float a = ang + float(k) * 1.0471976f, dx = std::cos(a), dz = std::sin(a);
        if (t.kind == kKindDead) {   // so o tronco (faixa do atlas)
            if (k < 2) { const float tw = std::fmax(t.trunkR * 1.25f, 0.12f), ty1 = t.y + t.trunkH; const float r[4][5] = {{-tw, t.y, 0, 0.877f, 0.0f}, {tw, t.y, 0, 0.998f, 0.0f}, {tw, ty1, 0, 0.998f, 1.0f}, {-tw, ty1, 0, 0.877f, 1.0f}}; for (const auto& p : r) { v.push_back(t.x + dx * p[0]); v.push_back(p[1]); v.push_back(t.z + dz * p[0]); v.push_back(p[3]); v.push_back(p[4]); v.push_back(PK(sh)); } }
            continue;
        }
        const float hw = t.crownR * (t.species == kConifer ? 0.95f : 1.0f) * wk, y0 = t.y + t.crownBase, y1 = y0 + t.crownH * hk;
        const float q[4][5] = {{-hw, y0, 0, u0, 0.0f}, {hw, y0, 0, u1, 0.0f}, {hw, y1, 0, u1, 1.0f}, {-hw, y1, 0, u0, 1.0f}};
        const float shk = sh * (k == 1 ? 0.94f : (k == 2 ? 1.04f : 1.0f));   // planos com brilhos ligeiramente diferentes: volume
        for (const auto& p : q) { v.push_back(t.x + dx * p[0]); v.push_back(p[1]); v.push_back(t.z + dz * p[0]); v.push_back(p[3]); v.push_back(p[4]); v.push_back(PK(shk)); }
        if (k < 2) {   // tronco: faixa estreita do atlas (tile 7), do pe ate o meio da copa
            const float tw = std::fmax(t.trunkR * 1.25f, 0.12f), ty1 = y0 + 0.45f * t.crownH;
            const float r[4][5] = {{-tw, t.y, 0, 0.877f, 0.0f}, {tw, t.y, 0, 0.998f, 0.0f}, {tw, ty1, 0, 0.998f, 1.0f}, {-tw, ty1, 0, 0.877f, 1.0f}};
            for (const auto& p : r) { v.push_back(t.x + dx * p[0]); v.push_back(p[1]); v.push_back(t.z + dz * p[0]); v.push_back(p[3]); v.push_back(p[4]); v.push_back(PK(sh)); }
        }
    }
}
void impostorCellVerts(int cell, std::vector<float>& v) {
    const int tc = cellTintCode(cell);
    for (int k = gTGStart[size_t(cell)]; k < gTGStart[size_t(cell) + 1]; ++k) impostorTree(gTrees[size_t(gTGIdx[size_t(k)])], v, tc);
}
void impostorWorker() {
    for (;;) {
        int cell; unsigned gen;
        {
            std::unique_lock<std::mutex> lk(gImpMx);
            gImpCv.wait(lk, [] { return gImpQuit || !gImpReq.empty(); });
            if (gImpQuit) return;
            cell = gImpReq.front(); gImpReq.pop_front(); gen = gImpGen;
        }
        ImpDone d; d.cell = cell; d.gen = gen; d.tris = 0;
        {
            std::lock_guard<std::mutex> wl(gWorldMx);
            if (!gTGStart.empty()) impostorCellVerts(cell, d.v);
        }
        d.tris = int(d.v.size() / 6 / 4);
        std::lock_guard<std::mutex> lk(gImpMx);
        gImpDone.push_back(std::move(d));
    }
}
void impostorsShutdown() {
    {
        std::lock_guard<std::mutex> lk(gImpMx);
        gImpQuit = true;
    }
    gImpCv.notify_all();
    if (gImpThread.joinable()) gImpThread.join();
}
struct ImpGuard { ~ImpGuard() { impostorsShutdown(); } } gImpGuard;
int gImpBoost = 0;   // v0.22.4: apos a troca de janela, mais listas por quadro (recompor os impostores distantes rapido)
void impostorsReset() {   // mundo novo: descarta tudo (chamar na thread do GL, fora de gWorldMx)
    {
        std::lock_guard<std::mutex> lk(gImpMx);
        ++gImpGen; gImpReq.clear(); gImpDone.clear();
    }
    for (int i = 0; i < kTGN * kTGN; ++i) { if (gImpList[i]) glDeleteLists(gImpList[i], 1); gImpList[i] = 0; gImpState[i] = 0; }
    gImpLive = 0;
}

// v0.22.5: troca de janela SEM apagar os impostores: as celulas da grade sao remapeadas (a origem anda em multiplos de 16 m) e as listas antigas continuam
// valendo (deslocadas ao desenhar). Antes tudo era descartado e as arvores de 80-175 m sumiam ate a thread refazer ~450 listas.
void impostorsRebase(int sx, int sz) {
    {
        std::lock_guard<std::mutex> lk(gImpMx);
        ++gImpGen; gImpReq.clear(); gImpDone.clear();
    }
    static GLuint nl[kTGN * kTGN]; static uint8_t ns[kTGN * kTGN]; static double no[kTGN * kTGN][3]; static bool moved[kTGN * kTGN];
    for (int i = 0; i < kTGN * kTGN; ++i) { nl[i] = 0; ns[i] = 0; moved[i] = false; }
    for (int cz = 0; cz < kTGN; ++cz)
        for (int cx = 0; cx < kTGN; ++cx) {
            const int ox = cx + sx, oz = cz + sz;
            if (ox < 0 || oz < 0 || ox >= kTGN || oz >= kTGN) continue;
            const int o = oz * kTGN + ox, n = cz * kTGN + cx;
            if (gImpState[o] != 2 || !gImpList[o]) continue;
            nl[n] = gImpList[o]; ns[n] = 2; no[n][0] = gImpO[o][0]; no[n][1] = gImpO[o][1]; no[n][2] = gImpO[o][2]; moved[o] = true;
        }
    int live = 0;
    for (int i = 0; i < kTGN * kTGN; ++i) {
        if (!moved[i] && gImpList[i]) glDeleteLists(gImpList[i], 1);
        gImpList[i] = nl[i]; gImpState[i] = ns[i]; gImpO[i][0] = no[i][0]; gImpO[i][1] = no[i][1]; gImpO[i][2] = no[i][2];
        if (ns[i] == 2) ++live;
    }
    gImpLive = live;
}

void ffMakeTextures(const std::vector<uint8_t>& atlas, int W);
void initImpostors() {   // sprites pintados em codigo: atlas 512x64: 0-2 folhosa, 3-4 conifera, 5-6 conifera nevada, 7 tronco
    const int W = 512, H = 64;
    std::vector<uint8_t> px(size_t(W) * H * 4, 0);
    auto put = [&](int x, int y, float r, float g, float b, float a) {   // y = 0 em BAIXO (coordenada v)
        uint8_t* q = &px[(size_t(y) * W + size_t(x)) * 4];
        q[0] = uint8_t(std::fmin(255.0f, r * 255.0f)); q[1] = uint8_t(std::fmin(255.0f, g * 255.0f)); q[2] = uint8_t(std::fmin(255.0f, b * 255.0f)); q[3] = uint8_t(a * 255.0f);
    };
    auto nz = [](float x, float y, float s) { return impHash(std::floor(x / s) * 1.0f + 0.37f * s, std::floor(y / s) * 1.0f + 0.11f); };
    // folhosa: varias bolhas (cachos de folhas) com sombreado esferico (luz de cima-esquerda), furos nas bordas e salpico de folhas
    for (int var = 0; var < 3; ++var) {
        struct Blob { float x, y, r, d; };
        Blob bl[9]; int nb = 5 + var * 2;
        for (int k = 0; k < nb; ++k) {
            const float a = impHash(float(k) * 3.1f + var * 7.0f, 1.3f) * 6.2831853f, rad = 0.50f * std::sqrt(impHash(float(k) * 5.7f + var * 2.0f, 9.1f));
            bl[k] = {std::cos(a) * rad * 0.95f, 0.50f + std::sin(a) * rad * 0.80f, 0.26f + 0.16f * impHash(float(k) + var * 11.0f, 4.4f), impHash(float(k) * 2.3f, var + 0.5f)};
        }
        bl[0] = {0.0f, 0.55f, 0.40f, 0.5f};   // bolha central grande
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < 64; ++x) {
                const float fx = (float(x) + 0.5f) / 64.0f * 2.0f - 1.0f, fy = (float(y) + 0.5f) / float(H);
                float best = -9.0f, lit = 0.0f; bool in = false;
                for (int k = 0; k < nb; ++k) {
                    const float dx = (fx - bl[k].x) / bl[k].r, dy = (fy - bl[k].y) / (bl[k].r * 1.15f), d2 = dx * dx + dy * dy;
                    if (d2 >= 1.0f) continue;
                    const float z = std::sqrt(1.0f - d2), depth = z + bl[k].d * 0.5f;
                    if (depth > best) { best = depth; in = true; lit = std::fmax(0.0f, -0.55f * dx + 0.65f * dy + 0.5f * z); }
                }
                if (!in) continue;
                const float sp = nz(float(x), float(y), 2.0f), sp2 = nz(float(x) + 31.0f, float(y), 4.0f);
                if (best < 0.34f && sp < 0.40f) continue;   // bordas furadas: o ceu aparece entre as folhas
                const float l = 0.38f + 0.75f * lit + 0.22f * (sp - 0.5f) + 0.14f * (sp2 - 0.5f) + 0.12f * fy;
                put(x + 64 * var, y, 0.19f * l, 0.40f * l, 0.10f * l, 1.0f);
            }
    }
    // conifera (3,4) e nevada (5,6): camadas triangulares com borda serrilhada e ponta irregular; a variante troca o numero de camadas
    for (int tvar = 0; tvar < 4; ++tvar) {
        const bool snowy = tvar >= 2, alt = (tvar & 1) != 0;
        const float layers = alt ? 6.0f : 4.5f;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < 64; ++x) {
                const float fx = (float(x) + 0.5f) / 64.0f * 2.0f - 1.0f, fy = (float(y) + 0.5f) / float(H);
                const float layer = std::fmod(fy * layers, 1.0f), base = 1.0f - fy;
                const float jag = 0.82f + 0.18f * nz(float(x), float(y), 3.0f) + 0.10f * std::sin(fy * 40.0f + float(tvar));
                const float half = (0.08f + 0.92f * base) * (0.55f + 0.45f * layer) * jag * 0.95f;
                if (std::fabs(fx) < half && fy > 0.0f) {
                    const float n = nz(float(x), float(y), 2.0f), n2 = nz(float(x) + 9.0f, float(y), 5.0f);
                    const float side = -0.20f * fx;   // luz da esquerda
                    const float lit = 0.46f + 0.28f * fy + 0.24f * (n - 0.5f) + 0.20f * (n2 - 0.5f) + 0.30f * layer + side;
                    float r = 0.08f * lit, g = 0.23f * lit, b = 0.11f * lit;
                    if (snowy && layer > 0.45f) { const float s = 0.72f + 0.22f * n; r = 0.82f * s; g = 0.87f * s; b = 0.94f * s; }
                    put(x + 64 * (3 + tvar), y, r, g, b, 1.0f);
                }
            }
    }
    for (int y = 0; y < H; ++y)   // 7: tronco
        for (int x = 0; x < 64; ++x) { const float n = nz(float(x), float(y), 2.0f); const float l = 0.7f + 0.3f * n; put(x + 448, y, 0.27f * l, 0.20f * l, 0.14f * l, 1.0f); }
    glGenTextures(1, &gImpTex);
    glBindTexture(GL_TEXTURE_2D, gImpTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    ffMakeTextures(px, W);
}

const char* kImpVertSrc = R"GLSL(#version 120
uniform vec3 uOff;
varying vec3 vWorld; varying vec2 vUV; varying vec3 vSh;
void main() {
    vWorld = gl_Vertex.xyz + uOff; vUV = gl_MultiTexCoord0.xy; vSh = gl_Color.rgb;
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
)GLSL";
const char* kImpFragSrc = R"GLSL(#version 120
const float PI = 3.14159265;
uniform sampler2D uTex;
uniform vec3 uCamPos; uniform vec3 uSunDir; uniform vec3 uMoonDir; uniform vec3 uSunCol; uniform vec3 uMoonCol;
uniform vec3 uRay; uniform vec3 uAmbSky; uniform vec3 uFogCol; uniform vec4 uFog; uniform float uBaseH; uniform float uVolOn; uniform vec4 uFade;
varying vec3 vWorld; varying vec2 vUV; varying vec3 vSh;
float phaseF(float c) { const float g = 0.6; float hg = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * c, 1.5); return 0.30 + 0.07 * hg; }
float layerDepth(float k, float b, float y0, float y1, float d) {
    float a0 = b * max(y0 - uBaseH, -4.0), a1 = b * max(y1 - uBaseH, -4.0), da = a1 - a0;
    float avg = abs(da) > 1e-3 ? (exp(-a0) - exp(-a1)) / da : exp(-a0);
    return k * d * avg;
}
void main() {
    vec4 tc = texture2D(uTex, vUV);
    if (tc.a < 0.5) discard;
    vec3 toCam = uCamPos - vWorld; float dist = length(toCam); vec3 V = toCam / dist;
    {   // v0.22.5: transicao entre niveis (real -> impostor -> manchas de copas): dither de gradiente entrelacado; os dois lados usam o mesmo padrao e sao complementares
        float sIn = smoothstep(uFade.x, uFade.y, dist), sOut = 1.0 - smoothstep(uFade.z, uFade.w, dist);
        float d = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        if (d >= sIn || d < 1.0 - sOut) discard;
    }
    // v0.22.5: auto-sombreamento PRE-GRAVADO: base e miolo da copa mais escuros que o topo (oclusao propria); lado oposto ao sol um pouco mais escuro
    float selfAO = mix(0.58, 1.0, smoothstep(0.0, 0.72, vUV.y));
    float side = 0.90 + 0.10 * clamp(dot(normalize(vec3(-(vWorld.z - uCamPos.z), 0.0, vWorld.x - uCamPos.x)), normalize(vec3(uSunDir.x, 0.001, uSunDir.z))) * 0.5 + 0.5, 0.0, 1.0);
    vec3 alb = pow(tc.rgb * vSh * (selfAO * side), vec3(2.2));
    vec3 col = alb * (uAmbSky * 0.95 + uSunCol * 0.50 + uMoonCol * 0.50);
    col = vec3(1.0) - exp(-col * 1.6);
    col = pow(col, vec3(1.0 / 2.2));
    float tau = layerDepth(uFog.x, uFog.y, uCamPos.y, vWorld.y, dist) + layerDepth(uFog.z, uFog.w, uCamPos.y, vWorld.y, dist);
    vec3 tauRGB = vec3(tau) + uRay * layerDepth(1.0, 1.0 / 8000.0, uCamPos.y, vWorld.y, dist);
    vec3 Tc = exp(-tauRGB);
    vec3 fogc = uFogCol * mix(vec3(1.0), vec3(0.74, 0.88, 1.14), clamp(1.0 - exp(-(tauRGB.b - tau)), 0.0, 1.0));
    if (uVolOn < 0.5) fogc += (uSunCol * phaseF(dot(-V, uSunDir)) + uMoonCol * phaseF(dot(-V, uMoonDir))) * 0.45;
    gl_FragColor = vec4(fogc * (vec3(1.0) - Tc) + col * Tc, 1.0);
}
)GLSL";


// ---------------------------------------------------------------- v0.22.5: chuva e neve em GPU (camera-relativo)
// Uma lista de exibicao estatica com N "particulas" (semente 3D no vertice). O vertex shader calcula a posicao a cada quadro: a caixa de 36 m anda COM a camera
// (cada gota e reciclada na borda oposta: nascimento relativo a camera), queda por tempo, inclinacao pelo vento. Sem estado na CPU, sem upload por quadro.
const char* kRainVertSrc = R"GLSL(#version 120
uniform vec3 uCamPos; uniform float uTime; uniform float uBox; uniform float uSpeed; uniform float uLen; uniform float uDensity; uniform float uSnow; uniform vec2 uWind;
varying float vA;
void main() {
    vec3 s = gl_Vertex.xyz;
    float flag = gl_MultiTexCoord0.x;
    if (gl_MultiTexCoord0.y > uDensity) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); vA = 0.0; return; }
    vec3 rel;
    rel.y = (fract(s.y - uTime * uSpeed / uBox - uCamPos.y / uBox) - 0.5) * uBox;
    vec2 sw = vec2(0.0);
    if (uSnow > 0.5) sw = vec2(sin(uTime * 0.9 + s.x * 40.0), cos(uTime * 0.7 + s.z * 40.0)) * 0.7;
    rel.xz = (fract(s.xz - uCamPos.xz / uBox + (uWind * uTime) / uBox) - 0.5) * uBox + sw;
    vec3 w = uCamPos + rel;
    w.xz += uWind * (rel.y / uSpeed) * -1.0;   // inclinacao (o vento arrasta a gota)
    vec3 vel = normalize(vec3(uWind.x, -uSpeed, uWind.y));
    if (flag > 0.5) w -= vel * uLen;
    gl_Position = gl_ModelViewProjectionMatrix * vec4(w, 1.0);
    float r = length(rel.xz) / (uBox * 0.5);
    vA = (1.0 - smoothstep(0.55, 1.0, r)) * (1.0 - 0.7 * flag) * smoothstep(0.0, 0.08, 0.5 - abs(rel.y / uBox));
}
)GLSL";
const char* kRainFragSrc = R"GLSL(#version 120
uniform vec3 uCol; uniform float uAlpha;
varying float vA;
void main() { gl_FragColor = vec4(uCol, vA * uAlpha); }
)GLSL";
const char* kBlobVertSrc = R"GLSL(#version 120
uniform vec3 uSun; uniform vec3 uOff; uniform vec3 uCamPos; uniform vec4 uFadeB;
varying vec2 vC; varying float vF;
void main() {
    float W = gl_Color.r * 255.0 * 0.25 * 1.0, H = gl_Color.g * 255.0 * 0.25;
    vec2 hs = uSun.xz; float hl = max(length(hs), 0.001);
    float L = min(H * hl / max(uSun.y, 0.12), H * 3.5);
    vec2 d = -hs / hl, perp = vec2(-d.y, d.x);
    float t = gl_MultiTexCoord0.x, v = gl_MultiTexCoord0.y;
    vec3 p = gl_Vertex.xyz;
    p.xz += d * (L * t - W * 0.30) + perp * v * (W * 0.42);
    p.y += 0.22;
    vC = vec2(t * 2.0 - 1.0, v);
    float dist = length(uCamPos - (p + uOff));
    vF = smoothstep(uFadeB.x, uFadeB.y, dist) * (1.0 - smoothstep(uFadeB.z, uFadeB.w, dist));
    gl_Position = gl_ModelViewProjectionMatrix * vec4(p, 1.0);
}
)GLSL";
const char* kBlobFragSrc = R"GLSL(#version 120
uniform float uStrength; varying vec2 vC; varying float vF;
void main() { float a = (1.0 - smoothstep(0.15, 1.0, length(vC))) * vF * uStrength; if (a < 0.004) discard; gl_FragColor = vec4(0.0, 0.0, 0.0, a); }
)GLSL";
GLuint gProgBlob = 0;
float gBlobSun[3] = {0, 1, 0}, gBlobK = 0.0f;
GLuint gProgRain = 0, gListRain = 0;
void initRain() {
    gProgBlob = buildProgram(kBlobVertSrc, kBlobFragSrc);
    gProgRain = buildProgram(kRainVertSrc, kRainFragSrc);
    if (!gProgRain) return;
    gListRain = glGenLists(1);
    glNewList(gListRain, GL_COMPILE);
    glBegin(GL_LINES);
    uint32_t h = 12345u;
    auto rnd = [&]() { h ^= h << 13; h ^= h >> 17; h ^= h << 5; return float(h & 0xFFFFFFu) / 16777216.0f; };
    for (int i = 0; i < 3200; ++i) {
        const float x = rnd(), y = rnd(), z = rnd(), d = rnd();
        for (int e = 0; e < 2; ++e) { glTexCoord2f(float(e), d); glVertex3f(x, y, z); }
    }
    glEnd();
    glEndList();
}
void drawPrecip(const Env& env, const Camera& cam) {
    const float rain = gWx.rain, snow = gWx.snow;
    if ((rain < 0.03f && snow < 0.03f) || !gProgRain || gInCave) return;
    const bool isSnow = snow > rain;
    const float k = isSnow ? snow : rain;
    gx.UseProgram(gProgRain);
    auto U = [](const char* n) { return gx.GetUniformLocation(gProgRain, n); };
    gx.Uniform3f(U("uCamPos"), cam.pos[0], cam.pos[1], cam.pos[2]);
    gx.Uniform1f(U("uTime"), gWx.time);
    gx.Uniform1f(U("uBox"), 36.0f);
    gx.Uniform1f(U("uSpeed"), isSnow ? 2.2f : 17.0f);
    gx.Uniform1f(U("uLen"), isSnow ? 0.16f : 0.55f + 0.5f * gWx.storm);
    gx.Uniform1f(U("uDensity"), std::fmin(1.0f, 0.12f + 0.88f * k));
    gx.Uniform1f(U("uSnow"), isSnow ? 1.0f : 0.0f);
    {   // v0.22.6: vento do mapa de ventos na posicao global do jogador (suavizado: ~4 s); tempestade sopra mais forte
        static float sw[2] = {0.0f, 0.0f}; static float lastT = -1.0f; static bool init = false;
        const macro::Wind2 wv = macro::windAt(gOx + double(cam.pos[0]), gOz + double(cam.pos[2]));
        const float f = 0.8f + 0.7f * gWx.storm, tx = wv.u * f, tz = wv.v * f;
        const float dt = lastT < 0.0f ? 1.0f : std::fmin(1.0f, std::fmax(0.0f, gWx.time - lastT)); lastT = gWx.time;
        if (!init) { sw[0] = tx; sw[1] = tz; init = true; }
        const float kk = std::fmin(1.0f, dt * 0.25f);
        sw[0] += (tx - sw[0]) * kk; sw[1] += (tz - sw[1]) * kk;
        const float m = std::sqrt(sw[0] * sw[0] + sw[1] * sw[1]), cap = 12.0f, fm = m > cap ? cap / m : 1.0f;
        gx.Uniform2f(U("uWind"), sw[0] * fm, sw[1] * fm);
    }
    const float lum = std::fmin(1.0f, 0.30f * env.ambient[0] + 0.59f * env.ambient[1] + 0.11f * env.ambient[2] + 0.25f * (env.sun[0] + env.sun[1]) + gWx.flash);
    const float c = 0.30f + 0.62f * lum;
    gx.Uniform3f(U("uCol"), c * 0.85f, c * 0.9f, c);
    gx.Uniform1f(U("uAlpha"), isSnow ? 0.85f : 0.55f);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glLineWidth(isSnow ? 2.6f : 1.2f);   // neve = tracos curtos e grossos que derivam; chuva = tracos longos e finos
    glCallList(gListRain);
    glLineWidth(1.0f);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    gx.UseProgram(0);
}

void impostorsUpdate(const Camera& cam, float viewDist) {
    if (!gProgImp || gTGStart.empty()) return;
    const int cx0 = tgCell(cam.pos[0]), cz0 = tgCell(cam.pos[2]);
    const int R = int((kImpFar + 20.0f) / kTGCell) + 1;
    // 1) consumir o que a thread terminou (no maximo 3 listas por quadro)
    {
        std::vector<ImpDone> got;
        {
            std::lock_guard<std::mutex> lk(gImpMx);
            const size_t n = std::min<size_t>(gImpBoost > 0 ? 10 : 3, gImpDone.size());
            if (gImpBoost > 0) --gImpBoost;
            for (size_t i = 0; i < n; ++i) got.push_back(std::move(gImpDone[i]));
            gImpDone.erase(gImpDone.begin(), gImpDone.begin() + long(n));
        }
        for (ImpDone& d : got) {
            if (d.gen != gImpGen) continue;
            const GLuint l = glGenLists(1);
            glNewList(l, GL_COMPILE);
            glBegin(GL_QUADS);
            for (size_t i = 0; i + 5 < d.v.size(); i += 6) { impColor(d.v[i + 5]); glTexCoord2f(d.v[i + 3], d.v[i + 4]); glVertex3f(d.v[i], d.v[i + 1], d.v[i + 2]); }
            glEnd();
            glEndList();
            if (gImpList[d.cell]) glDeleteLists(gImpList[d.cell], 1);
            gImpList[d.cell] = l; gImpState[d.cell] = 2; gImpO[d.cell][0] = gOx; gImpO[d.cell][1] = gOz; gImpO[d.cell][2] = double(gYoff);
        }
    }
    // 2) pedir celulas novas (as mais proximas primeiro), descartar as que sairam do raio
    struct Cand { float d2; int cell; };
    std::vector<Cand> cand;
    for (int cz = std::max(0, cz0 - R); cz <= std::min(kTGN - 1, cz0 + R); ++cz)
        for (int cx = std::max(0, cx0 - R); cx <= std::min(kTGN - 1, cx0 + R); ++cx) {
            const int c = cz * kTGN + cx;
            const float mx = -kWorldHalf + (float(cx) + 0.5f) * kTGCell - cam.pos[0], mz = -kWorldHalf + (float(cz) + 0.5f) * kTGCell - cam.pos[2];
            const float d2 = mx * mx + mz * mz;
            if (gImpState[c] == 0 && d2 < (kImpFar + 14.0f) * (kImpFar + 14.0f) && gTGStart[size_t(c) + 1] > gTGStart[size_t(c)]) cand.push_back({d2, c});
        }
    std::sort(cand.begin(), cand.end(), [](const Cand& a, const Cand& b) { return a.d2 < b.d2; });
    {
        std::lock_guard<std::mutex> lk(gImpMx);
        for (size_t i = 0; i < cand.size() && gImpReq.size() < 24; ++i) { gImpReq.push_back(cand[i].cell); gImpState[cand[i].cell] = 1; }
    }
    if (!cand.empty()) {
        if (!gImpThread.joinable()) gImpThread = std::thread(impostorWorker);
        gImpCv.notify_one();
    }
    int live = 0;
    for (int i = 0; i < kTGN * kTGN; ++i) {
        if (gImpState[i] != 2) continue;
        const int cx = i % kTGN, cz = i / kTGN;
        const float mx = -kWorldHalf + (float(cx) + 0.5f) * kTGCell - cam.pos[0], mz = -kWorldHalf + (float(cz) + 0.5f) * kTGCell - cam.pos[2];
        if (mx * mx + mz * mz > (kImpFar + 70.0f) * (kImpFar + 70.0f)) { glDeleteLists(gImpList[i], 1); gImpList[i] = 0; gImpState[i] = 0; } else ++live;
    }
    gImpLive = live;
    (void)viewDist;
}


// ---------------------------------------------------------------------------------------------------------------------------------
// v0.22.5: FLORESTA DISTANTE ate ~27 km. Alem dos impostores (175 m) nao havia arvores. Agora "manchas de copas": aneis de celulas
// alinhadas ao mundo (48 m, 160 m, 480 m, 1,5 km), cada celula = 2 faixas cruzadas verticais com a silhueta repetida de uma fileira de
// arvores (textura com mipmap: de longe vira uma faixa continua). Densidade e especie vem do macro-mapa (a mesma funcao que a malha
// distante usa na cor); a altura segue o relevo (3 amostras por faixa). Listas de exibicao por anel, reconstruidas aos poucos (fatias)
// quando a camera muda de celula do anel; guardadas em coordenadas relativas a origem da janela de quando foram feitas (a janela troca
// sem recompor tudo). Mesmo programa dos impostores: neblina e perspectiva aerea iguais.
struct FFTier { float s, r0, r1, hk; float fade[4]; long long ci, cj; double rox, roz; float ryoff; GLuint list[4]; bool have; };   // r0/r1: raio das celulas construidas; fade: entra (a,b) / sai (c,d) em distancia da camera
FFTier gFF[4] = {{48.0f, 110.0f, 560.0f, 1.0f, {150.0f, 175.0f, 400.0f, 520.0f}, 0, 0, 0, 0, 0, {0, 0, 0}, false},
                 {160.0f, 330.0f, 3300.0f, 1.15f, {400.0f, 520.0f, 2400.0f, 3000.0f}, 0, 0, 0, 0, 0, {0, 0, 0}, false},
                 {480.0f, 2000.0f, 9900.0f, 1.4f, {2400.0f, 3000.0f, 7000.0f, 9000.0f}, 0, 0, 0, 0, 0, {0, 0, 0}, false},
                 {1500.0f, 6000.0f, 29000.0f, 1.9f, {7000.0f, 9000.0f, 24000.0f, 27000.0f}, 0, 0, 0, 0, 0, {0, 0, 0}, false}};   // niveis encadeados: cada um entra por dither enquanto o anterior sai
GLuint gFFTex[3] = {0, 0, 0};
struct FFJob { bool on = false, abort = false; unsigned gen = 0; int tier = 0; long long ci = 0, cj = 0; int di = 0, dj = 0, N = 0; std::vector<float> v[4]; double rox = 0, roz = 0; float ryoff = 0; double ms = 0, worst = 0; } gFFJob;   // v[3] = manchas de sombra (blob shadows)
double gFFms = 0.0; int gFFquads = 0;

void ffMakeTextures(const std::vector<uint8_t>& atlas, int W) {   // 3 faixas 128x64 (2 arvores lado a lado) tiradas do atlas, com mipmap manual
    static const int kTiles[3][2] = {{0, 2}, {3, 4}, {5, 6}};
    for (int t = 0; t < 3; ++t) {
        int w = 128, h = 64;
        std::vector<uint8_t> cur(size_t(w) * size_t(h) * 4, 0);
        for (int k = 0; k < 2; ++k)
            for (int y = 0; y < 64; ++y)
                for (int x = 0; x < 64; ++x)
                    std::memcpy(&cur[(size_t(y) * size_t(w) + size_t(x + 64 * k)) * 4], &atlas[(size_t(y) * size_t(W) + size_t(x + 64 * kTiles[t][k])) * 4], 4);
        glGenTextures(1, &gFFTex[t]);
        glBindTexture(GL_TEXTURE_2D, gFFTex[t]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
        for (int lv = 0; ; ++lv) {
            glTexImage2D(GL_TEXTURE_2D, lv, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, cur.data());
            if (w == 1 && h == 1) break;
            const int nw = std::max(1, w / 2), nh = std::max(1, h / 2);
            std::vector<uint8_t> nx(size_t(nw) * size_t(nh) * 4);
            for (int y = 0; y < nh; ++y)
                for (int x = 0; x < nw; ++x) {
                    float r = 0, g = 0, b = 0, a = 0;
                    for (int q = 0; q < 4; ++q) {
                        const int sx = std::min(w - 1, x * 2 + (q & 1)), sy = std::min(h - 1, y * 2 + (q >> 1));
                        const uint8_t* p = &cur[(size_t(sy) * size_t(w) + size_t(sx)) * 4];
                        const float al = float(p[3]); r += float(p[0]) * al; g += float(p[1]) * al; b += float(p[2]) * al; a += al;   // cor ponderada pelo alfa (sem escurecer nas bordas)
                    }
                    uint8_t* o = &nx[(size_t(y) * size_t(nw) + size_t(x)) * 4];
                    if (a > 0.0f) { o[0] = uint8_t(r / a); o[1] = uint8_t(g / a); o[2] = uint8_t(b / a); }
                    else o[0] = o[1] = o[2] = 0;
                    o[3] = uint8_t(std::fmin(255.0f, a * 0.25f * (lv >= 1 ? 1.18f : 1.0f)));   // lv >= 1: realca a cobertura para a faixa nao sumir de longe
                }
            cur.swap(nx); w = nw; h = nh;
        }
    }
}

void ffReset() {
    for (FFTier& t : gFF) { for (GLuint& l : t.list) { if (l) glDeleteLists(l, 1); l = 0; } t.have = false; }
    gFFJob.on = false;
}

struct FFJobX { };
// v0.22.5: CACHE DE CELULAS (spatial hash): cada celula do anel (chave = tier + indice GLOBAL da celula) guarda seus vertices em coordenadas relativas ao centro da celula,
// independentes da origem da janela. Ao andar uma celula, so as celulas novas da borda sao calculadas; se a janela troca no meio (job abortado) o trabalho feito nao se perde.
struct FFCell { std::vector<float> v[4]; };
std::unordered_map<uint64_t, FFCell> gFFCache[4];
unsigned gFFCacheGen = 0;
struct FFCellFlush {   // ao sair da iteracao (inclusive por "continue") copia o que a celula gerou para o cache, em coordenadas relativas
    FFJob& J; FFCell& C; float ox, oz; size_t base[4];
    FFCellFlush(FFJob& j, FFCell& c, float x, float z) : J(j), C(c), ox(x), oz(z) { for (int i = 0; i < 4; ++i) base[i] = J.v[i].size(); }
    ~FFCellFlush() {
        for (int s = 0; s < 4; ++s) {
            C.v[s].assign(J.v[s].begin() + std::ptrdiff_t(base[s]), J.v[s].end());
            for (size_t q = 0; q + 5 < C.v[s].size(); q += 6) { C.v[s][q] -= ox; C.v[s][q + 1] -= J.ryoff; C.v[s][q + 2] -= oz; }
        }
    }
};
void ffRun(FFJob& J) {
    const FFTier& T = gFF[J.tier];
    int budget = 1 << 30;
    const double sc = double(T.s);
    if (gFFCacheGen != J.gen) { for (auto& c : gFFCache) c.clear(); gFFCacheGen = J.gen; }
    auto& cache = gFFCache[J.tier];
    if (cache.size() > size_t(J.tier == 0 ? 2600 : 5200)) {   // despeja as celulas longe da camera (fora de 1,25 x raio)
        for (auto it = cache.begin(); it != cache.end();) {
            const long long ex = (long long)(int32_t(it->first >> 32)), ez = (long long)(int32_t(it->first & 0xFFFFFFFFu));
            const double dx = (double(ex) - double(J.ci)) * sc, dz = (double(ez) - double(J.cj)) * sc;
            if (dx * dx + dz * dz > double(T.r1) * double(T.r1) * 1.56) it = cache.erase(it); else ++it;
        }
    }
    while (J.dj <= J.N && !J.abort) {
        const long long cx = J.ci + J.di, cz = J.cj + J.dj;
        if (++J.di > J.N) { J.di = -J.N; ++J.dj; }
        const double ccx = (double(cx) + 0.5) * sc, ccz = (double(cz) + 0.5) * sc;
        const double ddx = ccx - (double(J.ci) + 0.5) * sc, ddz = ccz - (double(J.cj) + 0.5) * sc;
        const double dd = std::sqrt(ddx * ddx + ddz * ddz);
        if (dd < double(T.r0) || dd > double(T.r1)) continue;
        --budget;
        std::lock_guard<std::mutex> wl(gWorldMx);   // v0.22.5: thread propria; trava por celula (o troca de janela espera no maximo uma celula)
        if (J.rox != gOx || J.roz != gOz || gTGStart.empty()) { J.abort = true; break; }   // janela trocou: resultado seria incoerente
        const uint64_t ckey = (uint64_t(uint32_t(int32_t(cx))) << 32) | uint64_t(uint32_t(int32_t(cz)));
        const float cOffX = float(macro::wrapD(ccx - J.rox)), cOffZ = float(ccz - J.roz);
        {
            auto hit = cache.find(ckey);
            if (hit != cache.end()) {
                for (int s = 0; s < 4; ++s) {
                    const std::vector<float>& src = hit->second.v[s];
                    const size_t n0 = J.v[s].size();
                    J.v[s].insert(J.v[s].end(), src.begin(), src.end());
                    for (size_t q = n0; q + 5 < J.v[s].size(); q += 6) { J.v[s][q] += cOffX; J.v[s][q + 1] += J.ryoff; J.v[s][q + 2] += cOffZ; }
                }
                continue;
            }
        }
        FFCellFlush flushGuard(J, cache[ckey], cOffX, cOffZ);
        if (J.tier == 0) {   // v0.22.5: ARVORES INDIVIDUAIS identicas as da floresta jogavel (mesmo hash espacial por celula de 8 m): ao chegar perto nada muda de lugar/especie/tamanho
            budget -= 14;   // ~6 celulas de 48 m por quadro (36 sub-celulas cada)
            for (int sj = 0; sj < 6; ++sj)
                for (int si = 0; si < 6; ++si) {
                    const long long ex = cx * 6 + si, ez = cz * 6 + sj;
                    const double gcx = (double(ex) + 0.5) * 8.0, gcz = (double(ez) + 0.5) * 8.0;
                    if (gcz < 0.0 || gcz >= macro::kWorldH) continue;
                    const macro::Local L = macro::sample(gcx, gcz);
                    if (L.tree <= 0.001f) continue;
                    const float chH = terrainH(float(macro::wrapD(gcx - J.rox)), float(gcz - J.roz));
                    const float alt = chH - J.ryoff;
                    if (alt < 0.3f) continue;
                    const float patch = macro::fbmP(gcx, gcz, macro::kPPatch, 2, 31u);
                    float lam = L.tree * (0.30f + 1.1f * L.T) * gForestK * lerp(0.55f, 1.15f, patch) * (1.0f - smooth(240.0f, 340.0f, alt));
                    lam = std::fmin(lam, 2.2f);
                    if (lam <= 0.001f) continue;
                    CellRng u(macro::hash2(int32_t(((ex % 423625LL) + 423625LL) % 423625LL), int32_t(ez), 0x7EEu));
                    const int nT = int(lam + u.f());
                    for (int k = 0; k < nT; ++k) {
                        const double tx = (double(ex) + double(u.f())) * 8.0, tz = (double(ez) + double(u.f())) * 8.0;
                        const float rs = u.f(), rv = u.f(), rr = u.f(), rh = u.f(), rw = u.f(), rt = u.f();
                        (void)rr;
                        if (macro::infra(tx, tz).clear > 0.3f) continue;
                        const float px0 = float(macro::wrapD(tx - J.rox)), pz0 = float(tz - J.roz);
                        const float hh = terrainH(px0, pz0), alt2 = hh - J.ryoff;
                        if (alt2 < 0.4f || macro::wetBelow(tx, tz, alt2)) continue;
                        const float sn = macro::snowOf(L, alt2, tx, tz);
                        if (rw < 0.30f * smooth(0.10f, 0.90f, sn)) continue;
                        const float pc = std::fmin(1.0f, lerp(L.conif, 1.0f, 0.75f * smooth(0.05f, 0.55f, sn)) + 0.45f * smooth(120.0f, 260.0f, alt2));
                        const bool con = rs < pc;
                        const int32_t khx = int32_t(((ex % 423625LL) + 423625LL) % 423625LL), khz = int32_t(ez);
                        const uint8_t kind = pickKind(L, macro::hash2(khx, khz, 0x77u + uint32_t(k)) / 4294967296.0f);
                        if (kind == kKindDead) continue;   // tronco fino: some de longe
                        const TreeDims D = treeDims(kind, kind == kKindCypress ? true : (kind != kKindStd ? false : con), rh, macro::hash2(khx, khz, 0x51u + uint32_t(k)) / 4294967296.0f, L.hscale);
                        const int st = (kind == kKindCypress || (kind == kKindStd && con)) ? ((kind == kKindStd && rt < smooth(0.30f, 0.80f, sn)) ? 2 : 1) : 0;
                        const float H = D.H;
                        const float Wd = D.cardW;
                        const float u0 = rv < 0.5f ? 0.0f : 0.5f, u1 = u0 + 0.5f;
                        const float shade = impPack(0.85f + 0.25f * rt, tintCode(L));
                        for (int pl = 0; pl < 2; ++pl) {
                            const float a = rr * 3.14159265f + float(pl) * 1.5707963f;
                            const float ux = std::cos(a) * Wd * 0.5f, uz = std::sin(a) * Wd * 0.5f;
                            J.v[st].insert(J.v[st].end(), {px0 - ux, hh - 0.6f, pz0 - uz, u0, 0.0f, shade, px0 + ux, hh - 0.6f, pz0 + uz, u1, 0.0f, shade,
                                                           px0 + ux, hh + H, pz0 + uz, u1, 1.0f, shade, px0 - ux, hh + H, pz0 - uz, u0, 1.0f, shade});
                        }
                        {   // mancha de sombra (blob shadow): quad no chao, esticado no vertex shader conforme o sol; W e H codificados (x4) em um float
                            const float pk = float(int(std::fmin(255.0f, Wd * 4.0f)) + 256 * int(std::fmin(255.0f, H * 4.0f)));
                            J.v[3].insert(J.v[3].end(), {px0, hh, pz0, 0.0f, -1.0f, pk, px0, hh, pz0, 1.0f, -1.0f, pk, px0, hh, pz0, 1.0f, 1.0f, pk, px0, hh, pz0, 0.0f, 1.0f, pk});
                        }
                    }
                }
            continue;
        }
        const int hx = int(cx % 1000003LL), hz = int(cz);
        const float r1 = hashF(hx, hz, 11u), r2 = hashF(hx, hz, 12u), r3 = hashF(hx, hz, 13u), r4 = hashF(hx, hz, 14u), r5 = hashF(hx, hz, 15u), r6 = hashF(hx, hz, 16u);
        const double gx = ccx + double(r1 - 0.5f) * sc * 0.6, gz = ccz + double(r2 - 0.5f) * sc * 0.6;
        if (gz < 0.0 || gz >= macro::kWorldH) continue;
        if (J.tier <= 1 && macro::infra(gx, gz).clear > 0.3f) continue;   // estrada / cidade: sem arvores
        const macro::Local L = macro::sample(gx, gz);
        if (L.tree <= 0.001f) continue;
        const float lx = float(macro::wrapD(gx - J.rox)), lz = float(gz - J.roz);
        const float h = terrainH(lx, lz);
        const float alt = h - J.ryoff;
        if (alt < 0.6f) continue;
        { const macro::Water wq = macro::water(gx, gz); if (wq.fade >= 0.5f && ((wq.anyL && wq.lc > 0.35f) || (wq.anyR && wq.rd < wq.rhw + 12.0f))) continue; }   // v0.22.6: sem faixas de arvores sobre lagos e rios
        // mesma lei de densidade da floresta jogavel (generateForest): arvores esperadas por celula de 8 m -> por celula do anel
        const float patch = macro::fbmP(gx, gz, macro::kPPatch, 2, 31u);
        float lam = L.tree * (0.30f + 1.1f * L.T) * gForestK * lerp(0.55f, 1.15f, patch) * (1.0f - smooth(240.0f, 340.0f, alt));
        lam = std::fmin(lam, 2.2f);
        if (lam <= 0.002f) continue;
        const float N = lam * (T.s / 8.0f) * (T.s / 8.0f);
        const float sn = macro::snowOf(L, alt, gx, gz);
        const float pc = std::fmin(1.0f, lerp(L.conif, 1.0f, 0.75f * smooth(0.05f, 0.55f, sn)) + 0.45f * smooth(120.0f, 260.0f, alt));
        if (N < 12.0f) {   // bioma ralo (savana, estepe, caatinga...): arvores avulsas (um sprite cada), nao faixas
            const int nT = int(N + r3);
            for (int k = 0; k < nT; ++k) {
                const float a1 = hashF(hx, hz, 100u + uint32_t(k) * 7u), a2 = hashF(hx, hz, 101u + uint32_t(k) * 7u), a3 = hashF(hx, hz, 102u + uint32_t(k) * 7u), a4 = hashF(hx, hz, 103u + uint32_t(k) * 7u);
                const double tx = ccx + double(a1 - 0.5f) * sc, tz = ccz + double(a2 - 0.5f) * sc;
                if (J.tier <= 1 && macro::infra(tx, tz).clear > 0.3f) continue;
                const float px0 = float(macro::wrapD(tx - J.rox)), pz0 = float(tz - J.roz);
                const float hh = terrainH(px0, pz0);
                if (hh - J.ryoff < 0.6f) continue;
                const int st = a3 < pc ? (sn > 0.45f ? 2 : 1) : (sn > 0.55f ? 2 : 0);
                const float H = (9.0f + 9.0f * a4) * T.hk;
                const float Wd = H * (st == 0 ? 0.85f : 0.55f);
                const float u0 = a1 < 0.5f ? 0.0f : 0.5f, u1 = u0 + 0.5f;
                const float shade = impPack(0.80f + 0.30f * a2, tintCode(L));
                for (int pl = 0; pl < 2; ++pl) {
                    const float a = a4 * 3.14159265f + float(pl) * 1.5707963f;
                    const float ux = std::cos(a) * Wd * 0.5f, uz = std::sin(a) * Wd * 0.5f;
                    J.v[st].insert(J.v[st].end(), {px0 - ux, hh - 1.0f, pz0 - uz, u0, 0.0f, shade, px0 + ux, hh - 1.0f, pz0 + uz, u1, 0.0f, shade,
                                                   px0 + ux, hh + H, pz0 + uz, u1, 1.0f, shade, px0 - ux, hh + H, pz0 - uz, u0, 1.0f, shade});
                }
            }
            continue;
        }
        const float cov = std::fmin(1.0f, N * 35.0f / (T.s * T.s));   // cobertura de copas
        const int strip = r4 < pc ? (sn > 0.45f ? 2 : 1) : (sn > 0.55f ? 2 : 0);
        const float H = (13.0f + 10.0f * r5) * T.hk * (0.80f + 0.20f * std::fmin(1.0f, cov * 3.0f));
        const float W = T.s * std::fmin(0.98f, std::fmax(0.10f, cov * 1.5f));
        const float shade = impPack(0.80f + 0.30f * r6, tintCode(L));
        const float ang = r5 * 3.14159265f + r1 * 1.5f;
        for (int pl = 0; pl < 2; ++pl) {
            const float a = ang + float(pl) * (1.5707963f + 0.25f * (r2 - 0.5f));
            const float ux = std::cos(a), uz = std::sin(a);
            const int segs = T.s > 100.0f ? 2 : 1;
            const float u1 = std::fmax(1.0f, W / 36.0f);
            for (int sg = 0; sg < segs; ++sg) {
                float yb[2], px[2], pz[2];
                for (int e = 0; e < 2; ++e) {
                    const float f = (float(sg + e) / float(segs) - 0.5f) * W;
                    px[e] = lx + ux * f; pz[e] = lz + uz * f;
                    yb[e] = segs == 1 ? h : terrainH(px[e], pz[e]);
                }
                std::vector<float>& V = J.v[strip];
                const float v0 = u1 * float(sg) / float(segs), v1 = u1 * float(sg + 1) / float(segs);
                const float yB0 = yb[0] - 2.5f, yB1 = yb[1] - 2.5f;
                V.insert(V.end(), {px[0], yB0, pz[0], v0, 0.0f, shade, px[1], yB1, pz[1], v1, 0.0f, shade, px[1], yb[1] + H, pz[1], v1, 1.0f, shade, px[0], yb[0] + H, pz[0], v0, 1.0f, shade});
            }
        }
    }
}
std::thread gFFThread; std::mutex gFFMx; std::condition_variable gFFCv;
bool gFFQuit = false, gFFHasReq = false, gFFHasDone = false, gFFBusy = false;
FFJob gFFReq, gFFDone; unsigned gFFGen = 1;
void ffWorker() {
    for (;;) {
        FFJob J;
        {
            std::unique_lock<std::mutex> lk(gFFMx);
            gFFCv.wait(lk, [] { return gFFQuit || gFFHasReq; });
            if (gFFQuit) return;
            J = std::move(gFFReq); gFFHasReq = false;
        }
        const unsigned gen = J.gen;
        const Uint64 t0 = SDL_GetPerformanceCounter();
        ffRun(J);
        J.ms = 1000.0 * double(SDL_GetPerformanceCounter() - t0) / double(SDL_GetPerformanceFrequency());
        std::lock_guard<std::mutex> lk(gFFMx);
        (void)gen;
        gFFDone = std::move(J); gFFHasDone = true;
    }
}
void ffShutdown() {
    if (!gFFThread.joinable()) return;
    { std::lock_guard<std::mutex> lk(gFFMx); gFFQuit = true; }
    gFFCv.notify_all();
    gFFThread.join();
}

void ffUpdate(const Camera& cam) {
    if (gFFDirty) { ffReset(); gFFDirty = false; ++gFFGen; }
    if (gForestK <= 0.0f || gTGStart.empty()) return;
    if (!gFFThread.joinable()) gFFThread = std::thread(ffWorker);
    const Uint64 t0 = SDL_GetPerformanceCounter();
    const double fq = double(SDL_GetPerformanceFrequency());
    const double camGx = gOx + double(cam.pos[0]), camGz = gOz + double(cam.pos[2]);
    // 1) resultado pronto da thread: so sobe as listas (a geracao dos vertices ja foi feita fora da thread do GL)
    FFJob J;
    bool got = false;
    {
        std::lock_guard<std::mutex> lk(gFFMx);
        if (gFFHasDone) { J = std::move(gFFDone); gFFHasDone = false; gFFBusy = false; got = true; }
    }
    if (got && !J.abort && J.gen == gFFGen) {
        FFTier& W = gFF[J.tier];
        for (int st = 0; st < 4; ++st) {
            if (W.list[st]) glDeleteLists(W.list[st], 1);
            W.list[st] = 0;
            if (J.v[st].empty()) continue;
            W.list[st] = glGenLists(1);
            glNewList(W.list[st], GL_COMPILE);
            glBegin(GL_QUADS);
            const std::vector<float>& V = J.v[st];
            if (st == 3) {
                for (size_t i = 0; i + 5 < V.size(); i += 6) { const int pk = int(V[i + 5] + 0.5f); glColor3f(float(pk & 255) / 255.0f, float(pk >> 8) / 255.0f, 0.0f); glTexCoord2f(V[i + 3], V[i + 4]); glVertex3f(V[i], V[i + 1], V[i + 2]); }
            } else
            for (size_t i = 0; i + 5 < V.size(); i += 6) { impColor(V[i + 5]); glTexCoord2f(V[i + 3], V[i + 4]); glVertex3f(V[i], V[i + 1], V[i + 2]); }
            glEnd();
            glEndList();
        }
        W.ci = J.ci; W.cj = J.cj; W.rox = J.rox; W.roz = J.roz; W.ryoff = J.ryoff; W.have = true;
        size_t q = 0; for (int st = 0; st < 3; ++st) q += J.v[st].size() / 24;
        gFFquads = int(q);
        if (std::getenv("FL_PHASELOG")) std::printf("floresta distante: anel %d (%.0f m): %zu faixas, %.0f ms na thread\n", J.tier, double(W.s), q, J.ms);
    }
    // 2) pede o proximo anel cuja celula da camera mudou (o mais proximo primeiro)
    {
        std::lock_guard<std::mutex> lk(gFFMx);
        if (!gFFBusy) {
            for (int ti = 0; ti < 4; ++ti) {
                FFTier& T = gFF[ti];
                const long long ci = (long long)std::floor(camGx / double(T.s)), cj = (long long)std::floor(camGz / double(T.s));
                if (T.have && T.ci == ci && T.cj == cj) continue;
                FFJob R; R.on = true; R.tier = ti; R.ci = ci; R.cj = cj; R.gen = gFFGen;
                R.N = int(std::ceil(T.r1 / T.s)) + 1; R.di = -R.N; R.dj = -R.N;
                R.rox = gOx; R.roz = gOz; R.ryoff = gYoff;
                gFFReq = std::move(R); gFFHasReq = true; gFFBusy = true;
                gFFCv.notify_one();
                break;
            }
        }
    }
    gFFms = 1000.0 * double(SDL_GetPerformanceCounter() - t0) / fq;
}

void ffDraw(const Camera& cam, GLuint prog) {
    if (gForestK <= 0.0f || !gFFTex[0]) return;
    auto U = [&](const char* n) { return gx.GetUniformLocation(prog, n); };
    const GLint uOff = U("uOff"), uFade = U("uFade");
    for (const FFTier& T : gFF) {
        if (!T.have) continue;
        const float dx = float(macro::wrapD(T.rox - gOx)), dz = float(T.roz - gOz), dy = gYoff - T.ryoff;
        gx.Uniform3f(uOff, dx, dy, dz);   // o shader calcula neblina/dither com a posicao real (a lista guarda coordenadas relativas a origem antiga)
        gx.Uniform4f(uFade, T.fade[0], T.fade[1], T.fade[2], T.fade[3]);
        glPushMatrix();
        glTranslatef(dx, dy, dz);
        for (int st = 0; st < 3; ++st) {
            if (!T.list[st]) continue;
            glBindTexture(GL_TEXTURE_2D, gFFTex[st]);
            glCallList(T.list[st]);
        }
        glPopMatrix();
    }
    gx.Uniform3f(uOff, 0.0f, 0.0f, 0.0f);
    // v0.22.5: BLOB SHADOWS (decals): mancha escura plana no chao sob cada arvore individual distante, esticada no vertex shader conforme a altura do sol / sombra do lado oposto
    const FFTier& T0 = gFF[0];
    if (gProgBlob && gBlobK > 0.01f && T0.have && T0.list[3]) {
        gx.UseProgram(gProgBlob);
        auto B = [&](const char* n) { return gx.GetUniformLocation(gProgBlob, n); };
        const float dx = float(macro::wrapD(T0.rox - gOx)), dz = float(T0.roz - gOz), dy = gYoff - T0.ryoff;
        gx.Uniform3f(B("uSun"), gBlobSun[0], gBlobSun[1], gBlobSun[2]);
        gx.Uniform3f(B("uOff"), dx, dy, dz);
        gx.Uniform3f(B("uCamPos"), cam.pos[0], cam.pos[1], cam.pos[2]);
        gx.Uniform4f(B("uFadeB"), T0.fade[0], T0.fade[1], T0.fade[2], T0.fade[3]);
        gx.Uniform1f(B("uStrength"), gBlobK);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(-3.0f, -3.0f);
        glDisable(GL_TEXTURE_2D);
        glPushMatrix(); glTranslatef(dx, dy, dz); glCallList(T0.list[3]); glPopMatrix();
        glEnable(GL_TEXTURE_2D);
        glDisable(GL_POLYGON_OFFSET_FILL); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        gx.UseProgram(prog);
    }
}

void drawImpostors(const Env& env, const Camera& cam, bool vol) {
    if (!gProgImp || !gImpTex || gTGStart.empty()) return;
    impostorsUpdate(cam, env.viewDist);
    gx.UseProgram(gProgImp);
    auto U = [](const char* n) { return gx.GetUniformLocation(gProgImp, n); };
    gx.Uniform3f(U("uCamPos"), cam.pos[0], cam.pos[1], cam.pos[2]);
    gx.Uniform3f(U("uSunDir"), env.sunDir[0], env.sunDir[1], env.sunDir[2]);
    gx.Uniform3f(U("uMoonDir"), env.moonDir[0], env.moonDir[1], env.moonDir[2]);
    gx.Uniform3f(U("uSunCol"), env.sun[0], env.sun[1], env.sun[2]);
    gx.Uniform3f(U("uMoonCol"), env.moon[0], env.moon[1], env.moon[2]);
    gx.Uniform3f(U("uAmbSky"), env.ambient[0], env.ambient[1], env.ambient[2]);
    gx.Uniform3f(U("uFogCol"), env.sky[0], env.sky[1], env.sky[2]);
    gx.Uniform4f(U("uFog"), env.fogK, env.fogB, env.hazeK, env.hazeB);
    gx.Uniform3f(U("uRay"), kRayleigh[0], kRayleigh[1], kRayleigh[2]);
    gx.Uniform1f(U("uBaseH"), gFogBaseH);
    gx.Uniform1f(U("uVolOn"), vol ? 1.0f : 0.0f);
    gx.Uniform3f(U("uOff"), 0.0f, 0.0f, 0.0f);
    gx.Uniform4f(U("uFade"), env.viewDist - 16.0f, env.viewDist, kImpFar - 25.0f, kImpFar);
    gx.ActiveTexture(kTex0 + 0);
    glBindTexture(GL_TEXTURE_2D, gImpTex);
    glEnable(GL_TEXTURE_2D);
    const GLboolean cullWas = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_CULL_FACE);
    const float vd = env.viewDist - 16.0f, vd2 = vd * vd, far2 = kImpFar * kImpFar;   // v0.22.5: impostores entram 16 m antes de viewDist (cross-fade por dither)
    int nl = 0, ni = 0;
    const GLint uOffI = U("uOff");
    for (int i = 0; i < kTGN * kTGN; ++i) {
        if (gImpState[i] != 2) continue;
        const int cx = i % kTGN, cz = i / kTGN;
        const float x0 = -kWorldHalf + float(cx) * kTGCell, z0 = -kWorldHalf + float(cz) * kTGCell;
        const float nx = std::fmax(x0 - cam.pos[0], std::fmax(0.0f, cam.pos[0] - (x0 + kTGCell))), nzz = std::fmax(z0 - cam.pos[2], std::fmax(0.0f, cam.pos[2] - (z0 + kTGCell)));
        const float near2 = nx * nx + nzz * nzz;
        if (near2 >= far2) continue;
        const float lo[3] = {x0 - 3.0f, -60.0f, z0 - 3.0f}, hi[3] = {x0 + kTGCell + 3.0f, 160.0f, z0 + kTGCell + 3.0f};
        if (!frustumBox(lo, hi)) continue;
        if (near2 >= vd2) {
            const float ox = float(macro::wrapD(gImpO[i][0] - gOx)), oz = float(gImpO[i][1] - gOz), oy = float(double(gYoff) - gImpO[i][2]);
            if (ox != 0.0f || oz != 0.0f || oy != 0.0f) {
                gx.Uniform3f(uOffI, ox, oy, oz);
                glPushMatrix(); glTranslatef(ox, oy, oz); glCallList(gImpList[i]); glPopMatrix();
                gx.Uniform3f(uOffI, 0.0f, 0.0f, 0.0f);
            } else glCallList(gImpList[i]);
            ++nl; continue;
        }
        // celula que cruza o limite das arvores reais: so as arvores alem de viewDist (modo imediato; poucas celulas)
        std::vector<float> v;
        const int tcI = cellTintCode(i);
        for (int k = gTGStart[size_t(i)]; k < gTGStart[size_t(i) + 1]; ++k) {
            const Tree& t = gTrees[size_t(gTGIdx[size_t(k)])];
            const float dx = t.x - cam.pos[0], dz = t.z - cam.pos[2];
            if (dx * dx + dz * dz > vd2 && dx * dx + dz * dz < far2) impostorTree(t, v, tcI);
        }
        if (v.empty()) continue;
        glBegin(GL_QUADS);
        for (size_t q = 0; q + 5 < v.size(); q += 6) { impColor(v[q + 5]); glTexCoord2f(v[q + 3], v[q + 4]); glVertex3f(v[q], v[q + 1], v[q + 2]); }
        glEnd();
        ++ni;
    }
    gImpDrawnList = nl; gImpDrawnImm = ni;
    ffUpdate(cam);
    {   // forca da sombra: luz dominante (sol/lua), reduzida por nuvens/chuva
        const float lumS = 0.30f * env.sun[0] + 0.59f * env.sun[1] + 0.11f * env.sun[2];
        gBlobK = std::fmin(0.45f, lumS * 0.65f) * (1.0f - 0.8f * smooth(0.55f, 1.0f, gWx.cover));
        for (int q = 0; q < 3; ++q) gBlobSun[q] = env.sunDir[q];
    }
    ffDraw(cam, gProgImp);   // v0.22.5: floresta distante (manchas de copas)
    if (cullWas) glEnable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_2D);
    gx.ActiveTexture(kTex0 + 0);
    glBindTexture(GL_TEXTURE_2D, gLmTex);
    gx.UseProgram(0);
}

// --- cena, caminho PBR (niveis Medio e Alto)
void renderSceneShader(const Env& env, const Camera& cam, float yaw, float pitch, bool vol) {
    collectVisible(env, cam, gVisible);
    renderTorchShadow(env, cam);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glLoadIdentity();
    glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
    glTranslatef(-cam.pos[0], -cam.pos[1], -cam.pos[2]);

    drawImpostors(env, cam, vol);   // v0.22.2: arvores distantes (alem de viewDist) como impostors, em streaming por grade

    gx.UseProgram(gProg);
    gx.ActiveTexture(kTex0 + 1); glBindTexture(GL_TEXTURE_2D, gCeilTex[0]);
    gx.ActiveTexture(kTex0 + 2); glBindTexture(GL_TEXTURE_2D, gCeilTex[1]);
    gx.ActiveTexture(kTex0 + 0); glBindTexture(GL_TEXTURE_2D, gLmTex);

    const float m[9] = {cam.right[0], cam.right[1], cam.right[2],
                        cam.up[0],    cam.up[1],    cam.up[2],
                        cam.back[0],  cam.back[1],  cam.back[2]};
    gx.UniformMatrix3fv(gU.worldFromEye, 1, 0, m);
    gx.Uniform3f(gU.camPos, cam.pos[0], cam.pos[1], cam.pos[2]);
    gx.Uniform3f(gU.sunDir, env.sunDir[0], env.sunDir[1], env.sunDir[2]);
    gx.Uniform3f(gU.moonDir, env.moonDir[0], env.moonDir[1], env.moonDir[2]);
    gx.Uniform3f(gU.sunCol, env.sun[0], env.sun[1], env.sun[2]);
    gx.Uniform3f(gU.moonCol, env.moon[0], env.moon[1], env.moon[2]);
    gx.Uniform3f(gU.ambSky, env.ambient[0], env.ambient[1], env.ambient[2]);
    gx.Uniform3f(gU.ambGround, env.ambient[0] * 0.45f, env.ambient[1] * 0.55f, env.ambient[2] * 0.40f);
    gx.Uniform3f(gU.fogCol, env.sky[0], env.sky[1], env.sky[2]);
    gx.Uniform4f(gU.fog, env.fogK, env.fogB, env.hazeK, env.hazeB);
    gx.Uniform3f(gU.ray, kRayleigh[0], kRayleigh[1], kRayleigh[2]);
    gx.Uniform1f(gU.baseH, gFogBaseH);
    gx.Uniform1f(gU.volOn, vol ? 1.0f : 0.0f);
    gx.Uniform1f(gU.terrSh, 1.0f);
    gx.Uniform3f(gU.flashPos, gFlashWorld[0], gFlashWorld[1], gFlashWorld[2]);
    gx.Uniform3f(gU.flashDir, cam.fwd[0], cam.fwd[1], cam.fwd[2]);
    gx.Uniform3f(gU.flashCol, env.flash[0], env.flash[1], env.flash[2]);
    gx.ActiveTexture(kTex0 + 5); glBindTexture(GL_TEXTURE_2D, gSh.tex); gx.ActiveTexture(kTex0 + 0);
    setShadowUniforms(false);
    {   // luzes pontuais extras: os 3 braseiros mais proximos (ate 28 m), com tremulacao
        const float tk = float(SDL_GetTicks()) * 0.001f;
        float bestD[3] = {784.0f, 784.0f, 784.0f}; int bi[3] = {-1, -1, -1};
        for (int i = 0; i < int(gTorches.size()); ++i) {
            const float dx = gTorches[size_t(i)].x - cam.pos[0], dy = gTorches[size_t(i)].y - cam.pos[1], dz = gTorches[size_t(i)].z - cam.pos[2], d2 = dx * dx + dy * dy + dz * dz;
            for (int s = 0; s < 3; ++s) if (d2 < bestD[s]) { for (int q = 2; q > s; --q) { bestD[q] = bestD[q - 1]; bi[q] = bi[q - 1]; } bestD[s] = d2; bi[s] = i; break; }
        }
        for (int s = 0; s < 3; ++s) {
            bi[s] = -1;   // v0.22.0: luzes dos braseiros da caverna NAO iluminam o mundo externo (ficam so na caverna, luz assada)
            if (bi[s] < 0) { gx.Uniform3f(gU2.pc[s], 0.0f, 0.0f, 0.0f); gx.Uniform3f(gU2.pl[s], 0.0f, 0.0f, 0.0f); continue; }
            const TorchPick& tp = gTorches[size_t(bi[s])];
            const float fl = 0.90f + 0.06f * std::sin(tk * 9.0f + tp.x) + 0.04f * std::sin(tk * 23.0f + tp.z);
            gx.Uniform3f(gU2.pl[s], tp.x, tp.y + 1.2f, tp.z);
            gx.Uniform3f(gU2.pc[s], 1.00f * fl, 0.52f * fl, 0.20f * fl);
        }
    }
    gx.Uniform1f(gU.bounce, env.bounceLevel);
    gx.Uniform1f(gU.time, gTex.liquidTime());

    gx.Uniform2f(gU.dith, 1.0e9f, 2.0e9f);   // sem dither (so as arvores reais)
    gx.Uniform1f(gU.wet, gWx.wet);

    // chao
    gx.Uniform2f(gU.mat, 0.95f, 0.0f);
    gx.Uniform1f(gU.ground, 1.0f);
    drawGround(true);

    // montanhas distantes (clipmap de 6 aneis, ate ~5 km)
    gx.Uniform1f(gU.ground, 2.0f);
    drawFarMesh(true);

    // troncos e copas (agrupados por material para trocar o minimo de estado)
    gx.Uniform1f(gU.ground, 0.0f);
    gx.Uniform2f(gU.mat, 0.85f, 0.0f);
    barkColor();
    useTex(gTexOn ? gTex.resolve(gTexBark, 0) : -1, true);
    gx.Uniform2f(gU.dith, env.viewDist - 16.0f, env.viewDist);   // v0.22.5: arvores reais somem por dither entre viewDist-16 e viewDist
    for (int i : gVisible) drawTrunk(gTrees[i]);
    drawMouth(true);
    gx.Uniform2f(gU.mat, 0.60f, 0.0f);
    drawCrowns(true, cam);
    gx.Uniform2f(gU.dith, 1.0e9f, 2.0e9f);
    drawShrubs(env, cam, true);
    drawGrass(env, cam, true);
    useTex(-1, true);
    gTexGL.end();
    drawFigures(env, cam, true);
    gx.UseProgram(0);
    drawWater(env, cam);   // v0.22.3: mar/lagos (sem escrever profundidade)
    drawPrecip(env, cam);  // v0.22.5: chuva / neve (particulas na GPU, camera-relativas)
}

// Pass volumetrico: copia a profundidade, marcha os raios em meia resolucao (FBO), mistura com o
// quadro anterior (reprojecao temporal) e soma o resultado ao quadro por cima da cena.
Camera gPrevCam{};
float  gFrameNo = 0.0f;

void drawFullscreenQuad() {
    glBegin(GL_QUADS);
    glVertex2f(-1.0f, -1.0f); glVertex2f(1.0f, -1.0f); glVertex2f(1.0f, 1.0f); glVertex2f(-1.0f, 1.0f);
    glEnd();
}

void renderVolumetric(const Env& env, const Camera& cam, int w, int h) {
    ensureVolBuffers(w, h);
    constexpr GLenum kFB = 0x8D40, kColor0 = 0x8CE0, kComplete = 0x8CD5;

    // 1) profundidade do quadro -> textura (copia na GPU). v0.22.5-android: com a cena em FBO, usa a textura de profundidade dela
    gx.ActiveTexture(kTex0 + 3);
    if (sceneDepthOn()) glBindTexture(GL_TEXTURE_2D, gScene.depth);
    else {
        glBindTexture(GL_TEXTURE_2D, gVol.depth);
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, w, h);
    }
    gx.ActiveTexture(kTex0 + 1); glBindTexture(GL_TEXTURE_2D, gCeilTex[0]);
    gx.ActiveTexture(kTex0 + 2); glBindTexture(GL_TEXTURE_2D, gCeilTex[1]);
    gx.ActiveTexture(kTex0 + 4); glBindTexture(GL_TEXTURE_2D, gVol.tex[1 - gVol.cur]);   // historico
    gx.ActiveTexture(kTex0 + 0); glBindTexture(GL_TEXTURE_2D, gLmTex);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_BLEND);

    // 2) ray-march em meia resolucao
    gx.BindFramebuffer(kFB, gVol.fbo);
    gx.FramebufferTexture2D(kFB, kColor0, GL_TEXTURE_2D, gVol.tex[gVol.cur], 0);
    if (gx.CheckFramebufferStatus(kFB) != kComplete) {   // sem FBO utilizavel: desliga o recurso
        gx.BindFramebuffer(kFB, gMainFbo);
        gVolOK = false;
        glEnable(GL_DEPTH_TEST);
        return;
    }
    glViewport(0, 0, gVol.hw, gVol.hh);
    gx.UseProgram(gProgVol);
    auto U = [](const char* n) { return gx.GetUniformLocation(gProgVol, n); };
    gx.Uniform3f(U("uCam"), cam.pos[0], cam.pos[1], cam.pos[2]);
    gx.Uniform3f(U("uFwd"), cam.fwd[0], cam.fwd[1], cam.fwd[2]);
    gx.Uniform3f(U("uRight"), cam.right[0], cam.right[1], cam.right[2]);
    gx.Uniform3f(U("uUp"), cam.up[0], cam.up[1], cam.up[2]);
    gx.Uniform2f(U("uTan"), gTanX, gTanY);
    gx.Uniform2f(U("uInvRes"), 1.0f / float(gVol.hw), 1.0f / float(gVol.hh));
    gx.Uniform2f(U("uZ"), kZNear, kZFar);
    gx.Uniform4f(U("uFog"), env.fogK, env.fogB, env.hazeK, env.hazeB);
    gx.Uniform1f(U("uBaseH"), gFogBaseH);
    gx.Uniform3f(U("uSunDir"), env.sunDir[0], env.sunDir[1], env.sunDir[2]);
    gx.Uniform3f(U("uMoonDir"), env.moonDir[0], env.moonDir[1], env.moonDir[2]);
    gx.Uniform3f(U("uSunCol"), env.sun[0], env.sun[1], env.sun[2]);
    gx.Uniform3f(U("uMoonCol"), env.moon[0], env.moon[1], env.moon[2]);
    gx.Uniform3f(U("uDomDir"), env.domDir[0], env.domDir[1], env.domDir[2]);
    gx.Uniform1f(U("uDomMoon"), env.domMoon);
    gx.Uniform1f(U("uFrame"), gFrameNo);
    gx.Uniform1f(U("uHistOn"), gVol.histValid ? 1.0f : 0.0f);
    gx.Uniform1f(U("uMaxD"), 4500.0f);
    {   // v0.22.2: nuvens e neblina em manchas
        const float tsec = float(SDL_GetTicks()) * 0.001f;
        gx.ActiveTexture(kTex0 + 6); glBindTexture(GL_TEXTURE_2D, gNoiseTex); gx.ActiveTexture(kTex0 + 0);
        gx.Uniform1f(U("uTime"), tsec);
        gx.Uniform3f(U("uCloudAmb"), env.ambient[0] * 1.5f + env.sky[0] * 0.25f, env.ambient[1] * 1.5f + env.sky[1] * 0.25f, env.ambient[2] * 1.5f + env.sky[2] * 0.25f);
        gx.Uniform1f(U("uCloudCover"), gCloudCover);
        gx.Uniform3f(U("uLightn"), 0.55f * gWx.flash, 0.62f * gWx.flash, 0.95f * gWx.flash);
        if (gNoise3Tex) { gx.ActiveTexture(kTex0 + 7); glBindTexture(0x806F, gNoise3Tex); gx.ActiveTexture(kTex0 + 0); }
        gx.Uniform1f(U("uCloudSteps"), gNoise3Tex ? gCloudSteps : 0.0f);
    }
    gx.ActiveTexture(kTex0 + 5); glBindTexture(GL_TEXTURE_2D, gSh.tex);
    setShadowUniforms(true);
    {   // luz volumetrica da tocha (mesma cor/tremulacao da luz difusa)
        const bool on = env.flashLevel > 0.03f && !gInCave;
        gx.Uniform1f(U("uTOn"), on ? 1.0f : 0.0f);
        gx.Uniform3f(U("uTPos"), gFlashWorld[0], gFlashWorld[1], gFlashWorld[2]);
        gx.Uniform3f(U("uTCol"), env.flash[0], env.flash[1], env.flash[2]);
    }
    gx.Uniform3f(U("uPCam"), gPrevCam.pos[0], gPrevCam.pos[1], gPrevCam.pos[2]);
    gx.Uniform3f(U("uPFwd"), gPrevCam.fwd[0], gPrevCam.fwd[1], gPrevCam.fwd[2]);
    gx.Uniform3f(U("uPRight"), gPrevCam.right[0], gPrevCam.right[1], gPrevCam.right[2]);
    gx.Uniform3f(U("uPUp"), gPrevCam.up[0], gPrevCam.up[1], gPrevCam.up[2]);
    drawFullscreenQuad();
    gx.BindFramebuffer(kFB, gMainFbo);
    glViewport(0, 0, w, h);

    // 3) soma ao quadro (bilinear sobe de meia para resolucao cheia)
    gx.ActiveTexture(kTex0 + 4);
    glBindTexture(GL_TEXTURE_2D, gVol.tex[gVol.cur]);
    gx.UseProgram(gProgComp);
    gx.Uniform2f(gx.GetUniformLocation(gProgComp, "uInvRes"), 1.0f / float(w), 1.0f / float(h));
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);   // v0.22.2: nuvens cobrem o ceu (alfa); a nevoa (alfa 0) continua somando
    drawFullscreenQuad();
    glDisable(GL_BLEND);
    gx.UseProgram(0);
    gx.ActiveTexture(kTex0 + 0);
    glEnable(GL_DEPTH_TEST);

    gPrevCam = cam;
    gVol.cur = 1 - gVol.cur;
    gVol.histValid = true;
    gFrameNo += 1.0f;
}

// v0.22.2: sombras de contato no espaco da tela (nivel Alto, tocha acesa)
void renderContactShadows(const Env& env, const Camera& cam, int w, int h) {
    if (!gProgSss || env.flashLevel < 0.05f) return;
    ensureVolBuffers(w, h);
    gx.ActiveTexture(kTex0 + 3);
    const bool sceneDepth = sceneDepthOn();   // v0.22.5-android
    if (sceneDepth) {
        gx.FramebufferTexture2D(0x8D40, 0x8D00 /*DEPTH_ATTACHMENT*/, GL_TEXTURE_2D, 0, 0);
        glBindTexture(GL_TEXTURE_2D, gScene.depth);
    } else {
        glBindTexture(GL_TEXTURE_2D, gVol.depth);
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, w, h);
    }
    const float rel[3] = {gFlashWorld[0] - cam.pos[0], gFlashWorld[1] - cam.pos[1], gFlashWorld[2] - cam.pos[2]};
    const float te[3] = {rel[0] * cam.right[0] + rel[1] * cam.right[1] + rel[2] * cam.right[2],
                         rel[0] * cam.up[0] + rel[1] * cam.up[1] + rel[2] * cam.up[2],
                         -(rel[0] * cam.fwd[0] + rel[1] * cam.fwd[1] + rel[2] * cam.fwd[2])};
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D);
    gx.UseProgram(gProgSss);
    auto U = [](const char* n) { return gx.GetUniformLocation(gProgSss, n); };
    gx.Uniform2f(U("uInvRes"), 1.0f / float(w), 1.0f / float(h));
    gx.Uniform2f(U("uTan"), gTanX, gTanY);
    gx.Uniform2f(U("uZ"), kZNear, kZFar);
    gx.Uniform3f(U("uTE"), te[0], te[1], te[2]);
    gx.Uniform1f(U("uStr"), 0.55f * std::fmin(1.0f, env.flashLevel));
    glEnable(GL_BLEND);
    glBlendFunc(GL_ZERO, GL_SRC_COLOR);
    drawFullscreenQuad();
    glDisable(GL_BLEND);
    gx.UseProgram(0);
    gx.ActiveTexture(kTex0 + 3); glBindTexture(GL_TEXTURE_2D, 0);
    if (sceneDepth) gx.FramebufferTexture2D(0x8D40, 0x8D00, GL_TEXTURE_2D, gScene.depth, 0);
    gx.ActiveTexture(kTex0 + 0);
    glEnable(GL_DEPTH_TEST);
}

// v0.22.5-android: cena em FBO (veja gScene). sceneBegin devolve false se a cena vai direto para a janela.
bool sceneBegin(int W, int H, int& rw, int& rh) {
    rw = W; rh = H;
    if (!gScene.enabled || gScene.failed || !gx.BindFramebuffer || !gx.GenFramebuffers) return false;
    const int sw = std::max(64, int(float(W) * gScene.scale + 0.5f)), sh = std::max(64, int(float(H) * gScene.scale + 0.5f));
    if (!gScene.fbo || sw != gScene.w || sh != gScene.h) {
        if (!gScene.fbo) { gx.GenFramebuffers(1, &gScene.fbo); glGenTextures(1, &gScene.color); glGenTextures(1, &gScene.depth); }
        gScene.w = sw; gScene.h = sh;
        auto setup = [](GLuint t, GLint filter) {
            glBindTexture(GL_TEXTURE_2D, t);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
        };
        gx.ActiveTexture(kTex0);
        setup(gScene.color, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, sw, sh, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        setup(gScene.depth, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, sw, sh, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
        glBindTexture(GL_TEXTURE_2D, 0);
        gx.BindFramebuffer(0x8D40, gScene.fbo);
        gx.FramebufferTexture2D(0x8D40, 0x8CE0 /*COLOR0*/, GL_TEXTURE_2D, gScene.color, 0);
        gx.FramebufferTexture2D(0x8D40, 0x8D00 /*DEPTH*/, GL_TEXTURE_2D, gScene.depth, 0);
        const bool ok = gx.CheckFramebufferStatus(0x8D40) == 0x8CD5;
        gx.BindFramebuffer(0x8D40, 0);
        if (!ok) {
            // sem textura de profundidade no FBO: cena direto na janela e SEM os passes que copiavam a profundidade (eram o gargalo)
            gScene.failed = true;
            gVolOK = false;
            std::fprintf(stderr, "cena em FBO indisponivel (%dx%d): luz volumetrica e sombras de contato desligadas\n", sw, sh);
            return false;
        }
        std::printf("cena em FBO: %dx%d (%.0f%% de %dx%d)\n", sw, sh, double(gScene.scale) * 100.0, W, H);
    }
    gx.BindFramebuffer(0x8D40, gScene.fbo);
    gMainFbo = gScene.fbo;
    glViewport(0, 0, sw, sh);
    rw = sw; rh = sh;
    return true;
}

// Estica a cena para a janela (bilinear). Depois disso HUD e menus desenham por cima, em resolucao cheia.
void sceneEnd(int W, int H) {
    if (!gMainFbo) return;
    gMainFbo = 0;
    gx.BindFramebuffer(0x8D40, 0);
    glViewport(0, 0, W, H);
    gx.UseProgram(0);
    for (int u = 3; u >= 1; --u) { gx.ActiveTexture(kTex0 + u); glDisable(GL_TEXTURE_2D); }
    gx.ActiveTexture(kTex0);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, 1.0, 0.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(GL_ALPHA_TEST);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, gScene.color);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 0.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, 0.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, 1.0f);
    glEnd();
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
}

// Escala da cena (F2 / botao RES): salva em <pasta do save>/res3d.txt
constexpr float kSceneScales[] = {0.5f, 0.6f, 0.7f, 0.85f, 1.0f};
std::string deltaPath();
void sceneScaleSave() {
    if (FILE* f = std::fopen((deltaPath() + "/res3d.txt").c_str(), "w")) { std::fprintf(f, "%.2f\n", double(gScene.scale)); std::fclose(f); }
}
void sceneScaleInit(int W, int H) {
    float s = 0.0f;
    if (FILE* f = std::fopen((deltaPath() + "/res3d.txt").c_str(), "r")) { if (std::fscanf(f, "%f", &s) != 1) s = 0.0f; std::fclose(f); }
    if (s < 0.3f || s > 1.0f) {   // padrao: o lado menor da cena fica perto de 720 px
        const float want = 720.0f / float(std::max(1, std::min(W, H)));
        s = kSceneScales[0];
        for (float k : kSceneScales) if (k <= want + 0.01f) s = k;
    }
    gScene.scale = s;
}

// Quadro: floresta + caverna no mesmo mundo. Decisao por frustum culling:
//  * a coluna de ceu da vala (caixa sobre o buraco) esta na tela? so entao a floresta/ceu sao desenhados quando a camera esta
//    DENTRO da caverna (dentro dela, de costas para a saida, nada da floresta vai para a GPU);
//  * a caverna e desenhada quando a camera esta dentro dela ou quando a vala aparece na tela (olhando para dentro do buraco).
void renderFrame(const Env& env, const Camera& cam, float yaw, float pitch, int tier, int w, int h) {
    setFrustum(cam);
    bool surface = true, cavePass = false;
    if (gSite.on) {
        const float lo[3] = {gSite.hx0 - 1.0f, gSite.oy - 1.0f, gSite.hz0 - 1.0f}, hi[3] = {gSite.hx1 + 1.0f, gSite.padY + 80.0f, gSite.hz1 + 1.0f};
        const float cx = 0.5f * (gSite.hx0 + gSite.hx1) - cam.pos[0], cz = 0.5f * (gSite.hz0 + gSite.hz1) - cam.pos[2];
        const bool skyVis = cx * cx + cz * cz < 90.0f * 90.0f && frustumBox(lo, hi);   // vala a vista e perto
        surface = !gInCave || skyVis;
        cavePass = gInCave || skyVis;
    }
    if (surface) {
        glClearColor(env.sky[0], env.sky[1], env.sky[2], 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
    const bool vol = surface && tier >= kTierHigh && gVolOK;
    const float skyGlow = tier > kTierLow ? (vol ? 0.65f : 1.0f) : 0.0f;
    if (surface) {
        drawSky(env, yaw, pitch, skyGlow);
        if (tier > kTierLow && gShaderOK) renderSceneShader(env, cam, yaw, pitch, vol);
        else                              renderSceneFixed(env, cam, yaw, pitch);
    } else {
        gCullTrees = gCullTotal = gCullGround = 0;
    }
    gSh.on = false;
    if (cavePass && gInCave && tier > kTierLow && gProgCaveSh) { setFrustum(cam); renderTorchShadow(env, cam); }   // v0.22.2: mapa de sombras da tocha na caverna
    if (cavePass) renderCavePass(env, cam, yaw, pitch, !surface);
    else          { gCaveDrawn = gCaveCulled = 0; }
    drawWorldItems(env, cam, yaw, pitch);
    if (tier >= kTierHigh && gVolOK && gProgSss) renderContactShadows(env, cam, w, h);   // v0.22.2
    if (vol) renderVolumetric(env, cam, w, h);
    else     gVol.histValid = false;
    drawHeldTorch(env, cam, yaw, pitch);
}

// ------------------------------------------------------------- janela / UI
void toggleFullscreen(SDL_Window* win) {
    bool fs = (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    SDL_SetWindowFullscreen(win, fs ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

// ---------------------------------------------------------------- menus
// Fonte 5x7 embutida (so os caracteres usados), desenhada com quads. Sem assets.
inline void rect(float x0, float y0, float x1, float y1) {
    glVertex2f(x0, y0); glVertex2f(x1, y0); glVertex2f(x1, y1); glVertex2f(x0, y1);
}

float textWidth(const char* s, float px) { return uifont::width(s, px); }

// Emite o texto (fonte Inter, ui_font.h); chamar dentro de glBegin(GL_QUADS): os glifos sao desenhados no glEnd seguinte.
void emitText(float x, float y, const char* s, float px) { uifont::emit(x, y, s, px); }

enum Screen { kScrTitle, kScrWorld, kScrPlay, kScrChar };
constexpr int kMaxMenu = 11;

// Layout proporcional a janela (mesmo calculo para desenhar e para o clique do mouse).
struct MenuLayout { float px, y0, step; };
MenuLayout menuLayout(float w, float h, int n = 0) {
    const float px = std::min(h / 130.0f, w / 150.0f);
    if (n > 6) { const float p2 = std::fmin(px, 0.79f * h / (10.4f * float(n) + 13.0f)); return {p2, h * 0.17f, 10.4f * p2}; }   // v0.22.5: menu de mods (lista mais longa): encolhe para caber na tela
    return {px, h * 0.30f, 12.0f * px};
}

int menuHit(float mx, float my, float w, float h, int n) {
    const MenuLayout L = menuLayout(w, h, n);
    if (mx < w * 0.15f || mx > w * 0.85f) return -1;
    for (int i = 0; i < n; ++i) {
        const float top = L.y0 + float(i) * L.step - 2.0f * L.px;
        if (my >= top && my < top + L.step) return i;
    }
    return -1;
}

// v0.21.9: tema "Dark Mode / Brutalismo Digital Suave": superficies planas e escuras, bordas finas, sombra dura em camadas (suave), acento verde-salvia.
// Hover/selecao = Elevation Overlay: a superficie ganha um veu claro (~8%), a borda vira acento, aparece a barra lateral e a sombra cresce.
// A elevacao anima (mola simples) com o relogio, sem estado no chamador. Todas as funcoes ui* devem ser chamadas dentro de glBegin(GL_QUADS).
constexpr float kAccent[3] = {0.58f, 0.78f, 0.64f};
inline float uiUnit(float h) { return std::fmax(1.0f, std::floor(h / 360.0f)); }
float uiElev(int slot, bool on) {   // 0..1 suavizado por item
    static float el[16] = {0}; static Uint32 last = 0;
    const Uint32 now = SDL_GetTicks();
    if (slot == 0 || last == 0) { /* um quadro por desenho de menu: o primeiro item avanca o relogio */ }
    static float dt = 0.016f;
    if (slot == 0) { dt = last ? std::fmin(0.1f, float(now - last) * 0.001f) : 0.016f; last = now; }
    float& e = el[slot & 15];
    e += ((on ? 1.0f : 0.0f) - e) * std::fmin(1.0f, dt * 14.0f);
    return e;
}
void uiBg(float w, float h, bool overlay) {
    if (overlay) { glColor4f(0.02f, 0.02f, 0.03f, 0.74f); rect(0, 0, w, h); return; }
    glColor4f(0.040f, 0.043f, 0.050f, 1.0f); glVertex2f(0, 0); glVertex2f(w, 0);
    glColor4f(0.078f, 0.082f, 0.094f, 1.0f); glVertex2f(w, h); glVertex2f(0, h);
    const float u = uiUnit(h), g = 48.0f * u;   // grade tecnica, quase invisivel
    glColor4f(1.0f, 1.0f, 1.0f, 0.028f);
    for (float x = g; x < w; x += g) rect(x, 0, x + u, h);
    for (float y = g; y < h; y += g) rect(0, y, w, y + u);
}
void uiCard(float x0, float y0, float x1, float y1, float el, float u, float fill = 0.092f) {
    for (int i = 3; i >= 1; --i) {   // sombra em camadas (cresce com a elevacao)
        const float o = (1.2f + 3.4f * el) * u * float(i) * 0.6f;
        glColor4f(0.0f, 0.0f, 0.0f, 0.15f);
        rect(x0 + o, y0 + o, x1 + o, y1 + o);
    }
    const float c = fill + el * 0.085f;   // veu de elevacao
    glColor4f(c, c + 0.003f, c + 0.012f, 1.0f); rect(x0, y0, x1, y1);
    const float bc = 0.20f + el * 0.0f;
    glColor4f(bc + (kAccent[0] - bc) * el, bc + (kAccent[1] - bc) * el, bc + 0.015f + (kAccent[2] - bc - 0.015f) * el, 1.0f);
    const float t = u;
    rect(x0, y0, x1, y0 + t); rect(x0, y1 - t, x1, y1); rect(x0, y0, x0 + t, y1); rect(x1 - t, y0, x1, y1);
    if (el > 0.02f) { glColor4f(kAccent[0], kAccent[1], kAccent[2], std::fmin(1.0f, el * 1.3f)); rect(x0, y0, x0 + 4.0f * u * el + t, y1); }
}

void drawMenu(int w, int h, const char* title, int n, int sel, const char (*labels)[40], const char* hint, bool overlay = false) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const MenuLayout L = menuLayout(float(w), float(h), n);
    const float fw = float(w), fh = float(h), u = uiUnit(fh);
    glBegin(GL_QUADS);
    uiBg(fw, fh, overlay);
    // painel central
    const float px0 = fw * 0.29f, px1 = fw * 0.71f, py0 = fh * 0.095f, py1 = L.y0 + float(n) * L.step + 5.0f * L.px + (hint && hint[0] ? 8.0f * L.px : 0.0f);
    uiCard(px0, py0, px1, std::fmin(py1, fh * 0.96f), 0.0f, u, 0.072f);
    const float tp = L.px * 0.78f;
    glColor4f(0.94f, 0.95f, 0.97f, 1.0f);
    emitText(px0 + 7.0f * u * 2.0f, py0 + 5.0f * u * 2.0f, title, tp);
    glColor4f(kAccent[0], kAccent[1], kAccent[2], 1.0f);
    rect(px0 + 14.0f * u, py0 + 5.0f * u * 2.0f + 7.0f * tp + 7.0f * u, px0 + 14.0f * u + 38.0f * u, py0 + 5.0f * u * 2.0f + 7.0f * tp + 10.0f * u);
    for (int i = 0; i < n; ++i) {
        const float top = L.y0 + float(i) * L.step;
        const float el = uiElev(i, i == sel);
        const float ix0 = px0 + 14.0f * u, ix1 = px1 - 14.0f * u, iy0 = top - 1.5f * L.px, iy1 = top + 8.6f * L.px;
        uiCard(ix0, iy0, ix1, iy1, el, u);
        const float g = 0.62f + 0.38f * el;
        glColor4f(g, g, g + 0.02f, 1.0f);
        const float lp = L.px * 0.66f;
        emitText(ix0 + 12.0f * u + 6.0f * u * el, top + 3.55f * L.px - 3.5f * lp, labels[i], lp);
        if (el > 0.5f) { glColor4f(kAccent[0], kAccent[1], kAccent[2], el); emitText(ix1 - 18.0f * u - 6.0f * lp, top + 0.9f * L.px, ">", lp); }
    }
    if (hint && hint[0]) {
        glColor4f(0.52f, 0.54f, 0.58f, 1.0f);
        emitText(px0 + 14.0f * u, std::fmin(py1, fh * 0.96f) - 6.0f * L.px, hint, L.px * 0.40f);
    }
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// ----------------------------------------------------- tela PERSONAGEM
// Esquerda: atributos + botoes GERAR / VOLTAR. Direita (55%): previa 3D (character_view.h).
constexpr int kCharItems = 3;   // GERAR OUTRO / COMECAR / VOLTAR
struct CharLayout { float px, textX, textY, line, btnY, btnStep, btnX0, btnX1; };
CharLayout charLayout(float w, float h) {
    const float px = std::min(h / 130.0f, w / 150.0f);
    return {px * 0.75f, w * 0.04f, h * 0.105f, 5.2f * px * 0.75f, h * 0.675f, 11.0f * px, w * 0.04f, w * 0.40f};
}
int charHit(float mx, float my, float w, float h) {
    const CharLayout L = charLayout(w, h);
    if (mx < L.btnX0 || mx > L.btnX1) return -1;
    for (int i = 0; i < kCharItems; ++i) {
        const float top = L.btnY + float(i) * L.btnStep - 2.0f * L.px;
        if (my >= top && my < top + L.btnStep) return i;
    }
    return -1;
}

void drawCharScreen(chr::Preview& pv, const chr::Character* c, int w, int h, int sel) {
    glViewport(0, 0, w, h);
    glClearColor(0.055f, 0.058f, 0.066f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    pv.draw(c, int(float(w) * 0.45f), 0, w - int(float(w) * 0.45f), h, &kSkinHooks);

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const float fw = float(w), fh = float(h);
    const CharLayout L = charLayout(fw, fh);
    const float mpx = L.px / 0.75f;   // mesmo tamanho dos menus
    const float u = uiUnit(fh);
    glBegin(GL_QUADS);
    // v0.21.9: painel escuro (brutalismo suave) com os atributos a esquerda; a previa 3D fica sobre o fundo escuro a direita
    uiCard(L.textX - 10.0f * u, fh * 0.012f, L.btnX1 + 10.0f * u, fh * 0.975f, 0.0f, u, 0.072f);
    glColor4f(0.94f, 0.95f, 0.97f, 1.0f);
    emitText(L.textX, fh * 0.03f, "PERSONAGEM", mpx * 0.8f);
    glColor4f(kAccent[0], kAccent[1], kAccent[2], 1.0f);
    rect(L.textX, fh * 0.03f + 7.0f * mpx * 0.8f + 6.0f * u, L.textX + 38.0f * u, fh * 0.03f + 7.0f * mpx * 0.8f + 9.0f * u);
    glColor4f(0.78f, 0.80f, 0.84f, 1.0f);

    char line[20][48];
    int n = 0;
    if (c) {
        const chr::RaceData& R = chr::data(c->race);
        std::snprintf(line[n++], 48, "NOME: %s", c->name);
        std::snprintf(line[n++], 48, "FENOTIPO: %s", R.name);
        std::snprintf(line[n++], 48, "SEXO: %s", c->sex == chr::Sex::Male ? "MASCULINO" : "FEMININO");
        std::snprintf(line[n++], 48, "IDADE: %d ANOS", c->ageYears);
        std::snprintf(line[n++], 48, "FASE: %s", chr::kStage[c->stage]);
        std::snprintf(line[n++], 48, "ALTURA: %d CM", int(c->heightCm + 0.5f));
        std::snprintf(line[n++], 48, "PESO: %d KG", int(c->weightKg + 0.5f));
        std::snprintf(line[n++], 48, "IMC: %.1f", double(c->bmi));
        std::snprintf(line[n++], 48, "PORTE: %s", c->build == chr::Build::Thin ? "MAGRO" : c->build == chr::Build::Heavy ? "GORDO" : "NORMAL");
        std::snprintf(line[n++], 48, "FORCA: %d (MOD %+d)", c->force, c->strength);
        std::snprintf(line[n++], 48, "VIDA: %d", c->force);
        std::snprintf(line[n++], 48, "BF: %.2f KG", double(grp::bf(float(c->force))));
        std::snprintf(line[n++], 48, "CABELO: %s%s", c->hair == 2 ? "GRISALHO" : c->hair == 3 ? "BRANCO" : chr::kHairName[c->hairColor], c->hairDyed ? " (PINTADO)" : "");
        std::snprintf(line[n++], 48, "TIPO: %s %s%s%s", chr::kHairThickName[c->hairThick], chr::kHairCurlName[c->hairCurl], c->hairBald ? " CALVO" : "", c->hairOily ? " OLEOSO" : "");
        if (c->race != chr::Race::Boreano && !c->hairBald) std::snprintf(line[n++], 48, "COMPRIMENTO: %s", chr::kHairLenName[c->hairLen]);
        std::snprintf(line[n++], 48, "CARISMA FACIAL: %+d", c->faceCharm);
        std::snprintf(line[n++], 48, "PELE: %s", chr::kSkinName[c->skin]);
        std::snprintf(line[n++], 48, "OLHOS: %s", chr::kEyeName[c->eye]);
        for (int i = 0; i < n; ++i) if (!std::strncmp(line[i], "IMC", 3) || !std::strncmp(line[i], "BF", 2))
            for (char* p = line[i]; *p; ++p) if (*p == '.') *p = ',';   // decimal com virgula
    } else {
        std::snprintf(line[n++], 48, "SEM PERSONAGEM");
    }
    for (int i = 0; i < n; ++i) emitText(L.textX, L.textY + float(i) * L.line, line[i], L.px * 0.62f);

    static const char* const kBtn[kCharItems] = {"GERAR OUTRO", "COMECAR", "VOLTAR"};
    for (int i = 0; i < kCharItems; ++i) {
        const float top = L.btnY + float(i) * L.btnStep;
        const float el = uiElev(i, i == sel);
        uiCard(L.btnX0, top - 1.5f * L.px, L.btnX1, top + 8.6f * L.px, el, u);
        const float g = 0.62f + 0.38f * el;
        glColor4f(g, g, g + 0.02f, 1.0f);
        const float lp = mpx * 0.66f;
        emitText((L.btnX0 + L.btnX1 - textWidth(kBtn[i], lp)) * 0.5f + 5.0f * u * el, top + 3.55f * L.px - 3.5f * lp, kBtn[i], lp);
    }
    glColor4f(0.52f, 0.54f, 0.58f, 1.0f);
    emitText(L.textX, fh * 0.93f, "W S ENTER ESC", mpx * 0.40f);
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// Mensagem curta no topo da tela (ex.: troca de camera). alpha 0..1.
void drawHudMsg(int w, int h, const char* msg, float alpha, float yf = 0.06f) {
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const float px = menuLayout(float(w), float(h)).px;
    glBegin(GL_QUADS);
    glColor4f(1.0f, 1.0f, 1.0f, alpha);
    emitText((float(w) - textWidth(msg, px)) * 0.5f, float(h) * yf, msg, px);
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

#ifdef FLORESTA_TOUCH
#include "touch.h"   // v0.22.5-android: joystick e botoes na tela (usa emitText/textWidth/menuLayout acima)
#endif


// ----------------------------------------------------- v0.21.0: painel do personagem e do grupo (tecla E)
// Esquerda: avatar + atributos individuais. Direita: forca coletiva. Embaixo: um cartao por integrante com REMOVER.
void drawTabBar(int w, int h, int active);
#ifndef GL_LINE_SMOOTH
#define GL_LINE_SMOOTH 0x0B20
#endif
const char* f2(char* buf, double v) {   // duas casas decimais, virgula
    std::snprintf(buf, 24, "%.2f", v);
    for (char* q = buf; *q; ++q) if (*q == '.') *q = ',';
    return buf;
}
int panelHit(float mx, float my, float w, float h, int n);   // v0.21.5: painel de estatisticas em pedra (definido apos o inventario)


// ----------------------------------------------------- v0.21.2: inventario (tecla I) - estetica PS2: vidro azul-violeta, bordas luminosas

struct IPt { float x, y; };
struct IR {
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    bool in(float x, float y) const { return x >= x0 && x <= x1 && y >= y0 && y <= y1; }
    float w() const { return x1 - x0; }
    float h() const { return y1 - y0; }
};
struct InvLay {
    float H = 1, A = 1;
    IR name, face, stats, tab[3], left, right, header, sortBtn, slot[inv::kEquipN], preview, grid;
    int cap = 9, cols = 3, rows = 3;
    float cell = 1;
    IR cellR(int i) const {
        const float gap = cell * 0.07f, gw = float(cols) * cell, gx = grid.x0 + (grid.w() - gw) * 0.5f;
        IR r;
        r.x0 = gx + float(i % cols) * cell + gap; r.y0 = grid.y0 + float(i / cols) * cell + gap;
        r.x1 = gx + float(i % cols + 1) * cell - gap; r.y1 = grid.y0 + float(i / cols + 1) * cell - gap;
        return r;
    }
};
InvLay invLayout(float w, float h, int cap) {
    InvLay L;
    L.H = std::min(0.95f * h, w * 0.98f / 1.3333f);
    L.A = L.H * 1.3333f;
    const float ox = (w - L.A) * 0.5f, oy = (h - L.H) * 0.5f;
    auto R = [&](float u0, float v0, float u1, float v1) { IR r; r.x0 = ox + u0 * L.A; r.y0 = oy + v0 * L.H; r.x1 = ox + u1 * L.A; r.y1 = oy + v1 * L.H; return r; };
    L.name = R(0.019f, 0.036f, 0.177f, 0.086f);
    L.face = R(0.019f, 0.092f, 0.177f, 0.289f);
    L.stats = R(0.206f, 0.096f, 0.952f, 0.288f);
    const float tu[3][2] = {{0.585f, 0.727f}, {0.734f, 0.876f}, {0.883f, 0.983f}};
    for (int i = 0; i < 3; ++i) L.tab[i] = R(tu[i][0], 0.037f, tu[i][1], 0.084f);
    L.left = R(0.049f, 0.313f, 0.551f, 0.899f);
    L.right = R(0.580f, 0.313f, 0.952f, 0.899f);
    L.header = R(0.580f, 0.313f, 0.952f, 0.370f);
    L.sortBtn = R(0.832f, 0.321f, 0.944f, 0.362f);
    const float S = 0.105f * L.H;
    const float lx = L.left.x0 + 0.025f * L.H, rx = L.left.x1 - 0.025f * L.H - S;
    {
        const float g = (L.left.h() - 4.0f * S) / 5.0f;
        for (int i = 0; i < 4; ++i) { L.slot[i].x0 = lx; L.slot[i].x1 = lx + S; L.slot[i].y0 = L.left.y0 + g + float(i) * (S + g); L.slot[i].y1 = L.slot[i].y0 + S; }
        const float g3 = (L.left.h() - 3.0f * S) / 4.0f;
        for (int i = 0; i < 3; ++i) { IR& r = L.slot[4 + i]; r.x0 = rx; r.x1 = rx + S; r.y0 = L.left.y0 + g3 + float(i) * (S + g3); r.y1 = r.y0 + S; }
    }
    L.preview.x0 = lx + S + 0.02f * L.H; L.preview.x1 = rx - 0.02f * L.H; L.preview.y0 = L.left.y0 + 0.03f * L.H; L.preview.y1 = L.left.y1 - 0.03f * L.H;
    L.cap = cap;
    L.cols = inv::kCols;   // 3 colunas fixas: itens altos (tocha = 2 celulas) ocupam celulas na vertical
    L.rows = (cap + L.cols - 1) / L.cols;
    L.grid.x0 = L.right.x0 + 0.02f * L.H; L.grid.x1 = L.right.x1 - 0.02f * L.H; L.grid.y0 = L.header.y1 + 0.02f * L.H; L.grid.y1 = L.right.y1 - 0.045f * L.H;
    L.cell = std::min(L.grid.w() / float(L.cols), L.grid.h() / float(L.rows));
    return L;
}
inv::Loc invHit(const InvLay& L, float x, float y) {
    for (int i = 0; i < inv::kEquipN; ++i) if (L.slot[i].in(x, y)) return inv::equipLoc(i);
    for (int i = 0; i < L.cap; ++i) if (L.cellR(i).in(x, y)) return inv::storeLoc(i);
    return inv::Loc();
}
int tabHit(float mx, float my, float w, float h) {
    const InvLay L = invLayout(w, h, 9);
    for (int i = 0; i < 3; ++i) if (L.tab[i].in(mx, my)) return i;
    return -1;
}

struct InvUi {
    bool drag = false;
    inv::Loc from, hover;
    float sx = 0, sy = 0;
    int mx = 0, my = 0;
    char msg[96] = "";
    float msgT = 0;
    float spin = 0;
    bool dragRot = false;   // R durante o arraste: gira o item ao soltar
} gUi;

void ortho2d(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D); glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
void chamferPts(const IR& r, float c, IPt* o, int& n) {
    const IPt p[8] = {{r.x0 + c, r.y0}, {r.x1 - c, r.y0}, {r.x1, r.y0 + c}, {r.x1, r.y1 - c}, {r.x1 - c, r.y1}, {r.x0 + c, r.y1}, {r.x0, r.y1 - c}, {r.x0, r.y0 + c}};
    n = 8;
    for (int i = 0; i < 8; ++i) o[i] = p[i];
}
// Estilo PEDRA MEDIEVAL (v0.21.4): placas de pedra escura com textura, moldura de bronze em relevo (luz vinda de cima/esquerda),
// espacos de equipamento fundos e celulas de couro com grade de metal. Textura procedural 64x64 (sem arquivos novos).
GLuint gStoneTex = 0, gLeatherTex = 0;
void makeUiTextures() {
    if (gStoneTex) return;
    auto make = [](GLuint& id, int kind) {
        unsigned char buf[64 * 64 * 3];
        float g[9][9];
        unsigned s = kind ? 77u : 31u;
        auto rnd = [&]() { s = s * 1664525u + 1013904223u; return float((s >> 8) & 0xffff) / 65535.0f; };
        for (auto& row : g) for (float& v : row) v = rnd();
        for (int i = 0; i < 9; ++i) { g[8][i] = g[0][i]; g[i][8] = g[i][0]; }   // repete: a textura emenda
        for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
            const float fx = float(x) / 8.0f, fy = float(y) / 8.0f;
            const int ix = int(fx), iy = int(fy);
            const float tx = fx - float(ix), ty = fy - float(iy);
            const float lo = g[iy][ix] * (1 - tx) + g[iy][ix + 1] * tx, hi = g[iy + 1][ix] * (1 - tx) + g[iy + 1][ix + 1] * tx;
            float v = lo * (1 - ty) + hi * ty;                   // manchas largas
            v = 0.72f + 0.20f * v + 0.10f * (rnd() - 0.5f);      // + grao fino
            if (kind && ((x + 2 * y) % 13 == 0 || (2 * x - y + 64) % 17 == 0)) v *= 0.78f;   // couro: riscos de dobra
            if (!kind && rnd() < 0.015f) v *= 0.6f;              // pedra: furinhos
            const unsigned char c = (unsigned char)(std::fmax(0.0f, std::fmin(1.0f, v)) * 255.0f);
            unsigned char* p = buf + (y * 64 + x) * 3; p[0] = p[1] = p[2] = c;
        }
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, buf);
        glBindTexture(GL_TEXTURE_2D, 0);
    };
    make(gStoneTex, 0);
    make(gLeatherTex, 1);
}
// kind: 0 placa de pedra, 1 espaco fundo (equipamento), 2 couro. line = cor-base da moldura (bronze normal, ouro no foco...).
void stoneShape(const IPt* p, int n, int kind, float k, const float* line) {
    makeUiTextures();
    float cx = 0, cy = 0, y0 = 1e9f, y1 = -1e9f, x0 = 1e9f, x1 = -1e9f;
    for (int i = 0; i < n; ++i) { cx += p[i].x; cy += p[i].y; y0 = std::fmin(y0, p[i].y); y1 = std::fmax(y1, p[i].y); x0 = std::fmin(x0, p[i].x); x1 = std::fmax(x1, p[i].x); }
    cx /= float(n); cy /= float(n);
    const float mn = std::fmin(x1 - x0, y1 - y0);
    const float bt = std::fmax(kind == 0 ? 3.0f : 2.0f, std::fmin(kind == 0 ? 9.0f : 4.5f, mn * (kind == 0 ? 0.045f : 0.05f)));   // espessura da moldura
    // interior
    static const float base[3][3] = {{0.17f, 0.16f, 0.15f}, {0.075f, 0.07f, 0.066f}, {0.36f, 0.15f, 0.10f}};
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, kind == 2 ? gLeatherTex : gStoneTex);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    const float ts = kind == 2 ? 1.0f / 90.0f : 1.0f / 150.0f;
    auto vtx = [&](float x, float y, float shade) {
        glColor4f(base[kind][0] * shade * k, base[kind][1] * shade * k, base[kind][2] * shade * k, 1.0f);
        glTexCoord2f(x * ts, y * ts); glVertex2f(x, y);
    };
    glBegin(GL_TRIANGLE_FAN);
    vtx(cx, cy, 1.0f);
    for (int i = 0; i <= n; ++i) { const IPt& q = p[i % n]; vtx(q.x, q.y, kind == 1 ? 0.75f + 0.5f * (q.y - y0) / (y1 - y0 + 1e-3f) * 0.0f + (q.y < cy ? 0.7f : 1.0f) : 1.0f); }   // espaco fundo: sombra no alto
    glEnd();
    glDisable(GL_TEXTURE_2D);
    // moldura em relevo: faixa entre o contorno e o contorno recuado; luz de cima/esquerda
    IPt q[8];
    for (int i = 0; i < n; ++i) { q[i].x = p[i].x + (p[i].x < cx ? bt : -bt); q[i].y = p[i].y + (p[i].y < cy ? bt : -bt); }
    const float lc[3] = {line[0], line[1], line[2]};
    glBegin(GL_QUADS);
    for (int i = 0; i < n; ++i) {
        const int j = (i + 1) % n;
        const float dx = p[j].x - p[i].x, dy = p[j].y - p[i].y, len = std::sqrt(dx * dx + dy * dy) + 1e-4f;
        const float nx = dy / len, ny = -dx / len;                   // normal para fora (contorno no sentido horario)
        float lit = -0.55f * nx - 0.83f * ny;                         // + = voltada para a luz
        if (kind == 1) lit = -lit;                                    // espaco fundo: relevo invertido (parece escavado)
        const float m = 0.80f + 0.42f * lit;
        glColor4f(lc[0] * m, lc[1] * m, lc[2] * m, 1.0f);
        glVertex2f(p[i].x, p[i].y); glVertex2f(p[j].x, p[j].y); glVertex2f(q[j].x, q[j].y); glVertex2f(q[i].x, q[i].y);
    }
    glEnd();
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(1.5f);
    glColor4f(0.03f, 0.025f, 0.02f, 0.95f);   // contorno escuro fora e dentro da faixa
    glBegin(GL_LINE_LOOP); for (int i = 0; i < n; ++i) glVertex2f(p[i].x, p[i].y); glEnd();
    glColor4f(0.03f, 0.025f, 0.02f, 0.75f);
    glBegin(GL_LINE_LOOP); for (int i = 0; i < n; ++i) glVertex2f(q[i].x, q[i].y); glEnd();
    glDisable(GL_LINE_SMOOTH);
    if (kind == 0 && mn > 70.0f) {   // blocos nos cantos (rebites de pedra)
        const float cs = bt * 1.9f;
        const float cxs[4] = {x0, x1 - cs, x0, x1 - cs}, cys[4] = {y0, y0, y1 - cs, y1 - cs};
        for (int c = 0; c < 4; ++c) {
            glBegin(GL_QUADS);
            glColor4f(lc[0] * 1.1f, lc[1] * 1.1f, lc[2] * 1.1f, 1.0f);
            glVertex2f(cxs[c], cys[c]); glVertex2f(cxs[c] + cs, cys[c]); glVertex2f(cxs[c] + cs, cys[c] + cs); glVertex2f(cxs[c], cys[c] + cs);
            glColor4f(lc[0] * 0.55f, lc[1] * 0.55f, lc[2] * 0.55f, 1.0f);
            glVertex2f(cxs[c] + cs * 0.3f, cys[c] + cs * 0.3f); glVertex2f(cxs[c] + cs * 0.7f, cys[c] + cs * 0.3f); glVertex2f(cxs[c] + cs * 0.7f, cys[c] + cs * 0.7f); glVertex2f(cxs[c] + cs * 0.3f, cys[c] + cs * 0.7f);
            glEnd();
        }
    }
}
void glassShape(const IPt* p, int n, float alpha, float k, const float* line) { (void)alpha; stoneShape(p, n, 0, k, line); }
const float kLineNorm[3] = {0.58f, 0.50f, 0.37f}, kLineHot[3] = {1.00f, 0.82f, 0.38f}, kLineOk[3] = {0.55f, 0.88f, 0.42f}, kLineBad[3] = {0.95f, 0.38f, 0.32f};
void glassRect(const IR& r, float cut, float alpha, float k = 1.0f, const float* line = kLineNorm) {
    IPt p[8]; int n;
    chamferPts(r, cut, p, n);
    glassShape(p, n, alpha, k, line);
}
void slotRect(const IR& r, float cut, const float* line) { IPt p[8]; int n; chamferPts(r, cut, p, n); stoneShape(p, n, 1, 1.0f, line); }
void leatherRect(const IR& r, float cut, const float* line, float k = 1.0f) { IPt p[8]; int n; chamferPts(r, cut, p, n); stoneShape(p, n, 2, k, line); }
void glassTab(const IR& r, float alpha, float k, const float* line) {
    (void)alpha;
    const float sk = r.h() * 0.22f;
    const IPt p[4] = {{r.x0 + sk, r.y0}, {r.x1, r.y0}, {r.x1 - sk, r.y1}, {r.x0, r.y1}};
    stoneShape(p, 4, 0, k, line);
}
void drawTabBar(int w, int h, int active) {
    static const char* const N[3] = {"ESTATIST.", "INVENTARIO", "SAIR"};
    const InvLay L = invLayout(float(w), float(h), 9);
    ortho2d(w, h);
    for (int i = 0; i < 3; ++i) glassTab(L.tab[i], 0.85f, i == active ? 1.9f : 1.0f, i == active ? kLineHot : kLineNorm);
    glBegin(GL_QUADS);
    for (int i = 0; i < 3; ++i) {
        const float ps = L.H * 0.0023f, tw = textWidth(N[i], ps);
        glColor4f(1.0f, 1.0f, 1.0f, i == active ? 1.0f : 0.85f);
        emitText(L.tab[i].x0 + (L.tab[i].w() - tw) * 0.5f + L.tab[i].h() * 0.1f, L.tab[i].y0 + (L.tab[i].h() - 7.0f * ps) * 0.5f, N[i], ps);
    }
    glEnd();
}

// Icone 3D (low-poly girando) dentro do retangulo r; depois e preciso chamar ortho2d de novo.
void drawIcon(int id, bool lit, const IR& r, int h, float spin, float bright = 1.0f, int orient = 0) {   // orient: 0 quadrado, 1 em pe (1x2), 2 deitado (2x1)
    const bool tall = orient == 1, wide = orient == 2;
    const int x = int(r.x0), y = int(float(h) - r.y1), ww = int(r.w()), hh = int(r.h());
    glViewport(x, y, ww, hh);
    glEnable(GL_SCISSOR_TEST); glScissor(x, y, ww, hh);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    if (tall) { const float hw = 0.38f, hh = hw * r.h() / r.w(); glOrtho(-hw, hw, -hh, hh, -4.0, 4.0); }   // item de 2 celulas: de pe, girando em torno do proprio eixo
    else if (wide) { const float hh = 0.38f, hw = hh * r.w() / r.h(); glOrtho(-hw, hw, -hh, hh, -4.0, 4.0); }
    else glOrtho(-0.78, 0.78, -0.78, 0.78, -4.0, 4.0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glRotatef((tall || wide) ? 14.0f : 24.0f, 1.0f, 0.0f, 0.0f); glRotatef(spin, 0.0f, 1.0f, 0.0f);
    if (tall) glRotatef(43.0f, 0.0f, 0.0f, 1.0f);   // a tocha do icone e diagonal; em pe fica vertical
    if (wide) glRotatef(-47.0f, 0.0f, 0.0f, 1.0f);  // deitada
    glEnable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    art::gManual = true; art::gBright = bright;
    art::drawItem(id, lit);
    art::gBright = 1.0f;
}

char* f2s(char* b, double v) { std::snprintf(b, 24, "%.2f", v); for (char* q = b; *q; ++q) if (*q == '.') *q = ','; return b; }

// Equipamento no corpo da previa (capacete, torso, calcas, botas, mochila e itens nas maos).
void previewExtra(const chr::Body& b, const float hands[2][3], void*) {
    const chr::ModelScale k = chr::toModelScale(b);
    art::gManual = false;
    for (int i = 0; i < 2; ++i) {   // previa de frente: hands[0] = mao direita do personagem
        const inv::Stack& s = gInv.eq[i == 0 ? inv::kHandR : inv::kHandL];
        if (s.empty()) continue;
        glPushMatrix();
        glTranslatef(hands[i][0], hands[i][1], hands[i][2] + 0.05f);
        glScalef(0.42f, 0.42f, 0.42f);
        art::drawItem(s.id, gTorchLit);
        glPopMatrix();
    }
    art::gManual = true;
}

void tooltipLines(const inv::Stack& s, char lines[8][40], int& n) {
    const inv::ItemDef& d = inv::def(s.id);
    char b[24];
    n = 0;
    std::snprintf(lines[n++], 40, "%s", d.name);
    std::snprintf(lines[n++], 40, "CATEGORIA: %s", inv::catName(d.cat));
    if (s.qty > 1) { std::snprintf(lines[n++], 40, "PESO: %s KG X %d", f2s(b, double(d.weight)), int(s.qty)); }
    else std::snprintf(lines[n++], 40, "PESO: %s KG", f2s(b, double(d.weight)));
    if (d.armor) std::snprintf(lines[n++], 40, "ARMADURA: +%d", int(d.armor));
    if (d.packSlots) std::snprintf(lines[n++], 40, "ESPACOS: +%d", int(d.packSlots));
    if (d.maxStack > 1) std::snprintf(lines[n++], 40, "QUANTIDADE: %d/%d", int(s.qty), int(d.maxStack));
    // descricao: quebra em linhas de ate 30 letras
    const char* t = d.desc;
    char cur[40] = "";
    while (*t && n < 8) {
        const char* e = t; while (*e && *e != ' ') ++e;
        const size_t wl = size_t(e - t), cl = std::strlen(cur);
        if (cl + wl + (cl ? 1 : 0) > 30 && cl) { std::snprintf(lines[n++], 40, "%s", cur); cur[0] = 0; continue; }
        if (cl) std::strcat(cur, " ");
        std::strncat(cur, t, wl);
        t = *e ? e + 1 : e;
    }
    if (cur[0] && n < 8) std::snprintf(lines[n++], 40, "%s", cur);
}

void drawInventory(chr::Preview& pv, int w, int h, const chr::Character& pc, float plHp, float carryKg, bool bfShown) {
    (void)bfShown;
    const InvLay L = invLayout(float(w), float(h), gInv.capacity());
    ortho2d(w, h);
    glBegin(GL_QUADS);
    glColor4f(0.02f, 0.015f, 0.01f, 0.55f);
    rect(0.0f, 0.0f, float(w), float(h));
    glEnd();
    const float cut = L.H * 0.012f;
    const inv::Stack* dragged = gUi.drag ? gInv.at(gInv.resolve(gUi.from)) : nullptr;
    auto cellLine = [&](inv::Loc l, bool& hot, const float*& line) {
        hot = gUi.hover.kind == l.kind && gUi.hover.idx == l.idx;
        line = hot ? kLineHot : kLineNorm;
        if (dragged && !dragged->empty() && l.kind == 1) line = inv::canEquip(l.idx, dragged->id) ? kLineOk : kLineNorm;
    };
    glassRect(L.name, cut, 0.85f);
    glassRect(L.face, cut, 0.85f);
    glassRect(L.stats, cut * 1.6f, 0.85f);
    glassRect(L.left, cut * 1.4f, 0.85f);
    glassRect(L.right, cut * 1.4f, 0.85f);
    glassRect(L.header, cut, 0.9f, 1.25f);
    {
        const bool hot = L.sortBtn.in(float(gUi.mx), float(gUi.my));
        glassRect(L.sortBtn, cut * 0.6f, 0.9f, hot ? 1.9f : 1.0f, hot ? kLineHot : kLineNorm);
    }
    for (int i = 0; i < inv::kEquipN; ++i) {
        bool hot; const float* line; cellLine(inv::equipLoc(i), hot, line);
        slotRect(L.slot[i], cut, line);
    }
    {   // grade: base de metal (a grade aparece nos vaos entre as celulas), celulas de couro e rebites nos cruzamentos
        const IR c0 = L.cellR(0), cl = L.cellR(L.cap - 1);
        const float gp = L.cell * 0.075f;
        IR back = {c0.x0 - gp * 1.6f, c0.y0 - gp * 1.6f, c0.x0 + L.cell * float(L.cols) - gp * 0.4f + gp * 1.6f, cl.y1 + gp * 1.6f};
        { IPt bp[8]; int bn; chamferPts(back, cut * 0.8f, bp, bn); stoneShape(bp, bn, 1, 1.35f, kLineNorm); }
        const inv::Loc hv = gInv.resolve(gUi.hover);
        inv::Stack ds;
        if (dragged && !dragged->empty()) { ds = *dragged; if (gUi.dragRot) ds.rot = !ds.rot; }
        bool tryOk = false;
        if (dragged && gUi.hover.kind == 2) { inv::Inventory t = gInv; tryOk = t.move(gUi.from, gUi.hover, nullptr, gUi.dragRot); }
        const int fromAnchor = (dragged && gUi.from.kind == 2) ? gInv.resolve(gUi.from).idx : -1;
        std::vector<char> done(size_t(L.cap), 0);
        auto plate = [&](int a, const inv::Stack& st, const float* line, float k) {   // um unico fundo para as celulas do item
            const IR r0 = L.cellR(a), r1 = L.cellR(std::min(L.cap - 1, a + (inv::sh(st) - 1) * L.cols + (inv::sw(st) - 1)));
            const IR r = {r0.x0, r0.y0, r1.x1, r1.y1};
            leatherRect(r, cut * 0.6f, line, k);
        };
        for (int i = 0; i < L.cap; ++i) {   // itens guardados (menos o que esta sendo arrastado): fundo unico quente
            const inv::Stack& st = gInv.store[size_t(i)];
            if (st.empty() || i == fromAnchor) continue;
            for (int dy = 0; dy < inv::sh(st); ++dy) for (int dx = 0; dx < inv::sw(st); ++dx) { const int c = i + dy * L.cols + dx; if (c < L.cap) done[size_t(c)] = 1; }
            plate(i, st, (!dragged && hv.kind == 2 && hv.idx == i) ? kLineHot : kLineNorm, 1.45f);
        }
        for (int i = 0; i < L.cap; ++i) {   // celulas livres
            if (done[size_t(i)]) continue;
            leatherRect(L.cellR(i), cut * 0.6f, kLineNorm);
        }
        if (dragged && !dragged->empty() && gUi.hover.kind == 2) {   // pegada do item arrastado: verde se cabe/troca, vermelho se nao
            const float* line = tryOk ? kLineOk : kLineBad;
            for (int dy = 0; dy < inv::sh(ds); ++dy) for (int dx = 0; dx < inv::sw(ds); ++dx) {
                const int c = gUi.hover.idx + dy * L.cols + dx;
                if (c < L.cap && gUi.hover.idx % L.cols + dx < L.cols) {
                    const IR r = L.cellR(c);
                    const IR rr = {r.x0 - 1, r.y0 - 1, r.x1 + 1, r.y1 + 1};
                    glBegin(GL_QUADS); glColor4f(line[0], line[1], line[2], 0.28f); glVertex2f(rr.x0, rr.y0); glVertex2f(rr.x1, rr.y0); glVertex2f(rr.x1, rr.y1); glVertex2f(rr.x0, rr.y1); glEnd();
                    glEnable(GL_LINE_SMOOTH); glLineWidth(2.0f); glColor4f(line[0], line[1], line[2], 0.95f);
                    glBegin(GL_LINE_LOOP); glVertex2f(rr.x0, rr.y0); glVertex2f(rr.x1, rr.y0); glVertex2f(rr.x1, rr.y1); glVertex2f(rr.x0, rr.y1); glEnd();
                    glDisable(GL_LINE_SMOOTH);
                }
            }
        }
        glBegin(GL_QUADS);   // rebites
        for (int r = 1; r < L.rows; ++r) for (int c = 1; c < L.cols; ++c) {
            const int c00 = (r - 1) * L.cols + c - 1, c01 = c00 + 1, c10 = c00 + L.cols, c11 = c10 + 1;
            auto same = [&](int p, int q) { const int u = gInv.cover(p), v = gInv.cover(q); return u >= 0 && u == v && u != fromAnchor; };
            if (same(c00, c01) || same(c10, c11) || same(c00, c10) || same(c01, c11)) continue;   // dentro do fundo de um item
            const IR a = L.cellR(c00), b = L.cellR(c11);
            const float x = 0.5f * (a.x1 + b.x0), y = 0.5f * (a.y1 + b.y0), d = gp * 1.25f;
            glColor4f(0.78f, 0.68f, 0.48f, 1.0f); glVertex2f(x, y - d); glVertex2f(x + d, y); glVertex2f(x, y + d); glVertex2f(x - d, y);
            glColor4f(0.30f, 0.24f, 0.16f, 1.0f); glVertex2f(x, y - d * 0.5f); glVertex2f(x + d * 0.5f, y); glVertex2f(x, y + d * 0.5f); glVertex2f(x - d * 0.5f, y);
        }
        glEnd();
    }
    // avatar do rosto e do corpo
    static char slotName[2][8] = {"PVF", "PVB"};
    const float bgFace[3] = {0.09f, 0.085f, 0.08f}, bgBody[3] = {0.075f, 0.07f, 0.066f};
    const chr::Body body = chr::toBody(pc);
    {
        gPreviewSlot = slotName[0];
        pv.headY = body.height * 0.88f;
        const IR& f = L.face;
        pv.draw(&pc, int(f.x0 + 2), int(float(h) - f.y1 + 2), int(f.w() - 4), int(f.h() - 4), &kSkinHooks, false, bgFace, previewExtra, nullptr);
        pv.headY = 0.0f;
        gPreviewSlot = slotName[1];
        const IR& b = L.preview;
        pv.draw(&pc, int(b.x0), int(float(h) - b.y1), int(b.w()), int(b.h()), &kSkinHooks, false, bgBody, previewExtra, nullptr);
        gPreviewSlot = "PC_PREVIEW";
    }
    // icones 3D dos objetos
    gUi.spin += 0.9f;
    for (int i = 0; i < inv::kEquipN; ++i) {
        const inv::Stack& s = gInv.eq[i];
        if (s.empty() || (dragged && gUi.from.kind == 1 && gUi.from.idx == i)) continue;
        const IR& r = L.slot[i];
        IR q = {r.x0 + 3, r.y0 + 3, r.x1 - 3, r.y1 - 3};
        drawIcon(s.id, gTorchLit, q, h, gUi.spin);
    }
    for (int i = 0; i < L.cap; ++i) {
        const inv::Stack& s = gInv.store[size_t(i)];
        if (s.empty() || (dragged && gUi.from.kind == 2 && gInv.resolve(gUi.from).idx == i)) continue;
        const int iw = inv::sw(s), ih = inv::sh(s);
        const IR r = L.cellR(i), r2 = L.cellR(std::min(L.cap - 1, i + (ih - 1) * L.cols + (iw - 1)));
        IR q = {r.x0 + 3, r.y0 + 3, r2.x1 - 3, r2.y1 - 3};   // o icone cobre todas as celulas do item
        drawIcon(s.id, gTorchLit, q, h, gUi.spin, 1.0f, ih > iw ? 1 : (iw > ih ? 2 : 0));
    }
    ortho2d(w, h);
    // textos
    char line[64], b1[24], b2[24];
    const float ps = L.H * 0.0046f, ts = L.H * 0.0030f, ss = L.H * 0.0034f;
    glBegin(GL_QUADS);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    {
        const float nw = textWidth(pc.name, ps);
        emitText(L.name.x0 + (L.name.w() - nw) * 0.5f, L.name.y0 + (L.name.h() - 7.0f * ps) * 0.5f, pc.name, ps);
    }
    {   // painel horizontal de atributos: duas colunas
        const float x0 = L.stats.x0 + L.H * 0.03f, x1 = L.stats.x0 + L.stats.w() * 0.52f, y0 = L.stats.y0 + L.H * 0.030f, st = L.stats.h() * 0.30f;
        const float bf = grp::bf(float(pc.force));
        std::snprintf(line, 64, "RACA: %s", chr::data(pc.race).name);            emitText(x0, y0, line, ss);
        std::snprintf(line, 64, "ALTURA: %d CM", int(pc.heightCm + 0.5f));        emitText(x0, y0 + st, line, ss);
        std::snprintf(line, 64, "PESO: %s KG", f2s(b1, double(pc.weightKg)));     emitText(x0, y0 + 2 * st, line, ss);
        std::snprintf(line, 64, "VIDA: %s/%d", f2s(b1, double(plHp)), pc.force); emitText(x1, y0, line, ss);
        std::snprintf(line, 64, "BF: %s KG", f2s(b1, double(bf)));                emitText(x1, y0 + st, line, ss);
        std::snprintf(line, 64, "CARGA: %s/%s KG", f2s(b1, double(carryKg)), f2s(b2, double(bf))); emitText(x1, y0 + 2 * st, line, ss);
    }
    {   // cabecalho da mochila
        std::snprintf(line, 64, "MOCHILA %d/%d", gInv.used(), gInv.capacity());
        emitText(L.header.x0 + L.H * 0.022f, L.header.y0 + (L.header.h() - 7.0f * ts) * 0.5f, line, ts);
        const float tw = textWidth("ORDENAR", ts);
        emitText(L.sortBtn.x0 + (L.sortBtn.w() - tw) * 0.5f, L.sortBtn.y0 + (L.sortBtn.h() - 7.0f * ts) * 0.5f, "ORDENAR", ts);
    }
    {   // rotulos dos espacos de equipamento vazios
        static const char* const lab[inv::kEquipN] = {"CAPACETE", "TORSO", "CALCAS", "BOTAS", "MAO D", "MAO E", "MOCHILA"};
        for (int i = 0; i < inv::kEquipN; ++i) {
            if (!gInv.eq[i].empty()) continue;
            const float s = L.H * 0.0017f, tw = textWidth(lab[i], s);
            glColor4f(0.60f, 0.54f, 0.43f, 0.85f);
            emitText(L.slot[i].x0 + (L.slot[i].w() - tw) * 0.5f, L.slot[i].y0 + (L.slot[i].h() - 7.0f * s) * 0.5f, lab[i], s);
        }
    }
    {   // quantidades
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        for (int i = 0; i < L.cap; ++i) {
            const inv::Stack& s = gInv.store[size_t(i)];
            if (s.empty() || s.qty <= 1) continue;
            char q[8]; std::snprintf(q, 8, "%d", int(s.qty));
            const IR r = L.cellR(i);
            emitText(r.x1 - textWidth(q, ts) - 4.0f, r.y1 - 7.0f * ts - 4.0f, q, ts);
        }
    }
    if (gUi.msgT > 0.0f) {
        glColor4f(1.0f, 0.75f, 0.75f, std::fmin(1.0f, gUi.msgT * 2.0f));
        const float tw = textWidth(gUi.msg, ts);
        emitText(L.right.x0 + (L.right.w() - tw) * 0.5f, L.right.y1 - 7.0f * ts - L.H * 0.013f, gUi.msg, ts);
    }
    glColor4f(0.80f, 0.72f, 0.55f, 0.9f);
    emitText(L.left.x0, L.left.y1 + L.H * 0.012f, "ARRASTE  R GIRA  BOTAO DIREITO EQUIPA  I OU ESC FECHA", ts);
    glEnd();
    drawTabBar(w, h, 1);
    // item arrastado e dica
    if (dragged && !dragged->empty()) {
        const float s = L.cell * 0.5f;
        inv::Stack dsx = *dragged; if (gUi.dragRot && gUi.from.kind == 2) dsx.rot = !dsx.rot;
        const int dw = gUi.from.kind == 2 ? inv::sw(dsx) : 1, dh = gUi.from.kind == 2 ? inv::sh(dsx) : 1;
        IR q = {float(gUi.mx) - s, float(gUi.my) - s, float(gUi.mx) - s + L.cell * float(dw), float(gUi.my) - s + L.cell * float(dh)};   // o cursor fica na celula do canto (a ancora)
        drawIcon(dragged->id, gTorchLit, q, h, gUi.spin, 1.0f, dh > dw ? 1 : (dw > dh ? 2 : 0));
        ortho2d(w, h);
    } else {
        const inv::Stack* hs = gInv.at(gInv.resolve(gUi.hover));
        if (hs && !hs->empty()) {
            char tl[8][40]; int n = 0;
            tooltipLines(*hs, tl, n);
            float tw = 0.0f;
            for (int i = 0; i < n; ++i) tw = std::fmax(tw, textWidth(tl[i], ts));
            const float lh = 10.0f * ts, pad = L.H * 0.014f;
            IR t;
            t.x0 = float(gUi.mx) + L.H * 0.03f; t.y0 = float(gUi.my) + L.H * 0.02f;
            t.x1 = t.x0 + tw + 2 * pad; t.y1 = t.y0 + float(n) * lh + 2 * pad;
            if (t.x1 > float(w) - 4) { const float d = t.x1 - (float(w) - 4); t.x0 -= d; t.x1 -= d; }
            if (t.y1 > float(h) - 4) { const float d = t.y1 - (float(h) - 4); t.y0 -= d; t.y1 -= d; }
            glassRect(t, cut * 0.8f, 0.96f, 1.2f, kLineHot);
            glBegin(GL_QUADS);
            for (int i = 0; i < n; ++i) {
                if (i == 0) glColor4f(1.0f, 0.90f, 0.55f, 1.0f); else if (i < 3 + 0) glColor4f(0.92f, 0.88f, 0.78f, 1.0f); else glColor4f(0.82f, 0.78f, 0.68f, 1.0f);
                emitText(t.x0 + pad, t.y0 + pad + float(i) * lh, tl[i], ts);
            }
            glEnd();
        }
    }
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}


// ----------------------------------------------------- v0.21.5: estatisticas (E) em pedra, com a forca coletiva e a lista do grupo (a aba GRUPO saiu)
IR statsRow(const InvLay& L, int i) {
    const float y0 = L.header.y1 + L.H * 0.018f, rh = (L.right.y1 - L.H * 0.03f - y0) / float(grp::kMaxGroup);
    return {L.right.x0 + L.H * 0.02f, y0 + float(i) * rh, L.right.x1 - L.H * 0.02f, y0 + float(i + 1) * rh - L.H * 0.008f};
}
IR statsBtn(const IR& row) { const float bw = row.h() * 1.75f; return {row.x1 - bw - row.h() * 0.12f, row.y0 + row.h() * 0.18f, row.x1 - row.h() * 0.12f, row.y1 - row.h() * 0.18f}; }
int panelHit(float mx, float my, float w, float h, int n) {
    const InvLay L = invLayout(w, h, 9);
    for (int i = 0; i < n && i < grp::kMaxGroup; ++i) if (statsBtn(statsRow(L, i)).in(mx, my)) return i;
    return -1;
}
void drawStatsPanel(chr::Preview& pv, int w, int h, const chr::Character& pc, float plHp, const grp::Totals& t, const std::vector<int>& mem, float plx, float ply_, float plz, int sel) {
    const InvLay L = invLayout(float(w), float(h), 9);
    ortho2d(w, h);
    glBegin(GL_QUADS);
    glColor4f(0.02f, 0.015f, 0.01f, 0.55f);
    rect(0.0f, 0.0f, float(w), float(h));
    glEnd();
    const float cut = L.H * 0.012f;
    glassRect(L.name, cut, 0.85f);
    glassRect(L.face, cut, 0.85f);
    glassRect(L.stats, cut * 1.6f, 0.85f);
    glassRect(L.left, cut * 1.4f, 0.85f);
    glassRect(L.right, cut * 1.4f, 0.85f);
    glassRect(L.header, cut, 0.9f, 1.25f);
    const float bgFace[3] = {0.09f, 0.085f, 0.08f}, bgBody[3] = {0.075f, 0.07f, 0.066f};
    const chr::Body body = chr::toBody(pc);
    {
        gPreviewSlot = "PVF";
        pv.headY = body.height * 0.88f;
        const IR& f = L.face;
        pv.draw(&pc, int(f.x0 + 2), int(float(h) - f.y1 + 2), int(f.w() - 4), int(f.h() - 4), &kSkinHooks, false, bgFace, nullptr, nullptr);
        pv.headY = 0.0f;
        gPreviewSlot = "PVB";
        const IR b = {L.left.x0 + L.H * 0.02f, L.left.y0 + L.H * 0.03f, L.left.x0 + L.left.w() * 0.46f, L.left.y1 - L.H * 0.03f};
        pv.draw(&pc, int(b.x0), int(float(h) - b.y1), int(b.w()), int(b.h()), &kSkinHooks, false, bgBody, nullptr, nullptr);
        gPreviewSlot = "PC_PREVIEW";
    }
    ortho2d(w, h);
    // grupo: linhas com botao REMOVER (brilha na selecionada)
    for (size_t i = 0; i < mem.size() && i < size_t(grp::kMaxGroup); ++i) {
        const IR row = statsRow(L, int(i)), bt = statsBtn(row);
        slotRect(row, cut * 0.6f, kLineNorm);
        const bool on = int(i) == sel;
        glassRect(bt, cut * 0.5f, 0.9f, on ? 1.5f : 1.0f, on ? kLineHot : kLineNorm);
    }
    char line[80], b1[24], b2[24];
    const float ps = L.H * 0.0046f, ts = L.H * 0.0030f, ss = L.H * 0.0034f;
    glBegin(GL_QUADS);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    { const float nw = textWidth(pc.name, ps); emitText(L.name.x0 + (L.name.w() - nw) * 0.5f, L.name.y0 + (L.name.h() - 7.0f * ps) * 0.5f, pc.name, ps); }
    {   // topo: dois blocos de atributos
        const float x0 = L.stats.x0 + L.H * 0.03f, x1 = L.stats.x0 + L.stats.w() * 0.52f, y0 = L.stats.y0 + L.H * 0.030f, st = L.stats.h() * 0.30f;
        std::snprintf(line, 80, "RACA: %s", chr::data(pc.race).name);            emitText(x0, y0, line, ss);
        std::snprintf(line, 80, "FASE: %s", chr::kStage[pc.stage]);              emitText(x0, y0 + st, line, ss);
        std::snprintf(line, 80, "ALTURA: %d CM", int(pc.heightCm + 0.5f));       emitText(x0, y0 + 2 * st, line, ss);
        std::snprintf(line, 80, "PESO: %s KG", f2(b1, double(pc.weightKg)));     emitText(x1, y0, line, ss);
        std::snprintf(line, 80, "FORCA: %d", pc.force);                          emitText(x1, y0 + st, line, ss);
        std::snprintf(line, 80, "VIDA: %s/%d", f2(b1, double(plHp)), pc.force);  emitText(x1, y0 + 2 * st, line, ss);
    }
    {   // painel esquerdo: atributos derivados e forca coletiva ao lado do corpo
        const float sl = ss * 0.86f;
        const float x0 = L.left.x0 + L.left.w() * 0.47f, st = L.H * 0.046f;
        float y = L.left.y0 + L.H * 0.04f;
        const float bf = grp::bf(float(pc.force));
        glColor4f(1.0f, 0.82f, 0.45f, 1.0f); emitText(x0, y, "INDIVIDUAL", sl); y += st * 1.2f;
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        std::snprintf(line, 80, "BF: %s KG", f2(b1, double(bf)));                               emitText(x0, y, line, sl); y += st;
        std::snprintf(line, 80, "LEVANTA: %s KG", f2(b1, double(grp::liftKg(bf))));             emitText(x0, y, line, sl); y += st;
        std::snprintf(line, 80, "CARGA: %s/%s", f2(b1, double(gInv.weight())), f2(b2, double(bf))); emitText(x0, y, line, sl); y += st * 1.8f;
        glColor4f(1.0f, 0.82f, 0.45f, 1.0f); emitText(x0, y, "FORCA COLETIVA", sl); y += st * 1.2f;
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        std::snprintf(line, 80, "PARTICIPANTES: %d", t.n);                                      emitText(x0, y, line, sl); y += st;
        std::snprintf(line, 80, "FORCA: %s", f2(b1, double(t.force)));                          emitText(x0, y, line, sl); y += st;
        std::snprintf(line, 80, "BF: %s KG", f2(b1, double(t.bfTotal)));                         emitText(x0, y, line, sl); y += st;
        std::snprintf(line, 80, "LEVANTA: %s KG", f2(b1, double(t.liftKg)));                    emitText(x0, y, line, sl);
    }
    {   // direita: cabecalho + integrantes
        std::snprintf(line, 80, "GRUPO %d/%d", int(mem.size()), grp::kMaxGroup);
        emitText(L.header.x0 + L.H * 0.022f, L.header.y0 + (L.header.h() - 7.0f * ts) * 0.5f, line, ts);
        if (mem.empty()) { glColor4f(0.80f, 0.72f, 0.55f, 0.9f); emitText(L.right.x0 + L.H * 0.03f, L.right.y0 + L.H * 0.12f, "SEM INTEGRANTES", ts); emitText(L.right.x0 + L.H * 0.03f, L.right.y0 + L.H * 0.16f, "F NA MIRA PARA CHAMAR", ts); }
        for (size_t i = 0; i < mem.size() && i < size_t(grp::kMaxGroup); ++i) {
            const Bot& m = gBots[size_t(mem[i])];
            const IR row = statsRow(L, int(i)), bt = statsBtn(row);
            const float xx = row.x0 + L.H * 0.012f, ms = L.H * 0.0026f;
            glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
            emitText(xx, row.y0 + row.h() * 0.12f, m.c.name, ms);
            const bool far = std::hypot(m.x - plx, m.z - plz) > grp::kRange || std::fabs(m.y - ply_) >= 8.0f;
            const char* st2 = m.downT > 0.0f ? "CAIDO" : (far ? "LONGE" : "ATIVO");
            std::snprintf(line, 80, "F%d V%s/%d", m.c.force, f2(b1, double(m.hp)), m.c.force);
            glColor4f(0.85f, 0.82f, 0.72f, 1.0f);
            emitText(xx, row.y0 + row.h() * 0.52f, line, ms);
            glColor4f(far || m.downT > 0.0f ? 0.95f : 0.55f, far || m.downT > 0.0f ? 0.62f : 0.92f, 0.5f, 1.0f);
            emitText(bt.x0 - textWidth(st2, ms) - L.H * 0.012f, row.y0 + row.h() * 0.12f, st2, ms);
            glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
            const float bs = ms * 0.95f;
            emitText(bt.x0 + (bt.w() - textWidth("REMOVER", bs)) * 0.5f, bt.y0 + (bt.h() - 7.0f * bs) * 0.5f, "REMOVER", bs);
        }
    }
    glColor4f(0.80f, 0.72f, 0.55f, 0.9f);
    emitText(L.left.x0, L.left.y1 + L.H * 0.012f, "W S ENTER REMOVE  E I OU ESC", ts);
    glEnd();
    drawTabBar(w, h, 0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// Face do personagem no canto inferior direito durante o jogo: placa com o nome, retrato e barra de vida.
void drawFaceHud(chr::Preview& pv, int w, int h, const chr::Character& pc, float plHp) {
    const float S = 0.19f * float(h), mg = 0.022f * float(h);
    IR face = {float(w) - mg - S, float(h) - mg - S - S * 0.12f, float(w) - mg, float(h) - mg - S * 0.12f};
#ifdef FLORESTA_TOUCH
    if (tch::enabled()) { const float y0 = mg + S * 0.30f; face.y0 = y0; face.y1 = y0 + S; }   // v0.22.5-android: rosto no alto (embaixo ficam os botoes)
#endif
    const IR bar = {face.x0, face.y1 + S * 0.03f, face.x1, face.y1 + S * 0.12f};
    const IR name = {face.x0, face.y0 - S * 0.27f, face.x1, face.y0 - S * 0.03f};
    ortho2d(w, h);
    glassRect(name, S * 0.05f, 0.9f);
    glassRect(face, S * 0.03f, 0.9f);
    slotRect(bar, S * 0.03f, kLineNorm);
    const chr::Body body = chr::toBody(pc);
    static const float bg[3] = {0.09f, 0.085f, 0.08f};
    gPreviewSlot = "PVH";
    pv.headY = body.height * 0.88f;
    pv.draw(&pc, int(face.x0 + 3), int(float(h) - face.y1 + 3), int(face.w() - 6), int(face.h() - 6), &kSkinHooks, false, bg, nullptr, nullptr);
    pv.headY = 0.0f;
    gPreviewSlot = "PC_PREVIEW";
    ortho2d(w, h);
    const float f = std::fmax(0.0f, std::fmin(1.0f, plHp / std::fmax(1.0f, float(pc.force))));
    glBegin(GL_QUADS);
    glColor4f(0.70f - 0.35f * f, 0.12f + 0.55f * f, 0.10f, 1.0f);
    const float bx0 = bar.x0 + 3, bx1 = bar.x1 - 3, by0 = bar.y0 + 3, by1 = bar.y1 - 3;
    glVertex2f(bx0, by0); glVertex2f(bx0 + (bx1 - bx0) * f, by0); glVertex2f(bx0 + (bx1 - bx0) * f, by1); glVertex2f(bx0, by1);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    const float ps = S * 0.0125f;
    const float nw = textWidth(pc.name, ps);
    emitText(name.x0 + (name.w() - nw) * 0.5f, name.y0 + (name.h() - 7.0f * ps) * 0.5f, pc.name, ps);
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// Itens no cenario: modelos low-poly girando; brilho segue a luz do local (caverna: luz assada; fora: ambiente do ceu).
void drawWorldItems(const Env& env, const Camera& cam, float yaw, float pitch) {
    if (gItems.empty()) return;
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
    glTranslatef(-cam.pos[0], -cam.pos[1], -cam.pos[2]);
    glDepthMask(GL_TRUE);
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glDisable(GL_FOG); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST);
    art::gManual = true;
    for (const WorldItem& it : gItems) {
        if (!frustumSphere(it.x, it.y + 0.25f, it.z, 0.6f)) continue;
        float br;
        if (gInCave) {
            float la[3];
            cave::lightAt(gCaveL, it.x - gSite.ox, it.y - gSite.oy + 0.3f, it.z - gSite.oz, la);
            br = std::fmin(1.25f, 0.42f + 1.5f * (la[0] + la[1] + la[2]) / 3.0f);
        } else {
            br = std::fmin(1.15f, std::fmax(0.30f, 0.30f + 1.2f * (env.ambient[0] + env.ambient[1] + env.ambient[2]) / 3.0f));
        }
        art::gBright = br;
        glPushMatrix();
        glTranslatef(it.x, it.y + 0.26f + 0.03f * std::sin(it.rot * 0.05f), it.z);
        glRotatef(it.rot, 0.0f, 1.0f, 0.0f);
        glScalef(0.42f, 0.42f, 0.42f);
        art::drawItem(it.s.id, gTorchLit);
        glPopMatrix();
    }
    art::gBright = 1.0f;
    glPopMatrix();
}

// ----------------------------------------------------------------- v0.22.3: agua (mar e lagos)
// Plano unico no nivel do mar (y = gYoff) em aneis concentricos em torno da camera (~350 vertices recalculados por quadro). A cor de cada vertice
// mistura o fundo escuro com o ceu pelo angulo de visada (Fresnel barato): perto olha-se para dentro d'agua, no horizonte ela vira o ceu.
// Desenhada por ultimo (depois de arvores/NPCs), com teste de profundidade e sem escrever nela.
// ----------------------------------------------------------------- v0.23.0: AGUA UNIFICADA (oceano + rios + lagos) - ondas de Gerstner no vertex shader, guiadas pelo mapa de ventos
// Malha do mar: quadrados aninhados centrados na camera (1/2/4/8 m ate +-32/80/200/480 m; Media: o dobro), VBO estatico unico, coordenadas RELATIVAS a camera.
// Rios e lagos (malhas da janela/fitas distantes) usam O MESMO fragment shader do mar (cor, Fresnel, brilho, bruma, profundidade): na foz o rio vira mar sem emenda
// (a altura e a amplitude das ondas entram aos poucos quando o nivel d'agua do rio chega perto do nivel do mar; ver vRt). Correnteza = direcao do leito por vertice.
// Campo de profundidade/distancia a costa: textura 96x96 (4 m, +-192 m; canais L = profundidade/16 m, A = distancia a costa/192 m), montada em fatias a partir de terrainH.
// Fase das ondas: estado persistente por onda; quando a direcao do vento gira, a fase e compensada NO PONTO DO JOGADOR (as cristas nao saltam).
const char* kSeaCommonVS = R"GLSL(#version 120
uniform vec2 uCam; uniform float uY, uAmpK, uHigh, uVtf, uPres;
uniform vec4 uW0, uW1, uW2, uW3, uPh;
uniform sampler2D uDepth; uniform vec3 uDC;
varying vec2 vXZ, vFlow; varying vec3 vN, vP; varying float vFoam, vEdge, vRt, vSp, vDepth, vExp;
vec3 dAt2(vec2 xz) {   // x = profundidade (m), y = distancia a costa (m), z = exposicao ao oceano aberto (0..1)
    vec2 uv = (xz - uDC.xy) / (2.0 * uDC.z) + 0.5;
    vec2 oq = max(abs(uv - 0.5) - 0.5, 0.0);
    vec3 t = texture2D(uDepth, clamp(uv, 0.0, 1.0)).rgb;
    float o = smoothstep(0.0, 0.25, max(oq.x, oq.y));
    return vec3(mix(t.r * 16.0, 16.0, o), mix(t.g * 192.0, 192.0, o), mix(t.b, 1.0, o));
}
void wave(vec4 w, float ph, vec2 xz, float kf, float qs, inout vec3 disp, inout vec3 nrm, inout float crest) {
    float k = length(w.xy); vec2 D = w.xy / k;
    float A0 = w.z * uAmpK, A = w.z * uAmpK * kf;
    float Q = qs / (k * max(A0, 0.02));
    float th = dot(w.xy, xz) + ph, s = sin(th), c = cos(th);
    disp.xz += D * (Q * A * c); disp.y += A * s;
    nrm.xz -= D * (k * A * c); nrm.y -= Q * k * A * s;
    crest += qs * kf * s;
}
// soma das ondas (kf = amplitude 0..1; dd = profundidade, distancia a costa, exposicao): deslocamento, normal e espuma de crista
void seaWaves(vec2 xz, float kf, vec3 dd, out vec3 disp, out vec3 nrm, out float foam) {
    float ex = mix(0.2, 1.0, dd.z);                      // canais/estuarios protegidos: ondas pequenas
    kf *= ex * (0.86 + 0.14 * sin(dot(xz, vec2(0.0121, 0.0173)) + uPh.x * 0.37));   // intensidade varia devagar no espaco (sem padrao repetitivo)
    float qs = 0.22 * smoothstep(0.3, 1.1, uAmpK);
    disp = vec3(0.0); nrm = vec3(0.0); float crest = 0.0;
    wave(uW0, uPh.x, xz, kf, qs, disp, nrm, crest);
    wave(uW1, uPh.y, xz, kf, qs, disp, nrm, crest);
    if (uHigh > 0.5) { wave(uW2, uPh.z, xz, kf, qs, disp, nrm, crest); wave(uW3, uPh.w, xz, kf, qs, disp, nrm, crest); }
    foam = smoothstep(0.74, 0.98, crest) * smoothstep(0.7, 1.3, uAmpK) * 0.7 * (0.3 + 0.7 * dd.z);
    if (uHigh > 0.5 && uVtf > 0.5 && dd.x < 9.0 && dd.z > 0.05) {   // arrebentacao SO em costa exposta ao oceano: cristas ~26 m (espacamento irregular), paralelas a costa
        float band = smoothstep(0.15, 1.6, dd.x) * (1.0 - smoothstep(2.8, 8.0, dd.x)) * (1.0 + 0.5 * smoothstep(7.0, 3.0, dd.x)) * kf * dd.z * (0.75 + 0.25 * sin(dot(xz, vec2(0.021, -0.017)) + 1.7));
        if (band > 0.0) {
            vec2 g = vec2(dAt2(xz + vec2(6.0, 0.0)).y - dAt2(xz - vec2(6.0, 0.0)).y, dAt2(xz + vec2(0.0, 6.0)).y - dAt2(xz - vec2(0.0, 6.0)).y);
            float gl = length(g); vec2 sd = gl > 1e-4 ? -g / gl : vec2(0.0);
            float kS = 0.2417, A0 = max(0.55 * uAmpK, 0.2), A = A0 * band, Qe = 0.85 / (kS * A0);
            float sw = dd.y + 3.2 * sin(dot(xz, vec2(0.037, 0.051))) + 1.9 * sin(dot(xz, vec2(-0.083, 0.061)) + 2.0);   // jitter de fase: espacamento nao uniforme
            float th = -kS * (sw + 2.5 * sin(dot(xz, vec2(0.0113, 0.0071)) + uPh.y * 0.11)) + uW3.w * (1.0 + 0.07 * sin(dot(xz, vec2(0.0049, -0.0083)))), s = sin(th), c = cos(th);
            disp.xz += sd * (Qe * A * c); disp.y += A * s;
            nrm.xz -= sd * (kS * A * c); nrm.y -= Qe * kS * A * s;
            foam = max(foam, band * smoothstep(0.82, 0.98, s) * smoothstep(0.3, 2.0, dd.x) * 0.3);   // quebra so em raso, espuma some perto da margem (a faixa fina cuida disso)
        }
        // avanco/recuo da lamina d'agua sobre a praia (so costa exposta): sobe o plano na beira e a linha d'agua anda sobre a areia
        float swv = dd.z * kf * (0.05 + 0.09 * uAmpK) * (0.5 + 0.5 * sin(-0.30 * dd.y + uW3.w * 0.85 + 1.5 * sin(dot(xz, vec2(0.029, 0.017))))) * (1.0 - smoothstep(0.4, 2.2, dd.x));
        disp.y += swv;
    }
}
)GLSL";
const char* kSeaVertMain = R"GLSL(
void main() {   // malha do mar (quadrados aninhados, coordenadas relativas a camera)
    vec2 rel = gl_Vertex.xy; vec2 xz = uCam + rel;
    float dist = max(abs(rel.x), abs(rel.y));
    float fade = 1.0 - smoothstep(280.0, 470.0, dist);
    vec3 dd = vec3(16.0, 192.0, 1.0);
    if (uVtf > 0.5) dd = dAt2(xz);
    float sh = mix(0.45, 1.0, smoothstep(0.3, 6.0, dd.x));
    vec3 disp, nrm; float foam;
    seaWaves(xz, fade * sh * uPres, dd, disp, nrm, foam);
    vec3 P = vec3(xz.x + disp.x, uY + disp.y, xz.y + disp.z);
    vXZ = xz; vP = P; vFoam = foam; vEdge = 1.0 - smoothstep(330.0, 470.0, dist);
    vN = vec3(nrm.x, 1.0 + nrm.y, nrm.z); vRt = 0.0; vFlow = vec2(0.0); vSp = 0.0; vDepth = 8.0; vExp = dd.z;
    gl_Position = gl_ModelViewProjectionMatrix * vec4(P, 1.0);
}
)GLSL";
const char* kRivVertMain = R"GLSL(
void main() {   // rios e lagos: vertices locais (x, y, z); gl_MultiTexCoord0 = correnteza (m/s); gl_Color.r = profundidade/8
    vec3 pw = gl_Vertex.xyz;
    float rt = smoothstep(0.25, 3.0, pw.y - uY);    // 0 = ao nivel do mar (foz: vira oceano), 1 = rio/lago acima do mar
    float dist = max(abs(pw.x - uCam.x), abs(pw.z - uCam.y));
    float fade = 1.0 - smoothstep(280.0, 470.0, dist);
    vec3 dd = vec3(16.0, 192.0, 1.0);
    if (uVtf > 0.5) dd = dAt2(pw.xz);
    float sh = mix(0.45, 1.0, smoothstep(0.3, 6.0, dd.x));
    vec3 disp, nrm; float foam;
    seaWaves(pw.xz, (1.0 - rt) * fade * sh * uPres, dd, disp, nrm, foam);
    vec3 P = vec3(pw.x + disp.x * (1.0 - rt), mix(uY + disp.y, pw.y, rt), pw.z + disp.z * (1.0 - rt));
    vXZ = pw.xz; vP = P; vFoam = foam * (1.0 - rt); vEdge = 1.0; vRt = rt;
    vN = mix(vec3(nrm.x, 1.0 + nrm.y, nrm.z), vec3(0.0, 1.0, 0.0), rt);
    vFlow = gl_MultiTexCoord0.xy * (0.35 + 0.65 * smoothstep(0.0, 1.0, rt + 0.0)) ; vSp = length(vFlow);   // a correnteza perde forca ao entrar no mar (rt -> 0)
    vDepth = gl_Color.r * 8.0; vExp = dd.z;
    gl_Position = gl_ModelViewProjectionMatrix * vec4(P, 1.0);
}
)GLSL";
const char* kSeaFragSrc = R"GLSL(#version 120
uniform vec3 uCam3, uLdir, uLcol, uSky, uZen, uDeep, uShal, uRiv, uRivSh; uniform float uAmb, uTime, uAmpK, uTurb;
uniform vec2 uWdir; uniform sampler2D uNrm, uDepth; uniform vec3 uDC;
varying vec2 vXZ, vFlow; varying vec3 vN, vP; varying float vFoam, vEdge, vRt, vSp, vDepth, vExp;
void main() {
    vec3 toC = uCam3 - vP; float dist = length(toC); vec3 V = toC / dist;
    vec3 N = normalize(vN);
    float rt = vRt;
    float fl = length(vFlow);
    bool river = rt > 0.01 && fl > 0.01;
    vec2 fd = fl > 0.01 ? vFlow / fl : uWdir;
    float spd = fl > 0.01 ? fl : 0.0;
    // micro-ondulacao: mar = vento; rio = arrastada pela correnteza do leito; lago = vento fraco
    vec2 v1 = mix(uWdir * 0.035, fd * (spd * 0.085), rt * step(0.01, fl));
    vec2 v2 = mix(vec2(-uWdir.y, uWdir.x) * 0.02 - uWdir * 0.012, fd * (spd * 0.19 * 0.8), rt * step(0.01, fl));
    vec4 a = texture2D(uNrm, vXZ * 0.06 - v1 * uTime * 0.7);
    vec4 b = texture2D(uNrm, vXZ * 0.14 - v2 * uTime * 0.7);
    vec4 c2 = texture2D(uNrm, vXZ * 0.031 + vec2(0.37, 0.11) + v1 * uTime * 0.3);   // 3a camada em escala nao multipla: quebra repeticao
    float mf = 1.0 - smoothstep(60.0, 320.0, dist);
    float ms = mix(uAmpK, river ? 0.6 + 0.12 * spd : 0.32 + 0.12 * uAmpK, rt);   // lago: calmo
    N = normalize(N + vec3((a.x + b.x + c2.x * 0.7 - 1.35), 0.0, (a.y + b.y + c2.y * 0.7 - 1.35)) * (0.28 * mf * (0.55 + 0.45 * ms)));
    vec2 uv = (vXZ - uDC.xy) / (2.0 * uDC.z) + 0.5;
    vec2 oq = max(abs(uv - 0.5) - 0.5, 0.0);
    vec3 dt = texture2D(uDepth, clamp(uv, 0.0, 1.0)).rgb;
    float oo = smoothstep(0.0, 0.25, max(oq.x, oq.y));
    float d = mix(dt.r * 16.0, 16.0, oo), sdist = mix(dt.g * 192.0, 192.0, oo);
    float cosv = max(dot(N, V), 0.0);
    float fres = 0.03 + 0.97 * pow(1.0 - cosv, 5.0);
    vec3 R = reflect(-V, N);
    vec3 refl = mix(uSky, uZen, sqrt(clamp(R.y, 0.0, 1.0)));
    // corpo d'agua: mar = raso (turquesa) -> fundo; rio/lago = tom do bioma, claro e translucido na margem, escuro no fundo
    float dR = mix(vDepth, d, 1.0 - rt);
    vec3 seaBody = mix(uShal, uDeep, smoothstep(0.3, 9.0, d));
    vec3 rivBody = mix(uRivSh, uRiv, smoothstep(0.0, 2.5, vDepth));
    vec3 body = mix(seaBody, rivBody, rt);
    vec3 col = mix(body, refl, clamp(fres * 0.80 + 0.08, 0.0, 1.0));
    vec3 H = normalize(uLdir + V);
    float nh = max(dot(N, H), 0.0);
    float sk = mix(1.0, 0.55, rt);   // brilho mais suave em rio/lago (menos "espelho")
    col += uLcol * sk * (pow(nh, 110.0) * 0.75 + pow(nh, 12.0) * 0.07);
    // espuma: crista (mar), lavagem da praia (irregular, avanca e recua), corredeiras (rio rapido); margens de rio/lago: franja fina
    float Ef = mix(dt.b, 1.0, oo);
    float ph = uTime * 0.85 + dot(vXZ, vec2(0.043, 0.029)) + 1.3 * sin(dot(vXZ, vec2(-0.021, 0.017)));
    float wash = 0.5 + 0.5 * sin(ph);                                         // 0 = recuo, 1 = avanco
    float front = (0.5 + (0.5 + 2.4 * uAmpK) * wash) * mix(0.35, 1.0, Ef);    // posicao da frente da lamina d'agua (m da margem)
    float fr = smoothstep(front - 1.3, front - 0.15, sdist) * (1.0 - smoothstep(front - 0.15, front + 0.55, sdist));
    float film = exp(-max(front - sdist, 0.0) * 0.55) * (1.0 - smoothstep(front - 0.1, front + 0.3, sdist)) * (0.35 + 0.65 * (1.0 - wash));   // pelicula que se desfaz no recuo
    float shore = (fr * 0.75 + film * 0.25) * (1.0 - rt) * (0.25 + 0.75 * Ef) * (0.6 + 0.4 * sin(uTime * 1.3 + a.a * 6.0 + dot(vXZ, vec2(-0.057, 0.071))));
    float wetK = (1.0 - rt) * (1.0 - smoothstep(0.0, front + 1.6, sdist)) * (0.4 + 0.6 * (1.0 - wash));   // areia molhada logo depois do recuo
    float edgeF = (1.0 - smoothstep(0.0, 0.5, vDepth)) * rt * 0.5;   // franja de espuma/lama na margem do rio e do lago
    float rapid = smoothstep(3.2, 5.0, spd) * rt * 0.55;
    float fn = texture2D(uNrm, vXZ * 0.045 - fd * (spd * 0.045 * uTime) + uWdir * (uTime * 0.01) * (1.0 - rt)).a * 0.6 + b.a * 0.5;
    float foam = clamp(vFoam * 1.25 + shore + rapid + edgeF, 0.0, 1.0);
    float thr = 1.0 - foam * 0.45;
    float mask = smoothstep(thr - 0.07, thr + 0.07, fn) * smoothstep(0.05, 0.25, foam);
    col = mix(col, vec3(0.30, 0.25, 0.17) * (0.35 + 0.65 * uAmb), wetK * 0.6);
    col = mix(col, vec3(0.92, 0.96, 1.0) * (0.35 + 0.65 * uAmb), mask * 0.8);
    // transparencia: o fundo aparece onde e raso, conforme a turbidez
    float Dv = 0.6 + 3.0 * (1.0 - uTurb);
    float alphaR = mix(0.25, 0.95, smoothstep(0.0, Dv, dR));
    float alpha = mix(mix(0.38, 0.95, smoothstep(0.1, 3.5, d)), alphaR, rt);
    alpha = mix(alpha, 0.2, wetK * 0.6);
    alpha = max(alpha, max(fres * 0.9, mask));
    float f = 0.8 * (1.0 - exp(-dist * 0.00018));
    col = mix(col, uSky, f);
    alpha = mix(alpha, 1.0, f * 0.5) * vEdge;
    gl_FragColor = vec4(col, alpha);
}
)GLSL";

struct Sea {
    GLuint prog = 0, progR = 0, vbo = 0, ibo = 0, nrmTex = 0, depTex = 0;
    int nIdx = 0, tierBuilt = -1; bool vtf = false, ok = false, bufOk = false;
    std::vector<float> vtx; std::vector<uint16_t> idx;
    static constexpr int N = 96; static constexpr float kCell = 4.0f;
    uint8_t cur[N * N * 3] = {}, stage[N * N * 3] = {};   // R = profundidade/16 m, G = distancia a costa/192 m, B = exposicao ao oceano aberto (0..1)
    int erow = -1;   // linha da etapa de exposicao (-1 = nao esta nessa etapa)
    double cGx = 0.0, cGz = 0.0, bGx = 0.0, bGz = 0.0;
    bool have = false, building = false; int row = 0; bool anySea = false, stageSea = false; double bOx = 1e18, bOz = 1e18, cOx = 1e18, cOz = 1e18;
    float pres = 0.0f; double t = 0.0; Uint32 lastTicks = 0;
    float wu = 1.0f, wv = 0.0f, wsp = 4.0f; bool wInit = false;
    // ondas (estado persistente)
    double kx[4] = {}, kz[4] = {}, phi[4] = {}; bool phInit = false;
    float W[4][4] = {}, Ph[4] = {}, ampK = 0.5f;   // do ultimo quadro (CPU: seaHeightAt)
    float riv[3] = {0.075f, 0.25f, 0.235f}, rivSh[3] = {0.16f, 0.36f, 0.30f}, turb = 0.35f; bool tintInit = false;   // cor/turbidez dos rios e lagos pelo bioma (suavizadas no tempo)
    uint8_t isR[N * N] = {}, stageR[N * N] = {};   // texel pertence a rio/lago (classificacao do corpo d'agua)
} gSea;
typedef void (*PFNBINDBUF)(GLenum, GLuint); typedef void (*PFNGENBUF)(GLsizei, GLuint*); typedef void (*PFNBUFDATA)(GLenum, ptrdiff_t, const void*, GLenum);
PFNBINDBUF pBindBuf = nullptr; PFNGENBUF pGenBuf = nullptr; PFNBUFDATA pBufData = nullptr;

void seaBuildMesh(int tier) {
    Sea& S = gSea;
    const float m = tier >= kTierHigh ? 1.0f : 2.0f;
    const float sp[4] = {1.0f * m, 2.0f * m, 4.0f * m, 8.0f * m}, in[4] = {0.0f, 32.0f, 80.0f, 200.0f}, out[4] = {32.0f, 80.0f, 200.0f, 480.0f};
    S.vtx.clear(); S.idx.clear();
    for (int r = 0; r < 4; ++r) {
        const int n = int(out[r] / sp[r]), nin = int(in[r] / sp[r]);
        std::vector<int> id(size_t(2 * n + 1) * size_t(2 * n + 1), -1);
        auto vid = [&](int i, int j) {
            int& q = id[size_t(j + n) * size_t(2 * n + 1) + size_t(i + n)];
            if (q < 0) { q = int(S.vtx.size() / 2); S.vtx.push_back(float(i) * sp[r]); S.vtx.push_back(float(j) * sp[r]); }
            return q;
        };
        for (int j = -n; j < n; ++j)
            for (int i = -n; i < n; ++i) {
                if (i >= -nin && i < nin && j >= -nin && j < nin) continue;
                const int a = vid(i, j), b = vid(i + 1, j), c = vid(i, j + 1), d = vid(i + 1, j + 1);
                const int q[6] = {a, c, b, b, c, d};
                for (int k = 0; k < 6; ++k) S.idx.push_back(uint16_t(q[k]));
            }
    }
    S.nIdx = int(S.idx.size()); S.tierBuilt = tier;
    if (S.bufOk) {
        pBindBuf(0x8892, S.vbo); pBufData(0x8892, ptrdiff_t(S.vtx.size() * sizeof(float)), S.vtx.data(), 0x88E4);
        pBindBuf(0x8893, S.ibo); pBufData(0x8893, ptrdiff_t(S.idx.size() * sizeof(uint16_t)), S.idx.data(), 0x88E4);
        pBindBuf(0x8892, 0); pBindBuf(0x8893, 0);
    }
}
void seaInit() {
    Sea& S = gSea;
    if (!gShaderOK) return;
    const std::string common(kSeaCommonVS);
    S.prog = buildProgram((common + kSeaVertMain).c_str(), kSeaFragSrc);
    S.progR = buildProgram((common + kRivVertMain).c_str(), kSeaFragSrc);
    if (!S.prog || !S.progR) { std::fprintf(stderr, "Oceano: shader indisponivel (fica o mar plano).\n"); S.prog = 0; return; }
    GLint vt = 0; glGetIntegerv(0x8B4C /*MAX_VERTEX_TEXTURE_IMAGE_UNITS*/, &vt); S.vtx.reserve(40000); S.vtf = vt > 0;
    S.bufOk = loadFn(pGenBuf, "glGenBuffers") && loadFn(pBindBuf, "glBindBuffer") && loadFn(pBufData, "glBufferData");
    if (S.bufOk) { pGenBuf(1, &S.vbo); pGenBuf(1, &S.ibo); }
    constexpr int T = 64; static uint8_t px[T * T * 4];
    auto hgt = [&](int x, int y) {
        const float u = float(x) / T * 6.2831853f, v = float(y) / T * 6.2831853f;
        return 0.50f * std::sin(u * 2.0f + 0.7f * std::sin(v)) * std::cos(v * 3.0f + 1.1f) + 0.35f * std::sin(u * 5.0f + v * 3.0f + 1.3f) + 0.25f * std::cos(v * 7.0f - u * 4.0f + 0.4f) + 0.15f * std::sin(u * 11.0f + v * 9.0f);
    };
    auto fh = [&](int x, int y) {
        const float u = float(x) / T * 6.2831853f, v = float(y) / T * 6.2831853f;
        return 0.5f + 0.25f * std::sin(u * 3.0f + 2.0f * std::sin(v * 2.0f + 1.0f)) + 0.2f * std::sin(v * 4.0f + u * 2.0f + 0.5f) + 0.12f * std::cos(u * 9.0f - v * 7.0f);
    };
    for (int y = 0; y < T; ++y)
        for (int x = 0; x < T; ++x) {
            const float dx = hgt((x + 1) % T, y) - hgt((x + T - 1) % T, y), dy = hgt(x, (y + 1) % T) - hgt(x, (y + T - 1) % T);
            uint8_t* o = &px[(y * T + x) * 4];
            o[0] = uint8_t(std::fmax(0.0f, std::fmin(255.0f, 128.0f + dx * 70.0f))); o[1] = uint8_t(std::fmax(0.0f, std::fmin(255.0f, 128.0f + dy * 70.0f)));
            o[2] = 255; o[3] = uint8_t(std::fmax(0.0f, std::fmin(255.0f, fh(x, y) * 255.0f)));
        }
    glGenTextures(1, &S.nrmTex); glBindTexture(GL_TEXTURE_2D, S.nrmTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, T, T, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glGenTextures(1, &S.depTex); glBindTexture(GL_TEXTURE_2D, S.depTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, Sea::N, Sea::N, 0, kGLRGB, GL_UNSIGNED_BYTE, S.cur);
    glBindTexture(GL_TEXTURE_2D, 0);
    S.ok = true;
}
// campo costeiro em fatias: profundidade e classe do corpo d'agua (rio/lago) por amostragem; depois distancia a costa (transformada 3-4) e EXPOSICAO ao oceano aberto
// (16 raios de 192 m; um raio conta como "aberto" se atravessa so agua e termina no mar - nao em rio/lago; canais protegidos e estuarios sobem aos poucos perto da foz)
void seaDepthStep(const Camera& cam) {
    Sea& S = gSea;
    constexpr int N = Sea::N;
    const double gx = gOx + double(cam.pos[0]), gz = gOz + double(cam.pos[2]);
    if (gHeight.empty()) return;
    if (S.building && (S.bOx != gOx || S.bOz != gOz)) { S.building = false; S.erow = -1; }
    if (!S.building) {
        if (!S.have || S.cOx != gOx || S.cOz != gOz || std::fabs(macro::wrapD(gx - S.cGx)) > 56.0 || std::fabs(gz - S.cGz) > 56.0) {
            S.building = true; S.row = 0; S.erow = -1; S.stageSea = false; S.bOx = gOx; S.bOz = gOz;
            S.bGx = std::floor(gx / 16.0) * 16.0; S.bGz = std::floor(gz / 16.0) * 16.0;
        } else return;
    }
    const float half = N * Sea::kCell * 0.5f;
    if (S.erow < 0) {
        for (int rr = 0; rr < 6 && S.row < N; ++rr, ++S.row)
            for (int i = 0; i < N; ++i) {
                const float lx = float(macro::wrapD(S.bGx - gOx)) - half + (float(i) + 0.5f) * Sea::kCell, lz = float(S.bGz - gOz) - half + (float(S.row) + 0.5f) * Sea::kCell;
                const float dep = gYoff - terrainH(lx, lz);
                if (dep > 0.15f) S.stageSea = true;
                S.stage[(S.row * N + i) * 3] = uint8_t(std::fmax(0.0f, std::fmin(255.0f, dep / 16.0f * 255.0f + 0.5f)));
                uint8_t rv = 0;
                if (macro::gW.ok) {
                    const macro::Water w = macro::water(S.bGx - half + (float(i) + 0.5f) * Sea::kCell, S.bGz - half + (float(S.row) + 0.5f) * Sea::kCell);
                    if (w.fade > 0.5f && (w.anyL || (w.anyR && w.rd < w.rhw + macro::bankW(w.rhw) + 12.0f))) rv = 1;
                }
                S.stageR[S.row * N + i] = rv;
            }
        if (S.row < N) return;
        static int dist[N * N];
        for (int q = 0; q < N * N; ++q) dist[q] = S.stage[q * 3] < 1 ? 0 : 9999;   // so terra de fato (prof. < ~0,03 m): o banco raso submerso NAO vira margem
        for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) {
            int& d = dist[j * N + i];
            if (i > 0) d = std::min(d, dist[j * N + i - 1] + 3);
            if (j > 0) d = std::min(d, dist[(j - 1) * N + i] + 3);
            if (i > 0 && j > 0) d = std::min(d, dist[(j - 1) * N + i - 1] + 4);
            if (i + 1 < N && j > 0) d = std::min(d, dist[(j - 1) * N + i + 1] + 4);
        }
        for (int j = N - 1; j >= 0; --j) for (int i = N - 1; i >= 0; --i) {
            int& d = dist[j * N + i];
            if (i + 1 < N) d = std::min(d, dist[j * N + i + 1] + 3);
            if (j + 1 < N) d = std::min(d, dist[(j + 1) * N + i] + 3);
            if (i + 1 < N && j + 1 < N) d = std::min(d, dist[(j + 1) * N + i + 1] + 4);
            if (i > 0 && j + 1 < N) d = std::min(d, dist[(j + 1) * N + i - 1] + 4);
        }
        for (int q = 0; q < N * N; ++q) S.stage[q * 3 + 1] = uint8_t(std::fmax(0.0f, std::fmin(255.0f, float(dist[q]) / 3.0f * Sea::kCell / 192.0f * 255.0f + 0.5f)));
        S.erow = 0;
        return;
    }
    static float rc[16], rs[16]; static bool rinit = false;
    if (!rinit) { for (int k = 0; k < 16; ++k) { rc[k] = std::cos(2.0f * kPi * float(k) / 16.0f); rs[k] = std::sin(2.0f * kPi * float(k) / 16.0f); } rinit = true; }
    for (int rr = 0; rr < 12 && S.erow < N; ++rr, ++S.erow)
        for (int i = 0; i < N; ++i) {
            uint8_t e = 0;
            if (S.stage[(S.erow * N + i) * 3] >= 1) {
                int open = 0;
                for (int k = 0; k < 16; ++k) {
                    float x = float(i) + 0.5f, y = float(S.erow) + 0.5f; bool blocked = false; int last = S.erow * N + i;
                    for (int st = 0; st < 8; ++st) {
                        x += rc[k] * 6.0f; y += rs[k] * 6.0f;
                        const int ix = int(std::floor(x)), iy = int(std::floor(y));
                        if (ix < 0 || ix >= N || iy < 0 || iy >= N) break;   // chegou a borda do mapa: aberto
                        last = iy * N + ix;
                        if (S.stage[last * 3] < 1) { blocked = true; break; }
                    }
                    if (!blocked && !S.stageR[last]) ++open;
                }
                e = uint8_t(smooth(0.20f, 0.45f, float(open) / 16.0f) * 255.0f + 0.5f);
            }
            S.stage[(S.erow * N + i) * 3 + 2] = e;
        }
    if (S.erow >= N) {
        if (std::getenv("FL_SEADBG")) { long sm = 0, em = 0; for (int q = 0; q < N * N; ++q) { sm += S.stage[q * 3]; em += S.stage[q * 3 + 2]; } std::fprintf(stderr, "SEA mapa: prof media %.1f; exposicao media %.1f\n", double(sm) / (N * N), double(em) / (N * N)); }
        std::memcpy(S.cur, S.stage, sizeof(S.cur)); S.cGx = S.bGx; S.cGz = S.bGz; S.cOx = S.bOx; S.cOz = S.bOz; S.anySea = S.stageSea; S.have = true; S.building = false; S.erow = -1;
        glBindTexture(GL_TEXTURE_2D, S.depTex); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, N, N, kGLRGB, GL_UNSIGNED_BYTE, S.cur); glBindTexture(GL_TEXTURE_2D, 0);
    }
}
// altura do mar (m, relativa ao nivel 0) em coordenadas LOCAIS: a mesma soma de ondas do shader (sem arrebentacao), para boias/objetos flutuantes
float seaHeightAt(float lx, float lz) {
    const Sea& S = gSea;
    float y = 0.0f;
    for (int i = 0; i < 4; ++i) y += S.W[i][2] * S.ampK * std::sin(S.W[i][0] * lx + S.W[i][1] * lz + S.Ph[i]);
    return y * S.pres;
}
// ondas: 4 componentes em torno da direcao do vento; fase persistente com compensacao no ponto da camera quando a direcao muda
void seaUpdateWaves(double cgx, double cgz, float dts) {
    Sea& S = gSea;
    const float wl[4] = {46.0f, 27.0f, 15.0f, 8.5f}, am[4] = {0.55f, 0.30f, 0.15f, 0.07f}, off[4] = {0.0f, 0.31f, -0.47f, 0.87f};
    const float th = std::atan2(S.wv, S.wu);
    S.ampK = std::fmin(1.9f, std::fmax(0.45f, 0.45f + 0.13f * S.wsp)) * (1.0f + 0.6f * gWx.storm);
    const double twoPi = 6.283185307179586;
    for (int i = 0; i < 4; ++i) {
        const double k = twoPi / double(wl[i]), a = double(th + off[i]);
        const double nkx = k * std::cos(a), nkz = k * std::sin(a), om = std::sqrt(9.81 * k) * 0.8;
        if (!S.phInit) S.phi[i] = 0.0;
        else S.phi[i] += (S.kx[i] - nkx) * cgx + (S.kz[i] - nkz) * cgz;   // a fase no ponto da camera nao muda quando k gira
        S.phi[i] -= om * double(dts);
        S.phi[i] = std::fmod(S.phi[i], twoPi);
        S.kx[i] = nkx; S.kz[i] = nkz;
        S.W[i][0] = float(nkx); S.W[i][1] = float(nkz); S.W[i][2] = am[i]; S.W[i][3] = float(om);
        S.Ph[i] = float(std::fmod(S.phi[i] + nkx * gOx + nkz * gOz, twoPi));
    }
    S.phInit = true;
}
// uniformes comuns aos dois programas (mar e rio/lago); devolve false se nao ha o que desenhar
bool seaBegin(const Env& env, const Camera& cam, int tier, float lum, const float deep[3], float warm, float lat) {
    Sea& S = gSea;
    if (!S.ok || tier < kTierMid) return false;
    const Uint32 tk = SDL_GetTicks();
    const float dts = S.lastTicks ? std::fmin(0.25f, float(tk - S.lastTicks) * 0.001f) : 0.016f; S.lastTicks = tk; S.t += double(dts);
    seaDepthStep(cam);
    S.pres += ((S.anySea ? 1.0f : 0.0f) - S.pres) * std::fmin(1.0f, dts * 0.8f);
    const macro::Wind2 wv = macro::windAt(gOx + double(cam.pos[0]), gOz + double(cam.pos[2]));
    if (!S.wInit) { S.wu = wv.u; S.wv = wv.v; S.wsp = std::sqrt(wv.u * wv.u + wv.v * wv.v); S.wInit = true; }
    { const float k = std::fmin(1.0f, dts * 0.15f), sp = std::sqrt(wv.u * wv.u + wv.v * wv.v); const float ux = sp > 0.3f ? wv.u / sp : S.wu, uz = sp > 0.3f ? wv.v / sp : S.wv;
      S.wu += (ux - S.wu) * k; S.wv += (uz - S.wv) * k; const float n = std::sqrt(S.wu * S.wu + S.wv * S.wv); if (n > 1e-4f) { S.wu /= n; S.wv /= n; } S.wsp += (sp - S.wsp) * k; }
    seaUpdateWaves(gOx + double(cam.pos[0]), gOz + double(cam.pos[2]), dts);
    {   // cor e turbidez dos rios/lagos pelo bioma local (suavizadas: nada muda de repente ao cruzar fronteiras)
        const macro::Local Lb = macro::sample(gOx + double(cam.pos[0]), gOz + double(cam.pos[2]));
        float tr[3] = {0.075f, 0.25f, 0.235f}, ts[3] = {0.17f, 0.36f, 0.30f}, tu = 0.35f;   // temperado: verde-azulado
        switch (Lb.biome) {
            case 15: { const float a[3] = {0.075f, 0.095f, 0.045f}, b[3] = {0.14f, 0.15f, 0.07f}; std::memcpy(tr, a, sizeof tr); std::memcpy(ts, b, sizeof ts); tu = 0.95f; break; }   // pantano: escuro, turvo, verde-lama
            case 8: case 7: case 6: { const float a[3] = {0.11f, 0.13f, 0.06f}, b[3] = {0.20f, 0.21f, 0.10f}; std::memcpy(tr, a, sizeof tr); std::memcpy(ts, b, sizeof ts); tu = 0.70f; break; }   // tropical: amarronzado
            case 10: case 12: case 14: case 11: { const float a[3] = {0.27f, 0.25f, 0.15f}, b[3] = {0.38f, 0.34f, 0.20f}; std::memcpy(tr, a, sizeof tr); std::memcpy(ts, b, sizeof ts); tu = 0.65f; break; }   // seco: barrento
            case 1: case 2: case 3: case 13: { const float a[3] = {0.06f, 0.16f, 0.21f}, b[3] = {0.12f, 0.26f, 0.30f}; std::memcpy(tr, a, sizeof tr); std::memcpy(ts, b, sizeof ts); tu = 0.15f; break; }   // frio: limpo, azul-ardosia
            default: break;
        }
        const float k = S.tintInit ? std::fmin(1.0f, dts * 0.35f) : 1.0f; S.tintInit = true;
        for (int q = 0; q < 3; ++q) { S.riv[q] += (tr[q] - S.riv[q]) * k; S.rivSh[q] += (ts[q] - S.rivSh[q]) * k; }
        S.turb += (tu - S.turb) * k;
    }
    (void)lat;
    return true;
}
void seaUniforms(GLuint prog, const Env& env, const Camera& cam, int tier, float lum, const float deep[3], float warm) {
    Sea& S = gSea;
    auto U = [&](const char* n) { return gx.GetUniformLocation(prog, n); };
    gx.UseProgram(prog);
    gx.Uniform2f(U("uCam"), cam.pos[0], cam.pos[2]); gx.Uniform1f(U("uY"), gYoff);
    gx.Uniform1f(U("uAmpK"), S.ampK); gx.Uniform1f(U("uHigh"), tier >= kTierHigh ? 1.0f : 0.0f);
    gx.Uniform1f(U("uVtf"), (tier >= kTierHigh && S.vtf) ? 1.0f : 0.0f); gx.Uniform1f(U("uPres"), S.pres);
    gx.Uniform4f(U("uW0"), S.W[0][0], S.W[0][1], S.W[0][2], S.W[0][3]); gx.Uniform4f(U("uW1"), S.W[1][0], S.W[1][1], S.W[1][2], S.W[1][3]);
    gx.Uniform4f(U("uW2"), S.W[2][0], S.W[2][1], S.W[2][2], S.W[2][3]);
    gx.Uniform4f(U("uW3"), S.W[3][0], S.W[3][1], S.W[3][2], float(std::fmod(-0.9 * S.t, 6.283185307179586)));   // .w = fase da arrebentacao (anda para a praia)
    gx.Uniform4f(U("uPh"), S.Ph[0], S.Ph[1], S.Ph[2], S.Ph[3]);
    gx.Uniform3f(U("uDC"), float(macro::wrapD(S.cGx - gOx)), float(S.cGz - gOz), Sea::N * Sea::kCell * 0.5f);
    gx.Uniform3f(U("uCam3"), cam.pos[0], cam.pos[1], cam.pos[2]);
    const bool moon = env.domMoon > 0.5f; const float lk = smooth(0.02f, 0.22f, env.domDir[1]) * (moon ? 0.5f : 1.0f);
    gx.Uniform3f(U("uLdir"), env.domDir[0], env.domDir[1], env.domDir[2]);
    const float* lc = moon ? env.moon : env.sun;
    gx.Uniform3f(U("uLcol"), lc[0] * lk, lc[1] * lk, lc[2] * lk);
    gx.Uniform3f(U("uSky"), env.sky[0], env.sky[1], env.sky[2]); gx.Uniform3f(U("uZen"), env.zenith[0], env.zenith[1], env.zenith[2]);
    gx.Uniform3f(U("uDeep"), deep[0], deep[1], deep[2]);
    const float kk = 0.25f + 0.9f * lum;
    gx.Uniform3f(U("uShal"), lerp(0.10f, 0.16f, warm) * kk, lerp(0.36f, 0.58f, warm) * kk, lerp(0.36f, 0.52f, warm) * kk);
    gx.Uniform3f(U("uRiv"), S.riv[0] * kk, S.riv[1] * kk, S.riv[2] * kk); gx.Uniform3f(U("uRivSh"), S.rivSh[0] * kk, S.rivSh[1] * kk, S.rivSh[2] * kk); gx.Uniform1f(U("uTurb"), S.turb);
    gx.Uniform1f(U("uAmb"), std::fmin(1.0f, lum)); gx.Uniform1f(U("uTime"), float(S.t));
    gx.Uniform2f(U("uWdir"), S.wu, S.wv);
    gx.Uniform1i(U("uNrm"), 0); gx.Uniform1i(U("uDepth"), 1);
    gx.ActiveTexture(kTex0 + 1); glBindTexture(GL_TEXTURE_2D, S.depTex);
    gx.ActiveTexture(kTex0 + 0); glBindTexture(GL_TEXTURE_2D, S.nrmTex);
    glEnable(GL_TEXTURE_2D);
}
void seaEnd() {
    gx.ActiveTexture(kTex0 + 1); glBindTexture(GL_TEXTURE_2D, 0);
    gx.ActiveTexture(kTex0 + 0); glBindTexture(GL_TEXTURE_2D, 0); glDisable(GL_TEXTURE_2D);
    gx.UseProgram(0);
}
void drawSeaMesh() {
    Sea& S = gSea;
    if (S.pres < 0.02f) return;
    if (S.tierBuilt != gTierNow) seaBuildMesh(gTierNow);
    glEnableClientState(GL_VERTEX_ARRAY);
    if (S.bufOk) { pBindBuf(0x8892, S.vbo); pBindBuf(0x8893, S.ibo); glVertexPointer(2, GL_FLOAT, 0, nullptr); glDrawElements(GL_TRIANGLES, S.nIdx, GL_UNSIGNED_SHORT, nullptr); pBindBuf(0x8892, 0); pBindBuf(0x8893, 0); }
    else { glVertexPointer(2, GL_FLOAT, 0, S.vtx.data()); glDrawElements(GL_TRIANGLES, S.nIdx, GL_UNSIGNED_SHORT, S.idx.data()); }
    glDisableClientState(GL_VERTEX_ARRAY);
}

void drawWater(const Env& env, const Camera& cam) {
    static const float kR[] = {0.0f, 8.0f, 20.0f, 45.0f, 90.0f, 180.0f, 360.0f, 720.0f, 1500.0f, 3200.0f, 7000.0f};
    constexpr int NR = 11, NS = 28;
    const float hy = std::fmax(cam.pos[1] - gYoff, 0.4f);
    const float lum = std::fmin(1.0f, (env.sky[0] + env.sky[1] + env.sky[2]) / 3.0f / 0.77f);
    const double lat = 90.0 - 180.0 * (macro::wrapX(0) * 0.0 + gOz + double(cam.pos[2])) / macro::kWorldH;
    const float warm = smooth(38.0f, 14.0f, float(std::fabs(lat)));   // mares quentes: verde-turquesa (recifes de coral)
    const float kk = 0.25f + 0.9f * lum;
    const float deep[3] = {lerp(0.03f, 0.05f, warm) * kk, lerp(0.13f, 0.36f, warm) * kk, lerp(0.20f, 0.36f, warm) * kk};
        const bool seaOn = gShaderOK && gSea.ok && gSea.prog && seaBegin(env, cam, gTierNow, lum, deep, warm, float(lat));
    const float pres = seaOn ? gSea.pres : 0.0f;
    // v0.23.0: UMA formula de cor para o mar plano, rios e lagos (a mesma do fragment shader: Fresnel entre o corpo d'agua e o ceu + bruma exponencial)
    auto wcol = [&](float dist, float cv, const float body[3], float o[3]) {
        const float fr = 0.03f + 0.97f * std::pow(1.0f - cv, 5.0f), m = std::fmin(1.0f, std::fmax(0.0f, fr * 0.85f + 0.10f)), sq = std::sqrt(std::fmax(0.0f, cv));
        const float hz = 0.8f * (1.0f - std::exp(-dist * 0.00018f));
        for (int q = 0; q < 3; ++q) { const float refl = lerp(env.sky[q], env.zenith[q], sq); o[q] = lerp(lerp(body[q], refl, m), env.sky[q], hz); }
    };
    static float vx[NR * (NS + 1)][2], vc[NR * (NS + 1)][4];
    for (int r = 0; r < NR; ++r) {
        const float rad = kR[r];
        const float dist = std::sqrt(rad * rad + hy * hy), cv = hy / dist;
        float c3[3]; wcol(dist, cv, deep, c3);
        const float hz = 0.8f * (1.0f - std::exp(-dist * 0.00018f));
        // com as ondas ativas o mar plano so aparece alem da malha (borda dissolvida de 250 a 400 m); sem ondas: como antes
        const float a = lerp(0.82f, 1.0f, hz) * lerp(1.0f - pres, 1.0f, smooth(250.0f, 400.0f, rad));
        for (int k = 0; k <= NS; ++k) {
            const float ang = 2.0f * kPi * float(k % NS) / float(NS);
            const int i = r * (NS + 1) + k;
            vx[i][0] = cam.pos[0] + rad * std::cos(ang); vx[i][1] = cam.pos[2] + rad * std::sin(ang);
            vc[i][0] = c3[0]; vc[i][1] = c3[1]; vc[i][2] = c3[2]; vc[i][3] = a;
        }
    }
    static const int wdbg = std::getenv("FL_WDBG") ? std::atoi(std::getenv("FL_WDBG")) : 0;   // diagnostico: 1 = sem mar plano, 2 = sem rios/lagos
    glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_TRIANGLES);
    for (int r = 0; r + 1 < (wdbg == 1 ? 0 : NR); ++r)
        for (int k = 0; k < NS; ++k) {
            const int a = r * (NS + 1) + k, b = a + 1, c = (r + 1) * (NS + 1) + k, d = c + 1;
            const int q[6] = {a, c, b, b, c, d};
            for (int t = 0; t < 6; ++t) { glColor4f(vc[q[t]][0], vc[q[t]][1], vc[q[t]][2], vc[q[t]][3]); glVertex3f(vx[q[t]][0], gYoff, vx[q[t]][1]); }
        }
    glEnd();
    if (seaOn) {   // mar com ondas (Media/Alta)
        seaUniforms(gSea.prog, env, cam, gTierNow, lum, deep, warm);
        drawSeaMesh();
        seaEnd();
        glDisable(GL_LIGHTING); glDisable(GL_FOG); glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    // rios e lagos: Media/Alta com o MESMO shader do mar (foz continua, correnteza pelo leito); Baixa: mesma formula de cor no pipeline fixo
    if ((!gWaterRiv.empty() || !gWaterLake.empty()) && wdbg != 2) {
        if (seaOn) {
            seaUniforms(gSea.progR, env, cam, gTierNow, lum, deep, warm);
            glBegin(GL_TRIANGLES);
            for (size_t q = 0, a = 0; q + 2 < gWaterRiv.size(); q += 3, a += 4) {
                if (a + 3 < gWaterRivA.size()) { glTexCoord2f(gWaterRivA[a] * gWaterRivA[a + 2], gWaterRivA[a + 1] * gWaterRivA[a + 2]); glColor4f(std::fmin(1.0f, gWaterRivA[a + 3] * 0.125f), 0.0f, 0.0f, 1.0f); }   // velocidade = direcao do leito x m/s; cor.r = profundidade/8
                else { glTexCoord2f(0.0f, 0.0f); glColor4f(0.3f, 0.0f, 0.0f, 1.0f); }
                glVertex3f(gWaterRiv[q], gWaterRiv[q + 1], gWaterRiv[q + 2]);
            }
            glTexCoord2f(0.0f, 0.0f); glColor4f(0.35f, 0.0f, 0.0f, 1.0f);   // lagos distantes: ~3 m
            for (size_t q = 0; q + 2 < gWaterLake.size(); q += 3) glVertex3f(gWaterLake[q], gWaterLake[q + 1], gWaterLake[q + 2]);
            glEnd();
            seaEnd();
        } else {
            const float tm = float(SDL_GetTicks()) * 0.001f;
            auto col = [&](float x, float y, float z, float fx, float fz, float sp, float dR) {
                const float dx = cam.pos[0] - x, dz = cam.pos[2] - z, dy = std::fmax(cam.pos[1] - y, 0.3f);
                const float dist = std::sqrt(dx * dx + dz * dz + dy * dy), cv = dy / dist;
                const float rt = smooth(0.25f, 3.0f, y - gYoff);   // 0 na foz (cor do mar), 1 no rio/lago
                const float dvis = smooth(0.0f, 0.6f + 3.0f * (1.0f - gSea.turb), dR);   // 0 = margem rasa (fundo aparece), 1 = fundo escuro
                float body[3]; for (int q = 0; q < 3; ++q) body[q] = lerp(deep[q], lerp(gSea.rivSh[q] * kk, gSea.riv[q] * kk, smooth(0.0f, 2.5f, dR)), rt);
                float c3[3]; wcol(dist, cv, body, c3);
                const float shim = 1.0f + 0.06f * rt * std::sin((x * fx + z * fz) * 0.35f - tm * sp * 0.9f);   // brilho que corre no sentido do leito
                const float hz = 0.8f * (1.0f - std::exp(-dist * 0.00018f));
                glColor4f(c3[0] * shim, c3[1] * shim, c3[2] * shim, lerp(lerp(0.88f, lerp(0.30f, 0.95f, dvis), rt), 1.0f, hz));
            };
            glBegin(GL_TRIANGLES);
            for (size_t q = 0, a = 0; q + 2 < gWaterRiv.size(); q += 3, a += 4) {
                const bool hv = a + 3 < gWaterRivA.size();
                col(gWaterRiv[q], gWaterRiv[q + 1], gWaterRiv[q + 2], hv ? gWaterRivA[a] : 0.0f, hv ? gWaterRivA[a + 1] : 0.0f, hv ? gWaterRivA[a + 2] : 0.0f, hv ? gWaterRivA[a + 3] : 2.5f);
                glVertex3f(gWaterRiv[q], gWaterRiv[q + 1], gWaterRiv[q + 2]);
            }
            for (size_t q = 0; q + 2 < gWaterLake.size(); q += 3) {
                col(gWaterLake[q], gWaterLake[q + 1], gWaterLake[q + 2], 0.0f, 0.0f, 0.0f, 3.0f);
                glVertex3f(gWaterLake[q], gWaterLake[q + 1], gWaterLake[q + 2]);
            }
            glEnd();
        }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// ----------------------------------------------------------------- v0.22.3: mapa-mundo (tecla M) e linha de localizacao
GLuint gMapTex = 0;
constexpr int kMapTW = 2048, kMapTH = 1024;   // v0.22.5: o dobro da grade macro (zoom nitido); borda de bioma com ruido (organica, nao em quadrados de 3,3 km)
void ensureMapTex() {
    if (gMapTex || !macro::gD.ok) return;
    std::vector<uint8_t> img(size_t(kMapTW) * size_t(kMapTH) * 3);
    for (int jy = 0; jy < kMapTH; ++jy)
        for (int ix = 0; ix < kMapTW; ++ix) {
            const double gx = (double(ix) + 0.5) / double(kMapTW) * macro::kWorldW, gz = (double(jy) + 0.5) / double(kMapTH) * macro::kWorldH;
            const double wx = gx + (macro::fbmP(gx, gz, 1100, 2, 71u) - 0.5) * macro::kCell * 1.1, wz = gz + (macro::fbmP(gx, gz, 1100, 2, 73u) - 0.5) * macro::kCell * 1.1;   // contorno organico
            const int i = int(std::floor(macro::wrapX(wx) / macro::kCell)), j = std::min(macro::kH - 1, std::max(0, int(std::floor(wz / macro::kCell))));
            const int b = macro::biomeCell(i, j);
            const float hh = macro::height(gx, gz);
            // sombreamento do relevo: luz do noroeste (diferenca da altura vizinha, bicubica)
            const float d0 = float(macro::kCell) * 0.7f;
            const float sh = (macro::height(gx - d0, gz - d0) - macro::height(gx + d0, gz + d0)) * 0.0035f;
            float c[3];
            if (b == macro::kOcean) {
                const float d = smooth(0.0f, 230.0f, -hh);
                const float lat = 90.0f - 180.0f * float(gz / macro::kWorldH);
                const float warm = smooth(32.0f, 14.0f, std::fabs(lat)) * smooth(60.0f, 2.0f, -hh);   // recife de coral: agua rasa e quente
                const float sea[3] = {lerp(0.114f, 0.059f, d), lerp(0.306f, 0.090f, d), lerp(0.847f, 0.165f, d)};   // #1D4ED8 -> #0F172A
                const float coral[3] = {0.282f, 0.792f, 0.894f};   // #48CAE4
                for (int q = 0; q < 3; ++q) c[q] = lerp(sea[q], coral[q], warm);
            } else {
                const uint32_t rgb = macro::kBiome[b].rgb;
                c[0] = float((rgb >> 16) & 255) / 255.0f; c[1] = float((rgb >> 8) & 255) / 255.0f; c[2] = float(rgb & 255) / 255.0f;
                const float k = 1.0f + std::fmax(-0.18f, std::fmin(0.18f, sh));
                for (int q = 0; q < 3; ++q) c[q] = std::fmin(1.0f, c[q] * k);
                const int ri = int(std::floor(macro::wrapX(gx) / macro::kCell)), rj = std::min(macro::kH - 1, int(std::floor(gz / macro::kCell)));
                (void)ri; (void)rj;
            }
            uint8_t* o = &img[(size_t(jy) * size_t(kMapTW) + size_t(ix)) * 3];
            for (int q = 0; q < 3; ++q) o[q] = uint8_t(std::fmax(0.0f, std::fmin(1.0f, c[q])) * 255.0f + 0.5f);
        }
    if (macro::gW.ok) {   // v0.22.6: rios (polilinhas reais) e lagos (mascara) sobre o mapa
        const auto put = [&](int x, int y, float r, float g, float b) {
            if (y < 0 || y >= kMapTH) return; x = ((x % kMapTW) + kMapTW) % kMapTW;
            uint8_t* o = &img[(size_t(y) * size_t(kMapTW) + size_t(x)) * 3]; o[0] = uint8_t(r * 255.0f); o[1] = uint8_t(g * 255.0f); o[2] = uint8_t(b * 255.0f);
        };
        for (int jy = 0; jy < kMapTH; ++jy)
            for (int ix = 0; ix < kMapTW; ++ix) {
                bool lk = false;
                for (int q = 0; q < 4 && !lk; ++q) lk = macro::gW.lake[size_t(jy * 2 + (q >> 1)) * size_t(waterdata::kW) + size_t(ix * 2 + (q & 1))] != 0;
                if (lk) put(ix, jy, 0.10f, 0.36f, 0.80f);
            }
    }
    glGenTextures(1, &gMapTex);
    glBindTexture(GL_TEXTURE_2D, gMapTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x2901);   // GL_REPEAT: o globo envolve em x
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);   // GL_CLAMP_TO_EDGE
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, kMapTW, kMapTH, 0, GL_RGB, GL_UNSIGNED_BYTE, img.data());
}
// Fronteiras dos reinos: arestas entre celulas macro de reinos diferentes (ambos > 0), encadeadas em polilinhas e suavizadas (Chaikin x3)
// rios do mapa (so os caminhos originais, sem as minhocas), em 5 classes de largura, desenhados como linhas com a largura REAL (min. 1,5 px)
std::vector<float> gMapRiv[5];
constexpr float kMapRivHw[5] = {8.0f, 30.0f, 80.0f, 170.0f, 320.0f};
void buildMapRivers() {
    if (!gMapRiv[0].empty() || !gMapRiv[1].empty() || !gMapRiv[2].empty() || !gMapRiv[3].empty() || !gMapRiv[4].empty() || !macro::gW.ok) return;
    const macro::WaterData& W = macro::gW;
    for (uint32_t p = 0; p < W.origPaths; ++p) {
        const uint32_t a = W.pstart[p], e = W.pstart[p + 1] - 1;
        for (uint32_t k = a; k < e;) {
            const uint32_t k2 = std::min(e, k + 3);
            const float hw = 0.5f * (W.vhw[k] + W.vhw[k2]);
            const int c = hw < 18.0f ? 0 : hw < 52.0f ? 1 : hw < 120.0f ? 2 : hw < 240.0f ? 3 : 4;
            const double x0 = W.vx[k], x1 = x0 + macro::wrapD(double(W.vx[k2]) - x0);
            gMapRiv[c].push_back(float(x0)); gMapRiv[c].push_back(W.vz[k]); gMapRiv[c].push_back(float(x1)); gMapRiv[c].push_back(W.vz[k2]);
            k = k2;
        }
    }
}
std::vector<std::vector<std::pair<double, double>>> gBorders;   // metros globais (x desenrolado)
void buildBorders() {
    if (!gBorders.empty() || !macro::gD.ok) return;
    const int W = macro::kW, H = macro::kH;
    auto K = [&](int i, int j) { return (j < 0 || j >= H) ? 0 : int(macro::gD.k[macro::at(i, j)]); };
    // cantos (i, j), i em [0,W), j em [0,H]; aresta = (canto, direcao): 0 = horizontal (i,j)->(i+1,j), 1 = vertical (i,j)->(i,j+1)
    struct E { int a, b; bool used; };   // ids de canto = j*W+i
    std::vector<E> es;
    for (int j = 0; j <= H; ++j)
        for (int i = 0; i < W; ++i) {
            const int k1 = K(i, j - 1), k2 = K(i, j);
            if (j > 0 && j < H && k1 > 0 && k2 > 0 && k1 != k2) es.push_back({j * W + i, j * W + (i + 1) % W, false});
            if (j < H) { const int l = K(i - 1, j), r = K(i, j); if (l > 0 && r > 0 && l != r) es.push_back({j * W + i, (j + 1) * W + i, false}); }
        }
    std::vector<std::vector<int>> adj(size_t(W) * size_t(H + 1));
    for (size_t e = 0; e < es.size(); ++e) { adj[size_t(es[e].a)].push_back(int(e)); adj[size_t(es[e].b)].push_back(int(e)); }
    auto walk = [&](int startCorner, int firstEdge) {
        std::vector<std::pair<double, double>> pl;
        int cur = startCorner, e = firstEdge;
        double ux = double(cur % W), uz = double(cur / W);
        pl.push_back({ux, uz});
        while (e >= 0 && !es[size_t(e)].used) {
            es[size_t(e)].used = true;
            const int nxt = es[size_t(e)].a == cur ? es[size_t(e)].b : es[size_t(e)].a;
            int di = nxt % W - cur % W; if (di > W / 2) di -= W; if (di < -W / 2) di += W;
            ux += di; uz += double(nxt / W - cur / W);
            pl.push_back({ux, uz});
            cur = nxt;
            e = -1;
            if (adj[size_t(cur)].size() == 2) for (int c : adj[size_t(cur)]) if (!es[size_t(c)].used) e = c;
        }
        return pl;
    };
    std::vector<std::vector<std::pair<double, double>>> raw;
    for (size_t c = 0; c < adj.size(); ++c)   // primeiro as pontas e juncoes (grau != 2)
        if (adj[c].size() != 2) for (int e : adj[c]) if (!es[size_t(e)].used) raw.push_back(walk(int(c), e));
    for (size_t e = 0; e < es.size(); ++e) if (!es[e].used) raw.push_back(walk(es[e].a, int(e)));   // lacos fechados
    for (auto& p : raw) {
        for (int it = 0; it < 3; ++it) {
            std::vector<std::pair<double, double>> q; q.push_back(p.front());
            for (size_t k = 0; k + 1 < p.size(); ++k) {
                q.push_back({0.75 * p[k].first + 0.25 * p[k + 1].first, 0.75 * p[k].second + 0.25 * p[k + 1].second});
                q.push_back({0.25 * p[k].first + 0.75 * p[k + 1].first, 0.25 * p[k].second + 0.75 * p[k + 1].second});
            }
            q.push_back(p.back()); p = q;
        }
        for (auto& v : p) { v.first *= macro::kCell; v.second *= macro::kCell; }
        gBorders.push_back(std::move(p));
    }
    if (std::getenv("FL_PHASELOG")) std::fprintf(stderr, "fronteiras: %zu polilinhas (%zu arestas)\n", gBorders.size(), es.size());
}
// visao do mapa: centro (m) e zoom (1 = mundo inteiro na largura)
double gMapZoom = 1.0, gMapCx = macro::kWorldW * 0.5, gMapCz = macro::kWorldH * 0.5;
bool gMapDrag = false;
void mapClamp() {
    gMapZoom = std::fmax(1.0, std::fmin(96.0, gMapZoom));
    const double hv = macro::kWorldH / gMapZoom;
    gMapCz = std::fmax(hv * 0.5, std::fmin(macro::kWorldH - hv * 0.5, gMapCz));
    gMapCx = macro::wrapX(gMapCx);
}
struct MapRect { float x, y, w, h; };
MapRect mapRect(int w, int h) {
    float mw = float(w) * 0.94f, mh = mw * 0.5f;
    if (mh > float(h) * 0.74f) { mh = float(h) * 0.74f; mw = mh * 2.0f; }
    return {(float(w) - mw) * 0.5f, (float(h) - mh) * 0.5f + float(h) * 0.02f, mw, mh};
}
std::string upperAscii(const char* s) { std::string r(s); for (char& c : r) c = char(std::toupper((unsigned char)c)); return r; }
// texto da localizacao: linha 1 = bioma (e reino); linha 2 = coordenadas (km a partir do canto noroeste do mapa)
std::string locationText(double gx, double gz, bool oneLine = true) {
    char b[200];
    const int bi = macro::biomeAt(gx, gz);
    const int kg = macro::kingdomAt(gx, gz);
    const std::string nm = bi == macro::kOcean ? std::string("MAR") : upperAscii(macro::kBiome[bi].name);
    std::snprintf(b, sizeof b, "%s%s%s%sX %.1f KM  Z %.1f KM", nm.c_str(), kg > 0 ? "  -  REINO DE " : "", kg > 0 ? upperAscii(macrodata::kKingdom[kg]).c_str() : "",
                  oneLine ? "  |  " : "\n", macro::wrapX(gx) / 1000.0, gz / 1000.0);
    return b;
}
void drawHudLoc(int w, int h, double gx, double gz) {
    const std::string t = locationText(gx, gz, false);
    const size_t nl = t.find('\n');
    const std::string l1 = t.substr(0, nl), l2 = t.substr(nl + 1);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const float px = menuLayout(float(w), float(h)).px * 0.55f;
    const float x = float(w) * 0.025f, y = float(h) * 0.03f;
    glBegin(GL_QUADS);
    glColor4f(0.0f, 0.0f, 0.0f, 0.5f);
    emitText(x + px * 0.12f, y + px * 0.12f, l1.c_str(), px); emitText(x + px * 0.12f, y + px * 9.5f + px * 0.12f, l2.c_str(), px * 0.85f);
    glColor4f(1.0f, 1.0f, 1.0f, 0.82f);
    emitText(x, y, l1.c_str(), px);
    glColor4f(1.0f, 1.0f, 1.0f, 0.55f);
    emitText(x, y + px * 9.5f, l2.c_str(), px * 0.85f);
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}
struct MapView { double x0, z0, wv, hv; };
MapView mapView() { const double wv = macro::kWorldW / gMapZoom, hv = macro::kWorldH / gMapZoom; return {gMapCx - wv * 0.5, gMapCz - hv * 0.5, wv, hv}; }
bool mapToWorld(float mx, float my, const MapRect& R, double& gx, double& gz) {
    if (mx < R.x || mx >= R.x + R.w || my < R.y || my >= R.y + R.h) return false;
    const MapView V = mapView();
    gx = macro::wrapX(V.x0 + double(mx - R.x) / double(R.w) * V.wv);
    gz = V.z0 + double(my - R.y) / double(R.h) * V.hv;
    return true;
}
void mapZoomBy(double f, float mx, float my, int ww, int wh) {   // zoom em torno do ponto (mx,my) da janela
    const MapRect R = mapRect(ww, wh);
    double gx = gMapCx, gz = gMapCz;
    const bool inside = mapToWorld(mx, my, R, gx, gz);
    const double fx = inside ? double(mx - R.x) / double(R.w) - 0.5 : 0.0, fz = inside ? double(my - R.y) / double(R.h) - 0.5 : 0.0;
    gMapZoom = std::fmax(1.0, std::fmin(96.0, gMapZoom * f));
    const MapView V = mapView();
    if (inside) { gMapCx = gx - fx * V.wv; gMapCz = gz - fz * V.hv; }
    mapClamp();
}
void drawWorldMap(int w, int h, double pgx, double pgz, int mx, int my) {
    ensureMapTex();
    buildBorders();
    mapClamp();
    glViewport(0, 0, w, h);
    glClearColor(0.02f, 0.03f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const MapRect R = mapRect(w, h);
    const MapView V = mapView();
    const float px = menuLayout(float(w), float(h)).px;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, gMapTex);
    glColor4f(1, 1, 1, 1);
    {
        const float u0 = float(V.x0 / macro::kWorldW), u1 = float((V.x0 + V.wv) / macro::kWorldW), v0 = float(V.z0 / macro::kWorldH), v1 = float((V.z0 + V.hv) / macro::kWorldH);
        glBegin(GL_QUADS);
        glTexCoord2f(u0, v0); glVertex2f(R.x, R.y); glTexCoord2f(u1, v0); glVertex2f(R.x + R.w, R.y);
        glTexCoord2f(u1, v1); glVertex2f(R.x + R.w, R.y + R.h); glTexCoord2f(u0, v1); glVertex2f(R.x, R.y + R.h);
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_SCISSOR_TEST);
    glScissor(int(R.x), int(float(h) - (R.y + R.h)), int(R.w), int(R.h));
    auto toScr = [&](double gx, double gz, float& sx, float& sy) {
        sx = R.x + float(macro::wrapD(gx - gMapCx) / V.wv + 0.5) * R.w; sy = R.y + float((gz - V.z0) / V.hv) * R.h;
    };
    const float mpp = float(V.wv / double(R.w));   // metros por pixel
    // fronteiras dos reinos (polilinhas suavizadas) e estradas. x desenrolado por polilinha (sem salto na emenda do globo); copias em -W, 0, +W
    auto sx1 = [&](double x) { return R.x + float((x - V.x0) / V.wv) * R.w; };
    auto sy1 = [&](double z) { return R.y + float((z - V.z0) / V.hv) * R.h; };
    glEnable(GL_LINE_SMOOTH);
    buildMapRivers();
    glColor4f(0.20f, 0.55f, 0.95f, 1.0f);
    for (int c = 0; c < 5; ++c) {
        glLineWidth(std::fmin(30.0f, std::fmax(1.5f, 2.0f * kMapRivHw[c] / mpp)));
        glBegin(GL_LINES);
        for (int k = -1; k <= 1; ++k) {
            const double off = double(k) * macro::kWorldW;
            for (size_t q = 0; q + 3 < gMapRiv[c].size(); q += 4) {
                const double x0 = double(gMapRiv[c][q]) + off, x1 = double(gMapRiv[c][q + 2]) + off;
                if (std::fmax(x0, x1) < V.x0 || std::fmin(x0, x1) > V.x0 + V.wv) continue;
                const double z0 = double(gMapRiv[c][q + 1]), z1 = double(gMapRiv[c][q + 3]);
                if (std::fmax(z0, z1) < V.z0 || std::fmin(z0, z1) > V.z0 + V.hv) continue;
                glVertex2f(sx1(x0), sy1(z0)); glVertex2f(sx1(x1), sy1(z1));
            }
        }
        glEnd();
    }
    for (int pass = 0; pass < 2; ++pass) {   // contorno escuro + linha clara
    glLineWidth(pass == 0 ? std::fmax(4.5f, px * 0.6f) : std::fmax(2.2f, px * 0.32f));
    if (pass == 0) glColor4f(0.08f, 0.05f, 0.02f, 0.85f); else glColor4f(1.0f, 0.93f, 0.40f, 1.0f);
    for (const auto& pl : gBorders)
        for (int k = -1; k <= 1; ++k) {
            const double off = double(k) * macro::kWorldW;
            const double mnx = pl.front().first + off;
            if (mnx > V.x0 + V.wv + 3.0e6 || mnx < V.x0 - 3.0e6) continue;
            glBegin(GL_LINE_STRIP);
            for (const auto& v : pl) glVertex2f(sx1(v.first + off), sy1(v.second));
            glEnd();
        }
    }
    glLineWidth(std::fmax(1.5f, px * 0.22f));
    glColor4f(1.0f, 0.55f, 0.15f, 1.0f);
    const int step = std::max(1, int(mpp / 700.0f));   // reamostra: nao desenha pontos mais densos que o pixel
    for (int r = 0; r < roaddata::kRoutes; ++r) {
        const int a0 = roaddata::kStart[r], a1 = roaddata::kStart[r + 1];
        if (roaddata::kStone[r]) glColor4f(0.86f, 0.88f, 0.92f, 1.0f); else glColor4f(1.0f, 0.55f, 0.15f, 1.0f);   // pedra: cinza claro (cidade grande); terra: laranja
        for (int k = -1; k <= 1; ++k) {
            const double off = double(k) * macro::kWorldW, x0 = double(roaddata::kXZ[a0 * 2]) + off;
            if (x0 > V.x0 + V.wv + 8.0e5 || x0 < V.x0 - 8.0e5) continue;
            glBegin(GL_LINE_STRIP);
            for (int q = a0; q < a1; q += step) glVertex2f(sx1(double(roaddata::kXZ[q * 2]) + off), sy1(double(roaddata::kXZ[q * 2 + 1])));
            glVertex2f(sx1(double(roaddata::kXZ[(a1 - 1) * 2]) + off), sy1(double(roaddata::kXZ[(a1 - 1) * 2 + 1])));
            glEnd();
        }
    }
    glDisable(GL_LINE_SMOOTH);
    // cidades: bloco quadrado real (480 m) com portoes; no minimo um marcador de 3 px
    glBegin(GL_QUADS);
    for (int i = 0; i < macrodata::kCities; ++i) {
        float sx, sy; toScr(double(macrodata::kCity[i].x), double(macrodata::kCity[i].z), sx, sy);
        if (sx < R.x - 40 || sx > R.x + R.w + 40 || sy < R.y - 40 || sy > R.y + R.h + 40) continue;
        const float half = std::fmax(roaddata::kBig[i] ? 4.5f : 3.0f, 0.5f * macro::kCitySide / mpp);   // cidade grande: marcador maior
        glColor4f(0.05f, 0.04f, 0.03f, 0.95f);
        glVertex2f(sx - half - 1.5f, sy - half - 1.5f); glVertex2f(sx + half + 1.5f, sy - half - 1.5f); glVertex2f(sx + half + 1.5f, sy + half + 1.5f); glVertex2f(sx - half - 1.5f, sy + half + 1.5f);
        glColor4f(0.98f, 0.95f, 0.85f, 1.0f);
        glVertex2f(sx - half, sy - half); glVertex2f(sx + half, sy - half); glVertex2f(sx + half, sy + half); glVertex2f(sx - half, sy + half);
        if (half > 9.0f) {   // portoes: lados abertos (mascara de roaddata::kGates)
            glColor4f(0.55f, 0.15f, 0.10f, 1.0f);
            const float g = half * 0.22f, t = 2.5f;
            const uint8_t m = roaddata::kGates[i];
            if (m & 1) { glVertex2f(sx + half - t, sy - g); glVertex2f(sx + half + t, sy - g); glVertex2f(sx + half + t, sy + g); glVertex2f(sx + half - t, sy + g); }
            if (m & 2) { glVertex2f(sx - half - t, sy - g); glVertex2f(sx - half + t, sy - g); glVertex2f(sx - half + t, sy + g); glVertex2f(sx - half - t, sy + g); }
            if (m & 4) { glVertex2f(sx - g, sy + half - t); glVertex2f(sx + g, sy + half - t); glVertex2f(sx + g, sy + half + t); glVertex2f(sx - g, sy + half + t); }
            if (m & 8) { glVertex2f(sx - g, sy - half - t); glVertex2f(sx + g, sy - half - t); glVertex2f(sx + g, sy - half + t); glVertex2f(sx - g, sy - half + t); }
        }
    }
    glEnd();
    glBegin(GL_QUADS);
    if (gMapZoom >= 5.0) {   // nomes das cidades (com zoom)
        for (int i = 0; i < macrodata::kCities; ++i) {
            float sx, sy; toScr(double(macrodata::kCity[i].x), double(macrodata::kCity[i].z), sx, sy);
            if (sx < R.x || sx > R.x + R.w || sy < R.y || sy > R.y + R.h) continue;
            const std::string nm = upperAscii(macrodata::kCity[i].name);
            const float off = std::fmax(5.0f, 0.5f * macro::kCitySide / mpp + 4.0f), tw = textWidth(nm.c_str(), px * 0.42f);
            glColor4f(0.0f, 0.0f, 0.0f, 0.7f); emitText(sx - tw * 0.5f + px * 0.06f, sy + off + px * 0.06f, nm.c_str(), px * 0.42f);
            glColor4f(1.0f, 1.0f, 1.0f, 0.98f); emitText(sx - tw * 0.5f, sy + off, nm.c_str(), px * 0.42f);
        }
    }
    // reinos: nome no centro (some quando o zoom passa de 10x)
    if (gMapZoom < 10.0) {
        const float ka = float(smooth(10.0f, 5.0f, float(gMapZoom)));
        for (int k = 1; k <= macrodata::kKingdoms; ++k) {
            double sx = 0, sz = 0; int n = 0; double x0 = -1;
            for (int i = 0; i < macrodata::kCities; ++i) if (macrodata::kCity[i].kingdom == k) {
                if (x0 < 0) x0 = macrodata::kCity[i].x;
                double dx = macrodata::kCity[i].x - x0; if (dx > macro::kWorldW / 2) dx -= macro::kWorldW; if (dx < -macro::kWorldW / 2) dx += macro::kWorldW;
                sx += dx; sz += macrodata::kCity[i].z; ++n;
            }
            if (!n) continue;
            float tx, ty; toScr(x0 + sx / n, sz / n, tx, ty);
            if (tx < R.x || tx > R.x + R.w || ty < R.y || ty > R.y + R.h) continue;
            const std::string nm = upperAscii(macrodata::kKingdom[k]);
            const float sc = px * 0.5f * (1.0f + 0.12f * float(std::fmin(gMapZoom, 8.0))), tw = textWidth(nm.c_str(), sc);
            glColor4f(0.0f, 0.0f, 0.0f, 0.6f * ka); emitText(tx - tw * 0.5f + px * 0.07f, ty - px * 0.3f + px * 0.07f, nm.c_str(), sc);
            glColor4f(1.0f, 0.96f, 0.80f, 0.95f * ka); emitText(tx - tw * 0.5f, ty - px * 0.3f, nm.c_str(), sc);
        }
    }
    glEnd();
    // jogador
    {
        float sx, sy; toScr(pgx, pgz, sx, sy);
        const float a = std::fmax(5.0f, R.w / 140.0f);
        glBegin(GL_QUADS);
        glColor4f(1.0f, 0.15f, 0.10f, 1.0f);
        glVertex2f(sx - a, sy - 1.5f); glVertex2f(sx + a, sy - 1.5f); glVertex2f(sx + a, sy + 1.5f); glVertex2f(sx - a, sy + 1.5f);
        glVertex2f(sx - 1.5f, sy - a); glVertex2f(sx + 1.5f, sy - a); glVertex2f(sx + 1.5f, sy + a); glVertex2f(sx - 1.5f, sy + a);
        glEnd();
    }
    glDisable(GL_SCISSOR_TEST);
    // moldura, titulo, dica e informacao do ponto sob o mouse
    glBegin(GL_QUADS);
    glColor4f(1.0f, 1.0f, 1.0f, 0.9f);
    char tt[96]; std::snprintf(tt, sizeof tt, "MAPA-MUNDO  3389 KM   ZOOM %.1fX", gMapZoom);
    emitText(R.x, R.y - px * 8.0f, tt, px * 0.8f);
    glColor4f(1.0f, 1.0f, 1.0f, 0.55f);
    {   // ajuda: duas linhas alinhadas a direita, acima do mapa (a esquerda fica o titulo)
        const char* h1 = "RODA OU + -: ZOOM  DIREITO: ARRASTAR  CLIQUE: VIAGEM  M: FECHAR";
        const char* h2 = "BRANCO: CIDADE  LARANJA: ESTRADA DE TERRA  CINZA: PEDRA  AMARELO: REINO";
        const float hs = px * 0.34f;
        emitText(R.x + R.w - textWidth(h1, hs), px * 1.7f, h1, hs);
        emitText(R.x + R.w - textWidth(h2, hs), px * 3.5f, h2, hs);
    }
    double hx, hz;
    if (mapToWorld(float(mx), float(my), R, hx, hz)) {
        const std::string t = locationText(hx, hz);
        glColor4f(1.0f, 0.96f, 0.80f, 1.0f);
        emitText(R.x, R.y + R.h + px * 5.0f, t.c_str(), px * 0.55f);
    }
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// v0.19.0: itens na mao (so aparece depois de pegar a tocha): 1 MAO / 2 TOCHA, o selecionado fica mais claro
void drawHudSlots(int w, int h, int slot) {
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0.0, w, h, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const float px = menuLayout(float(w), float(h)).px * 0.8f;
    const char* a = "1 MAO";
    const char* b = "2 TOCHA";
    const float x = float(w) * 0.03f, y = float(h) * 0.92f;
    glBegin(GL_QUADS);
    glColor4f(1.0f, 1.0f, 1.0f, slot == 0 ? 1.0f : 0.38f);
    emitText(x, y, a, px);
    glColor4f(1.0f, 0.72f, 0.35f, slot == 1 ? 1.0f : 0.38f);
    emitText(x + textWidth(a, px) + 5.0f * px, y, b, px);
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// Gera um mundo completo: terreno, malha, arvores, GI pre-calculada e sombras iniciais.
// v0.20.0: braseiros = os do layout da caverna (cave::placeWallTorches) em coordenadas de mundo; mais a tocha apagada da sala das sombras.
void placeTorches(unsigned) {
    gTorches.clear();
    gHallTorch = {0, 0, 0, false, false};
    if (!gSite.on || !gCaveL.ok) return;
    for (const cave::WallTorch& w : gCaveL.torches)
        gTorches.push_back({w.x + gSite.ox, w.y + gSite.oy, w.z + gSite.oz, w.nx, w.nz});
    if (gCaveL.pickX >= 0.0f)
        gHallTorch = {gCaveL.pickX + gSite.ox, cave::floorAt(gCaveL, gCaveL.pickX, gCaveL.pickZ) + gSite.oy, gCaveL.pickZ + gSite.oz, false, true};
}

std::vector<char> gTorchTaken;   // v0.22.3: tocha da sala das sombras ja pega, por caverna (a janela regenera)
// v0.22.5: DELTA SAVING: o mundo e funcao pura da posicao (nada dele e gravado); so as ALTERACOES do jogador vao para o disco (lista de cavernas cuja tocha ja foi pega).
// Arquivo ~/.local/share/floresta-mvp/delta.bin: "FDL1", n, n x uint32. Regenerar qualquer regiao distante reaplica so esse delta.
std::string deltaPath() {
#ifdef __ANDROID__
    // v0.22.5-android: pasta interna do app (/data/data/<pacote>/files/...); some junto quando o app e desinstalado
    if (char* p = SDL_GetPrefPath("floresta", "floresta-mvp")) {
        std::string d(p); SDL_free(p);
        while (d.size() > 1 && d.back() == '/') d.pop_back();
        return d;
    }
#endif
    const char* xdg = std::getenv("XDG_DATA_HOME"); const char* home = std::getenv("HOME");
#ifdef _WIN32
    const char* appd = std::getenv("APPDATA");   // Windows: %APPDATA%\floresta-mvp
    std::string d = appd && *appd ? std::string(appd) : std::string(".");
    (void)xdg; (void)home;
#else
    std::string d = xdg && *xdg ? std::string(xdg) : (home ? std::string(home) + "/.local/share" : std::string("."));
#endif
    d += "/floresta-mvp";
    return d;
}
void deltaSave() {
    const std::string dir = deltaPath();
    std::string cmd = dir;
    for (size_t p = 1; p <= cmd.size(); ++p) if (p == cmd.size() || cmd[p] == '/') { const std::string sub = cmd.substr(0, p); FL_MKDIR(sub.c_str()); }
    FILE* f = std::fopen((dir + "/delta.bin").c_str(), "wb");
    if (!f) return;
    std::vector<uint32_t> ids;
    for (size_t i = 0; i < gTorchTaken.size(); ++i) if (gTorchTaken[i]) ids.push_back(uint32_t(i));
    const uint32_t n = uint32_t(ids.size());
    std::fwrite("FDL1", 1, 4, f); std::fwrite(&n, 4, 1, f); if (n) std::fwrite(ids.data(), 4, n, f);
    std::fclose(f);
}
void deltaLoad() {
    FILE* f = std::fopen((deltaPath() + "/delta.bin").c_str(), "rb");
    if (!f) return;
    char mg[4]; uint32_t n = 0;
    if (std::fread(mg, 1, 4, f) == 4 && std::memcmp(mg, "FDL1", 4) == 0 && std::fread(&n, 4, 1, f) == 1 && n < 100000u)
        for (uint32_t i = 0; i < n; ++i) { uint32_t id; if (std::fread(&id, 4, 1, f) != 1) break; if (id < gTorchTaken.size()) gTorchTaken[id] = 1; }
    std::fclose(f);
}

// ---------------------------------------------------------------------------------------------------------------
// v0.22.4: MUNDO CONTINUO (sem tela de carregamento). A proxima janela e construida EM SEGUNDO PLANO, em fatias de ~4 ms por quadro,
// num conjunto "de bastidor" (WorldSet): antes e depois de cada fatia o conteudo dos globais do mundo e TROCADO (std::swap, O(1)) com o do
// conjunto, entao o codigo de geracao continua escrevendo nos mesmos globais e o mundo visivel nunca e tocado. Quando tudo esta pronto, uma
// unica troca (origem flutuante: o jogador/camera/bots/itens sao deslocados pela diferenca das origens, multiplo de 2 m) poe o mundo novo no ar.
// Texturas (lightmap, cascatas de sombra) so sobem a GPU nessa troca.
#define WS_FIELDS(X) X(gOx) X(gOz) X(gYoff) X(gWinCave) X(gHeight) X(gSnow) X(gDry) X(gGroundCol) X(gInfraW) X(gInfraClr) X(gWaterY) X(gWaterRiv) X(gWaterRivA) X(gWaterFl) X(gWaterLake) X(gEco) X(gTrees) X(gTGStart) X(gTGIdx) \
    X(gShrubs) X(gGrass) X(gHA) X(gHB) X(gCf) X(gCb) X(gLmRGBA) X(gHole) X(gMoundV) X(gTorches) X(gGround) X(gFar) X(gCaveChunks) X(gCaveSil) \
    X(gSilLo) X(gSilHi) X(gSite) X(gCaveL) X(gMouth) X(gHallTorch) X(gJob) X(gTS) X(gBots) X(gListPropLit) X(gPropLitSig) X(gFarMode) X(gFarSeed)
#define X(n) using WSType_##n = std::remove_reference_t<decltype(n)>;
WS_FIELDS(X)
#undef X
struct WorldSet {
#define X(n) WSType_##n s_##n;
    WS_FIELDS(X)
#undef X
    void swapAll() {
#define X(n) std::swap(s_##n, ::n);
        WS_FIELDS(X)
#undef X
    }
};
WorldSet* gSet = nullptr;   // conjunto de bastidor (alocado sob demanda: ~1 MB)

struct Stage {
    bool active = false, init = false;
    int ph = 0;
    double nox = 0.0, noz = 0.0;
    int ncave = -1;
    unsigned seed = 1;
    int trees = 1;
    float hour = 12.0f;
    int cur = 0;       // cursor da etapa em andamento
    BGState bg;
    BCState bc;
    double ms = 0.0;   // tempo total gasto (log)
    double worst = 0.0;
    int farState = 0;       // v0.23.2: 0 = nao pedida, 1 = em andamento no trabalhador, 2 = pronta
    unsigned farGen = 0;
} gStage;
constexpr int kPhases = 16;   // etapas 0..15; ph == kPhases: pronto
const char* const kPhaseName[kPhases] = {"caverna", "terreno", "chao", "montanhas", "alturas", "malha-caverna", "tochas", "floresta", "arbustos", "grama", "bots", "luz-estatica",
                                         "sombra-terreno-ini", "sombra-terreno", "sombra-arvores-ini", "sombra-arvores"};

// Executa UMA etapa do mundo corrente (os globais). big = ignora o fatiamento (geracao bloqueante).
void phaseStep(Stage& st, bool big) {
    static const int kCounts[3] = {1250, 2250, 3500};
    switch (st.ph) {
        case 0: genCaveLayout(gWinCave >= 0 ? macrodata::kCave[gWinCave].seed : st.seed, gWinCave >= 0); break;
        case 1: if (!generateTerrain(st.cur, big)) return; st.cur = 0; break;
        case 2: if (!buildGround(st.bg, big)) return; st.bg = BGState(); break;
        case 3: gFarMode = kTerrainMode; gFarSeed = st.seed;
            if (!big && farAsyncEnabled()) { st.farGen = farAsyncStart(); st.farState = 1; break; }   // v0.23.2: a malha distante e gerada em outra thread
            if (!buildFarMesh(st.cur, big)) return; st.cur = 0; break;
        case 4: if (!buildHeightGrids(st.cur, big)) return; st.cur = 0; break;
        case 5: if (!buildCave(st.bc, big)) return; st.bc = BCState(); break;
        case 6:
            placeTorches(st.seed);
            if (gWinCave >= 0 && gWinCave < int(gTorchTaken.size())) gHallTorch.taken = gTorchTaken[size_t(gWinCave)] != 0;
            break;
        case 7: generateForest(st.seed, kCounts[st.trees < 0 ? 0 : (st.trees > 2 ? 2 : st.trees)]); buildTreeGrid(); break;
        case 8: generateShrubs(st.seed); break;
        case 9: if (!generateGrass(st.seed, st.cur, big)) return; st.cur = 0; break;
        case 10: spawnBots(st.seed); break;   // depois das arvores (os bots nao nascem dentro de troncos)
        case 11: bakeStatic(); break;
        case 12: startTerrainShadows(computeEnv(st.hour)); break;
        case 13:   // etapas 0..3 de sombra de terreno + a 4a (upload adiado); uma por chamada
            stepTerrainShadows();
            if (big) while (gTS.active) stepTerrainShadows();
            if (gTS.active) return;
            break;
        case 14: startShadowJob(computeEnv(st.hour), st.hour, 0.0f, 0.0f); break;
        case 15: if (!stepShadowJob(big ? (size_t(1) << 20) : 600)) return; break;
        default: break;
    }
    ++st.ph;
}

// Mundo completo, bloqueante (largada, novo jogo, viagem pelo mapa). gOx/gOz/gWinCave definidos por quem chama.
void generateWorld(unsigned seed, int treeMode, float hour) {
    if (!macro::load()) { std::fprintf(stderr, "Macro: dados invalidos\n"); std::exit(1); }
    gInCave = false;
    impostorsReset();   // a thread de streaming para de ler as arvores antigas
    Stage st; st.seed = seed; st.trees = treeMode; st.hour = hour;
    gFJ = FarJob(); gRJ = RoadJob(); farAsyncCancel();
    const bool oldDefer = gDeferGL;
    gDeferGL = false;
    {
        std::lock_guard<std::mutex> wl(gWorldMx);
        while (st.ph < kPhases) phaseStep(st, true);
    }
    gDeferGL = oldDefer;
}

void stageBegin(double nox, double noz, int ncave, unsigned seed, int trees, float hour) {
    if (!gSet) gSet = new WorldSet();
    *gSet = WorldSet();
    gStage = Stage();
    gFJ = FarJob(); gRJ = RoadJob();   // v0.23.1: um job de malha distante interrompido (etapa cancelada) nao pode vazar para a etapa nova
    gStage.active = true; gStage.nox = nox; gStage.noz = noz; gStage.ncave = ncave; gStage.seed = seed; gStage.trees = trees; gStage.hour = hour;
}
void stageCancel() {
    farAsyncCancel();   // v0.23.2: resultado da thread auxiliar de uma etapa cancelada nunca e aplicado
    if (!gSet || !gStage.active) { gStage.active = false; return; }
    // o que estava pela metade fica no conjunto: libera as listas GL dele
    for (const GroundBatch& g : gSet->s_gGround) glDeleteLists(g.list, 1);
    for (CaveChunk& c : gSet->s_gCaveChunks) for (auto& row : c.list) for (GLuint& l : row) if (l) glDeleteLists(l, 1);
    if (gSet->s_gCaveSil) glDeleteLists(gSet->s_gCaveSil, 1);
    for (GLuint l : gSet->s_gListPropLit) if (l) glDeleteLists(l, 1);
    *gSet = WorldSet();
    gStage.active = false;
}
// Roda etapas por ate budgetMs (pelo menos uma). Retorna true quando o mundo novo esta completo.
bool stageSlice(double budgetMs) {
    if (!gStage.active) return false;
    if (gStage.ph >= kPhases && gStage.farState != 1) return true;
    const Uint64 t0 = SDL_GetPerformanceCounter();
    const double f = 1000.0 / double(SDL_GetPerformanceFrequency());
    std::lock_guard<std::mutex> wl(gWorldMx);
    gSet->swapAll();
    gDeferGL = true;
    if (!gStage.init) { gOx = gStage.nox; gOz = gStage.noz; gWinCave = gStage.ncave; gStage.init = true; }
    double el = 0.0;
    if (gStage.ph < kPhases) do {
        const Uint64 a = SDL_GetPerformanceCounter();
        const int ph = gStage.ph;
        gFarDeadline = t0 + Uint64(budgetMs / f);   // v0.23.1: a malha distante respeita o orcamento por dentro dos loops
        phaseStep(gStage, false);
        gFarDeadline = 0;
        const double d = double(SDL_GetPerformanceCounter() - a) * f;
        if (std::getenv("FL_PHASELOG")) std::fprintf(stderr, "fase %d (%s): %.1f ms\n", ph, kPhaseName[ph], d);
        gStage.worst = std::max(gStage.worst, d);
        el = double(SDL_GetPerformanceCounter() - t0) * f;
    } while (gStage.ph < kPhases && el < budgetMs);
    if (gStage.farState == 1 && farAsyncPoll(gStage.farGen, gFar)) {   // malha distante pronta (gerada em outra thread): so move os vetores
        gStage.farState = 2;
        if (std::getenv("FL_FARCMP")) {   // diagnostico: o resultado assincrono deve ser IDENTICO ao da geracao sincrona (mesmos globais do mundo novo)
            FarMesh ref; tOut = &ref; gFJ = FarJob(); gRJ = RoadJob(); const Uint64 sd = gFarDeadline; gFarDeadline = 0;
            int cur = 0; buildFarMesh(cur, true);
            tOut = nullptr; gFarDeadline = sd; gFJ = FarJob(); gRJ = RoadJob();
            const bool same = ref.pos == gFar.pos && ref.nrm == gFar.nrm && ref.col == gFar.col && ref.idx == gFar.idx && ref.rpos == gFar.rpos && ref.rcol == gFar.rcol && ref.ridx == gFar.ridx && ref.blocks.size() == gFar.blocks.size();
            std::fprintf(stderr, "FARCMP: %s (%zu vertices, %zu indices, %zu road verts)\n", same ? "IDENTICO" : "DIFERENTE", gFar.pos.size() / 3, gFar.idx.size(), gFar.rpos.size() / 3);
        }
        if (std::getenv("FL_LODDBG")) std::fprintf(stderr, "FARMESH(async %.0f ms na thread): %zu triangulos\n", gFA.lastMs, gFar.idx.size() / 3);
    }
    gDeferGL = false;
    gSet->swapAll();
    gStage.ms += double(SDL_GetPerformanceCounter() - t0) * f;
    return gStage.ph >= kPhases && gStage.farState != 1;
}
// Poe o mundo novo no ar: apos esta chamada os globais sao o mundo NOVO e gSet guarda o ANTIGO (o chamador le gSet->s_gBots/gOx/... e depois chama stageFinish).
void stageSwapIn() {
    std::lock_guard<std::mutex> wl(gWorldMx);
    gSet->swapAll();
}
void stageFinish() {
    // libera as listas GL do mundo antigo e zera o conjunto; sobe as texturas novas
    const double rdx = macro::wrapD(gOx - gSet->s_gOx), rdz = gOz - gSet->s_gOz;
    const bool keepImp = gWinCave < 0 && gSet->s_gWinCave < 0 && std::fabs(rdx / 16.0 - std::round(rdx / 16.0)) < 1e-4 && std::fabs(rdz / 16.0 - std::round(rdz / 16.0)) < 1e-4;
    for (const GroundBatch& g : gSet->s_gGround) glDeleteLists(g.list, 1);
    for (CaveChunk& c : gSet->s_gCaveChunks) for (auto& row : c.list) for (GLuint& l : row) if (l) glDeleteLists(l, 1);
    if (gSet->s_gCaveSil) glDeleteLists(gSet->s_gCaveSil, 1);
    for (GLuint l : gSet->s_gListPropLit) if (l) glDeleteLists(l, 1);
    *gSet = WorldSet();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D, gLmTex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kLM, kLM, GL_RGBA, GL_UNSIGNED_BYTE, gLmRGBA.data());
    for (int c = 0; c < 2; ++c) {
        glBindTexture(GL_TEXTURE_2D, gCeilTex[c]);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kCN, kCN, GL_RGBA, GL_UNSIGNED_BYTE, gCb[c].data());
    }
    if (keepImp) impostorsRebase(int(std::lround(rdx / 16.0)), int(std::lround(rdz / 16.0))); else impostorsReset();
    gImpBoost = 150;
    gStage.active = false;
}

std::string gTitleBase;
float gFpsNow = 0.0f;      // v0.22.5-android: ultimo FPS medido (medidor na tela do celular)
bool gShowFps = false;      // v0.22.0: --fps mostra FPS no titulo e no terminal; --bench=N mede N segundos e sai
float gBenchSec = 0.0f;
void announce(SDL_Window* win, float targetHour, int tier, bool autoQ) {
    char title[220];
    std::snprintf(title, sizeof title,
                  "Floresta MVP - %s | Qualidade: %s%s  [T: hora | E: pegar | 1/2: mao/tocha | V: camera | ESPACO: pular | Q: qualidade | F11 | ESC: menu]",
                  periodName(targetHour), kTierName[tier], autoQ ? " (auto)" : "");
    gTitleBase = title;
    SDL_SetWindowTitle(win, title);
    std::printf("Hora: %s | Qualidade: %s%s\n", periodName(targetHour), kTierName[tier],
                autoQ ? " (auto)" : "");
    std::fflush(stdout);
}

}  // namespace

int main(int argc, char** argv) {
    bool startFullscreen = false, autoQ = true, useTextures = true, startOnSurface = false;
    bool touchOn = false;   // v0.22.5-android
    (void)touchOn;
    int tier = kTierHigh;
    double gotoX = -1.0, gotoZ = -1.0;   // v0.22.3: --goto=X_km,Z_km: largada na floresta (janela livre) nesse ponto do mapa (teste)
    int startCave = 0;                    // --cave=N: caverna fixa N como largada
    for (int i = 1; i < argc; ++i) {
        if (!std::strncmp(argv[i], "--goto=", 7)) { std::sscanf(argv[i] + 7, "%lf,%lf", &gotoX, &gotoZ); continue; }
        if (!std::strncmp(argv[i], "--cave=", 7)) { startCave = std::atoi(argv[i] + 7); continue; }
        if (!std::strcmp(argv[i], "--fullscreen") || !std::strcmp(argv[i], "-f")) startFullscreen = true;
        else if (!std::strcmp(argv[i], "--quality=low"))    { tier = kTierLow;  autoQ = false; }
        else if (!std::strcmp(argv[i], "--quality=medium")) { tier = kTierMid;  autoQ = false; }
        else if (!std::strcmp(argv[i], "--quality=high"))   { tier = kTierHigh; autoQ = false; }
        else if (!std::strcmp(argv[i], "--quality=auto"))   { tier = kTierHigh; autoQ = true; }
        else if (!std::strcmp(argv[i], "--fps"))           gShowFps = true;
        else if (!std::strncmp(argv[i], "--bench=", 8))     { gShowFps = true; gBenchSec = float(std::atof(argv[i] + 8)); }
        else if (!std::strcmp(argv[i], "--no-textures"))    useTextures = false;
        else if (!std::strcmp(argv[i], "--no-compress"))    gTexGL.setCompress(false);
        else if (!std::strcmp(argv[i], "--no-cave"))        startOnSurface = true;   // largada na floresta (a caverna continua existindo)
#ifdef FLORESTA_TOUCH
        else if (!std::strcmp(argv[i], "--touch"))          touchOn = true;          // controles de toque tambem no desktop (tela sensivel ao toque)
#endif
    }
#ifdef __ANDROID__
    touchOn = true;
    startFullscreen = true;
#endif
#ifdef FLORESTA_TOUCH
    tch::init(touchOn);
#endif

    flRedirectStdio();   // v0.22.5-android: printf/fprintf vao para o log do Android (logcat, tag Floresta)
    flStage("inicio");
    flAndroidHints();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        flFatal("SDL_Init");
        return 1;
    }
    sfx::init();   // v0.21.2: sons da interface (sem dispositivo de audio = mudo)
    flGLAttributes();   // v0.22.5-android: GL 2.1 no desktop, GLES 2.0 (+ gl4es) no Android

    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE;
    if (startFullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_Window* win = SDL_CreateWindow("Floresta MVP",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, flags);
    if (!win) {
        std::fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        flFatal("SDL_CreateWindow");
        SDL_Quit();
        return 1;
    }
    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) {
        std::fprintf(stderr, "SDL_GL_CreateContext: %s\n", SDL_GetError());
        flFatal("SDL_GL_CreateContext");
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    flStage("janela e contexto GL criados");
    SDL_GL_SetSwapInterval(1);
    flAndroidInitGL();   // v0.22.5-android: liga o gl4es ao contexto GLES recem-criado (no desktop nao faz nada)
    flStage("gl4es iniciado");

    setupGL();
    flStage("setupGL ok");
#ifdef __ANDROID__
    {   // v0.22.5-android: cena em FBO com resolucao reduzida + medidor de FPS na tela
        int dw = 1, dh = 1; SDL_GL_GetDrawableSize(win, &dw, &dh);
        gScene.enabled = true;
        sceneScaleInit(dw, dh);
        gShowFps = true;
        gCloudSteps = 5.0f;   // nuvens volumetricas: 5 passos no celular (8 no PC)
    }
#endif
    gLmRGBA.assign(size_t(kLM) * kLM * 4, 255);  // o mundo e gerado depois, pelo menu
    createLightmapTexture();
    createCeilTextures();

    gShaderOK = initShaders();
    flStage(gShaderOK ? "shaders ok" : "shaders indisponiveis (pipeline fixo)");
    if (gShaderOK) {   // v0.22.2: impostors (programa proprio) + atlas pintado
        gProgImp = buildProgram(kImpVertSrc, kImpFragSrc);
        initRain();
        seaInit();   // v0.23.0
        if (gProgImp) { initImpostors(); gx.UseProgram(gProgImp); gx.Uniform1i(gx.GetUniformLocation(gProgImp, "uTex"), 0); gx.UseProgram(0); }
    }
    gVolOK = gShaderOK && initVolumetric();
    if (gShaderOK && !gVolOK)
        std::fprintf(stderr, "Pass volumetrico indisponivel (FBO/shader): o nivel Alto fica igual ao Medio.\n");
    if (!gShaderOK) {
        std::fprintf(stderr, "Shaders indisponiveis: usando o nivel Baixo (pipeline fixo).\n");
        tier = kTierLow;
        autoQ = false;
    }
    buildBox();
    buildCylinder();   // depois de initShaders: usam glMultiTexCoord (AO em texcoord1)
    buildCrowns();
    buildFoliageCards();
    initTextures(useTextures);
    if (kWeapons) wpn::load(gTex, gGun);   // sprites do revolver (~15 KB)
    gPreview.build();
    const uint32_t diceSeed = uint32_t(SDL_GetPerformanceCounter());
    chr::Dice dice(diceSeed);
    chr::Character pc;       // personagem do jogo em andamento (padrao: humano medio)
    chr::Character cand;     // candidato sorteado na tela PERSONAGEM; so vira pc ao COMECAR

    // ---- estado do jogo e dos menus
    static const char* const kTreesName[3]   = {"POUCAS", "MEDIAS", "MUITAS"};
    Screen screen = kScrTitle;
    unsigned wSeed = 4217u;   // v0.22.5: SEMENTE UNICA: o mundo e sempre o mesmo (arvores, arbustos e capim saem de hash espacial das coordenadas globais)
    const int wTrees = 1;  // v0.22.5: quantidade de arvores fixa em MEDIAS (a opcao saiu da tela NOVO MUNDO; biomas saem da semente)
    bool worldReady = false;

    ply::Player pl;                          // pes (x, y, z), velocidade vertical, ground check
    float& px = pl.x;
    float& pz = pl.z;
    bool thirdPerson = false, jumpReq = false;
    // v0.22.5: menu de mods (F1): voo, atravessar, velocidade, pulo, hora, viagem entre cidades
    bool modFly = false, modNoclip = false, modFreeze = false;
    int modSpd = 0, modJump = 0, modCity = 0;
    static const float kModSpd[4] = {1.0f, 2.0f, 4.0f, 8.0f};
    static const float kModJump[3] = {1.0f, 2.0f, 3.5f};
    int camMode = 0;             // v0.21.7: 0 = 1a pessoa, 1 = 3a pessoa (atras), 2 = camera de frente para o personagem (C/V alternam)
    float camMsgT = 0.0f;
    const char* hudText = "";    // aviso curto no topo (A CAVERNA / A FLORESTA)
    float hudT = 0.0f;
    float yaw = 0.0f, pitch = 0.0f;
    float hour = 8.0f;           // hora simulada (0..24); cada mundo novo comeca as 8h
    float jumpTarget = -1.0f;    // >= 0 enquanto a tecla T avanca o relogio
    const char* lastPeriod = periodName(hour);
    int slot = 0;                // v0.19.0: 1 = mao (0), 2 = tocha (1)
    bool hasTorch = false;       // pegou uma tocha (E perto de uma tocha da parede)
    bool pickReq = false;        // E apertado neste quadro
    bool torchNear = false;      // ha uma tocha ao alcance (mostra "E: PEGAR TOCHA")
    bool gBrazNear = false;      // braseiro ao alcance com tocha apagada na mao ("E: ACENDER TOCHA")
    float flashK = 0.0f;         // 0..1, transicao suave da luz da tocha
    bool menuOpen = false;       // pausa (ESC) durante o jogo
    int menuSel = 0;
    int panel = 0;               // v0.21.0: 1 = painel do personagem/grupo (E), 2 = menu de interacao (F); ambos pausam o jogo
    int panelTarget = -1;        // indice do bot alvo do menu F
    float punchT = -1.0f; bool punchHitDone = false, punchReq = false;   // v0.21.6: soco
    int aimBot = -1;             // bot na mira (a menos do alcance), calculado a cada quadro
    float plHp = 10.0f;          // vida do jogador (= Forca; ainda sem fonte de dano)
    int itemNear = -1;           // v0.21.2: objeto do cenario ao alcance (E recolhe)
    char hudBuf[160] = "";        // mensagem formatada do HUD

    bool running = true;
    int mapMx = 0, mapMy = 0;     // v0.22.3: mouse sobre o mapa-mundo (coordenadas da janela)
    int mapDragPx = 0;            // v0.22.5-android: quanto o dedo ja arrastou o mapa (toque curto = viagem rapida)
    int ignoreMouse = 0;         // quadros de movimento do mouse a ignorar apos mudar de modo
    float qAccum = 0.0f, grace = 1.5f;  // controle de FPS (qualidade automatica)
    int qFrames = 0;

    auto syncTorch = [&]() {   // v0.21.2: a tocha e um item do inventario; na mao (slot 2) ela aparece na tela
        hasTorch = gInv.has(inv::kTorch);
        if (slot == 1 && !gInv.inHand(inv::kTorch)) slot = 0;
        gTorchEquipped = slot == 1 && gInv.inHand(inv::kTorch);
    };
    auto setSlot = [&](int s) {
        if (s == 1) {
            if (!gInv.toHand(inv::kTorch)) { hudText = gInv.has(inv::kTorch) ? "MAOS OCUPADAS" : "SEM TOCHA"; hudT = 1.4f; return; }
        } else gInv.stowFromHand(inv::kTorch);
        slot = s;
        syncTorch();
    };
    auto setMouseLook = [&](bool look) {
        SDL_SetRelativeMouseMode(look ? SDL_TRUE : SDL_FALSE);
        if (look) ignoreMouse = 2;  // evita salto de camera ao capturar o mouse
    };
    auto goScreen = [&](Screen s) {
        screen = s;
        menuOpen = false;
        menuSel = 0;
        setMouseLook(s == kScrPlay);
        if (s == kScrPlay) announce(win, hour, tier, autoQ);
        else SDL_SetWindowTitle(win, "Floresta MVP");
    };
    auto setPause = [&](bool open) {
        menuOpen = open;
        if (!open) { if (panel) sfx::play(sfx::kClose); panel = 0; gUi.drag = false; }
        menuSel = 0;
        setMouseLook(!open);
    };
    auto groupMembers = [&]() {   // indices dos bots do grupo, na ordem do anel
        std::vector<int> m;
        for (size_t i = 0; i < gBots.size(); ++i) if (gBots[i].inGroup && !gBots[i].dead) m.push_back(int(i));
        std::sort(m.begin(), m.end(), [&](int a, int b) { return gBots[size_t(a)].gslot < gBots[size_t(b)].gslot; });
        return m;
    };
    auto openPanel = [&](int which, int target) {
        panel = which; panelTarget = target;
        gUi.drag = false; gUi.hover = inv::Loc();
        menuOpen = true; menuSel = 0;
        setMouseLook(false);
        sfx::play(sfx::kOpen);
    };
    auto removeMember = [&](int botIdx) {
        Bot& b = gBots[size_t(botIdx)];
        b.inGroup = false; b.wait = 1.0f;
        pickBotTarget(b);
    };
    auto say = [&](float t) { hudText = hudBuf; hudT = t; };
    // acoes do menu F (0 = atacar, 1 = grupo, 2 = empurrar) sobre o bot panelTarget
    auto interact = [&](int item) {
        if (panelTarget < 0 || panelTarget >= int(gBots.size())) { setPause(false); return; }
        item += 1;   // v0.21.6: o menu F so tem GRUPO e EMPURRAR (0 = atacar saiu; vale o soco)
        Bot& b = gBots[size_t(panelTarget)];
        char a[24], c[24], d2[24];
        if (b.dead) { setPause(false); return; }
        const grp::Totals t = groupTotals(pc, px, pl.y, pz, panelTarget);   // o alvo nunca soma a propria forca ao golpe
        if (item == 0) {   // ATACAR: Dano = Forca (individual, ou coletiva se ha grupo por perto); VidaInimigo -= Dano
            const float dmg = t.force;
            b.hp = std::max(0.0f, b.hp - dmg);
            if (b.inGroup) b.inGroup = false;   // quem apanha sai do grupo
            if (b.hp <= 0.0f) { b.dead = true; b.kt = 0.0f; std::snprintf(hudBuf, sizeof hudBuf, "%s ABATIDO  DANO %s", b.c.name, f2(a, double(dmg))); }
            else std::snprintf(hudBuf, sizeof hudBuf, "%s%s DANO %s  VIDA %s/%d", t.n > 1 ? "GOLPE COLETIVO " : "", b.c.name, f2(a, double(dmg)), f2(c, double(b.hp)), b.c.force);
            say(3.0f);
        } else if (item == 1) {   // GRUPO
            if (b.inGroup) std::snprintf(hudBuf, sizeof hudBuf, "%s JA ESTA NO GRUPO", b.c.name);
            else if (int(groupMembers().size()) >= grp::kMaxGroup) std::snprintf(hudBuf, sizeof hudBuf, "GRUPO CHEIO");
            else {
                bool used[grp::kMaxGroup] = {};
                for (const Bot& o : gBots) if (o.inGroup && o.gslot >= 0 && o.gslot < grp::kMaxGroup) used[o.gslot] = true;
                int g = 0; while (g < grp::kMaxGroup - 1 && used[g]) ++g;
                b.inGroup = true; b.gslot = g; b.downT = 0.0f;
                std::snprintf(hudBuf, sizeof hudBuf, "%s ENTROU NO GRUPO", b.c.name);
            }
            say(2.5f);
        } else {   // EMPURRAR: BF (individual ou coletiva) contra o peso do alvo
            const grp::Push r = grp::pushOutcome(t.bfTotal, b.c.weightKg);
            float dx = b.x - px, dz = b.z - pz; const float dl = std::hypot(dx, dz) + 1e-4f; dx /= dl; dz /= dl;
            const char* res = "FALHOU";
            if (r == grp::Push::Away) { b.kx = dx * 5.0f; b.kz = dz * 5.0f; b.kt = 0.45f; res = "AFASTOU"; }
            else if (r == grp::Push::Knock) { b.kx = dx * 7.0f; b.kz = dz * 7.0f; b.kt = 0.5f; b.downT = kDownTime; res = "DERRUBOU"; }
            std::snprintf(hudBuf, sizeof hudBuf, "%s %s  BF %s KG X %s KG", res, b.c.name, f2(a, double(t.bfTotal)), f2(d2, double(b.c.weightKg)));
            say(3.0f);
        }
        setPause(false);
    };
    // v0.21.6: SOCO. Com a mao equipada (slot 0), clique esquerdo: o golpe sai no meio do gesto (0,14 s) e acerta quem esta na mira a ate 2 m.
    // Dano = 35% da Forca (coletiva se ha grupo por perto) por soco; quem apanha sai do grupo; leve empurrao.
    auto punchHit = [&]() {
        if (aimBot < 0 || aimBot >= int(gBots.size())) { sfx::play(sfx::kNav); return; }
        Bot& b = gBots[size_t(aimBot)];
        if (b.dead || std::hypot(b.x - px, b.z - pz) > 2.0f) { sfx::play(sfx::kNav); return; }
        char a[24], c[24];
        const grp::Totals t = groupTotals(pc, px, pl.y, pz, aimBot);
        const float dmg = 0.35f * t.force;
        b.hp = std::max(0.0f, b.hp - dmg);
        b.inGroup = false;
        float dx = b.x - px, dz = b.z - pz; const float dl = std::hypot(dx, dz) + 1e-4f;
        b.kx = dx / dl * 3.0f; b.kz = dz / dl * 3.0f; b.kt = 0.18f;
        if (b.hp <= 0.0f) { b.dead = true; b.kt = 0.0f; std::snprintf(hudBuf, sizeof hudBuf, "%s ABATIDO  DANO %s", b.c.name, f2(a, double(dmg))); }
        else std::snprintf(hudBuf, sizeof hudBuf, "%s DANO %s  VIDA %s/%d", b.c.name, f2(a, double(dmg)), f2(c, double(b.hp)), b.c.force);
        hudText = hudBuf; hudT = 2.0f;
        sfx::play(sfx::kError);
    };
    auto invMsg = [&](const char* m) { std::snprintf(gUi.msg, sizeof gUi.msg, "%s", m); gUi.msgT = 2.5f; sfx::play(sfx::kError); };
    auto tabAction = [&](int t) {
        if (t == 0) { if (panel != 1) { panel = 1; menuSel = 0; gUi.drag = false; sfx::play(sfx::kSelect); } }
        else if (t == 1) { if (panel != 3) { panel = 3; menuSel = 0; gUi.drag = false; sfx::play(sfx::kSelect); } }
        else setPause(false);
    };
    auto dropToWorld = [&](const inv::Stack& st) {
        WorldItem wi;
        wi.s = st;
        wi.x = px - std::sin(yaw * kDeg2Rad) * 1.1f; wi.z = pz - std::cos(yaw * kDeg2Rad) * 1.1f; wi.y = pl.y; wi.rot = 0.0f;
        gItems.push_back(wi);
    };
    auto pickItem = [&](int idx) {
        if (idx < 0 || idx >= int(gItems.size())) return;
        const inv::Stack st = gItems[size_t(idx)].s;
        if (gInv.addStack(st, st.id == inv::kTorch)) {
            std::snprintf(hudBuf, sizeof hudBuf, "PEGOU %s", inv::def(st.id).name);
            gItems.erase(gItems.begin() + idx);
            sfx::play(sfx::kPick); syncTorch();
        } else {
            std::snprintf(hudBuf, sizeof hudBuf, "INVENTARIO CHEIO");
            sfx::play(sfx::kError);
        }
        hudText = hudBuf; hudT = 2.0f;
    };
    auto startReach = [&](int idx) {   // Hand IK: a mao vai ate o item (tronco inclina, quadril desce) e o item e recolhido no meio do gesto
        if (idx < 0 || idx >= int(gItems.size()) || gReachT >= 0.0f) return;
        inv::Inventory t = gInv;
        const inv::Stack st = gItems[size_t(idx)].s;
        if (!t.addStack(st, st.id == inv::kTorch)) { pickItem(idx); return; }   // sem espaco: so mostra o aviso
        gReachT = 0.0f; gReachPicked = false; gReachUid = st.uid;
        gReachPos[0] = gItems[size_t(idx)].x; gReachPos[1] = gItems[size_t(idx)].y + 0.10f; gReachPos[2] = gItems[size_t(idx)].z;
    };
    auto invMouse = [&](bool down, int button, int x, int y) {   // painel do inventario (panel == 3)
        int ww = 1, wh = 1;
        SDL_GetWindowSize(win, &ww, &wh);
        const InvLay L = invLayout(float(ww), float(wh), gInv.capacity());
        gUi.mx = x; gUi.my = y;
        if (down) {
            if (button == SDL_BUTTON_LEFT) {
                for (int t = 0; t < 3; ++t) if (L.tab[t].in(float(x), float(y))) { tabAction(t); return; }
                if (L.sortBtn.in(float(x), float(y))) { gInv.sort(); sfx::play(sfx::kSelect); return; }
            }
            const inv::Loc l = gInv.resolve(invHit(L, float(x), float(y)));   // celula de baixo de um item alto pega o item inteiro
            const inv::Stack* st = gInv.at(l);
            if (!st || st->empty()) return;
            if (button == SDL_BUTTON_LEFT) { gUi.drag = true; gUi.dragRot = false; gUi.from = l; gUi.sx = float(x); gUi.sy = float(y); sfx::play(sfx::kSelect); }
            else if (button == SDL_BUTTON_RIGHT) {
                const char* err = nullptr;
                if (gInv.quick(l, &err)) { sfx::play(sfx::kEquip); syncTorch(); } else invMsg(err ? err : "NAO FOI POSSIVEL");
            }
        } else if (button == SDL_BUTTON_LEFT && gUi.drag) {
            gUi.drag = false;
            const bool wantRot = gUi.dragRot; gUi.dragRot = false;
            const inv::Loc to = invHit(L, float(x), float(y));
            const char* err = nullptr;
            if (to.kind) {
                if (to.kind == gUi.from.kind && to.idx == gUi.from.idx && !wantRot) return;
                if (gInv.move(gUi.from, to, &err, wantRot)) { sfx::play(to.kind == 1 ? sfx::kEquip : sfx::kSelect); syncTorch(); }
                else invMsg(err ? err : "MOVIMENTO INVALIDO");
            } else if (!(L.left.in(float(x), float(y)) || L.right.in(float(x), float(y)) || L.stats.in(float(x), float(y)) || L.face.in(float(x), float(y)) || L.name.in(float(x), float(y)))) {
                inv::Stack out;   // fora dos paineis: descarta no cenario
                if (gInv.drop(gUi.from, &out, &err)) { dropToWorld(out); sfx::play(sfx::kDrop); syncTorch(); }
                else invMsg(err ? err : "NAO FOI POSSIVEL DESCARTAR");
            }
        }
    };
    auto cycleQuality = [&]() {
        if (!gShaderOK) return;
        tier = (tier + 2) % 3;  // Alto -> Medio -> Baixo -> Alto
        autoQ = false;
        grace = 1.5f; qAccum = 0.0f; qFrames = 0;
        announce(win, hour, tier, autoQ);
    };
    auto generate = [&]() {
        stageCancel();
        {   // um quadro "GERANDO..." antes do trabalho bloqueante
            int ww = 0, wh = 0;
            SDL_GL_GetDrawableSize(win, &ww, &wh);
            glViewport(0, 0, ww, wh);
            glClearColor(0.03f, 0.07f, 0.05f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            char none[kMaxMenu][40];
            none[0][0] = 0;
            drawMenu(ww, wh, "GERANDO...", 0, 0, none, "");
            SDL_GL_SwapWindow(win);
        }
        hour = 8.0f;
        jumpTarget = -1.0f;
        lastPeriod = periodName(hour);
        Uint64 t0 = SDL_GetPerformanceCounter();
        macro::load();
        gTorchTaken.assign(size_t(macrodata::kCaves), 0);
        deltaLoad();
        if (gotoX >= 0.0) { gOx = std::floor(gotoX * 1000.0 / 16.0) * 16.0; gOz = std::floor(gotoZ * 1000.0 / 16.0) * 16.0; gWinCave = -1; }
        else { startCave = std::max(0, std::min(macrodata::kCaves - 1, startCave)); gWinCave = startCave; gOx = double(macrodata::kCave[startCave].x); gOz = double(macrodata::kCave[startCave].z); }
        generateWorld(wSeed, wTrees, hour);
        std::printf("Mundo gerado: semente %u, arvores %s, %zu arvores, %zu arbustos, %zu touceiras de grama, %zu bots em %.0f ms\n",
                    wSeed, kTreesName[wTrees], gTrees.size(), gShrubs.size(), gGrass[0].size() + gGrass[1].size(), gBots.size(),
                    1000.0 * double(SDL_GetPerformanceCounter() - t0) / double(SDL_GetPerformanceFrequency()));
        std::fflush(stdout);
        worldReady = true;
        pitch = 0.0f;
        if (gSite.on && !startOnSurface) {   // a partida comeca no salao da caverna (embaixo do mapa), de frente para a parede das sombras
            px = gCaveL.spawnX + gSite.ox; pz = gCaveL.spawnZ + gSite.oz; yaw = gCaveL.spawnYaw;
            pl.y = caveFloorW(px, pz);
            hudText = "A CAVERNA"; hudT = 4.0f;
        } else if (gSite.on) {   // --no-cave: no platô da entrada, de frente para a vala
            px = gCaveL.endX + gSite.ox + gCaveL.exitDX * 3.0f; pz = gCaveL.endZ + gSite.oz + gCaveL.exitDZ * 3.0f;
            yaw = cave::yawFor(-gCaveL.exitDX, -gCaveL.exitDZ);
            pl.y = heightAt(px, pz);
        } else {
            px = 0.0f; pz = 0.0f; yaw = 0.0f;
            pl.y = heightAt(px, pz);
        }
        gInCave = underRoof(px, pz, pl.y + 0.5f);
        pl.vy = 0.0f; pl.grounded = true;
        thirdPerson = false; camMode = 0; jumpReq = false;
        plHp = float(pc.force); panel = 0; aimBot = -1;   // v0.21.0
        hasTorch = false; gTorchLit = false; gHallTorch.taken = false; std::fill(gTorchTaken.begin(), gTorchTaken.end(), char(0)); deltaSave(); slot = 0; gTorchEquipped = false; flashK = 0.0f; pickReq = false;   // v0.19.0: comeca de maos vazias
        gInv = inv::Inventory(); gInv.eq[inv::kTorso] = gInv.make(inv::kRobe, 1); gItems.clear(); gUi = InvUi(); itemNear = -1;   // v0.21.3: inventario vazio; a tocha da sala das sombras e o unico item
        grace = 1.5f; qAccum = 0.0f; qFrames = 0;
        goScreen(kScrPlay);
    };
    // v0.22.3: recentra a janela jogavel (400 x 400 m) no mundo macro. Tudo e regenerado de forma deterministica a partir das coordenadas globais;
    // o jogador, o grupo e os objetos largados sao transportados (as demais criaturas e o estado local da janela nao persistem).
    auto drawLoading = [&](const char* msg) {
        int ww = 0, wh = 0;
        SDL_GL_GetDrawableSize(win, &ww, &wh);
        glViewport(0, 0, ww, wh);
        glClearColor(0.03f, 0.07f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        char none[kMaxMenu][40];
        none[0][0] = 0;
        drawMenu(ww, wh, msg, 0, 0, none, "");
        SDL_GL_SwapWindow(win);
    };
    auto recenter = [&](double nox, double noz, int ncave, bool teleport) {
        stageCancel();
        drawLoading(teleport ? "VIAJANDO..." : "CARREGANDO REGIAO...");
        const double oox = gOx, ooz = gOz;
        const float yOld = gYoff;
        if (gWinCave >= 0 && gWinCave < int(gTorchTaken.size())) gTorchTaken[size_t(gWinCave)] = gHallTorch.taken ? 1 : 0;
        std::vector<Bot> keepB;
        for (const Bot& b : gBots) if (b.inGroup && !b.dead) keepB.push_back(b);
        const std::vector<WorldItem> keepI = gItems;
        nox = macro::wrapX(nox);
        double ddx = nox - oox; if (ddx > macro::kWorldW * 0.5) ddx -= macro::kWorldW; if (ddx < -macro::kWorldW * 0.5) ddx += macro::kWorldW;
        const float dx = float(ddx), dz = float(noz - ooz);
        gOx = nox; gOz = noz; gWinCave = ncave;
        Uint64 t0 = SDL_GetPerformanceCounter();
        generateWorld(wSeed, wTrees, hour);
        const float dy = gYoff - yOld;
        if (teleport) { px = 0.0f; pz = 0.0f; pl.y = heightAt(0.0f, 0.0f); pl.vy = 0.0f; }
        else { px -= dx; pz -= dz; pl.y += dy; }
        gLastPx = px; gLastPz = pz; gPlayerFeetY = pl.y;
        for (Bot b : keepB) {
            if (teleport) { const float a = 6.28318f * botRand(); b.x = px + 2.0f * std::cos(a); b.z = pz + 2.0f * std::sin(a); }
            else { b.x -= dx; b.z -= dz; }
            b.tx = b.x; b.tz = b.z; b.y = heightAt(b.x, b.z); b.stuckT = 0.0f;
            if (b.cave) continue;
            gBots.push_back(b);
        }
        if (!teleport)
            for (WorldItem it : keepI) {
                it.x -= dx; it.z -= dz; it.y += dy;
                if (std::fabs(it.x) < kWorldHalf - 2.0f && std::fabs(it.z) < kWorldHalf - 2.0f) gItems.push_back(it);
            }
        gInCave = underRoof(px, pz, pl.y + 0.5f);
        itemNear = -1; aimBot = -1;
        grace = 1.5f; qAccum = 0.0f; qFrames = 0;
        std::printf("Janela recentrada: origem (%.0f, %.0f) m, %s, %zu arvores, em %.0f ms\n", gOx, gOz, gWinCave >= 0 ? "caverna fixa" : "livre", gTrees.size(),
                    1000.0 * double(SDL_GetPerformanceCounter() - t0) / double(SDL_GetPerformanceFrequency()));
        std::fflush(stdout);
    };
    // v0.22.4: troca atomica da janela construida em segundo plano (origem flutuante): sem tela de carregamento
    auto commitStage = [&]() {
        const Uint64 t0 = SDL_GetPerformanceCounter();
        if (gWinCave >= 0 && gWinCave < int(gTorchTaken.size())) gTorchTaken[size_t(gWinCave)] = gHallTorch.taken ? 1 : 0;
        stageSwapIn();   // agora os globais sao o mundo NOVO e gSet guarda o antigo
        double ddx = gOx - gSet->s_gOx; if (ddx > macro::kWorldW * 0.5) ddx -= macro::kWorldW; if (ddx < -macro::kWorldW * 0.5) ddx += macro::kWorldW;
        const float dx = float(ddx), dz = float(gOz - gSet->s_gOz), dy = gYoff - gSet->s_gYoff;
        px -= dx; pz -= dz; pl.y += dy;
        gLastPx = px; gLastPz = pz; gPlayerFeetY = pl.y;
        std::vector<Bot> fresh = std::move(gBots);
        gBots.clear();
        int kept = 0;
        for (Bot b : gSet->s_gBots) {   // criaturas do mundo antigo: o grupo vem junto; as demais ficam onde estao (se ainda dentro da janela)
            if (b.dead || b.cave) continue;
            b.x -= dx; b.z -= dz;
            if (!b.inGroup && (std::fabs(b.x) > kWorldHalf - 10.0f || std::fabs(b.z) > kWorldHalf - 10.0f)) continue;
            b.tx -= dx; b.tz -= dz; b.y = heightAt(b.x, b.z); b.stuckT = 0.0f;
            if (!b.inGroup) ++kept;
            gBots.push_back(b);
        }
        for (Bot& b : fresh) {   // criaturas do mundo novo: as das cavernas sempre; as de fora so longe do jogador (nao brotam na frente dele)
            if (!b.cave && (kept >= kBotCount || std::hypot(b.x - px, b.z - pz) < 100.0f)) continue;
            if (!b.cave) ++kept;
            gBots.push_back(b);
        }
        std::vector<WorldItem> its;
        for (WorldItem it : gItems) {
            it.x -= dx; it.z -= dz; it.y += dy;
            if (std::fabs(it.x) < kWorldHalf - 2.0f && std::fabs(it.z) < kWorldHalf - 2.0f) its.push_back(it);
        }
        gItems = its;
        const std::string wasLoc = gWinCave >= 0 ? "caverna fixa" : "livre";
        stageFinish();
        gVol.histValid = false;
        gInCave = underRoof(px, pz, pl.y + 0.5f);
        itemNear = -1; aimBot = -1;
        std::printf("Janela trocada (sem carregamento): origem (%.0f, %.0f) m, %s, %zu arvores | construcao %.0f ms em fatias (pior %.1f ms), troca %.1f ms\n", gOx, gOz, wasLoc.c_str(), gTrees.size(), gStage.ms, gStage.worst,
                    1000.0 * double(SDL_GetPerformanceCounter() - t0) / double(SDL_GetPerformanceFrequency()));
        std::fflush(stdout);
    };
    // Todo jogo/mundo novo passa pela criacao de personagem antes da gameplay (a tela ja entra com um sorteado).
    auto newGame = [&]() {
        cand = chr::generate(dice);
        goScreen(kScrChar);
        menuSel = 1;   // COMECAR ja selecionado (GERAR OUTRO e opcional)
    };
    auto inMenu = [&]() { return screen != kScrPlay || menuOpen; };
    auto menuCount = [&]() { if (screen == kScrPlay && (panel == 3 || panel == 4)) return 1; if (screen == kScrPlay && panel == 5) return 11; if (screen == kScrPlay && panel == 1) return std::max(1, int(groupMembers().size())); if (screen == kScrPlay && panel == 2) return 2;
        return screen == kScrTitle ? 3 : (screen == kScrChar ? kCharItems : (screen == kScrWorld ? 3 : 4)); };
    // dir: 0 = Enter/clique, -1/+1 = setas (A/D) na tela NOVO MUNDO
    auto activate = [&](int item, int dir) {
        if (screen == kScrPlay && (panel == 3 || panel == 4)) return;
        if (screen == kScrPlay && panel == 1) {   // painel: Enter/clique remove o integrante selecionado
            const std::vector<int> m = groupMembers();
            if (item >= 0 && item < int(m.size())) { removeMember(m[size_t(item)]); menuSel = std::max(0, std::min(menuSel, int(m.size()) - 2)); }
            return;
        }
        if (screen == kScrPlay && panel == 2) { interact(item); return; }
        if (screen == kScrPlay && panel == 5) {   // v0.22.5: menu de mods
            const int ncity = macrodata::kCities, st = (dir == 0) ? 1 : dir;
            switch (item) {
                case 0: modFly = !modFly; if (modFly) { pl.grounded = false; pl.vy = 0.0f; } break;
                case 1: modNoclip = !modNoclip; break;
                case 2: modSpd = (modSpd + st + 4) % 4; break;
                case 3: modJump = (modJump + st + 3) % 3; break;
                case 4: hour = std::fmod(hour + float(st) + 24.0f, 24.0f); jumpTarget = -1.0f; break;
                case 5: modFreeze = !modFreeze; break;
                case 6: gWx.mode = (gWx.mode + st + 5) % 5; gWx.probeT = 0.0f; std::snprintf(hudBuf, sizeof hudBuf, "CLIMA: %s", kWxName[gWx.mode]); hudText = hudBuf; hudT = 2.0f; break;
                case 7: gWx.flash = 1.0f; gWx.pulse = 0.12f; gWx.thunderIn = 1.2f; break;   // RAIO AGORA
                case 8:
                    if (dir != 0) modCity = (modCity + dir + ncity) % ncity;
                    else {
                        const macrodata::City& c = macrodata::kCity[modCity];
                        setPause(false);
                        recenter(double(c.x), double(c.z), -1, true);
                        hudText = "VIAGEM RAPIDA"; hudT = 2.5f;
                    }
                    break;
                case 9: { const float g = groundFor(px, pz, pl.y); pl.y = g + 300.0f; pl.vy = 0.0f; pl.grounded = false; modFly = true; setPause(false); hudText = "VOO LIGADO"; hudT = 2.0f; break; }
                default: setPause(false); break;
            }
            return;
        }
        if (screen == kScrTitle) {
            if (item == 0) { if (worldReady) goScreen(kScrPlay); else newGame(); }
            else if (item == 1) newGame();
            else running = false;
        } else if (screen == kScrChar) {
            if (item == 0) cand = chr::generate(dice);                 // GERAR OUTRO
            else if (item == 1) { pc = cand; generate(); }             // COMECAR: confirma o personagem, gera o mundo e entra
            else goScreen(kScrTitle);
        } else if (screen == kScrWorld) {
            const int step = (dir == 0) ? 1 : dir;
            switch (item) {
                case 0: {
                    int v = int(wSeed) + dir;
                    if (dir == 0) v = int(SDL_GetPerformanceCounter() % 100000u);  // aleatoria
                    if (v < 0) v = 99999;
                    if (v > 99999) v = 0;
                    wSeed = unsigned(v);
                    break;
                }
                case 1: newGame(); break;
                default: goScreen(kScrTitle); break;
            }
        } else {  // pausa
            switch (item) {
                case 0: setPause(false); break;
                case 1: cycleQuality(); break;
                case 2: goScreen(kScrTitle); break;
                default: running = false; break;
            }
        }
    };
    // Monta titulo, itens e dica da tela atual; devolve o numero de itens.
    auto buildMenu = [&](char (*lab)[40], const char** title, const char** hint) -> int {
        if (screen == kScrTitle) {
            *title = "FLORESTA";
            *hint = "W S ENTER";
            std::snprintf(lab[0], 40, "%s", worldReady ? "CONTINUAR" : "JOGAR");
            std::snprintf(lab[1], 40, "NOVO PERSONAGEM");
            std::snprintf(lab[2], 40, "SAIR");
            return 3;
        }
        if (screen == kScrWorld) {
            *title = "NOVO MUNDO";
            *hint = "W S  A D  ENTER  ESC";
            std::snprintf(lab[0], 40, "SEMENTE: %u", wSeed);
            std::snprintf(lab[1], 40, "CRIAR PERSONAGEM");
            std::snprintf(lab[2], 40, "VOLTAR");
            return 3;
        }
        if (panel == 2 && panelTarget >= 0 && panelTarget < int(gBots.size())) {
            const Bot& b = gBots[size_t(panelTarget)];
            static char info[64];
            char a[24];
            std::snprintf(info, sizeof info, "%s  FORCA %d  VIDA %s/%d  PESO %s KG", chr::data(b.c.race).name, b.c.force, f2(a, double(b.hp)), b.c.force, f2(lab[5], double(b.c.weightKg)));
            *title = b.c.name;
            *hint = info;
            std::snprintf(lab[0], 40, "%s", b.inGroup ? "NO GRUPO" : "GRUPO");   // v0.21.6: sem ATACAR: soco com a mao equipada (clique esquerdo)
            std::snprintf(lab[1], 40, "EMPURRAR");
            return 2;
        }
        if (panel == 5) {
            *title = "MODS";
            *hint = "W S  A D AJUSTA  ENTER  F1 FECHA";
            std::snprintf(lab[0], 40, "VOAR: %s", modFly ? "SIM" : "NAO");
            std::snprintf(lab[1], 40, "ATRAVESSAR TUDO: %s", modNoclip ? "SIM" : "NAO");
            std::snprintf(lab[2], 40, "VELOCIDADE: X%d", int(kModSpd[modSpd]));
            std::snprintf(lab[3], 40, "PULO: X%d", int(kModJump[modJump] * 2.0f) / 2 + (kModJump[modJump] > 3.0f ? 1 : 0));
            std::snprintf(lab[4], 40, "HORA: %02d H", int(hour) % 24);
            std::snprintf(lab[5], 40, "TEMPO: %s", modFreeze ? "PARADO" : "ANDA");
            std::snprintf(lab[6], 40, "CLIMA: %s", kWxName[gWx.mode]);
            std::snprintf(lab[7], 40, "RAIO AGORA");
            std::snprintf(lab[8], 40, "CIDADE: %.22s", upperAscii(macrodata::kCity[modCity].name).c_str());
            std::snprintf(lab[9], 40, "SUBIR 300 M E VOAR");
            std::snprintf(lab[10], 40, "FECHAR");
            return 11;
        }
        *title = "PAUSA";
        *hint = "W S ENTER ESC";
        std::snprintf(lab[0], 40, "CONTINUAR");
        std::snprintf(lab[1], 40, "QUALIDADE: %s%s", kTierUpper[tier], autoQ ? " AUTO" : "");
        std::snprintf(lab[2], 40, "MENU PRINCIPAL");
        std::snprintf(lab[3], 40, "SAIR");
        return 4;
    };

    SDL_SetWindowTitle(win, "Floresta MVP");
    Uint64 prev = SDL_GetPerformanceCounter();
    const double freq = double(SDL_GetPerformanceFrequency());

    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = float(double(now - prev) / freq);
        prev = now;
        if (dt > 0.05f) dt = 0.05f;
        gTex.update(double(dt));   // relogio das texturas (anim. 10 Hz / liquidos)

        SDL_Event e;
#ifdef FLORESTA_TOUCH
        tch::setContext(win, screen == kScrPlay ? (!menuOpen ? tch::kCPlay : panel == 3 ? tch::kCInv : panel == 4 ? tch::kCMap : tch::kCPause)
                             : screen == kScrWorld ? tch::kCWorld : screen == kScrChar ? tch::kCChar : tch::kCTitle,
                        hasTorch, slot);
#endif
        while (SDL_PollEvent(&e)) {
#ifdef FLORESTA_TOUCH
            if (tch::handle(e, win)) continue;   // dedos viram teclas/mouse (eventos novos na fila)
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_AC_BACK) e.key.keysym.sym = SDLK_ESCAPE;   // botao VOLTAR do Android
#endif
            if (e.type == SDL_QUIT) {
                running = false;
            } else if (e.type == SDL_KEYDOWN) {
                const SDL_Keycode sym = e.key.keysym.sym;
                if (e.key.repeat) {  // segurar A/D na semente repete a mudanca
                    if (screen == kScrWorld && menuSel == 0) {
                        if (sym == SDLK_LEFT || sym == SDLK_a) activate(0, -1);
                        else if (sym == SDLK_RIGHT || sym == SDLK_d) activate(0, 1);
                    }
                    continue;
                }
                switch (sym) {
                    case SDLK_ESCAPE:
                        if (screen == kScrPlay && panel == 3 && gUi.drag) gUi.drag = false;   // cancela o arrasto (o item nunca saiu do lugar)
                        else if (screen == kScrPlay) setPause(!menuOpen);
                        else if (screen == kScrWorld || screen == kScrChar) goScreen(kScrTitle);
                        break;
                    case SDLK_UP: case SDLK_w:
                        if (inMenu()) menuSel = (menuSel + menuCount() - 1) % menuCount();
                        break;
                    case SDLK_DOWN: case SDLK_s:
                        if (inMenu()) menuSel = (menuSel + 1) % menuCount();
                        break;
                    case SDLK_LEFT: case SDLK_a:
                        if (screen == kScrWorld && menuSel == 0) activate(menuSel, -1);
                        else if (screen == kScrPlay && panel == 5) activate(menuSel, -1);
                        else if (screen == kScrPlay && panel == 1) menuSel = (menuSel + menuCount() - 1) % menuCount();
                        break;
                    case SDLK_RIGHT: case SDLK_d:
                        if (screen == kScrWorld && menuSel == 0) activate(menuSel, 1);
                        else if (screen == kScrPlay && panel == 5) activate(menuSel, 1);
                        else if (screen == kScrPlay && panel == 1) menuSel = (menuSel + 1) % menuCount();
                        break;
                    case SDLK_RETURN: case SDLK_KP_ENTER:
                        if (inMenu()) activate(menuSel, 0);
                        break;
                    case SDLK_SPACE:   // menu: confirma | jogo: pula
                        if (inMenu()) activate(menuSel, 0);
                        else if (screen == kScrPlay) jumpReq = true;
                        break;
                    case SDLK_v: case SDLK_c:   // 1a <-> 3a pessoa
                        if (screen == kScrPlay && !menuOpen) { camMode = (camMode + 1) % 3; thirdPerson = camMode > 0; camMsgT = 1.6f; }
                        break;
                    case SDLK_F11:
                        toggleFullscreen(win);
                        ignoreMouse = 2;
                        grace = 1.5f; qAccum = 0.0f; qFrames = 0;
                        break;
                    case SDLK_o: if (!menuOpen) {   // v0.21.6: O veste/tira o roupao (e item de 2x2 do inventario; tambem da para arrastar do espaco do TORSO)
                        const char* er = nullptr;
                        if (gInv.eq[inv::kTorso].id == inv::kRobe) { hudText = gInv.quick(inv::equipLoc(inv::kTorso), &er) ? "ROUPAO GUARDADO NO INVENTARIO" : "SEM ESPACO (4 QUADRADOS)"; }
                        else { int ri = -1; for (int k = 0; k < gInv.capacity(); ++k) if (gInv.at(inv::storeLoc(k)) && gInv.at(inv::storeLoc(k))->id == inv::kRobe) { ri = k; break; }
                               hudText = ri >= 0 && gInv.quick(inv::storeLoc(ri), &er) ? "ROUPAO VESTIDO" : "SEM ROUPAO NO INVENTARIO"; }
                        hudT = 2.0f; } break;
                    case SDLK_t:  // pula para o proximo marco (6h, 12h, 18h, 24h)
                        if (screen == kScrPlay && !menuOpen)
                            jumpTarget = (jumpTarget >= 0.0f) ? jumpTarget + 6.0f
                                                              : (std::floor(hour / 6.0f) + 1.0f) * 6.0f;
                        break;
                    case SDLK_1: case SDLK_KP_1:
                        if (screen == kScrPlay && !menuOpen) setSlot(0);
                        break;
                    case SDLK_2: case SDLK_KP_2:
                        if (screen == kScrPlay && !menuOpen) setSlot(1);
                        break;
                    case SDLK_e:   // E: tocha/braseiro ao alcance, depois objetos do cenario; senao abre/fecha as estatisticas
                        if (screen == kScrPlay && !menuOpen) { if (torchNear || gBrazNear) pickReq = true; else if (itemNear >= 0) startReach(itemNear); else openPanel(1, -1); }
                        else if (screen == kScrPlay && panel == 1) setPause(false);
                        else if (screen == kScrPlay && panel == 3) tabAction(0);
                        break;
                    case SDLK_F2:   // v0.22.5-android: resolucao da cena 3D (so quando a cena vai para o FBO)
                        if (gScene.enabled && !gScene.failed) {
                            const int n = int(sizeof kSceneScales / sizeof kSceneScales[0]);
                            int i = 0; while (i < n && kSceneScales[i] < gScene.scale - 0.01f) ++i;
                            gScene.scale = kSceneScales[(i + 1) % n];
                            sceneScaleSave();
                            static char msg[48]; std::snprintf(msg, sizeof msg, "RESOLUCAO 3D: %d%%", int(gScene.scale * 100.0f + 0.5f));
                            hudText = msg; hudT = 2.0f;
                        } else { hudText = gScene.failed ? "RESOLUCAO 3D: INDISPONIVEL NESTE APARELHO" : "RESOLUCAO 3D: SO NO ANDROID"; hudT = 2.0f; }
                        break;
                    case SDLK_r:   // R: gira o item no inventario (no arraste, ou o item sob o mouse); no jogo recarrega a arma
                        if (kWeapons && screen == kScrPlay && !menuOpen && !thirdPerson) gGun.reload();
                        if (screen == kScrPlay && menuOpen && panel == 3) {
                            if (gUi.drag) { if (gUi.from.kind == 2) { gUi.dragRot = !gUi.dragRot; sfx::play(sfx::kNav); } }
                            else if (gUi.hover.kind == 2) { const char* er = nullptr; if (gInv.rotate(gUi.hover, &er)) sfx::play(sfx::kSelect); else invMsg(er ? er : "NAO GIRA"); }
                        }
                        break;
                    case SDLK_i:   // I: abre/fecha o inventario
                        if (screen == kScrPlay && !menuOpen) openPanel(3, -1);
                        else if (screen == kScrPlay && panel == 3) setPause(false);
                        else if (screen == kScrPlay && panel == 1) tabAction(1);
                        break;
                    case SDLK_f:   // F: menu de interacao com o personagem na mira
                        if (screen == kScrPlay && !menuOpen && aimBot >= 0) openPanel(2, aimBot);
                        else if (screen == kScrPlay && panel == 2) setPause(false);
                        break;
                    case SDLK_F1:   // v0.22.5: menu de mods
                        if (screen == kScrPlay && !menuOpen) openPanel(5, -1);
                        else if (screen == kScrPlay && panel == 5) setPause(false);
                        break;
                    case SDLK_m:   // v0.22.3: mapa-mundo
                        if (screen == kScrPlay && !menuOpen) openPanel(4, -1);
                        else if (screen == kScrPlay && panel == 4) setPause(false);
                        break;
                    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS: case SDLK_PAGEUP:
                        if (screen == kScrPlay && menuOpen && panel == 4) { int ww = 1, wh = 1; SDL_GetWindowSize(win, &ww, &wh); mapZoomBy(1.4, float(mapMx), float(mapMy), ww, wh); }
                        break;
                    case SDLK_MINUS: case SDLK_KP_MINUS: case SDLK_PAGEDOWN:
                        if (screen == kScrPlay && menuOpen && panel == 4) { int ww = 1, wh = 1; SDL_GetWindowSize(win, &ww, &wh); mapZoomBy(1.0 / 1.4, float(mapMx), float(mapMy), ww, wh); }
                        break;
                    case SDLK_q:
                        if (screen == kScrPlay) cycleQuality();
                        break;
                    default: break;
                }
            } else if ((e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) && e.button.button == SDL_BUTTON_LEFT && screen == kScrPlay && menuOpen && panel == 4) {   // v0.22.3: viagem rapida pelo mapa
                // v0.22.5-android: com o dedo, arrastar move o mapa e so um toque curto (soltou sem arrastar) viaja
                const bool touchM = e.button.which == SDL_TOUCH_MOUSEID;
                if (touchM && e.type == SDL_MOUSEBUTTONDOWN) { mapDragPx = 0; continue; }
                if (e.type == SDL_MOUSEBUTTONUP && (!touchM || mapDragPx > 18)) continue;
                int ww = 1, wh = 1;
                SDL_GetWindowSize(win, &ww, &wh);
                const MapRect R = mapRect(ww, wh);
                double tgx, tgz;
                if (mapToWorld(float(e.button.x), float(e.button.y), R, tgx, tgz)) {
                    if (macro::biomeAt(tgx, tgz) == macro::kOcean) { hudText = "AGUA: ESCOLHA UMA TERRA"; hudT = 2.0f; sfx::play(sfx::kNav); }
                    else {
                        setPause(false);
                        recenter(std::floor(tgx / 16.0) * 16.0, std::floor(tgz / 16.0) * 16.0, -1, true);
                        hudText = "VIAGEM RAPIDA"; hudT = 2.5f;
                    }
                }
            } else if ((e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) && screen == kScrPlay && menuOpen && panel == 3) {
                invMouse(e.type == SDL_MOUSEBUTTONDOWN, e.button.button, e.button.x, e.button.y);
            } else if (e.type == SDL_MOUSEBUTTONDOWN) {
                if (inMenu()) {
                    int ww = 1, wh = 1;
                    SDL_GetWindowSize(win, &ww, &wh);
                    if (screen == kScrPlay && panel == 1 && e.button.button == SDL_BUTTON_LEFT) {
                        const int t = tabHit(float(e.button.x), float(e.button.y), float(ww), float(wh));
                        if (t >= 0) { tabAction(t); continue; }
                    }
                    const int hit = (screen == kScrPlay && panel == 1) ? panelHit(float(e.button.x), float(e.button.y), float(ww), float(wh), int(groupMembers().size()))
                                  : screen == kScrChar ? charHit(float(e.button.x), float(e.button.y), float(ww), float(wh))
                                                       : menuHit(float(e.button.x), float(e.button.y), float(ww), float(wh), menuCount());
                    if (hit >= 0) {
                        menuSel = hit;
                        if (e.button.button == SDL_BUTTON_LEFT) activate(hit, 0);
                        else if (e.button.button == SDL_BUTTON_RIGHT && ((screen == kScrWorld && hit == 0) || (screen == kScrPlay && panel == 5))) activate(hit, -1);
                    }
                } else if (e.button.button == SDL_BUTTON_LEFT) {
                    if (screen == kScrPlay && slot == 0 && !menuOpen) punchReq = true;   // v0.21.6: mao equipada: soco
                    if (kWeapons && !thirdPerson) gGun.shoot();   // arma so na 1a pessoa
                }
            } else if (e.type == SDL_MOUSEWHEEL && screen == kScrPlay && menuOpen && panel == 4) {   // v0.22.5: zoom do mapa em torno do cursor
                int ww = 1, wh = 1;
                SDL_GetWindowSize(win, &ww, &wh);
                int cmx = 0, cmy = 0;
                SDL_GetMouseState(&cmx, &cmy);   // posicao atual (nao depende do ultimo MOUSEMOTION)
                mapMx = cmx; mapMy = cmy;
                float wy = float(e.wheel.y);
#if defined(SDL_VERSION_ATLEAST)
#if SDL_VERSION_ATLEAST(2, 0, 18)
                if (wy == 0.0f) wy = e.wheel.preciseY;   // rodas de alta resolucao / touchpad
#endif
#endif
                if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) wy = -wy;
                mapZoomBy(wy > 0.0f ? 1.4 : (wy < 0.0f ? 1.0 / 1.4 : 1.0), float(mapMx), float(mapMy), ww, wh);
            } else if (e.type == SDL_MOUSEMOTION) {
                if (screen == kScrPlay && menuOpen && panel == 4) {
                    const bool touchDrag = e.motion.which == SDL_TOUCH_MOUSEID && (e.motion.state & SDL_BUTTON_LMASK);   // v0.22.5-android: arrastar com o dedo
                    if (touchDrag) mapDragPx += std::abs(e.motion.xrel) + std::abs(e.motion.yrel);
                    if ((e.motion.state & SDL_BUTTON_RMASK) || touchDrag) {   // v0.22.5: arrastar com o botao direito
                        int ww = 1, wh = 1;
                        SDL_GetWindowSize(win, &ww, &wh);
                        const MapRect R = mapRect(ww, wh);
                        const MapView V = mapView();
                        gMapCx -= double(e.motion.xrel) / double(R.w) * V.wv; gMapCz -= double(e.motion.yrel) / double(R.h) * V.hv;
                        mapClamp();
                    }
                    mapMx = e.motion.x; mapMy = e.motion.y; continue;
                }
                if (screen == kScrPlay && menuOpen && panel == 3) {
                    int ww = 1, wh = 1;
                    SDL_GetWindowSize(win, &ww, &wh);
                    gUi.mx = e.motion.x; gUi.my = e.motion.y;
                    const inv::Loc hv = invHit(invLayout(float(ww), float(wh), gInv.capacity()), float(e.motion.x), float(e.motion.y));
                    if ((hv.kind != gUi.hover.kind || hv.idx != gUi.hover.idx) && hv.kind) sfx::play(sfx::kNav);
                    gUi.hover = hv;
                    continue;
                }
                if (inMenu()) {
                    int ww = 1, wh = 1;
                    SDL_GetWindowSize(win, &ww, &wh);
                    const int hit = (screen == kScrPlay && panel == 1) ? panelHit(float(e.motion.x), float(e.motion.y), float(ww), float(wh), int(groupMembers().size()))
                                  : screen == kScrChar ? charHit(float(e.motion.x), float(e.motion.y), float(ww), float(wh))
                                                       : menuHit(float(e.motion.x), float(e.motion.y), float(ww), float(wh), menuCount());
                    if (hit >= 0) menuSel = hit;
                    continue;
                }
                if (ignoreMouse > 0) continue;
                yaw   -= float(e.motion.xrel) * kMouseSens;
                pitch -= float(e.motion.yrel) * kMouseSens;
                if (pitch >  89.0f) pitch =  89.0f;
                if (pitch < -89.0f) pitch = -89.0f;
            }
        }
        if (ignoreMouse > 0) --ignoreMouse;

        int w = 0, h = 0;
        SDL_GL_GetDrawableSize(win, &w, &h);

        if (screen == kScrPlay) {
            // Tempo: ciclo completo de 24 h simuladas = 10 min reais (T pula adiante)
            if (jumpTarget >= 0.0f) {
                hour += kHourSpeed * dt;
                if (hour >= jumpTarget) { hour = jumpTarget; jumpTarget = -1.0f; }
            } else if (!modFreeze) {
                hour += kDayHoursPerSec * dt;
            }
            if (hour >= 24.0f) {
                hour -= 24.0f;
                if (jumpTarget >= 0.0f) jumpTarget -= 24.0f;
            }
            if (periodName(hour) != lastPeriod) {
                lastPeriod = periodName(hour);
                announce(win, hour, tier, autoQ);
            }

            // Movimento (bloqueado na pausa): colisao com troncos + limite de inclinacao
#ifdef FLORESTA_TOUCH
            int tww = 1, twh = 1; SDL_GetWindowSize(win, &tww, &twh);
            const Uint8* ks = tch::keyState(float(tww), float(twh));   // teclado + botoes segurados (agachar, correr, pular no voo)
#else
            const Uint8* ks = SDL_GetKeyboardState(nullptr);
#endif
            float fwd  = float(ks[SDL_SCANCODE_W]) - float(ks[SDL_SCANCODE_S]);
            float side = float(ks[SDL_SCANCODE_D]) - float(ks[SDL_SCANCODE_A]);
#ifdef FLORESTA_TOUCH
            if (tch::moving()) { bool run; tch::stick(fwd, side, run, float(tww), float(twh)); }   // joystick analogico
#endif
            gPlayerGait.crouchWant = (!menuOpen && ks[SDL_SCANCODE_LCTRL]) ? 1.0f : 0.0f;   // v0.21.5: CTRL agacha (segurar)
            const bool sprint = !menuOpen && (ks[SDL_SCANCODE_LSHIFT] || ks[SDL_SCANCODE_RSHIFT]) && gPlayerGait.crouchWant < 0.5f && gReachT < 0.0f;   // v0.21.6: SHIFT corre (segurar)
            gSprintK += ((sprint ? 1.0f : 0.0f) - gSprintK) * std::fmin(1.0f, 6.0f * dt);
            gPlayerGait.runW = gSprintK;
            if (gReachT >= 0.0f) { fwd = 0.0f; side = 0.0f; }                               // pegando um item: parado
            float len = std::sqrt(fwd * fwd + side * side);
            const chr::Body body = chr::toBody(pc);   // corpo do personagem escolhido
            gPlayerR = std::max(0.25f, body.radius + 0.12f);
            const float headH = ply::eyeHeight(body) + 0.25f;   // v0.18.8: cabeca e camera (plano proximo) sempre abaixo do arco
            const float spdMul = kModSpd[modSpd];
            if (modFly && !menuOpen) {   // v0.22.5: voo livre (olhar para cima/baixo sobe/desce; ESPACO sobe, CTRL desce)
                const float up = float(ks[SDL_SCANCODE_SPACE]) - float(ks[SDL_SCANCODE_LCTRL]);
                const float yr = yaw * kDeg2Rad, pr = pitch * kDeg2Rad, cp = std::cos(pr);
                const float sp = kMoveSpeed * 2.2f * spdMul * (1.0f + 0.65f * gSprintK) * dt;
                float cx = px + (-std::sin(yr) * cp * fwd + std::cos(yr) * side) * sp, cz = pz + (-std::cos(yr) * cp * fwd - std::sin(yr) * side) * sp;
                pl.y += (std::sin(pr) * fwd + up) * sp;
                if (!modNoclip) { resolveCollisions(cx, cz); collideCaveWorld(cx, cz, gPlayerR, pl.y, headH); }
                px = cx; pz = cz;
            } else if (len > 0.0f && !menuOpen) {
                if (len > 1.0f) { fwd /= len; side /= len; }   // v0.22.5-android: so normaliza a diagonal (o joystick de toque e analogico)
                const float yr = yaw * kDeg2Rad;
                const float fx = -std::sin(yr), fz = -std::cos(yr);
                const float rx =  std::cos(yr), rz = -std::sin(yr);
                const float dxm = (fx * fwd + rx * side) * kMoveSpeed * spdMul * (1.0f - 0.5f * gPlayerGait.crouch) * (1.0f + 0.65f * gSprintK) * dt;
                const float dzm = (fz * fwd + rz * side) * kMoveSpeed * spdMul * (1.0f - 0.5f * gPlayerGait.crouch) * (1.0f + 0.65f * gSprintK) * dt;
                float cx = px + dxm, cz = pz + dzm;
                if (modNoclip) {   // v0.22.5: atravessar tudo (arvores, ladeiras, paredes)
                    px = cx; pz = cz;
                } else if (underRoof(px, pz, pl.y)) {   // sob o teto (caverna): so a grade (rocha, murete, fogueira); sem troncos nem ladeiras
                    collideCaveWorld(cx, cz, gPlayerR, pl.y, headH);
                    px = cx; pz = cz;
                } else {
                    const float curSlope = slopeAt(px, pz);
                    auto walkable = [&](float x, float z) {
                        if (holeAt(x, z) || holeAt(x + 1.5f, z) || holeAt(x - 1.5f, z) || holeAt(x, z + 1.5f) || holeAt(x, z - 1.5f)) return true;   // vala e boca: a inclinacao la usa o terreno elevado do teto (v0.19.0: parede invisivel ao entrar)
                        const float hw = heightAt(x, z);
                        if ((hw < gYoff - kWaterDepth || waterDepthAt(x, z) > kWaterDepth) && hw <= heightAt(px, pz)) return false;   // v0.22.3: agua funda (so se pode sair dela)
                        const float sl = slopeAt(x, z);
                        return sl <= kMaxSlope || sl < curSlope;
                    };
                    resolveCollisions(cx, cz);
                    collideCaveWorld(cx, cz, gPlayerR, pl.y, headH);   // paredes da vala
                    if (!walkable(cx, cz)) {  // ladeira ingreme demais: tenta deslizar por um eixo
                        float ax = px + dxm, az = pz;
                        float bx = px, bz = pz + dzm;
                        resolveCollisions(ax, az); collideCaveWorld(ax, az, gPlayerR, pl.y, headH);
                        resolveCollisions(bx, bz); collideCaveWorld(bx, bz, gPlayerR, pl.y, headH);
                        if (walkable(ax, az))      { cx = ax; cz = az; }
                        else if (walkable(bx, bz)) { cx = bx; cz = bz; }
                        else                       { cx = px; cz = pz; }
                    }
                    px = cx; pz = cz;
                }
            }

            if (gReachT >= 0.0f && !menuOpen) {   // Hand IK: gesto de pegar (0,9 s): vai, recolhe no meio, volta
                gReachT += dt;
                const float T = gReachT;
                const float w = T < 0.38f ? anim::smooth01(T / 0.38f) : (T < 0.52f ? 1.0f : 1.0f - anim::smooth01((T - 0.52f) / 0.38f));
                if (!gReachPicked && T >= 0.40f) {
                    gReachPicked = true;
                    for (size_t i = 0; i < gItems.size(); ++i) if (gItems[i].s.uid == gReachUid) { pickItem(int(i)); break; }
                }
                gPlayerGait.reachW = w;
                if (T >= 0.90f) { gReachT = -1.0f; gPlayerGait.reachW = 0.0f; }
            } else if (gReachT < 0.0f) gPlayerGait.reachW = 0.0f;
            if (!menuOpen) {
                gRobePlayer = gInv.eq[inv::kTorso].id == inv::kRobe;
                plYawDeg = yaw; gPlayerFeetY = pl.y;
                updateBots(dt, px, pz);
                animateBots(dt);
                pushOutOfBots(px, pz);
            }

            // Vertical: pulo (so com ground check) + gravidade; segue o relevo ou o piso da caverna (groundFor)
            if (!menuOpen) {
                if (jumpReq && !modFly && ply::jump(pl)) pl.vy *= kModJump[modJump];
                const bool wasUnder = underRoof(px, pz, pl.y);
                if (modFly) {   // voo: sem gravidade; so nao entra no chao (a menos que atravesse tudo)
                    pl.vy = 0.0f; pl.grounded = false;
                    if (!modNoclip) pl.y = std::fmax(pl.y, groundFor(px, pz, pl.y) + 0.05f);
                } else ply::stepVertical(pl, groundFor(px, pz, pl.y), dt);
                if (wasUnder && !modNoclip) {   // a cabeca nao atravessa o teto de rocha (na vala a ceu aberto nao ha teto)
                    const float ceilL = cave::ceilAt(gCaveL, px - gSite.ox, pz - gSite.oz);
                    if (ceilL < gCaveL.surfY - 0.01f) {
                        const float maxY = ceilL + gSite.oy - ply::eyeHeight(body) - 0.2f;
                        if (pl.y > maxY) { pl.y = maxY; if (pl.vy > 0.0f) pl.vy = 0.0f; }
                    }
                }
                {   // v0.19.0: pulando dentro do tunel da entrada a cabeca nao atravessa o arco (ia parar dentro da casca de pedra)
                    float a, v;
                    entranceAV(px, pz, a, v);
                    if (gSite.on && a > -gSite.hl - 0.3f && a < gSite.hl && std::fabs(v) < gSite.hw) {
                        const float q = std::fabs(v) / gSite.hw;
                        if (pl.y < gSite.padY + kHa * std::sqrt(1.0f - q * q) + 0.05f) {   // so quem esta SOB o arco (quem anda no teto tem os pes acima dele)
                        const float lim = std::fmax(gSite.padY + kHa * std::sqrt(1.0f - q * q) - headH, groundFor(px, pz, pl.y));
                        if (pl.y > lim) { pl.y = lim; if (pl.vy > 0.0f) pl.vy = 0.0f; }
                        }
                    }
                }
                camMsgT = std::max(0.0f, camMsgT - dt);
                hudT = std::max(0.0f, hudT - dt);
            }
            jumpReq = false;
            {   // estado "debaixo da terra" (rege luz da lanterna, sombras e o que a GPU desenha); aviso ao entrar/sair
                const bool was = gInCave;
                gInCave = underRoof(px, pz, pl.y + 0.5f);
                if (gInCave != was && !menuOpen) { hudText = gInCave ? "A CAVERNA" : "A FLORESTA"; hudT = 2.0f; }
                {   // v0.22.1: aviso ao entrar na sala de rituais
                    static bool inRit = false;
                    int rcx, rcz;
                    const bool now = gInCave && caveCellAt(px, pz, rcx, rcz) && gCaveL.region[cave::idx(rcx, rcz)] == cave::kRRitual;
                    if (now && !inRit && !menuOpen) { hudText = "SALA DE RITUAIS"; hudT = 2.5f; }
                    inRit = now;
                }
            }

            if (worldReady && !gInCave && !menuOpen) {   // v0.22.4: a janela jogavel segue o jogador; a proxima e construida em segundo plano e trocada sem pausa
                const double gpx = gOx + double(px), gpz = gOz + double(pz);
                int tgt = -2; double tox = 0.0, toz = 0.0;
                if (gWinCave < 0) {
                    int bi = -1; double bd = 100.0 * 100.0;
                    for (int i = 0; i < macrodata::kCaves; ++i) {
                        double ddx = double(macrodata::kCave[i].x) - macro::wrapX(gpx); if (ddx > macro::kWorldW * 0.5) ddx -= macro::kWorldW; else if (ddx < -macro::kWorldW * 0.5) ddx += macro::kWorldW;
                        const double ddz = double(macrodata::kCave[i].z) - gpz, d2 = ddx * ddx + ddz * ddz;
                        if (d2 < bd) { bd = d2; bi = i; }
                    }
                    if (bi >= 0) { tgt = bi; tox = double(macrodata::kCave[bi].x); toz = double(macrodata::kCave[bi].z); }
                    else if (std::hypot(px, pz) > 32.0f) { tgt = -1; tox = std::floor(gpx / 16.0 + 0.5) * 16.0; toz = std::floor(gpz / 16.0 + 0.5) * 16.0; }
                } else if (std::hypot(px, pz) > 125.0f) { tgt = -1; tox = std::floor(gpx / 16.0 + 0.5) * 16.0; toz = std::floor(gpz / 16.0 + 0.5) * 16.0; }
                if (gStage.active) {   // a construcao em curso ainda serve?
                    double sdx = gStage.nox - macro::wrapX(gpx); if (sdx > macro::kWorldW * 0.5) sdx -= macro::kWorldW; if (sdx < -macro::kWorldW * 0.5) sdx += macro::kWorldW;
                    const double sd = std::hypot(sdx, gStage.noz - gpz);
                    const bool stale = tgt == -2 || (tgt >= 0) != (gStage.ncave >= 0) || (tgt >= 0 && tgt != gStage.ncave) || (gStage.ncave < 0 && sd > 90.0);
                    if (stale) stageCancel();
                }
                if (!gStage.active && tgt != -2) stageBegin(macro::wrapX(tox), toz, tgt, wSeed, wTrees, hour);
            }
            if (gStage.active && worldReady && !menuOpen) {
                {   // v0.23.1: orcamento adaptativo da construcao do mundo: usa a folga do quadro (alvo ~16 ms: 3..10 ms); com o jogador longe do centro da janela (carga urgente) no minimo 6 ms
                    static double lastSliceMs = 0.0;
                    const double frameMs = double(dt) * 1000.0;
                    double budget = std::fmax(3.0, std::fmin(10.0, 15.5 - std::fmax(0.0, frameMs - lastSliceMs)));
                    if (std::hypot(px, pz) > 90.0f) budget = std::fmax(budget, 6.0);
                    const Uint64 s0 = SDL_GetPerformanceCounter();
                    const bool fin = stageSlice(budget);
                    lastSliceMs = double(SDL_GetPerformanceCounter() - s0) * 1000.0 / double(SDL_GetPerformanceFrequency());
                    if (fin && !gInCave) commitStage();
                }
            }

            if (gShowFps) {   // v0.22.0: medidor de FPS (media por segundo; no bench: media, minimo e 1% pior)
                static float acc = 0.0f, tot = 0.0f; static int fr = 0; static std::vector<float> all;
                if (!menuOpen) { acc += dt; tot += dt; ++fr; all.push_back(dt); }
                if (acc >= 1.0f) {
                    char t[300]; std::snprintf(t, sizeof t, "%s  [FPS %.0f | %.1f ms | %s]", gTitleBase.c_str(), double(fr) / double(acc), double(acc) * 1000.0 / double(fr), kTierName[tier]);
                    gFpsNow = float(fr) / float(acc);   // v0.22.5-android: mostrado na tela (no celular nao ha barra de titulo)
                    SDL_SetWindowTitle(win, t);
                    std::printf("FPS %.1f (%.1f ms) qualidade=%s\n", double(fr) / double(acc), double(acc) * 1000.0 / double(fr), kTierName[tier]); std::fflush(stdout);
                    acc = 0.0f; fr = 0;
                }
                if (gBenchSec > 0.0f && tot >= gBenchSec) {
                    std::vector<float> s(all.begin() + std::min<size_t>(all.size() / 10, all.size()), all.end());
                    std::sort(s.begin(), s.end());
                    float sum = 0.0f; for (float v : s) sum += v;
                    const size_t n = std::max<size_t>(1, s.size());
                    std::printf("BENCH qualidade=%s quadros=%zu media=%.1f FPS (%.1f ms) pior1%%=%.1f FPS pior=%.1f FPS\n", kTierName[tier], n, double(n) / double(sum), double(sum) * 1000.0 / double(n),
                                1.0 / double(s.empty() ? 1.0f : s[std::min(n - 1, size_t(double(n) * 0.99))]), 1.0 / double(s.empty() ? 1.0f : s.back()));
                    std::fflush(stdout);
                    running = false;
                }
            }
            // Qualidade automatica: se a media de 2 s passar de ~22 ms (< 45 FPS), desce um nivel
            if (autoQ && tier > kTierLow) {
                if (grace > 0.0f) {
                    grace -= dt;
                } else {
                    qAccum += dt; ++qFrames;
                    if (qAccum >= 2.0f) {
                        if (qAccum / float(qFrames) > 0.022f) {
                            --tier;
                            announce(win, hour, tier, autoQ);
                        }
                        qAccum = 0.0f; qFrames = 0; grace = 0.5f;
                    }
                }
            }

            if (kWeapons) gGun.update(menuOpen ? 0.0f : dt, len > 0.0f && !menuOpen);
            Env env = computeEnv(hour);
            {   // v0.22.4: sobre neve/gelo a neblina e a bruma ficam mais ralas (o branco do chao nao some no branco do ceu); suavizado no tempo
                static float snowK = 0.0f;
                const float tgt = gInCave ? 0.0f : snowAt(px, pz);
                snowK += (tgt - snowK) * std::fmin(1.0f, dt * 0.6f);
                env.fogK *= 1.0f - 0.55f * snowK; env.hazeK *= 1.0f - 0.45f * snowK;
            }
            weatherUpdate(dt, gOx + double(px), gOz + double(pz), gInCave, env);
            gCloudCover = 0.15f + 0.82f * gWx.cover;
            if (gInCave) {   // na caverna a lanterna vale a qualquer hora
                env.flashLevel = 1.0f;
                env.flash[0] = 1.00f; env.flash[1] = 0.60f; env.flash[2] = 0.26f;
            }
            {   // luz da tocha: acende/apaga suave e tremula como a chama
                const float tk = float(SDL_GetTicks()) * 0.001f;
                const float flick = 0.93f + 0.05f * std::sin(tk * 11.0f) + 0.03f * std::sin(tk * 27.3f);
                flashK += (((gTorchEquipped && gTorchLit) ? 1.0f : 0.0f) - flashK) * std::fmin(1.0f, dt * 12.0f);
                env.flashLevel *= flashK;
                for (int c = 0; c < 3; ++c) env.flash[c] *= flashK * flick;
            }
            gThirdView = thirdPerson;
            // Camera: 1a pessoa no olho (corpo recuado para tras, visivel ao olhar para baixo); 3a orbita atras
            gFogBaseH = groundFor(px, pz, pl.y);
            Camera cam;
                        gBody.on = true; gBody.b = body; gBody.sex = pc.sex; gBody.ch = pc;
            {   // v0.21.5: 3a pessoa: o corpo gira atras da camera (rapido andando, so depois de ~55 graus parado) e a cabeca olha o resto
                if (!gBodyYawInit || !thirdPerson) { gBodyYaw = yaw; gBodyYawInit = true; }
                float d = yaw - gBodyYaw; d -= 360.0f * std::floor((d + 180.0f) / 360.0f);
                if (len > 0.0f || gReachT >= 0.0f) gBodyYaw += d * std::fmin(1.0f, dt * 14.0f);
                else { const float lim = 55.0f, ex = d - std::fmax(-lim, std::fmin(lim, d)); gBodyYaw += ex * std::fmin(1.0f, dt * 10.0f); }
                float hd = yaw - gBodyYaw; hd -= 360.0f * std::floor((hd + 180.0f) / 360.0f);
                gBody.yaw = gBodyYaw;
                gBody.fe.headYaw = thirdPerson ? std::fmax(-80.0f, std::fmin(80.0f, hd)) : 0.0f;
                gBody.fe.headPitch = thirdPerson ? std::fmax(-40.0f, std::fmin(45.0f, pitch * 0.75f)) : 0.0f;
                gBody.fe.armsDone = true; gBody.fe.noLean = !thirdPerson;
            }
            const float eyeDrop = (0.30f * gPlayerGait.crouch + 0.18f * gPlayerGait.reachW) * ply::eyeHeight(body);   // agachado/abaixando: a camera desce
            float eyeW[3] = {px, pl.y + ply::eyeHeight(body) - eyeDrop, pz};   // olho do personagem
            if (!thirdPerson) {
                cam = makeCamera(eyeW[0], eyeW[1], eyeW[2], yaw, pitch);
                ply::firstPersonBody(pl, body, yaw, gBody.pos);
                ply::firstPersonHands(body, eyeW, cam.right, cam.up, cam.fwd, gBody.pos, gBody.hand);   // maos presas a camera
                {   // v0.21.5: 1a pessoa: pernas animadas (o corpo desenhado fica atras da camera; a velocidade vem do jogador de verdade)
                    const chr::ModelScale ms = chr::toModelScale(body);
                    gPlayerGait.useExt = true; gPlayerGait.evx = (px - gLastPx) / std::fmax(dt, 1e-3f); gPlayerGait.evz = (pz - gLastPz) / std::fmax(dt, 1e-3f);
                    gAnimFeet = pl.y; anim::update(gPlayerGait, dt, gBody.pos[0], pl.y, gBody.pos[2], yaw, ms.xz, ms.y, animGround);
                    gBody.gait = &gPlayerGait;
                    gBody.fe.holdHand = -1;
                }
            } else {
                float c3[3];
                ply::thirdPersonCam(pl, body, yaw, pitch, c3);
                if (camMode == 2) {   // v0.21.7: camera na frente do personagem, olhando para ele (espelho da orbita de tras)
                    c3[0] = 2.0f * pl.x - c3[0]; c3[2] = 2.0f * pl.z - c3[2];
                    const float hy0 = pl.y + body.height * 0.85f; c3[1] = 2.0f * hy0 - c3[1];
                }
                c3[1] -= eyeDrop * 0.7f;
                if (gInCave) {   // a camera nao atravessa a rocha: encurta o braco ate o primeiro obstaculo
                    const float f = cave::clearFraction(gCaveL, px - gSite.ox, pz - gSite.oz, c3[0] - gSite.ox, c3[2] - gSite.oz, 0.3f);
                    const float hy = pl.y + body.height * 0.85f;
                    c3[0] = px + (c3[0] - px) * f; c3[2] = pz + (c3[2] - pz) * f; c3[1] = hy + (c3[1] - hy) * f;
                    if (holeAt(c3[0], c3[2]) || !caveOpenAt(c3[0], c3[2])) {   // v0.19.0: vala/boca/fora da caverna: o teto e a pedra da entrada (tratada abaixo)
                        const float fl = caveFloorCellAt(c3[0], c3[2]) ? caveFloorW(c3[0], c3[2]) : groundFor(c3[0], c3[2], hy);
                        c3[1] = std::max(c3[1], fl + 0.3f);
                    } else
                        c3[1] = std::min(std::max(c3[1], caveFloorW(c3[0], c3[2]) + 0.3f), caveCeilW(c3[0], c3[2]) - 0.25f);
                } else {
                    c3[1] = std::max(c3[1], groundFor(c3[0], c3[2], pl.y + 1.0f) + 0.3f);   // camera nao entra no chao
                }
                {   // v0.19.0: a camera nunca fica dentro da pedra da entrada (descendo a rampa em 3a pessoa ela passava pelo teto)
                    const float hx = px, hy2 = pl.y + body.height * 0.85f, hz = pz;
                    if (inEntranceStone(c3[0], c3[1], c3[2])) {
                        float lo = 0.0f, hi = 1.0f;   // lo = fora da pedra (a cabeca), hi = dentro
                        for (int it = 0; it < 12; ++it) {
                            const float m = 0.5f * (lo + hi);
                            if (inEntranceStone(hx + (c3[0] - hx) * m, hy2 + (c3[1] - hy2) * m, hz + (c3[2] - hz) * m)) hi = m; else lo = m;
                        }
                        const float f = std::max(0.0f, lo - 0.04f);
                        c3[0] = hx + (c3[0] - hx) * f; c3[1] = hy2 + (c3[1] - hy2) * f; c3[2] = hz + (c3[2] - hz) * f;
                    }
                }
                cam = camMode == 2 ? makeCamera(c3[0], c3[1], c3[2], yaw + 180.0f, -pitch) : makeCamera(c3[0], c3[1], c3[2], yaw, pitch);
                gBody.pos[0] = pl.x; gBody.pos[1] = pl.y; gBody.pos[2] = pl.z;
                ply::handOffsets(body, yaw, gBody.hand);
                {   // v0.21.3: andar procedural do jogador (3a pessoa)
                    const chr::ModelScale ms = chr::toModelScale(body);
                    gPlayerGait.useExt = true; gPlayerGait.evx = (px - gLastPx) / std::fmax(dt, 1e-3f); gPlayerGait.evz = (pz - gLastPz) / std::fmax(dt, 1e-3f);
                    gAnimFeet = pl.y; anim::update(gPlayerGait, dt, pl.x, pl.y, pl.z, gBodyYaw, ms.xz, ms.y, animGround);
                    gBody.gait = &gPlayerGait;
                    armPose(body, gBodyYaw, gPlayerGait, gBody.hand);   // balanco/inclinacao; depois a tocha na mao
                    gBody.fe.holdHand = (gTorchEquipped && gInv.eq[inv::kHandR].id == inv::kTorch) ? 1 : ((gTorchEquipped && gInv.eq[inv::kHandL].id == inv::kTorch) ? 0 : -1);
                    if (gBody.fe.holdHand >= 0) gHoldHand = gBody.fe.holdHand;
                    gHoldK += ((gBody.fe.holdHand >= 0 ? 1.0f : 0.0f) - gHoldK) * std::fmin(1.0f, dt * 9.0f);
                    if (gHoldK > 0.005f) {   // Object Attachment: a mao sobe e vai a frente segurando a tocha (sem balancar)
                        float rest[2][3]; ply::handOffsets(body, gBodyYaw, rest);
                        const float yr2 = gBodyYaw * kDeg2Rad, sc = body.height / 1.78f; const int hh = gHoldHand;
                        const float hp[3] = {rest[hh][0] - std::sin(yr2) * 0.30f * sc, rest[hh][1] + 0.32f * sc - 0.12f * sc * gPlayerGait.crouch, rest[hh][2] - std::cos(yr2) * 0.30f * sc};
                        for (int k = 0; k < 3; ++k) gBody.hand[hh][k] += (hp[k] - gBody.hand[hh][k]) * gHoldK;
                    }
                }
            }
            if (punchReq && punchT < 0.0f && gReachT < 0.0f && !menuOpen) { punchT = 0.0f; punchHitDone = false; }
            punchReq = false;
            float punchK = 0.0f;
            if (punchT >= 0.0f) {   // soco: vai e volta em 0,38 s; o golpe acerta em 0,14 s
                punchT += dt;
                if (!punchHitDone && punchT >= 0.14f) { punchHitDone = true; punchHit(); }
                if (punchT >= 0.38f) punchT = -1.0f; else punchK = std::sin(3.14159265f * punchT / 0.38f);
            }
            if (punchK > 0.001f) {   // a mao da frente (a direita; a esquerda se a tocha esta na direita) vai ao alvo
                const int ph = (thirdPerson && gBody.fe.holdHand == 1) ? 0 : 1;
                if (!thirdPerson) {
                    for (int k = 0; k < 3; ++k) gBody.hand[ph][k] += cam.fwd[k] * 0.60f * punchK + cam.up[k] * 0.06f * punchK;
                } else {
                    const float yr3 = gBodyYaw * kDeg2Rad, sc3 = body.height / 1.78f;
                    gBody.hand[ph][0] += -std::sin(yr3) * 0.62f * sc3 * punchK; gBody.hand[ph][2] += -std::cos(yr3) * 0.62f * sc3 * punchK; gBody.hand[ph][1] += 0.28f * sc3 * punchK;
                }
            }
            {   // v0.21.7: Wall & Obstacle Touching: perto de parede/tronco/braseiro o personagem apoia a(s) mao(s) na superficie (3a pessoa)
                const float sc4 = body.height / 1.78f, rr = gPlayerR;
                const float yb = gBodyYaw * kDeg2Rad, fxb = -std::sin(yb), fzb = -std::cos(yb), lxb = -std::cos(yb), lzb = std::sin(yb);   // frente e esquerda
                bool bF = false, bL = false, bR = false;
                const float armL = 0.42f * body.height, reachMax = body.radius + armL;
                float wF = 0.0f, wL = 0.0f, wR = 0.0f;   // distancia ate a superficie (do centro do jogador)
                if (!menuOpen && thirdPerson && pl.grounded && gReachT < 0.0f) {
                    auto wallDist = [&](float ox, float oz, float maxD) {   // anda um raio fino ao longo da direcao ate bater (-1 = livre)
                        for (float d = 0.08f; d <= maxD; d += 0.04f) {
                            float cx = px + ox * d, cz = pz + oz * d;
                            botCollide(cx, cz, 0.02f, pl.y);
                            if (std::hypot(cx - (px + ox * d), cz - (pz + oz * d)) > 0.005f) return d;
                        }
                        return -1.0f;
                    };
                    const float lim = std::fmin(reachMax, rr + 0.18f);
                    wF = wallDist(fxb, fzb, lim); bF = wF > 0.0f;
                    if (gSprintK < 0.3f || len > 0.0f) { wL = wallDist(lxb, lzb, lim); wR = wallDist(-lxb, -lzb, lim); bL = wL > 0.0f; bR = wR > 0.0f; }
                    if (bF) bL = bR = false;
                }
                const float kk = std::fmin(1.0f, dt * 9.0f);
                gTouch[0] += ((bF ? 1.0f : 0.0f) - gTouch[0]) * kk; gTouch[1] += ((bL ? 1.0f : 0.0f) - gTouch[1]) * kk; gTouch[2] += ((bR ? 1.0f : 0.0f) - gTouch[2]) * kk;
                gPlayerGait.touchW = gTouch[0];
                if (thirdPerson && punchK < 0.001f) {
                    const int heldH = gBody.fe.holdHand;
                    const float hy = 0.60f * body.height, reach = std::fmin(wF, reachMax);
                    auto toward = [&](int h, float tx, float tz, float w) {   // mao h vai ate (tx, tz) relativo aos pes, com peso w
                        if (h == heldH || w < 0.004f) return;
                        const float tg[3] = {tx, hy, tz};
                        for (int k = 0; k < 3; ++k) gBody.hand[h][k] += (tg[k] - gBody.hand[h][k]) * w;
                    };
                    for (int h = 0; h < 2; ++h) {   // frente: as duas maos espalmadas na superficie, um pouco separadas
                        const float side = (h == 0 ? 1.0f : -1.0f) * 0.13f * sc4;
                        toward(h, fxb * reach + lxb * side, fzb * reach + lzb * side, gTouch[0]);
                    }
                    toward(0, lxb * std::fmin(wL, reachMax), lzb * std::fmin(wL, reachMax), gTouch[1]);      // parede a esquerda: mao esquerda
                    toward(1, -lxb * std::fmin(wR, reachMax), -lzb * std::fmin(wR, reachMax), gTouch[2]);    // parede a direita: mao direita
                }
            }
            {   // Hand IK: a mao ate o item no chao
                gLastPx = px; gLastPz = pz;
                if (gPlayerGait.reachW > 0.002f && gReachT >= 0.0f) {
                    const int rh = (thirdPerson && gBody.fe.holdHand == 1) ? 0 : 1;
                    for (int k = 0; k < 3; ++k) { const float tg = gReachPos[k] - gBody.pos[k]; gBody.hand[rh][k] += (tg - gBody.hand[rh][k]) * gPlayerGait.reachW; }
                }
            }
            // Lanterna: 1a pessoa = canto inferior direito da visao; 3a pessoa = ombro direito do PERSONAGEM (nao da camera)
            for (int k = 0; k < 3; ++k)
                gFlashWorld[k] = !thirdPerson ? cam.pos[k] + cam.right[k] * kTorchTip1[0] + cam.up[k] * kTorchTip1[1] + cam.back[k] * kTorchTip1[2]
                                              : eyeW[k] + cam.right[k] * (body.radius + 0.12f);
            if (thirdPerson) gFlashWorld[1] -= 0.15f;
            if (thirdPerson && gBody.fe.holdHand >= 0) {   // tocha presa a mao do personagem (a ponta fica acima da mao)
                for (int k = 0; k < 3; ++k) gFlashWorld[k] = gBody.pos[k] + gBody.hand[gBody.fe.holdHand][k];
                gFlashWorld[1] += 0.62f * 0.87f * kTorchScale;
            }
            {
                const float d[3] = {gFlashWorld[0] - cam.pos[0], gFlashWorld[1] - cam.pos[1], gFlashWorld[2] - cam.pos[2]};
                for (int k = 0; k < 3; ++k) gFlashEye[k] = 0.0f;
                for (int k = 0; k < 3; ++k) {   // projeta em (direita, cima, tras) da camera
                    gFlashEye[0] += d[k] * cam.right[k];
                    gFlashEye[1] += d[k] * cam.up[k];
                    gFlashEye[2] += d[k] * cam.back[k];
                }
            }
            {   // v0.21.2: a tocha e um item do inventario; objetos do cenario ao alcance (E recolhe)
                syncTorch();
                for (WorldItem& wi : gItems) wi.rot += 48.0f * dt;
                itemNear = -1;
                float bestD = 2.3f * 2.3f;
                if (!menuOpen)
                    for (size_t i = 0; i < gItems.size(); ++i) {
                        const WorldItem& wi = gItems[i];
                        const float dx = wi.x - px, dz = wi.z - pz, d2 = dx * dx + dz * dz;
                        if (d2 > bestD || std::fabs(wi.y - pl.y) > 1.6f) continue;
                        const float dl = std::sqrt(d2) + 1e-4f;
                        if (d2 > 1.0f && -(dx * cam.back[0] + dz * cam.back[2]) / dl < 0.35f) continue;   // longe: tem de estar na mira
                        bestD = d2; itemNear = int(i);
                    }
            }
            {   // v0.20.0: E pega a tocha apagada da sala das sombras; com a tocha apagada na mao, E perto de um braseiro a acende
                bool pickNear = false, brazNear = false;
                if (gInCave && !menuOpen) {
                    auto aimed = [&](float tx, float tz, float reach) {
                        const float dx = tx - px, dz = tz - pz, d2 = dx * dx + dz * dz;
                        if (d2 > reach * reach) return false;
                        const float dl = std::sqrt(d2) + 1e-4f;
                        return d2 <= 1.0f || -(dx * cam.back[0] + dz * cam.back[2]) / dl >= 0.35f;   // longe: tem de estar na mira
                    };
                    if (gHallTorch.valid && !gHallTorch.taken && std::fabs(gHallTorch.y - pl.y) < 1.5f) pickNear = aimed(gHallTorch.x, gHallTorch.z, 2.4f);
                    if (hasTorch && !gTorchLit) {
                        for (const TorchPick& tp : gTorches) if (std::fabs(tp.y - pl.y) < 1.5f && aimed(tp.x, tp.z, 2.4f)) brazNear = true;
                        if (aimed(gCaveL.fireX + gSite.ox, gCaveL.fireZ + gSite.oz, 3.0f) && std::fabs(cave::floorAt(gCaveL, gCaveL.fireX, gCaveL.fireZ) + gSite.oy - pl.y) < 1.5f) brazNear = true;
                    }
                }
                torchNear = pickNear && !hasTorch;
                gBrazNear = brazNear;
                if (pickReq) {
                    if (pickNear && !hasTorch) {
                        if (gInv.add(inv::kTorch, 1, true)) {
                            gHallTorch.taken = true; gTorchLit = false;
                            if (gWinCave >= 0 && gWinCave < int(gTorchTaken.size())) { gTorchTaken[size_t(gWinCave)] = 1; deltaSave(); }
                            syncTorch();
                            setSlot(1);
                            sfx::play(sfx::kPick);
                            hudText = gInv.inHand(inv::kTorch) ? "TOCHA APAGADA EQUIPADA" : "TOCHA APAGADA GUARDADA"; hudT = 2.4f;
                        } else { hudText = "INVENTARIO CHEIO"; hudT = 2.0f; sfx::play(sfx::kError); }
                    } else if (brazNear) {
                        gTorchLit = true;
                        hudText = "TOCHA ACESA"; hudT = 2.2f;
                    }
                }
                pickReq = false;
            }
            if (tier > kTierLow && !gInCave) {
                updateTerrainShadows(env, dt, jumpTarget >= 0.0f);          // relevo (cascatas A e B)
                updateShadows(env, hour, dt, jumpTarget >= 0.0f, px, pz);   // arvores (cascata 0)
            }

            gTierNow = tier;
            int rw = w, rh = h;
            sceneBegin(w, h, rw, rh);   // v0.22.5-android: no celular a cena vai para um FBO em resolucao reduzida (no desktop nao faz nada)
            setProjection(rw, rh);
            renderFrame(env, cam, camMode == 2 ? yaw + 180.0f : yaw, camMode == 2 ? -pitch : pitch, tier, rw, rh);   // v0.21.7: a camera de frente olha para o lado oposto   // floresta + caverna no mesmo quadro (frustum culling decide o que desenhar)
            if (kWeapons) wpn::draw(gTex, gTexGL, gGun, rw, rh, (env.ambient[0] + env.ambient[1] + env.ambient[2]) / 3.0f, !thirdPerson);
            sceneEnd(w, h);
            aimBot = menuOpen ? -1 : aimedBot(eyeW[0], eyeW[1], eyeW[2], yaw, pitch);
            if (aimBot >= 0 && !torchNear && !gBrazNear && !menuOpen) {
                char t[48];
                std::snprintf(t, sizeof t, "F: INTERAGIR %s", gBots[size_t(aimBot)].c.name);
                drawHudMsg(w, h, t, 1.0f, 0.80f);
            }
            if (itemNear >= 0 && !torchNear && !gBrazNear && aimBot < 0 && !menuOpen) {
                char t[64];
                std::snprintf(t, sizeof t, "E: PEGAR %s", inv::def(gItems[size_t(itemNear)].s.id).name);
                drawHudMsg(w, h, t, 1.0f, 0.80f);
            }
            if (torchNear && !menuOpen) drawHudMsg(w, h, "E: PEGAR TOCHA", 1.0f, 0.80f);
            else if (gBrazNear && !menuOpen) drawHudMsg(w, h, "E: ACENDER TOCHA", 1.0f, 0.80f);
            if (hasTorch && !menuOpen) drawHudSlots(w, h, slot);
            if (!menuOpen) drawFaceHud(gPreview, w, h, pc, plHp);
            if (!menuOpen && !gInCave) drawHudLoc(w, h, gOx + double(px), gOz + double(pz));   // v0.22.3
            if (hudT > 0.0f && !(menuOpen && panel)) drawHudMsg(w, h, hudText, std::min(1.0f, hudT * 1.5f));
            else if (camMsgT > 0.0f && !menuOpen) drawHudMsg(w, h, camMode == 2 ? "CAMERA: DE FRENTE" : (thirdPerson ? "CAMERA: 3 PESSOA" : "CAMERA: 1 PESSOA"), std::min(1.0f, camMsgT * 2.0f));
            if (menuOpen && panel == 4) {
                int ww = 1, wh = 1;
                SDL_GetWindowSize(win, &ww, &wh);
                drawWorldMap(w, h, gOx + double(px), gOz + double(pz), int(float(mapMx) * float(w) / float(std::max(ww, 1))), int(float(mapMy) * float(h) / float(std::max(wh, 1))));
            } else if (menuOpen && panel == 3) {
                if (gUi.msgT > 0.0f) gUi.msgT -= dt;
                drawInventory(gPreview, w, h, pc, plHp, gInv.weight(), true);
            } else if (menuOpen && panel == 1) {
                const std::vector<int> mem = groupMembers();
                drawStatsPanel(gPreview, w, h, pc, plHp, groupTotals(pc, px, pl.y, pz), mem, px, pl.y, pz, menuSel);
            } else if (menuOpen) {
                char lab[kMaxMenu][40];
                const char* title = "";
                const char* hint = "";
                const int n = buildMenu(lab, &title, &hint);
                drawMenu(w, h, title, n, menuSel, lab, hint, true);
            }
        } else {
            // Telas de menu: nada de cena 3D (economiza CPU/GPU)
            if (screen == kScrChar) {
                drawCharScreen(gPreview, &cand, w, h, menuSel);
            } else {
                glViewport(0, 0, w, h);
                glClearColor(0.03f, 0.07f, 0.05f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                char lab[kMaxMenu][40];
                const char* title = "";
                const char* hint = "";
                const int n = buildMenu(lab, &title, &hint);
                drawMenu(w, h, title, n, menuSel, lab, hint);
            }
        }
#ifdef FLORESTA_TOUCH
        if (tch::enabled()) {   // v0.22.5-android
            static char info[64] = "";
            if (screen == kScrPlay && gShowFps && gFpsNow > 0.0f) {
                if (gScene.enabled && !gScene.failed) std::snprintf(info, sizeof info, "%.0f FPS  %s  RES %d%%", double(gFpsNow), kTierUpper[tier], int(gScene.scale * 100.0f + 0.5f));
                else std::snprintf(info, sizeof info, "%.0f FPS  %s", double(gFpsNow), kTierUpper[tier]);
            } else info[0] = 0;
            tch::setInfo(info);
            int tww = 1, twh = 1; SDL_GetWindowSize(win, &tww, &twh); tch::draw(w, h, tww, twh);
        }
#endif
        SDL_GL_SwapWindow(win);
        { static bool firstFrame = true; if (firstFrame) { firstFrame = false; flStage("primeiro quadro do laco principal"); } }
    }

    std::printf("VRAM das texturas: %zu KB (com mipmaps)\n", gTexGL.vramBytes() / 1024);
    gTexGL.release();
    gPreview.release();
    releaseBots();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    sfx::shutdown();
    ffShutdown();
    impostorsShutdown();   // v0.22.2: encerra a thread de streaming
    SDL_Quit();
    return 0;
}
