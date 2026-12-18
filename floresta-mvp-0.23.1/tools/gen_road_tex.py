#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Gera road_tex.h (piso das estradas: pedra e terra) a partir de caminho_pedras.png e caminho_terra.png.
# So e preciso se a arte mudar; o jogo NAO usa Python.
#   python3 tools/gen_road_tex.py > road_tex.h        (requer Pillow + numpy; PNGs na pasta atual)
# Cada textura: reduz (BOX) -> costura as bordas (tileavel) -> clareia (a luz do jogo escurece; os PNGs ja sao escuros)
# -> 8 bits (paleta de 256 cores), formato do tex_core.h.
import numpy as np
from PIL import Image

SIZE = 128
TARGET_MEAN = 0.50   # luminancia media alvo (0..1) antes da iluminacao do jogo

def load(name, size):
    return np.asarray(Image.open(name).convert("RGB").resize((size, size), Image.BOX), dtype=np.float32)

def seam(a, band):
    n = a.shape[0]
    d = np.minimum(np.arange(n), n - 1 - np.arange(n)) / (band * n)
    w = np.clip(d, 0, 1); w = w * w * (3 - 2 * w)
    m = (w[:, None] * w[None, :])[..., None]
    return a * m + np.roll(a, (n // 2, n // 2), axis=(0, 1)) * (1 - m)

def brighten(a, target=TARGET_MEAN):
    lum = (0.30 * a[..., 0] + 0.59 * a[..., 1] + 0.11 * a[..., 2]) / 255.0
    g = target / max(float(lum.mean()), 1e-3)
    out = a * g
    top = np.percentile(out.max(axis=2), 99.7)
    if top > 255: out = out * (255.0 / top)
    return np.clip(out, 0, 255)

def quant(a, colors=256):
    q = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).quantize(colors, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = (q.getpalette() or [])[:768]; pal += [0] * (768 - len(pal))
    return np.array(pal, dtype=np.uint8), np.asarray(q, dtype=np.uint8).flatten()

def rows(b, n=32):
    return ",\n".join("    " + ",".join(str(int(v)) for v in b[i:i + n]) for i in range(0, len(b), n))

def emit(tag, size, pal, idx):
    print("constexpr int k%sSize = %d;" % (tag, size))
    print("static const uint8_t k%sPal[768] = {\n%s\n};" % (tag, rows(pal)))
    print("static const uint8_t k%sPx[%d] = {\n%s\n};\n" % (tag, size * size, rows(idx)))

print("// SPDX-License-Identifier: MIT\n// GERADO por tools/gen_road_tex.py a partir de caminho_pedras.png e caminho_terra.png - nao edite a mao.")
print("#pragma once\n#include <cstdint>\n")
emit("RoadStone", SIZE, *quant(brighten(seam(load("caminho_pedras.png", SIZE), 0.18), 0.32)))
emit("RoadDirt", SIZE, *quant(brighten(seam(load("caminho_terra.png", SIZE), 0.18), 0.22)))
