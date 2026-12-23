#!/usr/bin/env python3
"""TWMPC art (look B2): the raised keys and buttons, made with the light model of VARIANT's tools/gen_skin.py (L'Cronx) over
TRAUNWERK's own colours (upstream/Source/LookAndFeel.h). Everything else (knobs, panels, displays) is
TRAUNWERK's own look, drawn in src/ui.cpp.   Usage: make_art.py   -> data/art/*.png"""
import os, re, sys
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ndi
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = os.path.join(ROOT, "data", "art"); os.makedirs(OUT, exist_ok=True)
M = 28; B = 96; N = B + 2 * M
hx = lambda s: tuple(int(s[i:i + 2], 16) for i in (1, 3, 5))
def lum(h0):
    h = ndi.gaussian_filter(h0, 2.2); gy, gx = np.gradient(h); nx, ny = -gx * 1.1, -gy * 1.1; nl = np.sqrt(nx * nx + ny * ny + 1); nx, ny, nz = nx / nl, ny / nl, 1 / nl
    L = np.array([0, -.5, .866]); L /= np.linalg.norm(L); H = L + np.array([0, 0, 1.]); H /= np.linalg.norm(H)
    ndl = np.clip(nx * L[0] + ny * L[1] + nz * L[2], 0, 1); ndh = np.clip(nx * H[0] + ny * H[1] + nz * H[2], 0, 1)
    shade = ((.33 + .10 * nz) + .52 * ndl) / ((.33 + .10) + .52 * L[2]); spec = (.10 * ndh ** 38 - .10 * (H[2] ** 38)) * .9
    return h, shade, spec, ndi.shift(ndi.gaussian_filter(np.clip(h, 0, None) / 14, 5), (5, 0), order=1)
im = Image.new('L', (N * 4, N * 4)); ImageDraw.Draw(im).rounded_rectangle([M * 4, M * 4, (M + B) * 4 - 1, (M + B) * 4 - 1], 32, fill=255)
m = np.asarray(im.resize((N, N), Image.LANCZOS)).astype(float) / 255
def save(n, rgb, a):
    Image.fromarray((np.clip(np.dstack([rgb, a]), 0, 1) * 255 + .5).astype(np.uint8), 'RGBA').save(os.path.join(OUT, n + ".png"), optimize=True)
h, shade, spec, sh = lum(m * 14.)
def outside(n, glow=None):
    mul = shade * (1 - .45 * np.clip(sh, 0, 1) * (h < 1)); bg = np.array(hx('#11150e')) / 255
    add = np.clip(mul - 1, 0, None)[..., None] * bg + np.clip(spec, 0, None)[..., None]
    if glow: add = add + ndi.gaussian_filter(m, 9)[..., None] * np.array(hx(glow)) / 255 * .5
    a = np.maximum(np.clip(1 - mul, 0, 1), add.max(2)); save(n, add / np.maximum(a, 1e-4)[..., None], a * (1 - m))
outside('under'); outside('glow', '#b9d94a')
for n, c in dict(off='#2b3323', beat='#3d4733', soft='#5a6d2b', hit='#6b8030', lamp='#b9d94a', sand='#c9b47c').items():
    save(n, np.ones((N, N, 3)) * np.array(hx(c)) / 255 * shade[..., None] + spec[..., None], m)
print("art ->", OUT)
