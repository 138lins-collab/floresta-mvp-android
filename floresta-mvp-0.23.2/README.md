# Floresta MVP

FPS 3D minimalista em floresta procedural (C++17 + SDL2 + OpenGL 2.1), feito para rodar em hardware fraco.
Software livre sob a licença MIT (arquivo `LICENSE`): use, estude, modifique e redistribua.

## Compilar e gerar o .deb
    sudo apt install g++ libsdl2-dev libgl1-mesa-dev dpkg-dev
    ./build-deb.sh

## Controles
WASD mover | ESPACO pula | V camera 1a/3a pessoa | mouse olhar | 1/2 mao/tocha | E pega/acende tocha ou abre o painel do personagem e do grupo | F interagir com quem esta na mira | T hora | Q qualidade | ESC menu | F11 tela cheia
(armas desativadas temporariamente: o clique esquerdo e o R nao fazem nada por enquanto)

## Texturas
Sistema 8-bit estilo WAD3 (`tex_core.h`, `tex_gl.h`). Coloque um `textures.wad` ao lado do jogo
para substituir `-0GRASS..-3GRASS`, `BARK`, `{BROADLEAF`, `{CONIFER`, `{CONIFERSNOW`, `{BUSH`, `{SHRUB`, `CORPO_M` e `CORPO_F` (pele dos modelos). `--no-textures` desliga; `--no-compress` sobe tudo em RGBA8 (sem 16 bits).

## Contribuir
Mantenha o escopo minimalista: mudanças simples, leves e essenciais. Rode `tex_test.cpp` antes de enviar.

## Fluxo de inicio de partida
Todo jogo novo passa pela tela PERSONAGEM antes da gameplay: `JOGAR` (sem mundo) ou `NOVO MUNDO > CRIAR PERSONAGEM`.
A tela ja entra com um personagem sorteado; `GERAR OUTRO` sorteia de novo, `COMECAR` confirma, gera o mundo e entra,
`VOLTAR` cancela (o jogo em andamento, se houver, continua com o personagem anterior). `CONTINUAR` retoma sem passar por ela.

## Personagem
Sorteia fenotipo (d100), sexo, idade, altura e peso pela "Tabela de Personagens" (`character.h`, testado em `chartest.cpp`)
e mostra o corpo 3D (`character_view.h`). Regua lateral com marcas de 0,5 m.
**Modelos:** `models/masculino.obj` e `models/feminino.obj` (220 triangulos e textura 128x128 cada) sao os modelos-PADRAO. Todas as racas
usam o mesmo modelo do sexo e so mudam **altura** (escala Y = altura / 2,32 m) e **grossura** (escala X e Z = raio / 0,25 m; o raio vem do
peso, `chr::toBody`). Os dados ficam embutidos em `body_models.h`, gerado por `tools/gen_body_models.py` (so e preciso rodar se os OBJ/PNG
mudarem; paleta exata de 11 cores, sem perda). `body_model.h` cria uma display list por sexo UMA vez; escala e giro (yaw) entram na hora de desenhar.
**Pele:** texturas `CORPO_M` e `CORPO_F`, a mesma para todas as racas (um `textures.wad` com esses nomes as substitui). Com `--no-textures` o corpo vira cor lisa de pele.

## Jogador
O personagem confirmado vira o jogador: altura define o olho e a distancia da camera, a espessura define o raio da colisao e a grossura do modelo.
`V` alterna 1a/3a pessoa (1a: o corpo fica recuado atras do olho e aparece ao olhar para baixo; 3a: camera orbita atras).
`ESPACO` pula (gravidade + ground check em `player.h`, testado em `playertest.cpp`).

## Maos (provisorio)
Duas esferas pequenas de cor lisa (raio ~30% do raio do corpo) logo fora das coxas/quadris (`ply::handOffsets`, `player.h`); o modelo nao tem bracos.
Na 3a pessoa seguem posicao e giro do personagem. Na 1a pessoa ficam presas a camera (cantos de baixo da tela, estaveis ao girar e ao inclinar a cabeca; `ply::firstPersonHands`).


## Texturas do mundo (v0.11)
Grama e madeira vem de `grama.png` e `madeira.png`, convertidas por `tools/gen_textures.py` em
`world_tex.h` (8-bit, paleta de 256 cores, bordas costuradas para repetir sem emenda): grama 256x256
(4 variantes por espelhamento, uma por celula do chao), casca 128x128. A grama e guardada como "detalhe" (cor / cor
media) porque o chao mistura grama, rocha e neve pela cor de vertice: assim a grama fica com a cor do PNG sem tingir
rocha/neve de verde. O chao de neve segue o mesmo esquema. Um `textures.wad` com `BARK`, `-0GRASS..-3GRASS` continua sobrescrevendo.

## Ceu noturno
`ceu.jpg` virou um catalogo de 2094 estrelas (posicao, brilho e matiz; `tools/gen_stars.py` -> `stars_tex.h`, ~20 KB)
desenhado como pontos aditivos (nenhuma textura de ceu na RAM/GPU). Aparecem ao anoitecer, giram com a hora junto
com o sol e a lua e somem de dia.

## Bots
8 personagens sorteados com a mesma tabela do jogador (fenotipo, sexo, idade, altura, peso), gerados com a
semente do mundo (mesmo mundo = mesmos bots). Vagam: andam ate um ponto aleatorio, param, repetem; desviam de troncos
e de ladeiras ingremes. Sao solidos para o jogador. Sem IA alem disso (`kBotCount`, `kBotSpeed` em `main.cpp`).

## Lanterna
1a pessoa: sai do canto inferior direito da visao. 3a pessoa: sai do ombro direito do personagem (nao mais da camera,
que fica atras dele), apontando para onde a camera olha.

## Biomas e relevo (v0.12)
**Criacao do mundo:** so semente e quantidade de arvores. Terreno e bioma nao sao mais escolhidos: saem da semente.
**Relevo:** montanhas pequenas (~10 m, antes ~25 m) e suaves (`kMountBase`, `kMountAmp`, `kTerrainBlur` em `main.cpp`), com
inclinacao dentro do limite de caminhada (`kMaxSlope`): em 8 sementes testadas o topo era alcancavel em todas e 99-100% do
mapa pode ser percorrido. Os picos recebem neve. As montanhas distantes (fundo) nao mudaram.
**Bioma de neve:** manchas de baixa frequencia cobrindo ~40% do mapa (limiar por percentil, ver `kSnowCover`), sempre longe da
largada; a borda e irregular. Nele: chao `gramaneve.png` (4 variantes, como a grama), copas nevadas (paleta da folhagem
clareada em direcao a neve), floresta mais rala e ate 260 arbustos nevados (`arbustonevado.png`).
**Arbustos:** sprites 2D (billboards recortados, `{SHRUB`) sempre virados para a camera; sem colisao; 4 vertices cada.
Tudo gerado por `tools/gen_textures.py` em `world_tex.h`. `textures.wad` pode sobrescrever `-0SNOW..-3SNOW`, `{CONIFERSNOW`, `{SHRUB`.

## Noite
Ambiente global da noite ~4x mais escuro (`nightAmb` em `computeEnv`) e luz da lua levemente menor, mas sempre ativa:
sombras profundas e silhuetas sob o luar. A lanterna continua sendo a luz principal.

## Arma (desativada)
O revolver (`weapon.h`, `weapon_art.h`) continua no codigo, desligado por `constexpr bool kWeapons = false;` em `main.cpp`.
Para religar: `kWeapons = true`. Nao carrega sprites, nao desenha e nao responde a cliques/R enquanto estiver desligado.

## Copas, arbustos e transicao de bioma (v0.13)
**Copas = Foliage Cards:** sem cones. Cada copa e um aglomerado de "asas" (quadrados verticais subdivididos que saem do eixo do
tronco, em angulos variados e levemente inclinados); de frente e de tras elas se cruzam e dao volume. Material Double-Sided (sem
culling) com Alpha Test binario (limiar 0,5: `discard` no shader, `glAlphaFunc` no pipeline fixo) - sem alpha blend, sem ordenacao.
Sombreamento por vertice (`glColor` nas display lists): miolo e base escuros, pontas e topo claros; normais "de esfera" para luz macia
nos dois lados. 2 especies x 6 variantes x 3 LODs (perto/medio/longe: 6/4/3 asas na conifera, 8/5/3 na folhosa) em display lists.
Texturas (8-bit, indice 255 = transparente, geradas por `tools/gen_textures.py`): `{CONIFER` (atlas `copa01.png`|`copa02.png`, 192x256),
`{BROADLEAF` (`folhagem02.png`, 192x256, topo arredondado por mascara irregular), `{CONIFERSNOW` (paleta clareada). As copas usam a
textura mesmo com `--no-textures` (o alfa e a forma). `copa.png` e a arvore inteira (so referencia: as duas metades ja formam o atlas).
**Transicao grama -> neve:** rampa larga (`kSnowBlend`); cor do chao misturada por vertice; textura sorteada por celula pela
probabilidade local; cada arvore sorteia especie (folhosa -> conifera) e neve pela condicao local; arbustos comuns (`{BUSH`,
`arbusto.png`) e nevados se misturam na faixa. Ate 560 arbustos no total.

**v0.13.1 - iluminacao da folhagem:** no shader (qualidades Medio/Alto) as copas usam so luz difusa envolvente (`shade()`/`uSoft`),
sem o especular/Fresnel do Cook-Torrance (que dava brilho de metal e faixas prateadas em contraluz), com normais estaveis que nao
mudam conforme o lado visto, material fosco e sem lightmap do chao.

