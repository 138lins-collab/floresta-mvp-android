#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# v0.20.1: a nuca/costas da cabeca usava a MESMA area de textura que o torso e os ombros (UVs sobrepostas), entao pintar cabelo na nuca pintava as costas
# inteiras. Este script (so para o artista; o jogo NAO usa Python) amplia a textura para 128x256 e move a UV dos triangulos traseiros da cabeca para as
# linhas novas (128..): a copia 1:1 das linhas 65..114 da imagem original (linha' = linha + 63). Uso (na pasta models/ original):
#   python3 remap_head_uv.py masculino   |   python3 remap_head_uv.py feminino        (le NOME.obj/NOME.png, escreve NOME_h.obj/NOME_h.png)
import sys
import numpy as np
from PIL import Image

name = sys.argv[1]
V, VT, faces, header = [], [], [], []
lines = open(name + ".obj").read().splitlines()
for ln in lines:
    t = ln.split()
    if t and t[0] == "v": V.append([float(x) for x in t[1:4]])
    elif t and t[0] == "vt": VT.append([float(x) for x in t[1:3]])
V = np.array(V)
img = Image.open(name + ".png").convert("RGB")
W = img.size[0]
H0 = img.size[1]
out = Image.new("RGB", (W, 256), (0, 0, 0))
out.paste(img, (0, 0))
src = np.asarray(img)
dst = np.asarray(out).copy()
dst[128:128 + 50] = src[65:115]      # linhas 65..114 -> 128..177
dst[128 + 50:] = src[100:101]        # resto: cor lisa de pele
Image.fromarray(dst).save(name + "_h.png")
newvt = []
vtmap = {}
res = []
moved = 0
for ln in lines:
    t = ln.split()
    if t and t[0] == "vt": continue
    if t and t[0] == "f":
        vs = [tuple(int(i) - 1 for i in q.split("/")[:2]) for q in t[1:4]]
        ys = [V[a][1] for a, _ in vs]
        uv = [VT[b] for _, b in vs]
        rows = [(1.0 - q[1]) * H0 for q in uv]
        xs = [q[0] * W for q in uv]
        head_back = min(ys) >= 1.74 and min(xs) >= 63.5 and min(rows) >= 63.5
        out_f = ["f"]
        for (a, b) in vs:
            u, v = VT[b]
            r = (1.0 - v) * H0 + (63 if head_back else 0)
            key = (round(u, 6), round(r, 4))
            if key not in vtmap:
                vtmap[key] = len(newvt) + 1
                newvt.append((u, 1.0 - r / 256.0))
            out_f.append("%d/%d" % (a + 1, vtmap[key]))
        moved += head_back
        res.append(" ".join(out_f))
    else:
        res.append(ln)
# vt entram antes das faces
first_f = next(i for i, l in enumerate(res) if l.startswith("f "))
vtl = ["vt %.6f %.6f" % q for q in newvt]
res = res[:first_f] + vtl + res[first_f:]
open(name + "_h.obj", "w").write("\n".join(res) + "\n")
print(name, "triangulos movidos:", moved)
