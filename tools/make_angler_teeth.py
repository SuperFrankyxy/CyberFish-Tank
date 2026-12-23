# 灯笼鱼牙齿: 在大图上重画牙齿 -> lineart/angler_teeth.png (gen_sprites.py 用它生成鮟鱇鱼精灵)
#   清掉原图糊掉的牙齿, 重画上下颌线; 上下各 3 颗独立的白色斜牙:
#   上排从外向里斜 (牙尖朝下), 下排从里向外斜 (牙尖朝上), 两排刚好错位
# 用法: python make_angler_teeth.py
import os
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, 'lineart', 'angler_big.png')
DST = os.path.join(HERE, 'lineart', 'angler_teeth.png')
a = np.array(Image.open(SRC).convert('RGB')).astype(float)
H, W = a.shape[:2]
U  = [(718,623),(760,620),(800,614),(840,604),(880,592),(920,579),(960,566),(978,560)]
LW = [(718,630),(745,648),(775,662),(810,670),(850,673),(900,669),(950,661),(985,651),(996,646)]
def interp(P, x): return float(np.interp(x, [p[0] for p in P], [p[1] for p in P]))
top = [(x, interp(U, x) - 16) for x in range(714, 986, 4)]
bot = [(x, interp(LW, x) + 16) for x in range(986, 710, -4)]
mk = np.zeros((H, W), np.uint8); cv2.fillPoly(mk, [np.array(top + bot, np.int32)], 255)
mk = cv2.GaussianBlur(mk.astype(np.float32) / 255, (0, 0), 2.5)[..., None]
a = a * (1 - mk) + np.array([24, 42, 98.]) * mk
img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
def teeth(P, x0, x1, n, h, lean, base_ratio, off=0.0, inward=True):
    out = []; slot = (x1 - x0) / n; base = slot * base_ratio
    for k in range(n):
        c = x0 + (k + 0.5 + off) * slot
        ax, bx = c - base / 2, c + base / 2
        ay, by = interp(P, ax), interp(P, bx)
        tx = (ax - slot * lean) if inward else (bx + slot * lean)
        ty = interp(P, tx) + h
        out.append([(ax, ay), (tx, ty), (bx, by)])
    return out
UPe = [(x, y + 7) for x, y in U]
LOe = [(x, y - 7) for x, y in LW]
up = teeth(UPe, 846, 976, 3, 30, 0.18, 0.50)
lo = teeth(LOe, 848, 978, 3, -29, 0.18, 0.50, 0.0, inward=False)
glow = Image.new('RGB', (W, H)); gd = ImageDraw.Draw(glow)
core = Image.new('RGB', (W, H)); cd = ImageDraw.Draw(core)
for P in (U, LW):
    gd.line(P, fill=(50, 120, 255), width=30, joint='curve')
    cd.line(P, fill=(80, 165, 255), width=13, joint='curve')
for t in up + lo:
    gd.line(t + [t[0]], fill=(120, 190, 255), width=14, joint='curve')
glow = glow.filter(ImageFilter.GaussianBlur(8))
for P in (U, LW): cd.line(P, fill=(170, 225, 255), width=4, joint='curve')
for t in up + lo:
    cd.polygon(t, fill=(235, 245, 255))
    cd.line(t + [t[0]], fill=(255, 255, 255), width=4, joint='curve')
out = np.maximum(np.array(img).astype(float), np.array(glow).astype(float) * 0.85)
c = np.array(core).astype(float); m = c.max(2) > 0
out[m] = c[m]
Image.fromarray(np.clip(out, 0, 255).astype(np.uint8)).save(DST)
print('written', DST)
