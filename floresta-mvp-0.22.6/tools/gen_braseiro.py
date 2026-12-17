#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Gera braseiro_data.h (malha + textura do braseiro) a partir de braseiro.obj e braseiro_128.png. So e preciso se a arte mudar; o jogo NAO usa Python.
#   python3 tools/gen_braseiro.py > braseiro_data.h        (requer Pillow + numpy; arquivos na pasta atual)
import numpy as np
from PIL import Image

V, VT, F = [], [], []
for ln in open("braseiro.obj"):
    p = ln.split()
    if not p: continue
    if p[0] == "v": V.append([float(x) for x in p[1:4]])
    elif p[0] == "vt": VT.append([float(x) for x in p[1:3]])
    elif p[0] == "f": F.append([tuple(int(i) - 1 for i in t.split("/")[:2]) for t in p[1:4]])

im = Image.open("braseiro_128.png").convert("RGB").resize((128, 128), Image.BOX)
a = np.asarray(im, dtype=np.float32) * 1.15
q = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).quantize(64, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
pal = (q.getpalette() or [])[:768]; pal += [0] * (768 - len(pal))
idx = np.asarray(q, dtype=np.uint8).flatten()

def rows(b, n=32):
    return ",\n".join("    " + ",".join(str(int(v)) for v in b[i:i + n]) for i in range(0, len(b), n))

print("// SPDX-License-Identifier: MIT\n// GERADO por tools/gen_braseiro.py a partir de braseiro.obj e braseiro_128.png - nao edite a mao.")
print("#pragma once\n#include <cstdint>\n")
print("constexpr int kBraseiroSize = 128;")
print("static const uint8_t kBraseiroPal[768] = {\n%s\n};" % rows(np.array(pal, dtype=np.uint8)))
print("static const uint8_t kBraseiroPx[%d] = {\n%s\n};" % (128 * 128, rows(idx)))
print("constexpr int kBraseiroTris = %d;   // triangulos; cada vertice: x, y, z, u, t (t = 1 - v: a imagem nao tem origem embaixo)" % len(F))
out = []
for f in F:
    for vi, ti in f:
        out += [V[vi][0], V[vi][1], V[vi][2], VT[ti][0], 1.0 - VT[ti][1]]
print("static const float kBraseiroVtx[%d] = {\n%s\n};" % (len(out), ",\n".join("    " + ",".join("%.6f" % v for v in out[i:i + 5]) for i in range(0, len(out), 5))))
