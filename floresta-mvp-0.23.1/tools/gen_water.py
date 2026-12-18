#!/usr/bin/env python3
"""v0.22.6 - gera water_data.h (rios e lagos) a partir de tres mapas 4096x2048 (Rivers, rios_waterflow, waterbodies).
Uso: python3 tools/gen_water.py DIR_DOS_PNG [saida=water_data.h]
Rios: mascara fina -> esqueleto (skimage) -> grafo -> caminhos suavizados e decimados; cada vertice guarda a vazao (0..255, do mapa waterflow).
Lagos: ids por corrida (linha, x0, comprimento, id).  Tudo determinístico."""
import sys, os, base64
import numpy as np
from PIL import Image
from scipy import ndimage as ndi
from skimage.morphology import skeletonize
import matplotlib
SRC = sys.argv[1]
OUT = sys.argv[2] if len(sys.argv) > 2 else 'water_data.h'
F = dict(riv='a83480ea', flow='565b173a', wb='34623f81')
ld = lambda k: np.array(Image.open(os.path.join(SRC, F[k] + '-image.png')).convert('RGB'))
W, H = 4096, 2048
riv = ld('riv')[..., 0] > 200
flow = ld('flow')
# viridis inverso: cor -> t
lut = (matplotlib.colormaps['viridis'](np.linspace(0, 1, 256))[:, :3] * 255).astype(np.float32)
def flow_t(px):
    d = ((px[:, None, :].astype(np.float32) - lut[None]) ** 2).sum(2)
    return d.argmin(1) / 255.0
# fecha buracos pequenos antes de esqueletizar
rm = ndi.binary_closing(riv, structure=np.ones((3, 3)), iterations=1) | riv
sk = skeletonize(rm)
ys, xs = np.nonzero(sk)
print('esqueleto', len(xs), 'de', int(riv.sum()))
pix = {(int(x), int(y)) for x, y in zip(xs, ys)}
NB = [(-1, -1), (0, -1), (1, -1), (-1, 0), (1, 0), (-1, 1), (0, 1), (1, 1)]
def nbrs(p):
    return [(p[0] + dx, p[1] + dy) for dx, dy in NB if (p[0] + dx, p[1] + dy) in pix]
deg = {p: len(nbrs(p)) for p in pix}
# em 8-conectividade, pixels em "L" dao grau 3 falso: aceita-se (caminhos curtos entre nos)
visited_edges = set()
paths = []
def key(a, b): return (a, b) if a < b else (b, a)
nodes = [p for p in pix if deg[p] != 2]
starts = nodes if nodes else [next(iter(pix))]
for s in starts:
    for n in nbrs(s):
        if key(s, n) in visited_edges: continue
        path = [s]; prev = s; cur = n
        visited_edges.add(key(s, n))
        while True:
            path.append(cur)
            if deg[cur] != 2 and cur != s: break
            nx = [q for q in nbrs(cur) if q != prev and key(cur, q) not in visited_edges]
            if not nx: break
            # prefere vizinho 4-conectado (evita atalhos diagonais)
            nx.sort(key=lambda q: abs(q[0] - cur[0]) + abs(q[1] - cur[1]))
            q = nx[0]
            visited_edges.add(key(cur, q)); prev = cur; cur = q
            if cur == s: path.append(cur); break
        paths.append(path)
# aneis isolados sem nos
rest = [p for p in pix if all(key(p, q) not in visited_edges for q in nbrs(p))]
print('caminhos', len(paths), 'pixels sem aresta', len(rest))
# suaviza e decima
def smooth_path(pts, win=3, rep=3):
    a = np.array(pts, np.float64) + 0.5
    if len(a) < 4: return a
    for _ in range(rep):
        b = a.copy()
        for k in range(1, len(a) - 1):
            lo, hi = max(0, k - win), min(len(a), k + win + 1)
            b[k] = a[lo:hi].mean(0) if (k - lo) == (hi - 1 - k) else a[k]
        a = b
    return a
