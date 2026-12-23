import sys, subprocess, numpy as np
from PIL import Image
sk = "build/package/L'Cronx - VST - TWMPC/Plugin Skins/"; a = []; rng = np.random.default_rng(3)
def pic(k, page, idn, panel, rot, popup=False):
    land = np.zeros((800, 1280, 3), np.uint8) + 24; land[:86] = rng.integers(0, 90, (86, 1280, 3)); p = np.array(Image.open(sk + "sh_bg_%d.png" % page).convert("RGB")); p[0:8, 4:12] = np.array(Image.open(sk + "sh_id_%d.png" % idn).convert("RGB"))
    if panel < 1280: p[:, panel:] = 40; p[100:140, panel + 20:panel + 90] = 200
    if popup: p[150:450, 300:900] = 33
    land[86:714] = p; fb = {0: land, 1: np.rot90(land, -1), 2: np.rot90(land, 2), 3: np.rot90(land, 1)}[rot]; h, w = fb.shape[:2]
    out = np.zeros((h, w, 4), np.uint8); out[..., 0], out[..., 1], out[..., 2] = fb[..., 2], fb[..., 1], fb[..., 0]; n = "/tmp/fb%d.raw" % k; out.tofile(n); a.append("%s:%d:%d:%d:%d:%d:%d:0:86" % (n, w, h, page, idn, 0 if popup else panel, rot))
k = 0
for page in range(10): pic(k, page, page % 8, 1280, 3); k += 1
for rot in range(4): pic(k, 4, 7, 1280, rot); k += 1
pic(k, 1, 2, 1028, 3); k += 1   # MPC's Q-Link panel over the right of a page already found
pic(k, 2, 1, 1280, 3, True)
sys.exit(subprocess.call(sys.argv[1:] + a))
