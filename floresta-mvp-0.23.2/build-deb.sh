#!/bin/bash
# SPDX-License-Identifier: MIT (veja LICENSE)
# Recompila do codigo-fonte e gera o .deb para a arquitetura da SUA maquina (amd64, i386, arm64...)
# Requer: sudo apt install g++ libsdl2-dev libgl1-mesa-dev dpkg-dev
set -e
cd "$(dirname "$0")"
ARCH=$(dpkg --print-architecture); V=0.23.2; P=build/floresta-mvp_${V}_${ARCH}
rm -rf build; mkdir -p $P/DEBIAN $P/usr/games $P/usr/share/applications $P/usr/share/doc/floresta-mvp $P/usr/share/games/floresta-mvp
# testes dos nucleos sem GL (texturas, personagem e jogador): abortam o build se algo quebrar
mkdir -p build
for t in tex_test texgl_test chartest playertest grasstest cavetest grouptest inventest animtest captest robetest strandtest macrotest; do
  if [ -f $t.cpp ]; then g++ -std=c++17 -O1 -Wall -Wextra -pthread $t.cpp -o build/$t && ./build/$t; fi
done
g++ -std=c++17 -O2 -s main.cpp -o $P/usr/games/floresta-mvp $(sdl2-config --cflags --libs) -lGL -pthread
cp main.cpp android_port.h touch.h touchtest.cpp tex_core.h tex_mip.h tex_gl.h weapon.h weapon_art.h character.h character_view.h group.h grouptest.cpp inventory.h inventory_art.h inventest.cpp anim.h animtest.cpp body_joints.h body_caps.h captest.cpp robe.h robe_tex.h robetest.cpp strands.h strandtest.cpp ui_font.h ui_font_data.h hair_tex_data.h sfx.h player.h body_model.h body_models.h world_tex.h shrub_art.h stars_tex.h grass_art.h cave.h cave_tex.h road_tex.h macro.h macro_data.h roads_data.h water.h water_data.h soil_data.h wind_data.h macrotest.cpp tools/gen_macro.py tools/gen_roads.cpp tools/gen_water.py tools/gen_soil.py tools/gen_wind.py tools/gen_shrub_art.py torch_data.h braseiro_data.h ritual_data.h ritual_hit.h tools/gen_ritual.py tools/gen_ritual_hit.py textura_roupao_ocultista.jpg roupao_referencia.jpg LICENSE-Inter.txt tocha.obj tocha.png braseiro.obj braseiro_128.png assets_ritual/*.obj assets_ritual/*.png cavetest.cpp caminho_pedras.png caminho_terra.png tools/gen_road_tex.py paredecaverna.png texturablocos.png entradacaverna.png grama02.png grama.png madeira.png gramaneve.png arbustonevado.png arbusto.png copa.png copa01.png copa02.png folhagem02.png ceu.jpg LICENSE README.md $P/usr/share/doc/floresta-mvp/
mkdir -p $P/usr/share/doc/floresta-mvp/models; cp models/* $P/usr/share/doc/floresta-mvp/models/
mkdir -p $P/usr/share/doc/floresta-mvp/tools; cp tools/*.py $P/usr/share/doc/floresta-mvp/tools/
cat > $P/usr/share/doc/floresta-mvp/README <<'R'
Floresta MVP 0.23.2
Personagens: modelos-padrao masculino e feminino (220 triangulos cada, embutidos); as racas so mudam altura e grossura.
Vegetacao: arvores de 10 a 20 m, pinheiros com tronco conico, arbustos e grama em planos cruzados (Alpha Test).
Caverna de largada: BSP + salas e conectores (cave.h); a partida comeca no salao da fogueira e a saida e a rampa de luz.
Texturas embutidas (indexadas: 8 bits, e 4 bits na casca e na pele dos modelos; de PNGs): grama, neve, casca, copas (Foliage Cards), arbustos e pele dos modelos (~0,8 MB de RAM).
Mipmaps agressivos (cadeia na CPU, bias de LOD, cobertura de alfa preservada) e texturas opacas em 16 bits na VRAM (--no-compress desliga). Ceu: catalogo de estrelas.
Para usar as suas: coloque um WAD3 chamado textures.wad na pasta onde roda o jogo
ou em /usr/share/games/floresta-mvp/. Nomes que substituem as padrao:
  -0GRASS..-3GRASS (chao, variante por celula)   BARK (troncos)   {BROADLEAF/{CONIFER/{CONIFERSNOW (copas, recorte alfa)   CORPO_M / CORPO_F (pele dos modelos)
Lados multiplos de 16 (16..256). Opcao --no-textures desliga tudo.
R
cat > $P/DEBIAN/control <<C
Package: floresta-mvp
Version: $V
Section: games
Priority: optional
Architecture: $ARCH
Depends: libsdl2-2.0-0, libgl1, libstdc++6
Maintainer: Floresta MVP <floresta@localhost>
Description: FPS 3D minimalista em floresta procedural, software livre (MIT)
C
cat > $P/usr/share/applications/floresta-mvp.desktop <<C
[Desktop Entry]
Type=Application
Name=Floresta MVP
Exec=/usr/games/floresta-mvp
Terminal=false
Categories=Game;
C
dpkg-deb --root-owner-group --build $P .
echo "Pronto: $(ls *.deb)"
