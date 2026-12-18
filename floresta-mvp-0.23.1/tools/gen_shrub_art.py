#!/usr/bin/env python3
"""Gera shrub_art.h (3 sprites de arbusto: flores roxas, arbusto outonal, samambaia) a partir de PNGs RGBA com fundo transparente.
Uso: python3 tools/gen_shrub_art.py flores.png outonal.png samambaia.png shrub_art.h
Formato igual ao de world_tex.h: indices (255 = transparente, textura "{...") + paleta de 768 bytes; lados multiplos de 16."""
import sys
import numpy as np
from PIL import Image

def conv(path, maxw=128):
    im = Image.open(path).convert('RGBA')
    a = np.array(im).astype(np.float32)
    alpha = a[..., 3] / 255.0
    ys, xs = np.where(alpha > 0.5)
    x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    a = a[y0:y1, x0:x1]
    h0, w0 = a.shape[:2]
    asp = w0 / h0
    w = maxw
    h = max(16, int(round(w / asp / 16.0)) * 16)
    pm = a.copy()
    pm[..., :3] *= pm[..., 3:4] / 255.0   # pre-multiplica: sem franja escura/clara nas bordas
    t = Image.fromarray(pm.astype(np.float32), 'RGBA') if False else None
    chans = [Image.fromarray(pm[..., c]).resize((w, h), Image.BOX) for c in range(4)]
    r = np.stack([np.array(c) for c in chans], -1).astype(np.float32)
    al = r[..., 3] / 255.0
    rgb = np.where(al[..., None] > 0.01, r[..., :3] / np.maximum(al[..., None], 0.01) * 255.0 / 255.0, 0)
    rgb = np.clip(rgb * (255.0 / 255.0), 0, 255)
    # (r[...,:3] ja esta em 0..255 pre-multiplicado por alpha/255; divide por alpha)
    mask = al > 0.5
    img = Image.fromarray(rgb.astype(np.uint8), 'RGB')
    q = img.quantize(colors=255, method=Image.MEDIANCUT, dither=Image.NONE)
    idx = np.array(q).astype(np.uint8)
    pal = np.array(q.getpalette()[:765] + [0] * (765 - len(q.getpalette()[:765])), dtype=np.uint8)
    idx[~mask] = 255
    palf = np.zeros(768, dtype=np.uint8); palf[:765] = pal; palf[765:768] = (0, 0, 255)
    return w, h, idx.flatten(), palf, w / h

def emit(f, name, w, h, idx, pal, asp):
    f.write(f"constexpr int k{name}W = {w}, k{name}H = {h};\nconstexpr float k{name}Aspect = {asp:.4f}f;\n")
    f.write(f"static const uint8_t k{name}Px[{w*h}] = {{" + ",".join(map(str, idx)) + "};\n")
    f.write(f"static const uint8_t k{name}Pal[768] = {{" + ",".join(map(str, pal)) + "};\n")

if __name__ == '__main__':
    names = ['Flower', 'Autumn', 'Fern']
    with open(sys.argv[4], 'w') as f:
        f.write("// Gerado por tools/gen_shrub_art.py (nao editar). Sprites de arbusto: flores roxas, arbusto outonal, samambaia.\n#pragma once\n#include <cstdint>\n")
        for n, p in zip(names, sys.argv[1:4]):
            w, h, idx, pal, asp = conv(p)
            emit(f, n, w, h, idx, pal, asp)
