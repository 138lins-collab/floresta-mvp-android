#!/usr/bin/env python3
"""v0.22.6 - gera wind_data.h (campo de vento 2D, grade 128x64, 2 x int8 = u (leste), v (sul/+Z), em m/s*8) a partir do
'mapa dos ventos' (linhas de corrente estilo cometa: cabeca clara, cauda que some). Direcao = da cauda para a cabeca; modulo ~ comprimento do rastro.
Uso: python3 tools/gen_wind.py ventos_com_linhas.png [saida=wind_data.h]"""
import sys, base64
import numpy as np
from PIL import Image
from skimage.measure import label, regionprops
src = sys.argv[1]; out = sys.argv[2] if len(sys.argv) > 2 else 'wind_data.h'
im = np.array(Image.open(src).convert('RGB')).astype(np.float32)
H, W = im.shape[:2]
mn = im.min(2); mx = im.max(2)
mask = (mn > 150) & ((mx - mn) < 70)           # branco/cinza claro (rastros)
lab = label(mask, connectivity=2)
GW, GH = 128, 64
sx = np.zeros((GH, GW), np.float64); sy = np.zeros((GH, GW), np.float64); sw = np.zeros((GH, GW), np.float64)
lens = []
for r in regionprops(lab):
    if r.area < 6 or r.area > 400: continue
    ys, xs = r.coords[:, 0].astype(np.float64), r.coords[:, 1].astype(np.float64)
    inten = mn[r.coords[:, 0], r.coords[:, 1]].astype(np.float64)
    cx, cy = xs.mean(), ys.mean()
    c = np.cov(np.vstack([xs - cx, ys - cy]))
    ev, evec = np.linalg.eigh(c)
    if ev[1] < 1.5 * max(ev[0], 0.3): continue      # nao e alongado
    d = evec[:, 1]
    proj = (xs - cx) * d[0] + (ys - cy) * d[1]
    # cabeca = lado mais brilhante
    head = (proj * (inten - inten.mean())).sum()
    if head < 0: d = -d
    L = np.sqrt(ev[1]) * 3.46
    lens.append(L)
    gx = min(GW - 1, int(cx / W * GW)); gy = min(GH - 1, int(cy / H * GH))
    sx[gy, gx] += d[0] * L; sy[gy, gx] += d[1] * L; sw[gy, gx] += 1
print('rastros', len(lens), 'comprimento medio', np.mean(lens))
# suaviza/preenche: media ponderada em janela crescente (x periodico)
def blur(a, k):
    out = np.zeros_like(a)
    for dy in range(-k, k + 1):
        for dx in range(-k, k + 1):
            out += np.roll(np.roll(a, dy, 0), dx, 1) * (1.0 if abs(dy) + abs(dx) <= k + 1 else 0.0)
    return out
U = np.zeros((GH, GW)); V = np.zeros((GH, GW)); Wt = np.zeros((GH, GW))
for k in (1, 2, 4, 8):
    bu, bv, bw = blur(sx, k), blur(sy, k), blur(sw, k)
    m = (Wt <= 0) & (bw >= 2)
    U[m] = bu[m] / bw[m]; V[m] = bv[m] / bw[m]; Wt[m] = bw[m]
# normaliza modulo: media da velocidade ~5 m/s, limite 14
sp = np.hypot(U, V); mean = sp[sp > 0].mean() if (sp > 0).any() else 1
scale = 5.0 / mean
U *= scale; V *= scale
sp = np.hypot(U, V); f = np.minimum(1.0, 14.0 / np.maximum(sp, 1e-6)); U *= f; V *= f
print('vel media', np.hypot(U, V).mean(), 'celulas vazias', (Wt <= 0).sum())
q = lambda a: np.clip(np.round(a * 8), -127, 127).astype(np.int8)
b = np.stack([q(U), q(V)], -1).astype(np.int8).tobytes()
b64 = base64.b64encode(b).decode()
with open(out, 'w') as fh:
    fh.write('// Gerado por tools/gen_wind.py (nao editar): vento (u,v) em m/s*8 (int8), grade %dx%d sobre o mapa-mundi; u = leste, v = +Z.\n#pragma once\n' % (GW, GH))
    fh.write('constexpr int kWindW = %d, kWindH = %d;\nstatic const char* const kWindB64 =\n' % (GW, GH))
    for i in range(0, len(b64), 120): fh.write('"%s"\n' % b64[i:i + 120])
    fh.write(';\n')
# previa
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
fig = plt.figure(figsize=(12, 6)); plt.imshow(np.hypot(U, V), cmap='viridis'); plt.quiver(np.arange(0, GW, 2), np.arange(0, GH, 2), U[::2, ::2], V[::2, ::2], color='w', scale=150)
plt.savefig('/tmp/wind_prev.png', dpi=70)