## Mipmaps agressivos e compressao de texturas (v0.14)
**Mipmaps (`tex_mip.h`, sem GL, testado em `tex_test.cpp`):** a cadeia completa (256 -> 128 -> 64 -> ... -> 1x1) e feita na CPU e enviada
nivel a nivel (nada de `GL_GENERATE_MIPMAP` do driver). Filtro de reducao trilinear (`GL_LINEAR_MIPMAP_LINEAR`) e **bias de LOD positivo**
(`kLodBiasSolid` = +0,5 chao/casca/pele; `kLodBiasCutout` = +1 copas e arbustos): longe, o jogo passa para 64x64, 32x32, 16x16... antes do normal,
o que poupa banda de memoria e tira o chiado/cintilacao das folhas e da grama distantes. A ampliacao continua `NEAREST` (texels nitidos de perto).
Nos recortes (copas, arbustos) a cor dos texels transparentes e a media das folhas (sem franja azul) e a **cobertura do alfa e preservada** em cada
nivel: o alfa e reescalado (so para cima, ate 4x) para que a fracao de texels que passa no Alpha Test (0,5) fique perto da do nivel 0
(`keepCoverage`, por histograma). Sem isso, numa folhagem esparsa a cobertura vai a 0% no nivel 3 (8x8) e a copa distante some.
**Paletas indexadas:** o jogo ja guardava texturas em 8 bits (256 cores) com paleta; agora tambem em **4 bits** (16 cores): se so os indices 0..15 sao
usados, `TexLib::add` guarda 2 indices por byte, sem perda (`Texture8::bits`/`at(i)`; um WAD3 continua em 8 bits e volta a 4 ao carregar). Usam 4 bits a
**casca** (45 dB contra 55 dB com 256 cores) e a **pele dos modelos** (11 cores, sem perda); a grama e a neve ficam em 256 (com 16 cairiam a ~33 dB e ficariam
posterizadas); as copas usam 255 cores + transparencia. Gere de novo com `tools/gen_textures.py` (`COLORS`) / `tools/gen_body_models.py`.
**VRAM:** texturas opacas sobem em 16 bits (`GL_RGB5`) com dither ordenado 4x4 (a pele e quase lisa: sem dither apareceriam faixas);
recortes ficam em RGBA8 porque o alfa fracionario das mipmaps precisa de mais de 1 bit. Conjunto do jogo (grama x4, neve x4, casca, pele, 2 copas
de conifera, folhosa e 2 arbustos): ~4,0 MB -> ~2,6 MB (-35%), calculado a partir do tamanho das cadeias (o jogo mostra o valor real ao sair).
Na RAM a economia dos 4 bits e pequena (~16 KB de ~780 KB). Testes: `tex_test.cpp` (CPU) e `texgl_test.cpp` (upload com um OpenGL falso).


## Vegetacao (v0.15)
**Planos cruzados + Alpha Test:** arbustos (`{BUSH`, `{SHRUB`) e grama (`{GRASSTUFT`, `{GRASSDRY`) sao 2 quadrados verticais a 90 graus
(3 a 60 graus a menos de 22 m / 10 m) que se atravessam no eixo, Double-Sided, com recorte alfa (limiar 0,5; sem blend, sem ordenar).
A geometria e fixa (display lists); a CPU so posiciona cada planta. Antes os arbustos eram um unico sprite virado para a camera.
**Grama:** 12000 touceiras por mundo em manchas (clareiras e trechos ralos), longe de troncos e de picos; desenha so ate 34 m
(encolhe entre 26 e 34 m, sem "pipoco") e no maximo 2200 por quadro. A textura da touceira e **gerada por codigo** (`grass_art.h`,
64x64, 8 bits, ~4 KB; testada em `grasstest.cpp`): verde, e capim seco/palido no bioma de neve. Sombra de arvores/AO vem do lightmap
do chao, entao arbustos e grama escurecem sob as copas.
**Arvores:** altura total de 10 a 20 m (sorteada), copas e troncos proporcionais. **Pinheiro:** tronco conico que afina de 1,0 ate ~4% do raio
na ponta (`buildTrunk`, `main.cpp`), indo ate o topo; folhosa mantem tronco cilindrico (~42% de H). `Tree::crownBase` guarda onde a copa comeca
(usado no desenho, nas sombras e na sombra de terreno).
**Neblina:** o horizonte/neblina de dia e cinza claro quente (antes azulado); o azul fica so no zenite do ceu.


## Caverna de largada (v0.17)
Todo mundo tem uma caverna (alegoria da caverna) e a partida comeca dentro dela, no **salao**: voce nasce de frente para a
parede das sombras (silhuetas de cavalo, lua, arvore e homem); atras de voce ficam o murete e a fogueira. A **rampa de luz**
(em outra sala, sempre a mais longe do salao) leva a uma boca de pedra na floresta; entrar na boca volta a caverna.
`--no-cave` comeca na floresta (a caverna continua acessivel pela boca, na origem).

**Geracao** (`cave.h`, por semente, sem GL, testada em `cavetest.cpp`): (1) BSP corta a grade de 72 x 72 celulas (1 m) em folhas de
15 celulas ou mais; (2) cada folha vira um modulo: SALAO (maior folha), CAMARA (sala com cantos cortados e colunas) ou SAIDA (rampa
de 5 m de largura); (3) cada modulo expoe CONECTORES (sockets) nos lados N/E/S/W; so se ligam sockets de lados opostos e mesma
largura (`socketsMatch`), com corredores em Z de 3 celulas; as ligacoes sao a arvore do BSP (conexo) mais 1 laco opcional;
(4) a saida tem uma unica porta e nenhum corredor estranho encosta nela nem atras da parede das sombras; (5) alturas continuas por
vertice, luz da fogueira e da abertura assadas nas cores de vertice. Se uma verificacao falha, tenta de novo (ate 64 vezes,
sempre deterministico). Custo: ~5 ms para gerar, ~18 mil triangulos em 2 display lists, 32 KB de texturas (128x128, 8 bits).
Dentro da caverna so ela e desenhada (pipeline fixo, 1 luz da lanterna): mais leve que a floresta.
`tools/gen_cave_tex.py` gera `cave_tex.h` de `paredecaverna.png` (rocha), `texturablocos.png` (blocos) e `entradacaverna.png` (pedra com musgo).

## Caverna no mapa, sem carregamento + Frustum Culling (v0.18)
A caverna deixou de ser outro espaco com fade: ela fica **embaixo da floresta**, no mesmo mundo e no mesmo quadro.
* **Como se entra:** a rampa de saida (agora com 6 m de largura e 4 m de desnivel) sobe ate o nivel do chao e vira uma **vala de pedra a ceu
  aberto** com um buraco no terreno. O jogador desce andando pela vala, sem tela preta: a parte alta e a ceu aberto, o resto ja e tunel.
  `main.cpp` posiciona a grade da caverna (`placeCaveSite`) de modo que o topo da rampa fique perto da origem e a caverna inteira caiba no
  mapa, e molda o relevo (`shapeCaveSite`): platô plano de altura `padY` na entrada, colina baixa que cobre os tetos dos saloes e buraco
  (celulas do chao nao desenhadas, `gHole`) sobre a vala. O teto da saida nunca passa do plano do chao (`Layout::surfY`).
* **Fisica em camadas:** `groundFor()` escolhe o chao (relevo ou piso da caverna) ate 0,75 m acima dos pes; a rocha so bloqueia quem esta
  abaixo do terreno (`collideCaveWorld`), entao na borda da vala se cai/entra normalmente e nos telhados da caverna se anda por cima.
* **View Frustum Culling:** 6 planos da camera (`setFrustum`). Arvores, touceiras, arbustos, **pedacos de 20 m do chao** e **pedacos de 12 m da
  caverna** fora do campo de visao nao sao enviados. Dentro da caverna a floresta/ceu so sao desenhados se a vala esta na tela (e a caverna so
  e desenhada da superficie ao olhar para dentro do buraco): o custo da outra metade do mundo e zero.
* **Luz do dia na vala:** uma luz assada larga sobre a rampa, escalada pela luz do dia (a noite a vala escurece).
* `--no-cave` ainda comeca na superficie (agora no platô, de frente para a vala).

**v0.18.8 (correcao da entrada):** frestas que mostravam o vazio entre o teto de pedra e o terreno foram fechadas (espessura do teto = altura dos
ombros = `kT0`, saias laterais, arco que nasce 0,3 m dentro da parede, face do fundo que desce sob a tampa do tunel); diante da boca o terreno
e plano (sem cunhas); `collideCaveWorld` limita o lado do jogador sob o arco conforme a altura do teto (cabeca de 1,9 m); luz assada do dia na vala reduzida.

**v0.18.3 (entrada arredondada + grama):** a vala da caverna e coberta por um teto de pedra em arco (`roofD`, `buildGround`, `cave.h: archCell`):
por fora pedra com musgo (`entradacaverna.png`) e aro de blocos na boca, por dentro o mesmo arco, com a parede do fundo de blocos; uma calota
de rocha fecha o terreno sobre o tunel (acaba a faixa fina de terra) e ombros de colina descem dos lados. Toda a caverna usa a luz assada
(nao ha mais trecho a ceu aberto). A touceira de grama vem de `grama02.png` (`tools/gen_textures.py`); o capim seco do bioma de neve e a mesma imagem com paleta de palha.

