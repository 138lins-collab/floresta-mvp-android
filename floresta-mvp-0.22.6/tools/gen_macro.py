#!/usr/bin/env python3
"""v0.22.3 - gera macro_data.h (mundo macro pre-gerado) a partir dos mapas 4096x2048 equirretangulares.

Uso: python3 tools/gen_macro.py DIR_DOS_PNG [saida=macro_data.h] [preview_dir]
DIR_DOS_PNG contem os 11 mapas (nomes de upload: veja MAPS). Grade macro 1024x512 (3389 km de largura -> ~3,3 km por celula).
Camadas (por celula):  H (int16, 0,25 m)  |  bioma(4b) rio(2b) vulcao(1b)  |  arvore(4b) arbusto(4b)  |  grama(4b) rugosidade(4b)  |  reino(8b)
Fixos, gerados aqui por algoritmo: cavernas, cidades, reinos (so nomes). Tudo determinístico (semente fixa).
"""
import sys, os, base64, random
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

SRC = sys.argv[1]
OUT = sys.argv[2] if len(sys.argv) > 2 else 'macro_data.h'
PREV = sys.argv[3] if len(sys.argv) > 3 else None
MAPS = dict(volc='b038e6c5', bio='61a10192', cur='b5ed4241', dbg='0a738b32', elev='ceafe319', flo='06423ec7',
            plate='d0cf861e', flow='8c3cb774', riv='11c6f27c', slope='34b60323', veg='c1279078')
GW, GH = 1024, 512
WORLD_W = 3389000.0
CELL = WORLD_W / GW
rng = random.Random(220300)

def ld(k):
    p = os.path.join(SRC, MAPS[k] + '-image.png')
    return np.array(Image.open(p).convert('RGB'))