fl_t = flow_t(flow.reshape(-1, 3)[(ys * W + xs)]) if False else None
flow_img = flow.astype(np.int16)
def flow_at(x, y):
    xi, yi = int(x), int(y)
    best = 0.0
    sub = flow[max(0, yi - 1):yi + 2, max(0, xi - 1):xi + 2].reshape(-1, 3)
    return float(flow_t(sub).max())
out_paths = []; tot = 0
for p in paths:
    a = smooth_path(p)
    if len(a) < 2: continue
    idx = list(range(0, len(a), 2))
    if idx[-1] != len(a) - 1: idx.append(len(a) - 1)
    a = a[idx]
    if len(a) < 2: continue
    ft = np.array([flow_at(x, y) for x, y in a])
    # suaviza a vazao ao longo do caminho
    if len(ft) > 4: ft = np.convolve(np.pad(ft, 2, mode='edge'), np.ones(5) / 5, mode='valid')
    out_paths.append((a, ft)); tot += len(a)
print('vertices', tot, 'caminhos', len(out_paths))
# lagos
wb = ld('wb')
lk = ~(((wb == 30).all(2)) | ((wb == 80).all(2)))
cols, inv = np.unique(wb[lk].reshape(-1, 3), axis=0, return_inverse=True)
ids = np.zeros((H, W), np.int32); ids[lk] = inv + 1
sizes = np.bincount(ids.ravel())[1:]
order = np.argsort(-sizes)
keep = [int(i) + 1 for i in order if sizes[i] >= 10][:255]
remap = np.zeros(len(cols) + 1, np.int32)
for n, i in enumerate(keep): remap[i] = n + 1
ids = remap[ids].astype(np.uint8)
print('lagos', len(keep), 'px', int((ids > 0).sum()))
runs = []
for y in range(H):
    row = ids[y]; x = 0
    nz = np.nonzero(row)[0]
    if len(nz) == 0: continue
    start = nz[0]; cur = row[start]; prev = start
    for x in nz[1:]:
        if row[x] == cur and x == prev + 1: prev = x; continue
        runs.append((y, start, prev - start + 1, cur)); start = x; cur = row[x]; prev = x
    runs.append((y, start, prev - start + 1, cur))
print('corridas', len(runs))
# blob: [P u16][V u32][comprimentos u16*P][verts: x16 z16 f8][R u32][corridas: y16 x16 len16 id8]
blob = bytearray()
blob += np.uint16(len(out_paths)).tobytes() + np.uint32(tot).tobytes()
for a, ft in out_paths: blob += np.uint16(len(a)).tobytes()
for a, ft in out_paths:
    for (x, y), f in zip(a, ft):
        blob += np.uint16(round(x * 16)).tobytes() + np.uint16(round(y * 16)).tobytes() + np.uint8(round(f * 255)).tobytes()
blob += np.uint32(len(runs)).tobytes()
for y, x, l, i in runs: blob += np.uint16(y).tobytes() + np.uint16(x).tobytes() + np.uint16(l).tobytes() + np.uint8(i).tobytes()
b64 = base64.b64encode(bytes(blob)).decode()
with open(OUT, 'w') as f:
    f.write('// GERADO por tools/gen_water.py (v0.22.6) - nao edite. Rios (caminhos suavizados, 1/16 px) e lagos (corridas) em grade de 4096 x 2048.\n#pragma once\nnamespace waterdata {\n')
    f.write('constexpr int kW = %d, kH = %d, kLakes = %d;\nconstexpr unsigned kBlobLen = %d;\nstatic const char kB64[] =\n' % (W, H, len(keep), len(blob)))
    for i in range(0, len(b64), 120): f.write('"%s"\n' % b64[i:i + 120])
    f.write(';\n}\n')
print('ok', len(blob), 'bytes')