**v0.18.1 (emergencia):** a vala a ceu aberto da caverna e desenhada com a iluminacao dinamica da floresta (ambiente, sol, lua, lanterna e a
nevoa/cor de horizonte do ceu), nao mais com luz assada e nevoa preta; so os tuneis e saloes fechados seguem com luz assada. O teto fora do
buraco ganhou uma tampa de rocha 4 cm abaixo do terreno (cave.h: `skyHole`).

**v0.19.0 (tochas):** a lanterna foi removida. Ha 6 tochas apagadas na caverna (duas no salao da fogueira); **E** pega a tocha quando voce esta perto e olhando para ela,
**1** equipa a mao vazia e **2** a tocha (acesa, com chama e luz quente que ilumina em todas as direcoes). Modelo e textura vem de `tocha.obj`/`tocha.png`
(`tools/gen_torch.py` -> `torch_data.h`). Correcoes: a boca da caverna vista de fora recebe a nevoa da floresta, a colina ao lado da boca desce suave
(sem vao) e a ponta traseira da casca de pedra nao aparece mais dentro do salao.

**v0.19.1 (iluminacao, tochas de parede e idades):** as tochas agora ficam **acesas nas paredes** da caverna (uma por sala e algumas nos corredores) e
iluminam o ambiente (luz assada na malha, chama e halo); **E** perto de uma delas da uma tocha para a mao (a da parede continua la). A luz minima da caverna
subiu: nao fica mais tudo preto. O personagem em 3a pessoa dentro da caverna usa uma unica iluminacao (acabou o branco/preto). Novas **faixas etarias** com
modificadores sobre o jovem adulto (altura/peso): Idade 0 20%/5%, Bebe 40%/40%, Crianca 80%/60%, Puberdade 90%/80%, Meia-idade 99%/110% (alguns fios grisalhos),
Velhice 98%/110% (cabelo grisalho), Veneravel 97%/110% (cabelo branco).

**v0.19.2 (pilares de tocha e Forca):** as tochas de parede ficam na lateral de **pilares de pedra** (modelo `pilar.obj`/`pedra_128.png`, `tools/gen_pilar.py` -> `pilar_data.h`),
encostados na parede de salas largas, com colisao; nao flutuam mais. A tela do personagem mostra **FORCA** (modificador pelo peso; ainda sem mecanica):
Boreanos +1 a cada 1,36 kg acima do peso medio / -1 a cada 3,18 kg abaixo; Humano 0,91 / 2,27; Pele de suino 0,45 / 1,36; Neanderthals 2,27 / 4,54.

**v0.20.0 (braseiros, tocha para acender, cabelo e pele):** os pilares de tocha foram trocados por **braseiros** acesos (`braseiro.obj`/`braseiro_128.png`,
`tools/gen_braseiro.py` -> `braseiro_data.h`) com colisao e luz. A **sala das sombras** tem um unico braseiro grande (sobre a base de pedra da antiga fogueira) que gera as
sombras, e uma **tocha apagada** no chao: **E** pega, **2** equipa e **E** perto de qualquer braseiro **acende**. O personagem ganha **cor de cabelo** (tabela geral; Boreanos
com tabela propria; Neanderthals pintam de loiro) e **cor de pele** (Humano: d100 + modificador racial em 5 faixas; Pele de suino branco-prateado ou
branco-avermelhado; Neanderthals marrom-escuro; Boreanos pelagem). Cada personagem tem a propria textura, gerada trocando a paleta da pele-base do sexo.

**v0.20.1 (texturas em camadas e olhos):** a pele ganhou camadas montadas por personagem: **pele** (cor), **cabelo** (agora tambem na nuca e nas laterais da cabeca, por mascara
gerada da UV do modelo) e **olhos** (iris colorida + pupila; tabela d100 por raca: Boreanos castanho/castanho-escuro/preto; Humano preto, castanho, azul-acinzentado, azul, verde;
Pele de suino castanho, cinza, azul-acinzentado, azul; Neanderthals castanho-escuro, castanho, cinza-escuro, cinza, preto).

**v0.20.2 (olhos, costas e pelagem):** olhos com branco e pupila grande na cor sorteada. O cabelo da nuca pintava as costas inteiras porque a UV da nuca dividia
texels com o torso; a textura da pele passou a 128x256 com area propria para nuca e alto da cabeca (`tools/remap_head_uv.py`). Pelagem dos Boreanos refeita:
fios verticais em 24 tons da cor do cabelo, mantendo o relevo da pele-base.

**v0.21.0 (atributos, grupos e forca coletiva):** cada personagem ganha **Forca** (3d6 + bonus racial + modificador de peso, minimo 1), **Vida maxima = Forca**,
**BF = Forca² / 10** (kg) e **levantamento = BF × 8** (kg). A **forca coletiva** nao soma Forcas: soma as BF e converte de volta, `sqrt(BF_total × 10)`
(A=10, B=15, C=20 → BF 72,5 kg, Forca coletiva ≈ 26,93). Participam o jogador e os integrantes vivos, em pe e a ate 15 m; ninguem tem o atributo alterado.
**E** (sem tocha ao alcance) abre o painel: avatar, nome, raca, atributos, vida, BF, peso, valores coletivos e um cartao por integrante com REMOVER
(mouse, ou A/D + Enter). **F** na mira abre ATACAR (dano = Forca, ou Forca coletiva), GRUPO (o alvo passa a seguir o jogador, ate 6) e EMPURRAR
(BF contra o peso do alvo em kg: razao < 0,5 falha, 0,5 a 1,0 afasta, ≥ 1,0 derruba). Formulas em `group.h`, testadas por `grouptest.cpp`.

**v0.21.1:** layout da tela PERSONAGEM corrigido (titulo sobrepunha o texto); o modificador de peso da Forca passa a valer de -3 a +6 (Forca tipica 3 a 27); fonte do HUD com traco grosso, estilo Pricedown (a fonte Pricedown em si e proprietaria e nao pode ser embutida).

**v0.21.2 (inventario):** **I** abre/fecha o inventario (E continua nas estatisticas; ESC fecha). Estilo PS2: paineis de vidro azul-violeta (85% de opacidade), bordas luminosas.
Em cima: nome, rosto, atributos (raca, altura, peso, vida, BF, carga) e abas ESTATIST./GRUPO/INVENTARIO/SAIR. Esquerda: o modelo 3D do personagem com 7 espacos
(capacete, torso, calcas, botas, mao direita, mao esquerda, mochila); o equipamento aparece no corpo (previa, 3a pessoa) e os itens das maos tambem. Direita: grade 3x3 que
vira 15 (mochila pequena) ou 24 espacos (grande). Mouse: arraste e solte (soltar fora dos paineis descarta no cenario), botao direito equipa/guarda, passe o mouse para a
descricao, ORDENAR organiza. Todas as mudancas sao validadas numa copia: nada some nem duplica, e a mochila so sai se o conteudo couber nos 9 espacos basicos.
Objetos no cenario: E recolhe. A tocha e um item (teclas 1/2 guardam/seguram na mao). Carga = soma dos pesos (kg) mostrada contra a BF, sem penalidades.
Itens e icones sao gerados no codigo (sem arquivos novos); sons de interface sintetizados (quadrada curta, estilo anos 2000).

## 0.21.3
Itens: so a tocha existe (capacete, colete, mochilas, pedras etc. foram removidos; os espacos de equipamento ficam vazios para uso futuro).
Animacao de andar procedural (anim.h, sem arquivos novos): IK de 2 ossos em cada perna, passos por "pose matching" (o pe so avanca quando fica atras do ponto ideal, a
passada acompanha a velocidade e o pe plantado nao desliza), seguimento suave do tronco (inclinacao ate 9 graus) e bracos em oposicao as pernas. Vale para NPCs, seguidores e o
jogador em 3a pessoa; acompanha o relevo. O modelo e cortado em 5 pecas rigidas (tronco, 2 coxas, 2 canelas). Teste: animtest.

## 0.21.4
Corpo fechado: as pecas rigidas (tronco, coxas, canelas) ganharam tampas em todo anel de arestas livres (body_caps.h, teste: captest) - some o "oco" no quadril/joelho.
Andar: corrigido o "pulo com as duas pernas". Os passos agora sao por tempo e sempre alternados; andando devagar ha dois pes no chao entre os passos, em velocidade alta vira corrida
com fase de voo curta. Degraus e descidas curtas nao levantam as duas pernas de uma vez (animtest cobre curvas, paradas, mudancas de velocidade e piso irregular).
Inventario: a tocha ocupa 2 celulas na vertical (grade de 3 colunas; arraste por qualquer celula do item; troca/ordenacao/descarte validados, inventest). Visual de pedra medieval.

## 0.21.5
Agachar (CTRL segurando), pegar item com Hand IK (a mao vai ate o item, o tronco inclina; a tocha fica presa a mao em 3a pessoa), cabeca que olha para os lados/cima em 3a pessoa,
pernas visiveis em 1a pessoa, arranque rapido sem "agachada" involuntaria. Inventario: tecla R gira o item, fundo unico para cada item (a tocha mostra os 2 espacos). Estatisticas
no mesmo estilo de pedra (sem aba GRUPO), Face ID no canto inferior direito, braseiros menores mais afastados da parede e com chama maior, troncos das folhosas com raizes e afinamento.

## 0.21.6
Cabeca corrigida (presa ao pescoco ao girar), chama do braseiro sentada na bacia, SHIFT corre, roupao de ocultista preto com roxo (tecla O veste/guarda; alguns NPCs usam),
caverna ligada ao mundo (NPCs se movem la dentro; integrantes do grupo seguem o jogador para dentro e para fora), mundo 6,25x maior (400 x 400 m) com Renderizacao Hibrida:
perto, instancias individuais (arvores, arbustos, grama) buscadas por uma grade espacial; longe, malha de terreno em aneis (clipmap) sob a nevoa; LOD de tronco (>= 45 m)
e de copa (3 niveis). Soco com a mao equipada (clique esquerdo, dano = 35% da Forca, coletiva se ha grupo); o menu F so tem GRUPO e EMPURRAR.

