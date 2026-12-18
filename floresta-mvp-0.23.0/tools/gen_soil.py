#!/usr/bin/env python3
"""v0.22.6 - gera soil_data.h (profundidade de solo 0..1, grade 256x128) a partir do mapa 'profundidade de solo' (viridis; fundo escuro = sem dado).
Uso: python3 tools/gen_soil.py profundidade_de_solo.png [saida=soil_data.h]"""
import sys, base64
import numpy as np
from PIL import Image
import matplotlib
src = sys.argv[1]; out = sys.argv[2] if len(sys.argv) > 2 else 'soil_data.h'
im = np.array(Image.open(src).convert('RGB')).astype(np.float32)
H, W = im.shape[:2]
lut = (matplotlib.colormaps['viridis'](np.linspace(0, 1, 256))[:, :3] * 255).astype(np.float32)
flat = im.reshape(-1, 3)
t = np.zeros(len(flat), np.float32); valid = np.zeros(len(flat), bool)
for i in range(0, len(flat), 1 << 18):
    c = flat[i:i + (1 << 18)]
    d = ((c[:, None, :] - lut[None]) ** 2).sum(2)
    m = d.min(1); t[i:i + (1 << 18)] = d.argmin(1) / 255.0; valid[i:i + (1 << 18)] = m < 900
t = t.reshape(H, W); valid = valid.reshape(H, W)
GW, GH = 256, 128; fx, fy = W // GW, H // GH
tt = (t * valid).reshape(GH, fy, GW, fx).sum((1, 3)); vv = valid.reshape(GH, fy, GW, fx).sum((1, 3))
g = np.where(vv > 0, tt / np.maximum(vv, 1), -1.0)
# preenche celulas sem dado com a media vizinha (dilatacao iterativa) ou 0.45
for _ in range(40):
    m = g < 0
    if not m.any(): break
    p = np.pad(g, 1, mode='edge'); s = np.zeros_like(g); c = np.zeros_like(g)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            q = p[1 + dy:1 + dy + GH, 1 + dx:1 + dx + GW]; s += np.where(q >= 0, q, 0); c += (q >= 0)
    g = np.where(m & (c > 0), s / np.maximum(c, 1), g)
g = np.where(g < 0, 0.45, g)
u8 = np.clip(g * 255 + 0.5, 0, 255).astype(np.uint8)
b64 = base64.b64encode(u8.tobytes()).decode()
with open(out, 'w') as f:
    f.write('// Gerado por tools/gen_soil.py (nao editar): profundidade de solo 0..1 (u8), grade %dx%d sobre o mapa-mundi.\n#pragma once\n' % (GW, GH))
    f.write('constexpr int kSoilW = %d, kSoilH = %d;\nstatic const char* const kSoilB64 =\n' % (GW, GH))
    for i in range(0, len(b64), 120): f.write('"%s"\n' % b64[i:i + 120])
    f.write(';\n')
print('valid frac', valid.mean(), 'grid mean', g.mean())
