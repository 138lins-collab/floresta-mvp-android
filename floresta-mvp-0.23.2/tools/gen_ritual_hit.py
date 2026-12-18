#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Gera ritual_hit.h: hitbox por FATIAS CONVEXAS de cada modelo da sala de rituais (assets_ritual/*.obj).
# Cada modelo e cortado em fatias horizontais; de cada fatia sai o casco convexo (x,z) dos vertices que ela toca (<= 10 pontos).
# O jogo testa o circulo do jogador contra as fatias que cruzam a altura do corpo: a mesa triangular e a estatua (pescoco fino) ficam fieis.
#   python3 tools/gen_ritual_hit.py > ritual_hit.h        (requer numpy; o jogo NAO usa Python)
import numpy as np

MODELS = [("Altar", "altar_texturizado.obj", 5), ("Mesa", "mesa.obj", 4), ("Busto", "busto.obj", 7), ("Livro", "livro.obj", 1)]
MAXP = 10

def hull(pts):
    pts = sorted(set((round(float(x), 4), round(float(z), 4)) for x, z in pts))
    if len(pts) < 3: return pts
    def cross(o, a, b): return (a[0]-o[0])*(b[1]-o[1]) - (a[1]-o[1])*(b[0]-o[0])
    lo = []
    for p in pts:
        while len(lo) >= 2 and cross(lo[-2], lo[-1], p) <= 0: lo.pop()
        lo.append(p)
    up = []
    for p in reversed(pts):
        while len(up) >= 2 and cross(up[-2], up[-1], p) <= 0: up.pop()
        up.append(p)
    return lo[:-1] + up[:-1]          # anti-horario

def shrink(h):
    h = list(h)
    while len(h) > MAXP:             # tira o vertice que menos area acrescenta
        best, bi = 1e9, 0
        for i in range(len(h)):
            a, b, c = h[i-1], h[i], h[(i+1) % len(h)]
            ar = abs((b[0]-a[0])*(c[1]-a[1]) - (b[1]-a[1])*(c[0]-a[0])) * 0.5
            if ar < best: best, bi = ar, i
        h.pop(bi)
    return h

print("// SPDX-License-Identifier: MIT\n// GERADO por tools/gen_ritual_hit.py (hitbox por fatias convexas dos modelos de assets_ritual/) - nao edite a mao.\n#pragma once\n#include <cstdint>\n")
print("namespace hit {\nconstexpr int kMaxPts = %d;\nstruct Slice { float y0, y1; int n; float p[kMaxPts][2]; };   // fatia: altura (m, escala 1) e casco convexo anti-horario (x, z)\nstruct Model { int n; const Slice* s; };" % MAXP)
names = []
for name, obj, ns in MODELS:
    V = []; F = []
    for ln in open("assets_ritual/" + obj):
        p = ln.split()
        if not p: continue
        if p[0] == "v": V.append([float(x) for x in p[1:4]])
        elif p[0] == "f":
            idx = [int(t.split("/")[0]) - 1 for t in p[1:]]
            for k in range(1, len(idx) - 1): F.append((idx[0], idx[k], idx[k + 1]))
    V = np.array(V)
    y0, y1 = V[:, 1].min(), V[:, 1].max()
    edges = np.linspace(y0, y1, ns + 1)
    sl = []
    for i in range(ns):
        a, b = edges[i], edges[i+1]
        # vertices da fatia + os que a cruzam (ate a fatia seguinte/anterior): ve o casco do que existe naquela faixa
        P = []
        for f in F:   # recorta cada triangulo pela faixa [a, b]: vertices dentro + cruzamentos das arestas com os planos y=a e y=b
            q = [V[i] for i in f]
            for v in q:
                if a - 1e-4 <= v[1] <= b + 1e-4: P.append((v[0], v[2]))
            for i in range(3):
                u, w = q[i], q[(i + 1) % 3]
                for yy in (a, b):
                    if (u[1] - yy) * (w[1] - yy) < 0:
                        t = (yy - u[1]) / (w[1] - u[1]); P.append((u[0] + t * (w[0] - u[0]), u[2] + t * (w[2] - u[2])))
        P = np.array(P) if P else np.zeros((0, 2))
        if len(P) < 3: continue
        h = shrink(hull(P))
        if len(h) < 3: continue
        sl.append((float(a), float(b), h))
    print("static const Slice k%sS[%d] = {" % (name, len(sl)))
    for a, b, h in sl:
        pts = ",".join("{%.3ff,%.3ff}" % (x, z) for x, z in h)
        print("    {%.3ff, %.3ff, %d, {%s}}," % (a, b, len(h), pts))
    print("};")
    names.append((name, len(sl)))
print("static const Model kModels[4] = {" + ", ".join("{%d, k%sS}" % (n, nm) for nm, n in names) + "};")
print("}  // namespace hit")