O roupao de ocultista e um item de 4 quadrados (2x2) do inventario: o personagem comeca vestido; tire arrastando-o do espaco TORSO para a grade (ou tecla O).

## 0.21.7
NPCs nao usam mais o roupao. Frente do roupao refeita. Apoio em paredes e obstaculos: perto de parede, tronco ou braseiro (3a pessoa) as maos se apoiam na superficie e o
tronco inclina para ela. Ao correr (SHIFT): passos mais longos, inclinacao para frente, rolagem (banking) para dentro das curvas e arrasto/inercia procedurais de
maos, cabeca e roupao (molas amortecidas).

Camera (C ou V): 1a pessoa -> 3a pessoa -> camera de frente para o personagem -> 1a pessoa. O capuz do roupao agora tem a frente aberta e mostra o rosto.

## 0.21.8
Correcoes: pe que subia ao encostar numa parede da caverna; inclinacao da corrida menor; cabeca gira inteira com a pele do pescoco.

## 0.21.9
Interface: menus (titulo, novo mundo, pausa e criacao de personagem) em Dark Mode / brutalismo digital suave: superficies planas escuras, bordas finas, sombra dura em camadas; hover/selecao (teclado ou mouse) = sobreposicao de elevacao (superficie mais clara, borda e barra de acento, sombra maior, animada). Fonte nao-pixel: Inter SemiBold (SIL OFL 1.1, ver LICENSE-Inter.txt), embutida como atlas 768x384 (RLE, ~155 KB de fonte).
Personagens: costas com relevo (coluna, omoplatas, trapezio, lombar, covinhas). Comprimento do cabelo (1d100, exceto Boreanos): 01-10 pescoco, 11-29 ombros, 30-50 costas altas, 51-80 meio das costas, 81-97 costas baixas, 98-99 quadris, 100 coxas; aparece na tela do personagem.
Fisica leve (strands.h): manto do ocultista (com o roupao) e cabelo comprido = fios 1D de Verlet desacoplados (5 fios do manto e 7 mechas afiladas de cabelo, so a menos de 45 m do jogador). Neanderthais (ocultistas de roupao) so nascem nas cavernas (3 por mapa, andam so no piso da caverna); a floresta nao gera mais Neanderthais.
Tocha: no inventario mas fora da mao, fica presa ao quadril (3a pessoa), rente ao corpo, com pendulo; sacar/guardar mistura cintura <-> mao.
Correcoes: a raiz do cabelo acompanha a cabeca (giro e inclinacao) e as mechas nao atravessam mais o cranio (colisao com um superelipsoide da cabeca). Sombra macia sob cada personagem (mancha radial que segue o relevo/piso da caverna e some com a distancia).
Cabelo e manto (2a passada): passos fixos de 1/60 s, cada ponto e puxado a uma forma de repouso presa a cabeca/tronco (rigidez maior na raiz, menor na ponta), com inercia amortecida e velocidade limitada: sem espasmos parado ou andando. Sombra na caverna: sem a linha ate a superficie.
Cabelo (3a passada): cortina continua com espessura (duas folhas ligadas) e a textura de cabelo da pele do personagem; de lado nao vira mais filete; atras das costas ha um plano que impede o cabelo de atravessar o corpo ao andar de re.
Cabelo (4a passada): tipos liso/ondulado/cacheado/crespo/muito crespo com texturas de detalhe derivadas das fotos de referencia (hair_tex_data.h, 5x128x128 luminancia), espessura (fino/medio/grosso), oleoso (mais escuro) e calvo (sem cabelo; a cabeca fica com pele). Nova tabela de Espessura e Tipo de Cabelo (1d100 + Feminino +8, Boreano/Pele de suino/Neanderthal +10, Bebe/Infante -74) com Modificador de Carisma Facial, mostrado na tela do personagem. Sem tremor: passo de simulacao com dt real, colisoes por ultimo e folga contra z-fighting. Costas: textura sem granulado. Roupao: pregas verticais, barra ondulada, capuz/mozzetta com dobras e faixas roxas pendentes do cinto.
Cabelo simplificado (5a passada): sem fisica; o cabelo e so textura da pele (cabeca + costas/pernas conforme o comprimento sorteado, com o mapa de detalhe do tipo e a cor/oleosidade). Costas da pele com sombreamento continuo de 21 tons (sem granulado e sem faixas). A simulacao de fios (strands.h) ficou apenas no manto do ocultista.
Cabelo (6a passada): hair cards rigidos (sem fisica) com skinning rigido por peso (cabeca/tronco), espessura em 2 camadas, usando a propria textura de pele do personagem (cor e padrao identicos aos do cabelo pintado e do topo da cabeca); rugosidade menor no cabelo no modo shader; normais cilindricas por tira.
Cabelo (7a passada): voltou a ser mechas afuniladas (ponta fina), agora com cadeia de juntas (strand::Joints) com atraso/follow-through: inercia do corpo (aceleracao, giro) vira impulso na raiz, rotacao acumulada por matrizes, sem entrar no corpo; cabelo nao e mais pintado nas costas.
Cabelo (8a passada): mechas coladas ao cranio/costas e nao mais largas que a cabeca; tabela de espessura/tipo reescrita (23 faixas; modificadores F+6, nao-humano+8, bebe -45; carisma facial por faixa).

### v0.21.10 (mesma pasta; ajustes sobre a 0.21.9)
- Cabelo comprido com textura propria 128x128 (64 tons continuos, mesma cor/rampa do cabelo da cabeca) e rente a cabeca/costas (balanco de inercia limitado).
- Luz da tocha (niveis Medio/Alto): mapa de sombras dinamico 768x768 (troncos proximos + caixas dos NPCs; 1 mapa em perspectiva 110 graus voltado para onde a camera olha, PCF de 4 amostras); lista de ate 3 luzes pontuais extras (braseiros mais proximos) acumuladas no mesmo passe; no nivel Alto, luz volumetrica da tocha no passe volumetrico (ray-march com oclusao pelo mapa de sombras). Caverna e nivel Baixo continuam com luz assada/fixa.

### v0.22.0
- Luz volumetrica da tocha bem mais fraca e de curto alcance (14 m) - antes a noite ficava toda laranja; luz da tocha so difusa (sem brilho de espelho em personagem, cabelo e arvores).
- As luzes dos braseiros da caverna nao entram mais no passe do mundo externo (iluminavam copas por baixo).
- Cabelo comprido segue a superficie real das costas/cabeca do modelo (perfil medido nos 220 triangulos, curvatura lateral), colado, mesmo parado; balanco por inercia limitado a ~3 cm.
- Medidor de desempenho: `floresta-mvp --fps` (FPS no titulo e no terminal) e `--bench=30` (mede 30 s e imprime media, 1% pior e pior FPS). Use com `--quality=high|medium|low`.

### v0.22.1 - SALA DE RITUAIS (cavernas)
- Nova sala **hexagonal** (apotema 7 m; 6 se a folha for menor) ao lado do salao das sombras, **sem saida**: um unico corredor curto (o do salao); a ligacao antiga da folha e refeita para que o resto da caverna continue conexo. Nenhum corredor alheio toca o hexagono. Teto plano de 5,6 m. Geometria propria (6 paredes retas de pedra, piso e teto em aneis) e colisao fina nas arestas de 60 graus (`ritualClamp`); a camera em 3a pessoa nao atravessa a parede.
- Dentro: **altar de sacrificios** no centro (x1,3), **estatua grande** (busto de pedra x2,6 = 4,5 m) na parede do fundo de frente para a porta, **mesa triangular com um livro** sobre o tampo, e 4 braseiros nos vertices do fundo. Modelos de `assets_ritual/` (OBJ + textura 128x128), embutidos por `tools/gen_ritual.py` em `ritual_data.h`.
- Aviso "SALA DE RITUAIS" ao entrar; Neanderthais e NPCs da caverna nao nascem nem andam la.
- Testes (`cavetest`, 400 sementes): uma unica sala de ritual, 1 porta, 1 ligacao (com o salao), >= 120 celulas, 1 altar/1 mesa/1 estatua (escala >= 2, abaixo do teto)/1 livro dentro do hexagono, andada aleatoria com colisao sem atravessar parede.

