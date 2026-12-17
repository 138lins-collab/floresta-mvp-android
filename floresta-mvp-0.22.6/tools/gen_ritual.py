#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Gera ritual_data.h (4 modelos + texturas paletizadas 128x128 da SALA DE RITUAIS) a partir de assets_ritual/*.obj e *.png.
#   python3 tools/gen_ritual.py > ritual_data.h        (requer Pillow + numpy; rode na pasta do projeto). O jogo NAO usa Python.
import numpy as np
from PIL import Image

MODELS = [("Altar", "altar_texturizado.obj", "altar_diffuse_128.png"),
          ("Mesa", "mesa.obj", "mesa_pedra_128.png"),
          ("Busto", "busto.obj", "pedra_escura_128.png"),
          ("Livro", "livro.obj", "livro_128.png")]

def rows(b, n=32):
    return ",\n".join("    " + ",".join(str(int(v)) for v in b[i:i + n]) for i in range(0, len(b), n))

print("// SPDX-License-Identifier: MIT\n// GERADO por tools/gen_ritual.py a partir de assets_ritual/ - nao edite a mao.\n#pragma once\n#include <cstdint>\n")
for name, obj, png in MODELS:
    V, VT, F = [], [], []
    for ln in open("assets_ritual/" + obj):
        p = ln.split()
        if not p: continue
        if p[0] == "v": V.append([float(x) for x in p[1:4]])
        elif p[0] == "vt": VT.append([float(x) for x in p[1:3]])
        elif p[0] == "f":
            idx = [tuple(int(i) - 1 for i in t.split("/")[:2]) for t in p[1:]]
            for k in range(1, len(idx) - 1): F.append((idx[0], idx[k], idx[k + 1]))
    im = Image.open("assets_ritual/" + png).convert("RGB").resize((128, 128), Image.BOX)
    im = Image.fromarray(np.clip(np.asarray(im, dtype=np.float32) * 1.15, 0, 255).astype(np.uint8))   # +15% (como o braseiro: a luz assada escurece)
    q = im.quantize(64, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = (q.getpalette() or [])[:768]; pal += [0] * (768 - len(pal))
    px = np.asarray(q, dtype=np.uint8).flatten()
    print("constexpr int k%sSize = 128;" % name)
    print("static const uint8_t k%sPal[768] = {\n%s\n};" % (name, rows(np.array(pal, dtype=np.uint8))))
    print("static const uint8_t k%sPx[%d] = {\n%s\n};" % (name, 128 * 128, rows(px)))
    print("constexpr int k%sTris = %d;   // cada vertice: x, y, z, u, t (t = 1 - v)" % (name, len(F)))
    out = []
    for f in F:
        for vi, ti in f:
            out += [V[vi][0], V[vi][1], V[vi][2], VT[ti][0], 1.0 - VT[ti][1]]
    print("static const float k%sVtx[%d] = {\n%s\n};\n" % (name, len(out), ",\n".join("    " + ",".join("%.5f" % v for v in out[i:i + 5]) for i in range(0, len(out), 5))))