def block(a, f=4):  # media por blocos f x f
    h, w = a.shape[:2]
    return a.reshape(h // f, f, w // f, f, *a.shape[2:]).mean(axis=(1, 3))

# ---------------------------------------------------------------- terra / mar
plate = ld('plate')[..., 0] > 50
lf = block(plate.astype(np.float32))
land = lf >= 0.5

# ---------------------------------------------------------------- elevacao: inverte a rampa hipsometrica (terra) e usa o brilho do azul (mar)
elev = ld('elev').astype(np.float32)
ramp = np.array([(104, 184, 88), (152, 216, 136), (216, 232, 168), (248, 248, 200), (250, 220, 165), (232, 184, 120),
                 (200, 136, 72), (168, 88, 24), (120, 40, 8), (88, 8, 8), (110, 92, 100), (232, 232, 232)], np.float32)
tk = np.array([0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.88, 0.94, 1.0], np.float32)
px = elev[plate]
best = np.full(len(px), 1e18, np.float32); tval = np.zeros(len(px), np.float32)
for i in range(len(ramp) - 1):
    a, b = ramp[i], ramp[i + 1]; d = b - a
    s = np.clip(((px - a) @ d) / float(d @ d), 0, 1)
    q = a + s[:, None] * d
    dist = ((px - q) ** 2).sum(1)
    m = dist < best
    best[m] = dist[m]; tval[m] = tk[i] + s[m] * (tk[i + 1] - tk[i])
T = np.zeros(plate.shape, np.float32); T[plate] = tval
tc = block(T) / np.maximum(lf, 1e-3)          # media apenas sobre pixels de terra
tc = np.where(land, tc, 0)
# mar: profundidade pelo brilho (escuro = fundo)
lum = elev.mean(2)
oc = ~plate
olum = np.where(oc, lum, np.nan)
omin, omax = np.nanpercentile(olum, 2), np.nanpercentile(olum, 98)
depth_px = np.clip((omax - lum) / (omax - omin), 0, 1)
od = block(np.where(oc, depth_px, 0)) / np.maximum(1 - lf, 1e-3)
od = np.where(land, 0, od)

Hland = 3.0 + 470.0 * tc ** 1.55
Hsea = -(5.0 + 230.0 * od ** 1.3)
H = np.where(land, Hland, Hsea).astype(np.float32)
# celulas de costa (fracao de terra intermediaria): mistura, mantendo o sinal pelo limiar 0,5
Hmix = lf * Hland + (1 - lf) * Hsea
coast = (lf > 0.05) & (lf < 0.95)
H = np.where(coast, np.where(land, np.maximum(Hmix, 1.5), np.minimum(Hmix, -2.0)), H)
# suaviza um pouco (so o relevo, sem cruzar o sinal da costa)
Hs = ndi.gaussian_filter(H, 0.7, mode=('nearest', 'wrap'))
H = np.where(land, np.maximum(Hs, 1.0), np.minimum(Hs, -1.0)).astype(np.float32)

# ---------------------------------------------------------------- bioma
bio = ld('bio')
BIOCOL = {(255, 255, 255): 0, (236, 236, 236): 1, (135, 222, 205): 2, (44, 160, 90): 3, (0, 85, 0): 4, (113, 200, 55): 5,
          (68, 120, 33): 7, (205, 222, 135): 9, (255, 221, 85): 10, (212, 170, 0): 11, (200, 113, 55): 12, (198, 175, 233): 13,
          (255, 246, 213): 14}
cols = np.array(list(BIOCOL.keys()), np.int32); ids = np.array(list(BIOCOL.values()), np.uint8)
flat = bio.reshape(-1, 3).astype(np.int32)
code = (flat[:, 0] << 16) | (flat[:, 1] << 8) | flat[:, 2]
ccode = (cols[:, 0] << 16) | (cols[:, 1] << 8) | cols[:, 2]
lut = {int(c): int(i) for c, i in zip(ccode, ids)}
bid = np.array([lut.get(int(c), 0) for c in np.unique(code)], np.uint8)
uc = np.unique(code)
idx = np.searchsorted(uc, code)
bfull = bid[idx].reshape(bio.shape[:2])
# moda por bloco 4x4 (so entre pixels de terra do mapa de bioma)
b4 = bfull.reshape(GH, 4, GW, 4).transpose(0, 2, 1, 3).reshape(GH, GW, 16)
cnt = np.zeros((GH, GW, 16), np.int16)
for k in range(16):
    cnt[..., k] = (b4 == k).sum(2)
cnt[..., 0] = 0
biome = cnt.argmax(2).astype(np.uint8)
biome[cnt.max(2) == 0] = 0
# celulas de terra sem bioma: vizinho mais proximo valido
need = land & (biome == 0)
if need.any():
    iy, ix = ndi.distance_transform_edt(~(land & (biome > 0)), return_distances=False, return_indices=True)
    biome = np.where(need, biome[iy, ix], biome)
biome = np.where(land, biome, 0).astype(np.uint8)
lat = 90.0 - 180.0 * (np.arange(GH) + 0.5) / GH
LAT = np.repeat(lat[:, None], GW, 1)
biome = np.where((biome == 7) & (np.abs(LAT) < 11), 8, biome).astype(np.uint8)   # floresta tropical sazonal perto do equador -> chuvosa

# ---------------------------------------------------------------- rios, vulcao
riv = (ld('riv')[..., 0] > 200).astype(np.float32)
rc = block(riv) * 16
river = np.select([rc >= 6, rc >= 3, rc >= 1], [3, 2, 1], 0).astype(np.uint8) * land
v = ld('volc').max(2) >= 200
volc = (block(v.astype(np.float32)) > 0).astype(np.uint8) * land

# pantano: terra baixa de floresta/savana com muito rio
wet = land & (river >= 2) & (tc < 0.12) & np.isin(biome, [3, 4, 5, 7, 8, 10, 9])
biome = np.where(wet, 15, biome).astype(np.uint8)

# ---------------------------------------------------------------- vegetacao (verde = grama, vermelho = arbusto, azul = arvore)
veg = ld('veg').astype(np.float32) / 255.0
vm = block(veg)
Gf, Sf, Tf = vm[..., 1], vm[..., 0], vm[..., 2]
def q4(x): return np.clip(np.round(x * 15), 0, 15).astype(np.uint8)
vT, vS, vG = q4(Tf) * land, q4(Sf) * land, q4(Gf) * land
# rugosidade: mapa de inclinacao (luminosidade) + altitude
sl = ld('slope').astype(np.float32).mean(2)
sl = np.where(plate, sl, np.nan)
lo, hi = np.nanpercentile(sl, 5), np.nanpercentile(sl, 99)
slc = np.nan_to_num(block(np.clip((np.nan_to_num(sl, nan=lo) - lo) / (hi - lo), 0, 1))) / np.maximum(lf, 1e-3)
rug = np.clip(0.25 * slc + 0.9 * np.clip((tc - 0.25) / 0.6, 0, 1), 0, 1)
vR = q4(rug) * land

# ---------------------------------------------------------------- cidades, cavernas, reinos (algoritmos; posicoes FIXAS)
def hs(i):  # altura macro (m) para checar o local
    return H[i[1] % GH, i[0] % GW]

coastal = ndi.binary_dilation(~land, iterations=2) & land
cand_city = land & np.isin(biome, [3, 4, 5, 7, 8, 9, 10, 11, 12, 15]) & (tc < 0.5)
score = 1.0 + 0.6 * (river > 0) + 0.5 * coastal + 0.4 * np.isin(biome, [5, 9, 10]) - 0.8 * (tc > 0.3)
cells = np.argwhere(cand_city)
order = sorted(range(len(cells)), key=lambda i: -(score[tuple(cells[i])] + rng.random() * 1.4))
cities = []
MIN_CITY = 34   # celulas (~112 km)
def far_enough(pts, y, x, mind):
    for (py, px_) in pts:
        dx = abs(px_ - x); dx = min(dx, GW - dx)
        if (dx * np.cos(np.radians(lat[y]))) ** 2 + (py - y) ** 2 < mind * mind: return False
    return True
cpts = []
for i in order:
    y, x = cells[i]
    if far_enough(cpts, y, x, MIN_CITY):
        cpts.append((y, x))
    if len(cpts) >= 72: break

SYL_A = ['Al', 'Bre', 'Cor', 'Dor', 'El', 'Fen', 'Gal', 'Hol', 'Is', 'Jar', 'Kar', 'Lor', 'Mar', 'Nor', 'Or', 'Pel', 'Quen', 'Ros', 'Sar', 'Tor', 'Ul', 'Val', 'Wen', 'Yar', 'Zan', 'Bran', 'Cael', 'Dun', 'Eld', 'Thal']
SYL_B = ['a', 'e', 'i', 'o', 'u', 'ae', 'io', 'ar', 'en', 'or', 'an', 'el']
SYL_C = ['dor', 'wick', 'mere', 'gard', 'holm', 'vale', 'haven', 'ford', 'stein', 'moor', 'th', 'ia', 'ara', 'on', 'is', 'burg', 'mont', 'lan']
used = set()
def name(kind=0):
    while True:
        s = rng.choice(SYL_A) + rng.choice(SYL_B) * (rng.random() < 0.5) + rng.choice(SYL_C)
        if kind == 1: s = rng.choice(SYL_A) + rng.choice(['ia', 'land', 'mark', 'oria', 'heim', 'ara', 'ven', 'dria'])
        s = s[0].upper() + s[1:]
        if s not in used and len(s) <= 14:
            used.add(s); return s

# reinos: capitais por amostragem do ponto mais distante entre as cidades; celula -> capital mais proxima no mesmo continente
lab, nl = ndi.label(land)
KN = 10
caps = [max(range(len(cpts)), key=lambda i: 0)]
def dist2(a, b):
    dx = abs(a[1] - b[1]); dx = min(dx, GW - dx)
    return (dx * np.cos(np.radians(lat[a[0]]))) ** 2 + (a[0] - b[0]) ** 2
caps = [0]
while len(caps) < min(KN, len(cpts)):
    j = max((i for i in range(len(cpts)) if i not in caps), key=lambda i: min(dist2(cpts[i], cpts[c]) for c in caps))
    caps.append(j)
yy, xx = np.mgrid[0:GH, 0:GW]
kid = np.zeros((GH, GW), np.uint8)
dmin = np.full((GH, GW), 1e18)
cl = np.array([lab[cpts[c]] for c in caps])
for k, c in enumerate(caps):
    cy, cx = cpts[c]
    dx = np.abs(xx - cx); dx = np.minimum(dx, GW - dx)
    d = (dx * np.cos(np.radians(lat))[:, None]) ** 2 + (yy - cy) ** 2
    d = d + np.where(lab == cl[k], 0, 1e7)        # outro continente: so se nao houver capital no continente
    m = d < dmin
    kid = np.where(m, k + 1, kid); dmin = np.where(m, d, dmin)
kid = np.where(land, kid, 0).astype(np.uint8)
kname = [name(1) for _ in caps]
cname = []
for i, (y, x) in enumerate(cpts):
    cname.append(name())
ckingdom = [int(kid[y, x]) for (y, x) in cpts]

# cavernas: colinas/relevo moderado, longe do gelo e do deserto quente
cand_cave = land & np.isin(biome, [3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 15]) & (tc > 0.06) & (tc < 0.8)
ccells = np.argwhere(cand_cave)
corder = sorted(range(len(ccells)), key=lambda i: -(0.6 * rug[tuple(ccells[i])] + rng.random()))
vpts = []
for i in corder:
    y, x = ccells[i]
    if far_enough(vpts, y, x, 13) and far_enough(cpts, y, x, 5):
        # vizinhanca 3x3 toda em terra (a caverna cabe na janela de 400 m, mas a costa fica longe)
        if land[max(y - 1, 0):y + 2, [(x - 1) % GW, x, (x + 1) % GW]].all():
            vpts.append((y, x))
    if len(vpts) >= 240: break

def jitter(y, x, amp):
    return ((x + 0.5 + (rng.random() - 0.5) * amp) * CELL, (y + 0.5 + (rng.random() - 0.5) * amp) * CELL)
caves = []
for (y, x) in vpts:
    cx, cz = jitter(y, x, 0.8)
    caves.append((int(cx // 2) * 2, int(cz // 2) * 2, rng.randrange(1, 2 ** 31 - 1)))
cities_out = []
for (y, x), nm, kg in zip(cpts, cname, ckingdom):
    cx, cz = jitter(y, x, 0.6)
    cities_out.append((int(cx // 2) * 2, int(cz // 2) * 2, nm, kg))

# caverna de largada: perto do centro do maior bloco de floresta temperada folhosa/mista (bioma 5), relevo baixo
def start_score(c):
    x, z = c[0] / CELL, c[1] / CELL
    xi, yi = int(x) % GW, int(z)
    if biome[yi, xi] != 5 or tc[yi, xi] > 0.4: return -1
    win = biome[max(yi - 6, 0):yi + 7, [(xi + d) % GW for d in range(-6, 7)]]
    return (win == 5).mean() - 0.5 * rug[yi, xi]
caves.sort(key=lambda c: -start_score(c))
start_cave = 0   # a primeira da lista passa a ser a largada

# ---------------------------------------------------------------- compacta (PackBits) e escreve
def packbits(b):
    b = bytes(b); out = bytearray(); i = 0; n = len(b)
    while i < n:
        j = i
        while j + 1 < n and b[j + 1] == b[i] and j - i < 127: j += 1
        run = j - i + 1
        if run >= 3:
            out.append(257 - run); out.append(b[i]); i += run
        else:
            k = i
            while k < n and k - i < 128 and not (k + 2 < n and b[k] == b[k + 1] == b[k + 2]): k += 1
            if k == i: k = i + 1
            out.append(k - i - 1); out.extend(b[i:k]); i = k
    return bytes(out)

Hq = np.clip(np.round(H * 4), -32768, 32767).astype(np.int16)
Hu = Hq.view(np.uint16)
dx = np.diff(np.concatenate([np.zeros((GH, 1), np.int32), Hq.astype(np.int32)], 1), axis=1)
dl = (dx & 0xFF).astype(np.uint8); dh = ((dx >> 8) & 0xFF).astype(np.uint8)
packA = (biome | (river << 4) | (volc << 6)).astype(np.uint8)
packB = ((vT << 4) | vS).astype(np.uint8)
packC = ((vG << 4) | vR).astype(np.uint8)
planes = [dl, dh, packA, packB, packC, kid]
blob = b''.join(packbits(p.tobytes()) + b'' for p in planes)
sizes = [len(packbits(p.tobytes())) for p in planes]
print('planos comprimidos (bytes):', sizes, 'total', sum(sizes))

def cstr(s): return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
with open(OUT, 'w') as f:
    f.write('// GERADO por tools/gen_macro.py (v0.22.3) - nao edite. Mundo macro pre-gerado: %d x %d celulas, %.0f km de largura.\n' % (GW, GH, WORLD_W / 1000))
    f.write('#pragma once\n#include <cstdint>\nnamespace macrodata {\n')
    f.write('constexpr int kW = %d, kH = %d;\nconstexpr double kWorldW = %.1f;\n' % (GW, GH, WORLD_W))
    f.write('constexpr uint32_t kPlaneSize[6] = {%s};\n' % ','.join(str(s) for s in sizes))
    b64 = base64.b64encode(blob).decode()
    f.write('constexpr unsigned kBlobLen = %d;\nstatic const char kB64[] =\n' % len(blob))
    for i in range(0, len(b64), 120):
        f.write('"%s"\n' % b64[i:i + 120])
    f.write(';\n')
    f.write('struct Cave { int x, z; uint32_t seed; };\nstruct City { int x, z; const char* name; int kingdom; };\n')
    f.write('constexpr int kCaves = %d;\nstatic const Cave kCave[] = {\n' % len(caves))
    for c in caves: f.write('{%d,%d,%du},\n' % c)
    f.write('};\nconstexpr int kCities = %d;\nstatic const City kCity[] = {\n' % len(cities_out))
    for c in cities_out: f.write('{%d,%d,%s,%d},\n' % (c[0], c[1], cstr(c[2]), c[3]))
    f.write('};\nconstexpr int kKingdoms = %d;\nstatic const char* const kKingdom[] = {"", %s};\n' % (len(caps), ','.join(cstr(n) for n in kname)))
    f.write('}\n')
print('cavernas', len(caves), 'cidades', len(cities_out), 'reinos', len(caps), 'largada', caves[0])
print('bioma (celulas):', {int(k): int(v) for k, v in zip(*np.unique(biome[land], return_counts=True))})

if PREV:
    os.makedirs(PREV, exist_ok=True)
    pal = {0: (29, 78, 216), 1: (224, 242, 254), 2: (203, 213, 225), 3: (45, 90, 76), 4: (46, 111, 64), 5: (85, 166, 48), 7: (124, 181, 24),
           8: (19, 138, 54), 9: (197, 216, 109), 10: (227, 210, 111), 11: (158, 157, 88), 12: (217, 180, 111), 13: (194, 178, 128),
           14: (237, 201, 103), 15: (64, 145, 140)}
    img = np.zeros((GH, GW, 3), np.uint8)
    for k, c in pal.items(): img[biome == k] = c
    sea = ~land
    img[sea] = (np.array([29, 78, 216]) * (1 - 0.7 * np.clip(-H[sea] / 235, 0, 1))[:, None] + np.array([15, 23, 42]) * (0.7 * np.clip(-H[sea] / 235, 0, 1))[:, None]).astype(np.uint8)
    for c in cities_out: img[int(c[1] / CELL), int(c[0] / CELL)] = (255, 0, 0)
    for c in caves: img[int(c[1] / CELL), int(c[0] / CELL)] = (255, 255, 255)
    Image.fromarray(img).save(os.path.join(PREV, 'macro_biomes.png'))
    h8 = np.clip((H + 240) / 720, 0, 1)
    Image.fromarray((h8 * 255).astype(np.uint8)).save(os.path.join(PREV, 'macro_height.png'))
    Image.fromarray(((kid.astype(int) * 25) % 256).astype(np.uint8)).save(os.path.join(PREV, 'macro_kingdoms.png'))