### v0.22.2 - hitbox, sombras na caverna, nuvens, SSS, impostors
- **Hitbox por fatias convexas** (`ritual_hit.h`, gerado por `tools/gen_ritual_hit.py` a partir dos .obj): cada item (altar, mesa, estatua) e cortado em fatias horizontais e cada fatia guarda o casco convexo (x, z). O jogador colide so com as fatias que cruzam a altura do corpo (degrau de 0,25 m); a mesa triangular e a base/cabeca da estatua ficam fieis ao desenho (antes: um circulo). A camera em 3a pessoa tambem e barrada pelos itens. Testado em `cavetest` (400 sementes: de 8 direcoes o jogador para na superficie e nunca entra no volume).
- **Caverna - luz assada**: sombra assada dos itens (o raio braseiro -> ponto que atravessa o volume escurece o ponto, com penumbra), oclusao de contato no piso, luz por vertice nos itens com **sonda de luz** (media da luz assada em volta) e **AO assado** por 16 raios contra a propria malha e o piso (no lugar de SSAO por quadro: os itens nao se movem).
- **Caverna - tocha dinamica** (Medio/Alto): mapa de sombras 768^2 da tocha agora tambem na caverna (rocha proxima, itens, NPCs fazem sombra); um passe extra escurece, sobre a luz assada, so a parcela da luz da tocha que esta ocluida. No **Alto**: sombras de contato no espaco da tela (marcha de 8 passos no buffer de profundidade ate a tocha).
- **Fora**: nuvens volumetricas por ray-march (laje 900-1500 m, 3 oitavas de ruido, luz do sol/lua com 2 amostras, 8 passos) e neblina em manchas que derivam com o vento, no passe volumetrico (**Alto**); **SSS** da folhagem (translucencia por contraluz, espessura vinda da oclusao da copa); neblina baixa mais rala (enxerga-se mais longe).
- **Impostors + streaming por grade + thread**: alem de viewDist (~70 m) ate 175 m cada arvore vira 2 planos cruzados (copa) + 2 finos (tronco) com sprites pintados em codigo; uma **thread separada** monta os vertices das celulas de 16 m que entram no raio (mais proximas primeiro; ate 3 viram display list por quadro na thread do GL; celulas fora do raio sao descartadas). Medio e Alto. O mundo continua sendo gerado por inteiro na largada (o streaming e da geometria dos impostors).
- Build: `-pthread` (std::thread).

### v0.22.3 - MUNDO HIERARQUICO (3389 km)
Geracao procedural hierarquica: **macro pre-gerado** (fixo, embutido) + **micro em tempo de execucao** (funcoes puras das coordenadas globais).

**Camada 1 - macro (`macro_data.h`, 1,2 MB, gerado por `tools/gen_macro.py` a partir dos 11 mapas 4096x2048):**
- Grade de 1024 x 512 celulas; o mundo mede **3389 km de largura** (celula ~3,3 km; 1694 km de altura; o mapa e um globo: **x envolve** ao chegar na borda). *Suposicao: 3389 km = largura do mapa.*
- Por celula: terra/mar, **bioma** (tabela do pedido: calota de gelo, tundra, taiga, conifera, folhosa/mista, chuvosa tropical, sazonal, estepe, savana, mediterraneo, caatinga, deserto frio, deserto quente, pantano; mar com tom de recife de coral nas aguas rasas e quentes no mapa e na cor da agua), **relevo** (rampa hipsometrica invertida: terra 0..~520 m, mar ate -235 m), **vegetacao** do mapa verde/vermelho/azul/preto (grama / arbustos / arvores / vazio), **rios** (so como dado e linha azul no mapa), **atividade vulcanica** (escurece o chao) e **reino**.
- Fixos por algoritmo (offline): **240 cavernas**, **72 cidades**, **10 reinos**. Cavernas e cidades ficam em posicoes fixas (cavernas: colinas/relevo moderado, afastadas ~45 km; cidades: biomas habitaveis, perto de rios/costa, afastadas ~110 km). **Reinos: so o nome**, no mapa. Cidades: so a posicao (marcador no mapa; nada construido ainda).
- A caverna de largada e a primeira da lista (floresta temperada folhosa, relevo baixo). Cada caverna usa uma semente fixa (mesma caverna sempre no mesmo lugar).

**Camada 2 - micro (tempo de execucao):**
- O mundo jogavel continua sendo uma **janela de 400 x 400 m** (mesmo custo por quadro da 0.22.2). A janela e um recorte do mundo: `gOx/gOz` = centro em coordenadas globais (double); y local = altura global + `gYoff` (as cascatas de sombra guardam alturas em 8 bits).
- **Relevo** = macro bicubico (suave) + micro-relevo posicional (planicie, colinas e cristas com amplitude pela rugosidade do macro; sem micro no mar). **Arvores**: celulas de 8 m alinhadas ao mundo, cada uma sorteia suas arvores com hash da posicao e da ecologia local (densidade, fracao de conifera, altura por bioma; mais coniferas no alto; sem arvores acima de ~340 m, na agua ou em encostas). **Grama/arbustos**: densidade e aridez (grama seca) por bioma. **Neve**: por bioma + altitude (linha de neve ~330-390 m). **Cor do chao** por bioma (areia, savana, estepe, pedra...), faixa de areia na beira da agua. A ecologia e misturada bilinearmente entre as celulas vizinhas com a posicao deformada por ruido (bordas organicas, sem quadrados de 3 km).
- **Janela que acompanha o jogador**: janela livre recentra quando voce se afasta ~70 m do centro; a ~85 m de uma caverna fixa a janela passa a ser a da caverna (entrada no centro; sai de volta a ~125 m). A mesma arvore/colina aparece no mesmo lugar de qualquer janela. Durante o recentramento aparece "CARREGANDO REGIAO..." (regenera terreno, floresta, malha distante, sombras). O jogador, o grupo e os objetos largados sao transportados; as demais criaturas sao regeradas e a tocha da sala das sombras fica registrada por caverna.
- **Montanhas distantes**: a malha distante (aneis ate 6,4 km) usa o mesmo macro + micro (silhueta real dos continentes), colorida por bioma/neve.
- **Agua**: plano no nivel do mar em aneis em torno da camera (cor por angulo de visada, sem escrever profundidade) em todos os niveis de qualidade. O jogador **nao entra** onde a agua passa de 1,25 m (ainda nao ha nado nem barco).
- **Mapa-mundo (tecla M)**: biomas, relevo sombreado, cidades (quadrados brancos), rios, nomes dos reinos e a cruz vermelha da sua posicao; ao passar o mouse mostra bioma/reino/coordenadas; **clique = viagem rapida** (modo de teste; o mundo e enorme). A linha no canto superior esquerdo mostra bioma, reino e coordenadas em km.
- Opcoes de linha de comando: `--goto=X_km,Z_km` (larga na floresta nesse ponto do mapa), `--cave=N` (larga na caverna N).
- Testes: `macrotest` (decodificacao, terra/mar coerentes, funcoes puras, **costura do globo** em x, continuidade do relevo, inclinacao caminhavel em 6000 pontos, caverna/cidades em terra firme e plano ao redor da entrada, largada em floresta temperada).
- Limites conhecidos: rios ainda nao cavam leito nem ha agua corrente; cidades e reinos sao so dados/mapa; recentrar a janela tem uma pausa de carregamento; a semente do menu agora so muda personagens/NPCs, grama e arbustos (o mundo e fixo).

### v0.22.4 - MUNDO CONTINUO (sem telas de carregamento) + neve legivel
- **Origem flutuante + streaming continuo**: a proxima janela (400 x 400 m) e construida **em segundo plano**, em fatias de ~4 ms por quadro (caverna, terreno por linhas, chao por pedacos, malha distante por lados, grades de altura por linhas, malha da caverna, floresta, arbustos, grama por linhas, luz assada, sombras de terreno e de arvores), num conjunto de bastidor. Antes/depois de cada fatia o conteudo dos globais do mundo e **trocado** (`std::swap`, O(1)) com o do conjunto, entao o mundo visivel nunca e tocado. Quando tudo esta pronto ha **uma unica troca atomica** (~1 ms): o jogador, a camera, o grupo, os bots e os itens sao deslocados pela diferenca das origens (multiplo de 2 m: a grade do chao coincide vertice a vertice) e as texturas de luz/sombra sobem a GPU. **Nao existe mais "CARREGANDO REGIAO..."** ao andar.
- **Reciclagem (treadmill)**: a janela livre comeca a trocar quando voce se afasta ~48 m do centro (antes 70 m); a construcao e descartada se deixou de ser util (voce voltou, ou a janela de caverna passou a ser outra). A janela de caverna e preparada a ~100 m da entrada (sai a ~125 m). Bots que ja estao dentro da nova janela **permanecem**; os novos so aparecem a mais de 100 m de voce.
- **Arvores, arbustos e grama sao posicionais** (hash da celula do mundo): a mesma planta aparece no mesmo lugar em qualquer janela, sem "reembaralhar" na troca. (A semente do menu agora so muda personagens/NPCs.) Densidade de grama/arbustos por celula de 4 m/8 m (limites 48 000 / 3 200).
- `bakeStatic` (AO/luz refletida das copas) passou de O(texels x arvores) para por arvore: ~30x mais barato.
- **Montanhas distantes**: mantidos os 5 aneis (clipmap 200 m -> 6,4 km, celula = raio/16, saias verticais escondem as costuras entre aneis) e a altura que mistura suavemente o relevo jogavel com a funcao distante; a malha distante tambem e reconstruida em fatias.
- **Neve / calota de gelo legiveis** (captura enviada: branco sobre branco): neve do chao mais escura e azulada, **sombreado por inclinacao** e variacao suave por vertice (o relevo aparece), neve distante mais escura/azulada, e sobre neve a neblina baixa e a bruma ficam ~55 % / 45 % mais ralas (transicao suave), para o horizonte nao sumir no ceu.
- Teste de tempo das etapas: `FL_PHASELOG=1` imprime o tempo de cada etapa no stderr.
- Limites conhecidos: a malha da caverna (`cave::buildMesh`) ainda e uma etapa unica (~50 ms aqui; uma vez por caverna que voce se aproxima); impostors distantes (80-175 m) sao remontados apos a troca (leva ~1 s a reencher); viagem rapida pelo mapa (M) e a largada/novo jogo continuam com tela "VIAJANDO.../GERANDO..." (e uma viagem, nao caminhada). Nao medido em Celeron real.

