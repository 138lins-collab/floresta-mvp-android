#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Gera world_tex.h (grama, neve, madeira, arbustos e copas de Foliage Cards) a partir dos PNGs. So e preciso se a arte mudar; o jogo NAO usa Python.
#   python3 tools/gen_textures.py > world_tex.h        (requer Pillow + numpy; PNGs na pasta atual)
# Cada textura: reduz (BOX) -> costura as bordas (tileavel) -> 8 bits (paleta de 256 cores), formato do tex_core.h.
# A GRAMA e guardada como "detalhe" (cor / cor media), porque o chao mistura grama, rocha e neve pela cor de
# vertice; o jogo multiplica pelo kGrassMean e a grama fica com a cor do PNG sem tingir rocha nem neve de verde.
import numpy as np
from PIL import Image

def load(name, size):
    return np.asarray(Image.open(name).convert("RGB").resize((size, size), Image.BOX), dtype=np.float32)

def seam(a, band):
    """Torna tileavel: perto das bordas mistura com a imagem deslocada meio tile (ali ela e continua). band = fracao do lado."""
    n = a.shape[0]
    d = np.minimum(np.arange(n), n - 1 - np.arange(n)) / (band * n)       # 0 na borda -> 1 a 'band' do lado
    w = np.clip(d, 0, 1); w = w * w * (3 - 2 * w)
    m = (w[:, None] * w[None, :])[..., None]
    return a * m + np.roll(a, (n // 2, n // 2), axis=(0, 1)) * (1 - m)

def quant(a, colors=256):
    """colors = 16 -> paleta de 4 bits: o jogo (tex_core.h) guarda esses indices 2 por byte. 256 = 8 bits."""
    q = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).quantize(colors, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = (q.getpalette() or [])[:768]; pal += [0] * (768 - len(pal))
    return np.array(pal, dtype=np.uint8), np.asarray(q, dtype=np.uint8).flatten()

def rows(b, n=32):
    return ",\n".join("    " + ",".join(str(int(v)) for v in b[i:i + n]) for i in range(0, len(b), n))

def emit(tag, size, pal, idx):
    print("constexpr int k%sSize = %d;" % (tag, size))
    print("static const uint8_t k%sPal[768] = {\n%s\n};" % (tag, rows(pal)))
    print("static const uint8_t k%sPx[%d] = {\n%s\n};\n" % (tag, size * size, rows(idx)))

print("// SPDX-License-Identifier: MIT\n// GERADO por tools/gen_textures.py a partir de grama.png, gramaneve.png, madeira.png, arbusto*.png, grama02.png, copa01/02.png e folhagem02.png - nao edite a mao.")
print("#pragma once\n#include <cstdint>\n")

bark = seam(load("madeira.png", 128), 0.18)
emit("Bark", 128, *quant(bark, 16))   # casca: 16 cores bastam (45 dB vs 55 dB com 256); o chao fica em 256 (33 dB com 16)

def ground_detail(png, tag, label):
    """Textura de chao como detalhe (cor / cor media): a cor media vai para o jogo como cor de vertice."""
    g = seam(load(png, 256), 0.06)
    mean = g.mean(axis=(0, 1))
    ratio = g / mean
    sc = 1.0 / np.percentile(ratio.max(axis=2), 99.5)           # realces claros ainda cabem em 255
    pal, idx = quant(np.clip(ratio * sc * 255.0, 0, 255))
    dmean = float((pal.reshape(256, 3)[idx].astype(np.float32) / 255.0).mean())
    print("// %s = detalhe (cor / media * escala). Cor de vertice = k%sMean / k%sDetailMean." % (label, tag, tag))
    print("constexpr float k%sMean[3] = {%.4ff, %.4ff, %.4ff};   // cor media do PNG (0..1)" % ((tag,) + tuple(mean / 255.0)))
    print("constexpr float k%sDetailMean = %.4ff;   // media do detalhe guardado" % (tag, dmean))
    emit(tag, 256, pal, idx)

ground_detail("grama.png", "Grass", "Grama")
ground_detail("gramaneve.png", "Snow", "Neve")

def cutout(tag, comment, rgba_img, w, h, crop=True, mask=None, seam_fix=False):
    """Sprite recortado (canal alfa do PNG) -> w x h, 8 bits, indice 255 = transparente (cutout, ver tex_core.h).
    Cor so dos pixels opacos (sem franja clara/escura nas bordas); alfa binario em 0.5 (Alpha Test)."""
    rgba = np.asarray(rgba_img.convert("RGBA"), dtype=np.float32)
    opaque = rgba[..., 3] > 127
    if mask is not None:
        opaque &= mask(opaque.shape)       # recorte extra (ex.: arredonda a copa onde o PNG foi cortado em linha reta)
    if crop:
        ys, xs = np.nonzero(opaque)
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1      # recorta o espaco vazio
        rgba, opaque = rgba[y0:y1, x0:x1], opaque[y0:y1, x0:x1]
    else:
        y0, y1, x0, x1 = 0, rgba.shape[0], 0, rgba.shape[1]
    op = opaque.astype(np.float32)
    def box(a):   # BOX por canal (o PIL so faz float em 1 canal)
        a = a if a.ndim == 3 else a[..., None]
        out = np.stack([np.asarray(Image.fromarray(np.ascontiguousarray(a[..., c])).resize((w, h), Image.BOX), dtype=np.float32)
                        for c in range(a.shape[2])], axis=-1)
        return out if out.shape[2] > 1 else out[..., 0]
    cov = box(op)
    rgb = box(rgba[..., :3] * op[..., None]) / np.maximum(cov[..., None], 1e-3)
    rgb = np.where(cov[..., None] > 0.01, rgb, rgb[cov > 0.5].mean(axis=0))
    q = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8)).quantize(255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = np.zeros(768, np.uint8); p0 = (q.getpalette() or [])[:765]; pal[:len(p0)] = p0; pal[765:] = (0, 0, 255)
    idx = np.asarray(q, dtype=np.uint8).copy(); idx[cov < 0.5] = 255
    if seam_fix:   # atlas de duas metades: fecha as colunas do meio (tronco) para nao abrir uma fresta de ceu entre as metades
        cx = w // 2
        for y in range(h):
            win = idx[y, cx - 5:cx + 5]
            if (win != 255).any():
                near = [int(v) for v in win if v != 255]
                for x in range(cx - 2, cx + 2):
                    if idx[y, x] == 255: idx[y, x] = near[len(near) // 2]
    print("// %s" % comment)
    print("constexpr float k%sAspect = %.4ff;   // largura / altura do desenho recortado" % (tag, (x1 - x0) / (y1 - y0)))
    print("constexpr int k%sW = %d, k%sH = %d;" % (tag, w, tag, h))
    print("static const uint8_t k%sPal[768] = {\n%s\n};" % (tag, rows(pal)))
    print("static const uint8_t k%sPx[%d] = {\n%s\n};\n" % (tag, w * h, rows(idx.flatten())))
    return idx, pal

# touceira de grama (grama02.png, v0.18.3): sprite recortado, cortado na caixa do desenho
cutout("GrassTuft", "Touceira de grama (grama02.png): planos cruzados, cutout.", Image.open("grama02.png"), 224, 96)

# arbustos 2D (billboards): nevado e comum
cutout("Shrub", "Arbusto nevado: sprite 2D (cutout, indice 255 = transparente).", Image.open("arbustonevado.png"), 256, 256)
cutout("Bush", "Arbusto comum (bioma temperado): sprite 2D em faixa larga (cutout).", Image.open("arbusto.png"), 256, 64)

# copas (Foliage Cards): conifera = copa01 (metade esquerda) + copa02 (metade direita) lado a lado num atlas de 192x256.
# Em cada metade o tronco fica na borda de dentro (u = 0,5 do atlas); cada "asa" do jogo vai do eixo da arvore para fora.
l, r = Image.open("copa01.png").convert("RGBA"), Image.open("copa02.png").convert("RGBA")
atlas = Image.new("RGBA", (l.width + r.width, l.height)); atlas.paste(l, (0, 0)); atlas.paste(r, (l.width, 0))
cutout("Conifer", "Copa de conifera (Foliage Card): atlas copa01|copa02, tronco no meio (u=0,5). Cutout.", atlas, 192, 256, crop=False, seam_fix=True)
def value_noise(shape, cells, seed):
    rng = np.random.RandomState(seed)
    g = rng.rand(cells[0], cells[1]).astype(np.float32)
    return np.asarray(Image.fromarray(g).resize((shape[1], shape[0]), Image.BICUBIC), dtype=np.float32).clip(0, 1)

def broad_mask(shape):
    """O PNG da folhosa foi cortado em linha reta no topo e na borda do tronco: vira uma meia-copa redonda de borda irregular."""
    h, w = shape
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    d = np.sqrt((xx / w / 0.99) ** 2 + ((yy / h - 0.43) / 0.405) ** 2)             # elipse: centro no tronco (x=0), meia altura
    n = 0.65 * value_noise(shape, (22, 16), 3) + 0.35 * value_noise(shape, (90, 70), 4)
    return d < 0.80 + 0.30 * n

# folhosa: folhagem02.png = galho folhoso que sai do tronco (borda esquerda) para a direita
cutout("Broad", "Copa de folhosa (Foliage Card): galho folhoso, tronco na borda esquerda (u=0). Cutout.", Image.open("folhagem02.png"), 192, 256, crop=False, mask=broad_mask)
