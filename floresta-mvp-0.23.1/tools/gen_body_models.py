#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Gera body_models.h a partir de models/masculino.obj + .png e models/feminino.obj + .png
# (so e preciso se os modelos mudarem; o jogo NAO usa Python).
#   python3 tools/gen_body_models.py > body_models.h        (requer Pillow + numpy)
# Cada modelo vira: 220 triangulos (normal da face + 3 x [x y z u v]) e uma textura indexada de 128x128 (paleta
# exata, sem perda: os PNGs tem 11 cores). O v do UV e invertido aqui (OBJ: v=0 embaixo; a textura do jogo: linha 0 = topo).
import os
import sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
MODELS = os.path.join(HERE, "..", "models")


def load_obj(path):
    v, vt, tris = [], [], []
    for line in open(path):
        t = line.split()
        if not t:
            continue
        if t[0] == "v":
            v.append([float(x) for x in t[1:4]])
        elif t[0] == "vt":
            vt.append([float(x) for x in t[1:3]])
        elif t[0] == "f":
            if len(t) != 4:
                sys.exit("%s: so triangulos (face com %d vertices)" % (path, len(t) - 1))
            tris.append([tuple(int(i) - 1 for i in q.split("/")[:2]) for q in t[1:]])
    return np.array(v), np.array(vt), tris


def geometry(path):
    v, vt, tris = load_obj(path)
    # sentido das faces: o volume com sinal tem de ser > 0 (anti-horario visto de fora, como o GL espera)
    vol = sum(np.dot(v[a], np.cross(v[b], v[c])) / 6.0 for ((a, _), (b, _), (c, _)) in tris)
    flip = vol < 0
    rows = []
    for tri in tris:
        if flip:
            tri = [tri[0], tri[2], tri[1]]
        p = [v[i] for i, _ in tri]
        n = np.cross(p[1] - p[0], p[2] - p[0])
        ln = np.linalg.norm(n)
        n = n / ln if ln > 1e-12 else np.array([0.0, 1.0, 0.0])
        row = list(n)
        for (i, j), q in zip(tri, p):
            row += list(q) + [vt[j][0], 1.0 - vt[j][1]]
        rows.append(row)
    return np.array(rows), v, flip


def texture(path):
    img = np.asarray(Image.open(path).convert("RGB"))
    h, w, _ = img.shape
    if w % 16 or h % 16 or not 16 <= w <= 256 or not 16 <= h <= 256:
        sys.exit("%s: tamanho %dx%d invalido (multiplos de 16, 16..256)" % (path, w, h))
    flat = img.reshape(-1, 3)
    cols, idx = np.unique(flat, axis=0, return_inverse=True)
    if len(cols) > 16:
        sys.exit("%s: %d cores (maximo 16 para paleta de 4 bits)" % (path, len(cols)))
    pal = np.zeros((256, 3), np.uint8)
    pal[: len(cols)] = cols
    return (w, h), pal.flatten(), idx.reshape(-1).astype(np.uint8)


def rows(vals, per, fmt):
    return ",\n".join("    " + ",".join(fmt(x) for x in vals[i:i + per]) for i in range(0, len(vals), per))


def emit(name, tag, obj, png):
    g, v, flip = geometry(os.path.join(MODELS, obj))
    size, pal, idx = texture(os.path.join(MODELS, png))
    sys.stderr.write("%s: %d triangulos, altura %.3f, meia-largura %.3f, meia-profundidade %.3f, faces %s, %d cores\n" % (
        obj, len(g), v[:, 1].max() - v[:, 1].min(), np.abs(v[:, 0]).max(), np.abs(v[:, 2]).max(),
        "invertidas" if flip else "ok", len(set(map(tuple, pal.reshape(-1, 3)[: idx.max() + 1])))))
    print("// %s: %s (%d triangulos). Por triangulo: nx ny nz + 3 x (x y z u v)." % (name, obj, len(g)))
    print("static const float k%sGeo[%d] = {\n%s\n};" % (tag, g.size, rows(g.flatten(), 18, lambda x: ("%.5g" % x))))
    print("constexpr int k%sSize = %d, k%sTexH = %d;   // textura %s (largura x altura; v0.20.1: 128x256, a metade de baixo guarda a nuca): indices + paleta de 768 bytes" % (tag, size[0], tag, size[1], png))
    print("static const uint8_t k%sPal[768] = {\n%s\n};" % (tag, rows(pal, 32, lambda x: str(int(x)))))
    print("static const uint8_t k%sPx[%d] = {\n%s\n};\n" % (tag, idx.size, rows(idx, 32, lambda x: str(int(x)))))
    return v


print("// SPDX-License-Identifier: MIT")
print("// GERADO por tools/gen_body_models.py a partir de models/*.obj e models/*.png - nao edite a mao.")
print("// Modelos-padrao do corpo (masculino e feminino): as outras racas so mudam altura e grossura (character.h).")
print("#pragma once\n#include <cstdint>\n")
print("constexpr int kBodyTris = 220;")
vm = emit("Masculino", "Male", "masculino.obj", "masculino.png")
vf = emit("Feminino", "Female", "feminino.obj", "feminino.png")