## v0.22.5 — distancia, estradas, cidades (areas), mapa, mods
- Distancia: 8 aneis de terreno ate ~51 km, plano distante 60 km, culling por bloco na malha distante, perspectiva aerea (Rayleigh por canal + Mie) em terreno, arvores e impostores; micro-relevo some com a distancia.
- Floresta ate o horizonte (Medio/Alto): alem dos impostores (175 m) ha "manchas de copas" em 4 aneis (celulas de 48 m, 160 m, 480 m e 1,5 km, ate ~27 km): 2 faixas cruzadas por celula, textura de fileira de arvores com mipmap, densidade/especie/neve vindas do macro-mapa (mesma funcao da cor da malha distante), altura seguindo o relevo. Reconstruida em fatias quando a camera muda de celula; as listas sao relativas a janela (nao recompoe ao trocar de janela). Alem de 27 km vale a cor de floresta da malha distante. No nivel Baixo (sem shader) nao ha impostores nem manchas.
- Impostores: atlas 512x64 (3 folhosas, 2 conifferas, 2 conifferas nevadas, tronco), 3 planos cruzados, espelhamento e variacao de proporcao.
- Estradas: `tools/gen_roads.cpp` gera `roads_data.h` (Delaunay + MST + circuitos extras; A* 8 vizinhos com custo por inclinacao, agua intransponivel; Chaikin; 69 rotas). Cidade grande = entroncamento (4+ estradas): 9 de 72. Estrada de PEDRA se alguma ponta e cidade grande, senao de TERRA (`kBig[]`, `kStone[]`). Em execucao, `macro::infra()` usa hash espacial (CSR por celula macro): pintura (peso, praca, tipo de piso), achatamento com suavizacao da inclinacao, limpeza de vegetacao.
- Piso das estradas: texturas `caminho_pedras.png` / `caminho_terra.png` (-> `road_tex.h` por `tools/gen_road_tex.py`, 128x128 paleta 8 bits). Na neve o piso ganha tom compactado azulado (continua visivel; a logica do mapa nao muda).
- Tilemap Bitmasking: cada celula de 2 m do chao classificada (nada / terra / pedra); mascara de 8 bits da vizinhanca de Moore; o autotile orienta a textura ao longo da estrada (celulas em corrida x/z), espelha por hash e mistura a borda com o chao conforme os vizinhos (beira gramada/nevada).
- Cidades: 72 areas quadradas de 480 m niveladas no terreno, anel viario (de pedra nas grandes), praca de pedra (tambem na malha distante), pelo menos 2 portoes; construcoes ainda NAO existem.
- Mapa: roda do mouse (ou + / - / PgUp / PgDn) = zoom em torno do cursor, botao direito = arrastar, fronteiras dos reinos, estradas (laranja = terra, cinza = pedra), cidades (maiores = grandes) e nomes.
- Menu de mods (F1): voar (ESPACO sobe, CTRL desce, olhar para cima/baixo tambem), atravessar tudo, velocidade x1/x2/x4/x8, pulo x1/x2/x3,5, hora, congelar o tempo, viagem para qualquer das 72 cidades, subir 300 m. A/D ajustam, Enter aciona.
- Nao implementado: rasterizacao Bresenham explicita (usa-se o caminho A* + polilinhas), NPCs seguindo estradas (vizinhanca de Moore), descarte de fragmentos na malha distante (ja ha buraco central + saias).
- Testes apenas com renderizacao por software; FPS em Celeron nao medido.

### v0.22.5 (ajustes finais: névoa, LOD, relevo)
- Névoa bem mais fraca (Rayleigh x1.4, fogK/hazeK/fogDensity reduzidos): paisagens distantes ficam nítidas.
- Impostores: transições por dither (sem pop-up). Árvores reais somem entre viewDist-16 e viewDist enquanto os impostores entram; os 4 níveis da floresta distante (48/160/480/1500 m) se encadeiam, cada um entra enquanto o anterior sai; o último some suavemente perto de 27 km.
- Biomas ralos (savana, estepe): a floresta distante usa a mesma lei de densidade da floresta jogável e desenha árvores avulsas quando há poucas por célula.
- Ilhas/costas: malha distante agora usa as mesmas bandas micro e a mesma infraestrutura da janela jogável, então a forma não muda com o chunk.
- Montanhas: máscara por altitude/rugosidade, domain warp, multifractal "ridged" (5 km/1,8 km/700 m) e terraços em platôs; relevo até ~1200 m.
- Tela de semente: opção de quantidade de árvores removida (fixa em MÉDIAS).
- Personagem já nasce com a capa equipada.
- (ajuste 2) Estradas e cidades agora seguem o terreno completo (macro + montanhas): altura-alvo suavizada ao longo da rota e corte/aterro limitado (estrada +-18 m, cidade +-150 m), sem valas/canyons.
- (ajuste 2) Pintura da estrada com degrade largo (2,2 -> 7,5 m) e cor por vertice nas celulas de borda (o padrao da textura some gradualmente).
- (ajuste 2) Nevoa: camada baixa quase removida e bruma gradual (chao nitido ate ~1 km, azulado a 3-5 km, funde com o ceu no horizonte). Linha de neve sobe em deserto/savana.
- (ajuste 3) Semente unica: removida a escolha de semente (mundo fixo; arvores/arbustos/capim ja eram hash espacial das coordenadas globais). Menu: NOVO PERSONAGEM.
- (ajuste 3) Estrada = camada de alfa por cima do chao (degrade suave nas bordas, sem serrilhado) com variantes por bioma: terra, pedra, neve compactada (ROADSNOW/ROADSNOWSTONE), areia (ROADSAND), geradas por paleta a partir das texturas existentes.
- (ajuste 3) Corte/aterro da estrada limitado a +-7 m e faixa de aplanamento mais larga (sem canyon).
- (ajuste 3) Nuvens: laje fina (1000-1280 m) - corrige as listras azuis radiais no ceu.
- (ajuste 3) Floresta distante: ate ~500 m sao arvores individuais IDENTICAS as da floresta jogavel (mesmo hash por celula de 8 m); faixas de copas so depois.
- (ajuste 4) Cor dos impostores/manchas de copas por bioma e clima (seco = oliva/amarelado, frio = azulado, bioma ralo toma o tom do chao; base dessaturada).
- (ajuste 4) Auto-sombreamento pre-gravado nos impostores (base/miolo mais escuros, lado oposto ao sol), Far Shadows no chao distante (mata densa escurece a malha), transicao por dither entre niveis (ja existente).
- (ajuste 4) Estrada distante: faixa engorda com a celula da malha (sem pontilhado), variantes neve/areia tambem de longe.
- (ajuste 4) Inclinacao maxima caminhavel 0,9 -> 1,35.
- (ajuste 4) Delta Saving: o mundo nao e gravado; so as alteracoes (tochas pegas por caverna) vao para ~/.local/share/floresta-mvp/delta.bin.

### Ajuste 5 (0.22.5)
- Neblina de distância: escala de ~1,8 km (sem faixa pálida), montanhas em camadas azul/cinza.
- Clima (F1 > CLIMA / RAIO AGORA): AUTO, LIMPO, NUBLADO, CHUVA, TEMPESTADE. Mapa de clima 2D, neve em regiões frias, raios com trovão sintetizado.
- Nuvens com textura de ruído 3D 32³ (Perlin-Worley/Worley), HG + Beer-Lambert, reprojeção temporal e dither IGN. Não há grade de froxels: o passe volumétrico em meia resolução recebe o brilho dos raios.
- Chuva/neve: partículas na GPU, geradas relativas à câmera. Shader de umidade (albedo escuro, rugosidade baixa, poças).
- Cache de células da floresta distante (hash espacial) e blob shadows nas árvores individuais (<= ~520 m).

### Ajuste 6 (0.22.5)
- Streaming: troca de janela agora aos 32 m (antes 48), fatias de 7 ms; os impostores NAO sao mais apagados na troca (celulas remapeadas e listas deslocadas), entao nao ha mais faixa sem arvores. Corrigido o sinal do deslocamento vertical das listas de floresta distante apos trocas de janela.
- Neblina: bruma com escala ~8 km e densidade maior: gradual com a distancia e a altitude, sem faixa no chao.
- Menu de mods encolhe para caber os 11 itens; tela de personagem com linhas mais compactas (botoes nao sobrepoem).

## v0.22.6 - Rios e lagos
- Dados: `tools/gen_water.py` (Rivers, rios_waterflow, waterbodies, 4096x2048) -> `water_data.h` (~480 KB): rios esqueletizados e suavizados (61 mil vertices, vazao por vertice) e 255 lagos (corridas por linha).
- `water.h` (funcoes puras das coordenadas globais, como o resto do macro): consulta de rio por indice espacial (baldes de 2 pixels) com meandros por ruido; nivel d'agua = fundo do vale suavizado, sempre descendo rumo a foz; vale (leito, margem, mistura com a encosta); lago = cobertura 3x3 interpolada + ruido, nivel = percentil baixo do relevo sob ele; cidades e entradas de caverna ficam secas.
- Jogo: terreno escavado (`applyWater` em janela, malha distante e `macro::terrain`), lama/areia na margem, sem arvores/arbustos/grama na agua, estrada vira vau, malhas d'agua (rios: fitas dentro da janela; lagos: ate ~1 km), mapa-mundo mostra rios e lagos reais, jogador nao entra onde a agua passa de 1,25 m.
- Impostores nao somem mais na troca de janela, troca aos 32 m, fatias de 7 ms (ver ajuste 6 da 0.22.5).
- Limites: rios so aparecem na janela jogavel (~200 m); largura minima 10 m (a grade do terreno e de 2 m); lagos distantes (>1 km) so existem como bacia no relevo.

