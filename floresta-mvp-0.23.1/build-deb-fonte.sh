#!/bin/bash
# SPDX-License-Identifier: MIT (veja LICENSE)
# Gera um .deb "de codigo-fonte" (Architecture: all): leva o codigo em /usr/src/floresta-mvp e COMPILA na instalacao (postinst),
# para a arquitetura da propria maquina. Use quando nao ha g++/SDL2 no lugar onde voce empacota; ./build-deb.sh gera o .deb binario.
# Na maquina de destino: sudo apt install ./floresta-mvp_<versao>_all.deb   (o apt traz g++, libsdl2-dev e libgl-dev sozinho)
set -e
cd "$(dirname "$0")"
V=0.17.0; P=build/floresta-mvp_${V}_all
rm -rf build; mkdir -p $P/DEBIAN $P/usr/src/floresta-mvp $P/usr/games $P/usr/share/applications $P/usr/share/doc/floresta-mvp
cp main.cpp tex_core.h tex_mip.h tex_gl.h weapon.h weapon_art.h character.h character_view.h group.h grouptest.cpp inventory.h inventory_art.h inventest.cpp anim.h animtest.cpp body_joints.h body_caps.h captest.cpp robe.h robe_tex.h robetest.cpp strands.h strandtest.cpp ui_font.h ui_font_data.h hair_tex_data.h sfx.h player.h body_model.h body_models.h world_tex.h shrub_art.h stars_tex.h grass_art.h cave.h cave_tex.h road_tex.h macro.h macro_data.h roads_data.h water.h water_data.h soil_data.h wind_data.h torch_data.h braseiro_data.h ritual_data.h ritual_hit.h $P/usr/src/floresta-mvp/
cp LICENSE README.md $P/usr/share/doc/floresta-mvp/
cat > $P/DEBIAN/control <<C
Package: floresta-mvp
Version: $V
Section: games
Priority: optional
Architecture: all
Depends: g++, libsdl2-dev, libgl-dev, libsdl2-2.0-0, libgl1, libstdc++6
Installed-Size: $(du -sk $P/usr | cut -f1)
Maintainer: Floresta MVP <floresta@localhost>
Description: FPS 3D minimalista em floresta procedural (compila na instalacao), software livre (MIT)
 Este pacote leva o codigo-fonte e compila o jogo no postinst (1 a 3 minutos em CPU fraca).
C
cat > $P/DEBIAN/postinst <<'S'
#!/bin/sh
set -e
if [ "$1" = "configure" ]; then
    echo "Floresta MVP: compilando o jogo (pode levar de 1 a 3 minutos)..."
    if ! g++ -std=c++17 -O2 -s /usr/src/floresta-mvp/main.cpp -o /usr/games/floresta-mvp $(sdl2-config --cflags --libs) -lGL -pthread; then
        echo "Floresta MVP: a compilacao falhou (confira g++, libsdl2-dev e libgl-dev)." >&2
        exit 1
    fi
fi
exit 0
S
cat > $P/DEBIAN/prerm <<'S'
#!/bin/sh
set -e
case "$1" in remove|purge|upgrade|deconfigure) rm -f /usr/games/floresta-mvp ;; esac
exit 0
S
chmod 755 $P/DEBIAN/postinst $P/DEBIAN/prerm
cat > $P/usr/share/applications/floresta-mvp.desktop <<C
[Desktop Entry]
Type=Application
Name=Floresta MVP
Exec=/usr/games/floresta-mvp
Terminal=false
Categories=Game;
C
dpkg-deb --root-owner-group --build $P .
echo "Pronto: floresta-mvp_${V}_all.deb"
