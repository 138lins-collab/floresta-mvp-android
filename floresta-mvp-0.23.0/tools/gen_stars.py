#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Gera stars_tex.h: catalogo de estrelas extraido da foto do ceu (ceu.jpg). So e preciso se a foto mudar.
#   python3 tools/gen_stars.py ceu.jpg > stars_tex.h        (requer Pillow + numpy)
# A foto (retrato) e girada para paisagem: x -> azimute (360 graus), y -> elevacao (+90 no topo, -50 embaixo).
# Cada estrela = maximo local de brilho. O jogo as desenha como pontos (sem textura de ceu em RAM/GPU).
# Perto do zenite o mapa equirretangular amontoa estrelas: aqui elas sao afinadas por cos(elevacao) (hash fixo).
import sys
import numpy as np
from PIL import Image

THR = 25          # brilho minimo (0..255) para contar como estrela
EL_TOP, EL_SPAN = 90.0, 140.0

a = np.asarray(Image.open(sys.argv[1]).convert("RGB").transpose(Image.ROTATE_90), dtype=np.float32)
H, W = a.shape[:2]
L = a.max(axis=2)
p = np.pad(L, 1, mode="edge")
mx = np.max([p[i:i + H, j:j + W] for i in range(3) for j in range(3)], axis=0)
ys, xs = np.nonzero((L == mx) & (L > THR))

out = []
for y, x in zip(ys, xs):
    el = EL_TOP - EL_SPAN * y / H
    h = ((int(x) * 73856093) ^ (int(y) * 19349663)) & 0xFFFF
    if h / 65535.0 > max(0.15, np.cos(np.radians(el))): continue      # afina o zenite
    c = a[y, x] / max(1.0, a[y, x].max())                              # cor normalizada (so o matiz)
    out.append((int(x * 65535 // (W - 1)), int(y * 65535 // (H - 1)), int(min(255, L[y, x])), *(int(v * 255) for v in c)))

print("// SPDX-License-Identifier: MIT\n// GERADO por tools/gen_stars.py a partir de ceu.jpg - nao edite a mao.")
print("// %d estrelas. x = azimute (0..65535 = 0..360 graus), y = 0..65535 = elevacao %+.0f..%+.0f graus, b = brilho, r g b = matiz." % (len(out), EL_TOP, EL_TOP - EL_SPAN))
print("#pragma once\n#include <cstdint>\n")
print("constexpr float kStarElTop = %.1ff, kStarElSpan = %.1ff;" % (EL_TOP, EL_SPAN))
print("struct StarRec { uint16_t x, y; uint8_t b, r, g, bl; };")
print("static const StarRec kStars[%d] = {" % len(out))
print(",\n".join("    {%d,%d,%d,%d,%d,%d}" % s for s in out))
print("};")