### Ajuste 2 (0.22.6): agua visivel de longe
- Rios do mapa agora sao splines Catmull-Rom (6 trechos por segmento) com meandros por deformacao de dominio (dois ruidos: ~350 m e ~1,5 km).
- Minhocas de Perlin (`wormPath`): ~6 400 afluentes procedurais, um por bloco de 2x2 celulas com vegetacao fora de deserto; descem o relevo (gradiente + ruido de Perlin no angulo) ate o mar, um rio ou um lago; so valem se chegarem a um deles. Geradas em paralelo ao carregar (~0,45 s, ordem fixa => deterministico).
- Longe: rios pintados na malha distante (engordam com a celula, como as estradas); lagos com bacia em qualquer distancia e, alem de ~1 km, o proprio relevo vira o espelho d'agua plano e azul. Faixas de arvores distantes nao nascem sobre lagos/rios.

### Ajuste 3 (0.22.6): rios refeitos
- Secao transversal esculpida: leito parabolico (margem exatamente na meia-largura), berma de lama estreita e vale largo erodido (mistura ate 300 m). Profundidade 0,8 + 0,09*meia-largura.
- Largura pelo mapa: meia-largura 4..42 m pela vazao (rios principais ~85 m); afluentes de minhoca 2,5..4,5 m (nascem finos).
- Agua da janela = malha por vertice nivelada ao rio/lago; a margem e a interseccao com o relevo (sempre alinhada ao leito). Alem da janela, quadrados de 32 m ate ~520 m; vale distante ate 600 m.
- Deformacao de dominio reduzida (30 m / 90 m) para nao distorcer a largura.

### Ajuste 4 (0.22.6): proporcao do mapa, visibilidade e arvores
- Largura pela vazao do mapa: meia-largura 8..228 m (rio principal ~450 m; mediana ~55 m); afluentes de minhoca 10..18 m. Profundidade 0,5+0,55*sqrt(meia-largura), com vaus (leito alto, atravessavel) em ~25% do curso.
- Piso do relevo fora da berma (sem poças soltas), berma firme +0,9 m; alcance do indice espacial proporcional a largura.
- Arvores/arbustos: sem vegetacao ate meia-largura + 0,4*berma + 4 m.
- Rios distantes: pintura mais escura e continua (largura >= 0,8 celula da malha), vale distante ate 1 km, agua em quadrados de 48 m ate 900 m.
- Lagos quase ao nivel do mar (< 4 m) viram mar (nivel 0), sem terracos.

### Ajuste 5 (0.22.6): rios distantes em geometria, mapa e arvores
- Rios alem da janela agora sao fitas de geometria (ate 24 km) no eixo exato do rio (inversa da deformacao de consulta, ponto fixo de 4 iteracoes), cobrindo o relevo distante; largura real, no minimo ~3,5 m por km de distancia. Fim da pintura por vertice (que entortava o rio de longe). Bruma da agua exponencial, como a do relevo.
- Mapa (M): o desenho ja inclui so os rios do arquivo (sem as minhocas, que formavam manchas azuis) e as linhas tem a largura real (minimo 1,5 px) em qualquer zoom.
- Arvores: `wetBelow` tambem exclui terreno abaixo do nivel d'agua local (+1 m).

### Novos troncos de arvore (0.22.6)
Seis tipos so de TRONCO (malhas procedurais de tubos com galhos; a folhagem e a textura da casca sao as que ja existiam, com tinta por tipo):
Arvore morta, Sumauma, Acacia, Baoba, Cipreste de brejo (com sapopema e "joelhos") e Carvalho.
- Distribuicao por bioma (`pickKind`, funcao pura por arvore): carvalho em floresta temperada folhosa/mista (38%), mediterraneo (25%), chuvosa temperada (18%) e campo (15%); acacia na savana (58%), caatinga (40%) e campo (6%); baoba na savana (7%), sazonal (3%) e caatinga (3%); sumauma na floresta tropical chuvosa (7%) e sazonal (3%); cipreste no pantano (55%); arvore morta em qualquer floresta (2%), mais em tundra/deserto frio (+20%), caatinga, pantano e perto de vulcoes.
- Cada tipo tem 3 variantes x 2 LOD (< 45 m / longe); medidas em `treeDims`; copa = as mesmas cartas (folhosa / conifera), so em outra escala (acacia = guarda-sol achatado; cipreste = cone). Impostores e floresta distante usam as cartas genericas (arvore morta so aparece de perto).
- `texturas_novas/`: imagens de flores, arbusto outonal e samambaia enviadas para as proximas texturas (ainda nao ligadas).

## Arbustos novos, rios sem canyon, solo e rios largos (0.22.6)
- **Arbustos**: flores roxas, arbusto outonal e samambaia (`shrub_art.h`, gerado por `tools/gen_shrub_art.py` a partir dos PNGs em `texturas_novas/`; 128x128, paleta de 256 cores, ~190 KB no codigo). Entram como especies extras do sistema de arbustos, sorteadas pelo bioma (samambaia em floresta umida/pantano, flores em campo/savana/mediterraneo, outonal em floresta temperada). Mesmo custo de desenho que os arbustos antigos (cartoes cruzados, 3 planos perto / 2 longe).
- **Sem canyons**: o nivel d'agua nunca fica mais que 36 m + 0,5*meia-largura abaixo da crista local do caminho; onde o caminho do mapa cruza um espigao o rio sobe e forma uma passagem. A encosta do vale tem declive maximo (0,25..0,42): o terreno so e rebaixado ate um "teto" que sobe com a distancia da margem, entao o vale alarga o quanto precisar (alcance do indice 520 m).
- **Profundidade de solo** (`soil_data.h`, grade 256x128, 45 KB; `tools/gen_soil.py`): solo fundo = vale mais manso/largo, leito mais fundo e lagos mais fundos; solo raso = encosta mais firme.
- **Rios principais mais largos**: meia-largura `8 + 400*t^2.2` (ate ~400 m); mapa (M) com classes de largura atualizadas (8/30/80/170/320 m).

## Vento no mapa e chuva (0.22.6)
- `wind_data.h` (22 KB, grade 128x64, gerado por `tools/gen_wind.py` a partir do mapa de ventos com linhas de corrente: direcao = da cauda para a cabeca do rastro, modulo ~ comprimento, media 5 m/s, max 14). `macro::windAt(gx,gz)` devolve o vento (m/s) em qualquer ponto do mundo (periodico em X).
- A chuva/neve usa o vento da posicao global do jogador (suavizado ~4 s; tempestade +70%): inclinacao e deriva das gotas seguem o mapa.

## 0.23.0 - Etapa 1: oceano com ondas (Media/Alta)
- **Malha**: quadrados aninhados centrados na camera, VBO estatico (~30 mil vertices na Alta: 1/2/4/8 m ate +-32/80/200/480 m; Media: o dobro do espacamento). Alem de 480 m e na Baixa: o mar plano de antes (tambem fica por baixo como "fundo"). Desvio da especificacao: 1 m (nao 0,5 m) no anel interno, por custo na iGPU.
- **Ondas**: 4 ondas de Gerstner no vertex shader (Media: 2), comprimentos 46/27/15/8,5 m, direcao e amplitude vindas do mapa de ventos (`macro::windAt`, suavizado) e da tempestade; fase por onda calculada na CPU em double a partir das coordenadas globais (continua ao trocar a janela). `seaHeightAt()` repete a soma na CPU (base para boias; ainda nao usada).
- **Costa**: campo de profundidade 96x96 (4 m, +-192 m) montado em fatias a partir de `terrainH`; na Alta (com leitura de textura no vertex shader) uma onda de arrebentacao com fase = profundidade (cristas paralelas a costa), que anda para a praia, empina, empurra para frente e se dissipa na areia; espuma na linha da agua e nas cristas.
- **Luz**: Fresnel, reflexo do ceu (mistura horizonte/zenite), Blinn-Phong do sol ou lua dominante, 2 camadas de micro-ondulacao (normal map procedural 64x64) deslizando com o vento, cor por profundidade (turquesa tropical a azul frio), bruma como a dos rios.
- **Ainda nao feito**: correntes oceanicas, particulas de spray, correnteza/espuma dos rios, flutuacao no jogo, anel de transicao de 1 km, medicoes de desempenho.

## 0.23.0 - correcoes da agua (relatorio de auditoria)
- **Agua unificada**: rios e lagos (Media/Alta) passam a usar o MESMO fragment shader do mar (cor por profundidade, Fresnel, reflexo, brilho, bruma). Na foz o rio nao tem mais cor/contorno proprio: o nivel d'agua do rio ao se aproximar do nivel do mar (0,25 a 3 m) faz a superficie descer ao nivel do mar, ganhar as ondas e a cor do mar (`vRt`). Baixa: o mar plano, os rios e os lagos usam a mesma formula de cor no pipeline fixo.
- **Plano de reserva**: o mar plano antigo so aparece alem da malha com ondas (borda dissolvida de 250 a 400 m, proporcional a presenca das ondas), sem dupla mistura.
- **Correnteza pelo leito**: cada vertice do rio leva a direcao do segmento mais proximo (nascente -> foz) e a velocidade (mais rapida em trechos estreitos); a micro-ondulacao e arrastada nesse sentido (substitui a diagonal fixa X/Z). Fitas distantes tambem. Espuma em corredeiras (rio rapido).
- **Fase das ondas sem saltos**: a fase por onda e um estado persistente; quando o vento gira, a fase e compensada no ponto do jogador.
- **Arrebentacao por distancia**: a textura de profundidade ganhou um canal de distancia a costa (transformada de distancia 3-4); as cristas tem espacamento fixo (~26 m) e a altura vem da profundidade. Espuma da praia com largura que oscila; bordas de espuma suavizadas.
- Diagnostico visual (relatorio): pendente testar movimento continuo (fase/vento variavel) e medir desempenho na Celeron.

## 0.23.0 — correções do Relatório 02 (ambiente)
- **Exposição ao oceano (0..1)**: mapa 96×96 (4 m/célula) com profundidade, distância à costa e exposição (16 raios; rio/lago classificados por `macro::water` não contam como mar aberto). Calculado em fatias (6 linhas + 12 linhas de raios por quadro), sem alocação por quadro.
- A arrebentação (faixas de espuma ~26 m) só aparece em costa exposta; dentro de rios/estuários as ondas caem a 20 % e as faixas paralelas somem. Espaçamento/intensidade com jitter de fase e modulação lenta.
- Rios/lagos: profundidade local por vértice → transparência, fundo visível no raso, escurece no fundo; cor/turbidez por bioma (pântano, tropical, seco, frio, temperado) suavizada no tempo; lagos mais calmos; brilho do sol mais suave em rio/lago; 3ª camada de micro-ondulação contra repetição.
- Foz: correnteza perde força ao entrar no mar (rt → 0), ondas crescem gradualmente.
- Low: sem shader, cor de profundidade simplificada pela mesma tinta de bioma.
### Não feito / limitações
- Pop-in de árvores (fila de instalação, cross-fade 3D↔impostor): NÃO alterado.
- Low: polígonos claros ao lado do rio (terreno/areia sob névoa) NÃO corrigidos.
- Faixa cinzenta distante na foz (High) investigada só visualmente, não resolvida.
- Testes apenas com renderização por software (sem FPS em Celeron); .exe Windows não verificado.

## 0.23.0 — correções do Relatório 03
- **Rio some atrás do terreno distante (Thalara):** o vale distante agora é escavado até ~2,5–6 km (antes 450–1000 m) e com largura ≥ ~1,45 célula do anel (a malha não resolve o canal; um triângulo grande o cobria). O mesmo fator (`tf`) controla terreno e fita d'água, então os dois mudam juntos; elevação da fita longe reduzida (menos "flutuando"). Cor/profundidade das fitas distantes igualadas à seção da janela.
- **Ondas de praia:** linha de costa só onde há terra de fato (o banco raso submerso deixou de contar como margem → fim da espuma espalhada); quebra progressiva em raso (empolamento, quebra, dissipação); frente de espuma estreita que avança e recua com película que se desfaz; areia molhada após o recuo; avanço/recuo real da linha d'água (plano sobe na beira); comprimento/velocidade/altura variando no espaço; menos espuma de crista (pontos brancos).
### Não feito / não verificado (Rel. 03)
- LOD adaptativo por complexidade, geomorphing, costura entre anéis, janela jogável "quadrada" e transição de textura/cor: NÃO implementados.
- Rios muito distantes (representação simplificada/máscara subpixel) e lagos distantes: NÃO alterados.
- Classes de praia aberta/enseada/baía só pela exposição existente; Média continua com profundidade/exposição padrão nos vértices.
- Sem medição de FPS/p95/RAM (só renderização por software); sem teste de movimento contínuo; .exe não verificado.

## 0.23.0 — LOD global (lista do Relatório 03, item 1)
- **LOD adaptativo** da malha distante (`addFarGrid`): cada célula do anel tem nível 0..2 (1×, 2×, 4× subdivisões). Refina onde há rio, lago ou costa (nível 2 até ~1,6 km, 1 além) e onde a curvatura do relevo é alta (cristas: preserva a silhueta). Perímetro dos blocos nunca é refinado; diferença máxima de 1 nível entre vizinhas.
- **Costura/sem buracos:** nas arestas com vizinha mais grossa os vértices extras recebem a altura interpolada linear dela (sem T-junction aberta); entre anéis seguem as saias. Transição de detalhe gradual célula a célula (geomorph espacial, não temporal).
- **Rios distantes:** vale escavado até 2,5–6 km, largo o bastante para a célula (ver seção anterior); fitas d'água invadem 20 m a janela; células refinadas junto aos rios.
- **Cor/textura:** variação de brilho do chão distante por ruído suave global (sem quadriculado por célula, some com a distância); estradas pintadas com a célula real (mais contínuas nas refinadas).
- Custo: +~67 % de triângulos na malha distante no teste de Thalara (57 k → 96 k). `FL_NOLOD=1` desliga; `FL_LODDBG=1` imprime contagem.
### Não feito / não verificado
- Geomorphing temporal (interpolação animada entre níveis) NÃO feito; a janela quadrada de 400 m não foi tratada além da suavização de cor; rios muito distantes simplificados e lagos distantes não alterados; sem medição em Celeron.

## 0.23.1 — transição definitiva terreno próximo/distante
- **Causa raiz dos rios interrompidos (Thalara):** `terrainH()` fora da janela fazia `lerp(heightAt(x,z), farProc(x,z), smooth(0,300,dE))`; como `gridAt` prende as coordenadas na borda, a altura da borda era estendida por até 300 m, enchendo vales e cobrindo rios.
- **Correção:** fora da janela a altura é `farProc(x,z)` + desvio `(heightAt − farProc)` medido no ponto da borda mais próximo, dissolvido em 150 m. Em dE=0 coincide exatamente com a janela (sem degrau); a partir de 150 m é só a função distante (nada é "esticado"). O teste de profundidade da água não foi alterado nem os rios foram elevados.
- Fitas d'água invadem 5 m a janela (antes 20 m: a sobreposição de duas camadas translúcidas escurecia um polígono).
- Cena de teste (Thalara, Alta, 13 h): rio em Y contínuo, sem ponta triangular; verificado também em Média/Baixa, foz, garganta e rio largo.
### Limitações 0.23.1
- Sem medição de FPS (só software); geomorphing temporal e janela "quadrada" além da transição de altura/cor não tratados; o LOD adaptativo de 0.23.0 (+67 % de triângulos) foi mantido — não reduzi nem medi o custo; .exe não verificado.

## 0.23.1 — streaming, estradas distantes, cores
- **Streaming sem travadas:** `addFarGrid` virou um job retomável (`FarJob`: alturas → vértices → níveis → células → saias) com relógio checado por linha/célula; `stageSlice(4.0)`; geração do terreno em 1 linha/passo e final (blur, ecologia, malha d'água em 3 partes) retomável; normais da malha pelos vizinhos (antes 4 `terrainH` extras/vértice); cache de hidrografia por coordenada (`waterC`). Pior fatia no pântano: 515 → ~10–24 ms (software, ver `RELATORIO_TESTES_0.23.1_streaming.md`).
- **LOD adaptativo por erro projetado na tela** (px = erro/dist·700) e só refina água/costa onde há mudança real de superfície (planos de brejo ao nível do mar não são mais refinados): 94,5 k → ~77 k triângulos nessa cena.
- **Estradas:** faixas geométricas (190 m–3,2 km) seguindo `macro::gI.seg`, sobre a superfície desenhada do anel, polygon offset; cor = terreno sem estrada ↔ estrada (terra/pedra/areia/trilha na neve), esmaece 1,8→3,2 km; além disso, pintura nos vértices com contraste ∝ cobertura (sem engordar a estrada). `FL_NOROADRIB=1` desliga.
- **Macro-textura procedural** (3 escalas globais: ~180 m, ~1,1 km, ~6 km) no terreno distante: clareiras/densidade de mata, solo exposto/capim/vegetação (secos), lama/água escura (pântano), afloramentos por inclinação, falhas na neve.
- `terrainH()` da 0.23.1 preservado.
### Não feito / não validado
- Threads auxiliares (async), double buffering além do existente, cache espacial entre janelas, máscara de estrada em textura/mipmaps, texturas médias reais do terreno próximo como referência, geomorphing temporal, janela "quadrada" além da transição existente.
- Sem FPS/p95/p99/RAM em Celeron; sem teste de montanha nevada COM estrada, deserto e transições entre biomas; mudança de cor distante é sutil nas capturas.

## 0.23.1 (b) — carga mais rápida e terreno distante graduado
- **Orçamento adaptativo** da construção do mundo: 3–10 ms/quadro conforme a folga do quadro (alvo ~16 ms), mínimo 6 ms quando o jogador está longe do centro da janela. (Antes: fixo 4 ms, que deixou a carga lenta.)
- **Terreno distante com resolução por anel** (`kRingN`): célula 6,25 / 16,7 / 40 / 100 / 200 / 400 / 800 / 1600 m (antes 12,5 / 25 / 50 / 100 …); a qualidade cai gradualmente com a distância. Thresholds do LOD adaptativo ajustados (≈92 k triângulos na cena de teste, contra ≈77 k antes).
- **Janela de 1 km × 1 km NÃO foi implementada** (ver relatório): a janela física continua 400 × 400 m; os anéis 200–800 m (≈1,6 km de lado) ficaram bem mais finos.

## 0.23.2 — streaming assíncrono da malha distante
Ver `ARQUITETURA_STREAMING_0.23.2.md` (o que foi feito e o que NÃO foi) e `RELATORIO_0.23.2.md` (medições). Resumo: a malha distante (anéis + estradas) é gerada numa thread persistente com contexto imutável, bit a bit idêntica à síncrona; chunks de 32 m, LRU e clipmaps toroidais NÃO foram implementados.
