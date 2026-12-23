# 生成海洋生物霓虹精灵 -> ../CyberFishTank/sprites.h   (v1.4.4)
#
# 素材来源:
#   chalk/chalk_73..77.jpg        粉笔画: 海龟 海马 魔鬼鱼 电鳗 珊瑚 章鱼 鱿鱼
#   lineart/whale_dolphin.png     线稿: 鲸鱼 海豚
#   lineart/sea_creatures.png     线稿: 寄居蟹
#   lineart/clown_lobster.png     线稿: 小丑鱼 龙虾 (带圆点眼睛)
#   lineart/crab_jelly_neon.png   霓虹截图: 水母, 螃蟹 (crab_big.png 不在时用它)
#   lineart/crab_big.png          (可选) 霓虹大图 1030x599: 螃蟹
#   lineart/angler_teeth.png      霓虹大图 + 重画的牙齿 (make_angler_teeth.py 生成): 鮟鱇鱼
#   lineart/shark_eat.png         线稿: 鲨鱼 6 帧
#   lineart/horseshoe.png         线稿: 鲎 (逆时针转 20° 趴平; 头朝左, 尾刺朝右)
#   lineart/diver.png             线稿: 潜水员, 水平游泳姿势, 头朝右; 96 像素长
#   海星不用图片, 由程序按 3D 投影实时绘制 (见 draw.h)
#
# 尺寸: 龙虾 48 像素, 寄居蟹 29 像素, 鲎 56 像素, 潜水员 96 像素长
#
# 单色精灵每像素 1 字节: 高 4 位 = 线条亮度, 位 1-3 = 辉光, 位 0 = 身体内部
# 彩色精灵另有一张 RGB565 图 (rgb), d 只用 位 0 = 身体内部
# 用法: python make_angler_teeth.py && python gen_sprites.py
import os
import numpy as np
from PIL import Image
from scipy import ndimage as nd
from skimage.morphology import skeletonize, disk, convex_hull_image

HERE = os.path.dirname(os.path.abspath(__file__))
CH = os.path.join(HERE, 'chalk')
LA = os.path.join(HERE, 'lineart')
OUT = os.path.join(HERE, '..', 'CyberFishTank', 'sprites.h')
PAD = 4
LINE_PX = 1.35


def size_px(meters):
    """现实体长 -> 屏幕像素: 32*(L/0.1m)^0.34 (保持大小顺序, 压缩极端差距)"""
    return 32.0 * (meters / 0.1) ** 0.34


def binary_closing(m, se):
    p = se.shape[0]
    return nd.binary_closing(np.pad(m, p), structure=se.astype(bool))[p:-p, p:-p]


def remove_small_objects(m, min_size, connectivity=1):
    st = nd.generate_binary_structure(2, connectivity)
    lab, n = nd.label(m, structure=st)
    if n == 0:
        return m
    sizes = nd.sum(m, lab, range(1, n + 1))
    return np.isin(lab, np.where(sizes >= min_size)[0] + 1)


# 名字, 来源, 图号/格子, 裁剪框, 旋转(逆时针度), 翻转(让头朝左), 尺寸(像素), 量哪一边
SPRITES = [
    ('WHALE',    'line',  'whale_dolphin', (741, 369, 1513, 701), 0,  False, size_px(20.0), 'w'),
    ('DOLPHIN',  'line',  'whale_dolphin', (35, 311, 668, 632),   0,  True,  size_px(2.5),  'w'),
    ('TURTLE',   'chalk', 73, (70, 640, 445, 1030),  0,  False, size_px(1.1),  'w'),
    ('SEAHORSE', 'chalk', 73, (500, 600, 725, 1075), 0,  False, size_px(0.2),  'h'),
    ('CRAB',     'crab',  None, None,                0,  False, size_px(0.2) * 0.80, 'w'),
    ('LOBSTER',  'line',  'clown_lobster', 1, 0, False, 48.0, 'w'),
    ('HERMIT',   'grid',  (2, 4), None,              0,  False, 29.0, 'w'),
    ('MANTA',    'chalk', 75, (80, 170, 425, 530),   0,  True,  size_px(5.0) * 0.5, 'w'),
    ('EEL',      'chalk', 75, None,                  0,  False, size_px(2.5),  'w'),
    ('CORAL',    'chalk', 75, (835, 170, 1185, 530), 0,  False, 60.0, 'w'),
    ('CLOWN',    'line',  'clown_lobster', 0, 0, True, 20.0, 'w'),
    ('JELLY',    'neonline', 'jelly', (338, 12, 422, 126), 0, False, 30.0, 'h'),
    ('OCTO',     'chalk', 77, (435, 160, 815, 530),  0,  False, size_px(1.0) * 2 / 3, 'w'),
    ('SQUID',    'chalk', 77, (845, 90, 1145, 525),  90, False, size_px(0.6),  'w'),
    ('ANGLER',   'anglerbig', None, None,            0,  True,  84.0,  'w'),
    ('HORSESHOE', 'horseshoe', None, None,           20, False, 56.0,  'w'),
    ('DIVER',    'diver', None, None,                0,  False, 96.0,  'w'),
]

MANTA_EYES = [(197, 68), (245, 103)]
MANTA_EYE_R = 7.0
SHARK_ROWS = [(59, 371), (583, 895)]
SHARK_COLS = [(40, 610), (655, 1225), (1268, 1838)]
SHARK_W = size_px(4.5)
ANGLER_BULB = (1071, 204)
HOU_EYE = (316, 283)
HOU_JOINT = (893, 640)
LOB_GRAB = (105, 40)           # 龙虾: 潜水员抓的位置 = 背上靠后 (头胸甲后端), 龙虾裁剪图坐标
DIVER_HAND = (975, 508)        # 潜水员往前伸的那只手 (diver.png 原图坐标, 头朝右)
DIVER_REG = (835, 410)         # 呼吸器
DIVER_FINS = [((212, 565), (0, 512, 232, 642)),       # 上面的脚蹼: 踝关节, 摆动区域
              ((226, 705), (0, 650, 244, 800))]       # 下面的脚蹼


def load_chalk(n):
    return np.array(Image.open(os.path.join(CH, 'chalk_%d.jpg' % n)).convert('RGB')).astype(float)


def stroke_mask(rgb, tol=30):
    v = rgb.max(2)
    bg = np.median(rgb.reshape(-1, 3), 0)
    d = np.sqrt(((rgb - bg) ** 2).sum(2))
    m = (v > 105) & (d > 75)
    hsv = np.array(Image.fromarray(rgb.astype(np.uint8)).convert('HSV')).astype(float)
    h = hsv[..., 0]
    hs = h[m]
    if hs.size > 50:
        hist = np.bincount(hs.astype(int), minlength=256)
        hist = nd.uniform_filter1d(hist.astype(float), 9, mode='wrap')
        peak = hist.argmax()
        dh = np.abs(((h - peak + 128) % 256) - 128)
        m &= (dh < tol) | (hsv[..., 1] < 60)
    return m


def clean_mask(m, close_r=3, keep_outside=False):
    m = binary_closing(m, disk(close_r))
    m = remove_small_objects(m, 30)
    holes = nd.binary_fill_holes(m) & ~m
    lab, n = nd.label(holes)
    if n:
        sizes = nd.sum(holes, lab, range(1, n + 1))
        m = m | np.isin(lab, np.where(sizes < 60)[0] + 1)
    lab, n = nd.label(m, structure=np.ones((3, 3)))
    if n == 0 or keep_outside:
        return m
    sizes = nd.sum(m, lab, range(1, n + 1))
    big_thr = max(400, sizes.max() * 0.08)
    big = np.isin(lab, np.where(sizes >= big_thr)[0] + 1)
    hull = convex_hull_image(big)
    out = big.copy()
    for i in range(1, n + 1):
        if sizes[i - 1] >= big_thr:
            continue
        cy, cx = nd.center_of_mass(lab == i)
        if hull[int(cy), int(cx)]:
            out |= lab == i
    return out


EEL_BOX = (455, 205, 810, 530)
EEL_CENTER = [(474, 262), (520, 268), (570, 282), (620, 302), (670, 325), (715, 348), (745, 375),
              (754, 410), (742, 445), (712, 468), (670, 470), (620, 460), (570, 452), (530, 455),
              (500, 470), (478, 495), (466, 508)]
EEL_HEAD = 85
EEL_HALF = 62
EEL_TAIL_FROM = 0.62
EEL_EYE = (64, -24, 6.0)


def straighten_eel():
    rgb = load_chalk(75)
    m = clean_mask(stroke_mask(rgb[EEL_BOX[1]:EEL_BOX[3], EEL_BOX[0]:EEL_BOX[2]]), keep_outside=True)
    full = np.zeros(rgb.shape[:2], bool)
    full[EEL_BOX[1]:EEL_BOX[3], EEL_BOX[0]:EEL_BOX[2]] = m
    body = nd.binary_fill_holes(binary_closing(full, disk(2)))
    P = np.array(EEL_CENTER, float)
    seg = np.sqrt(((P[1:] - P[:-1]) ** 2).sum(1)); cum = np.concatenate([[0], np.cumsum(seg)])
    ss = np.arange(0, cum[-1], 1.0)
    cx = nd.gaussian_filter1d(np.interp(ss, cum, P[:, 0]), 5, mode='nearest')
    cy = nd.gaussian_filter1d(np.interp(ss, cum, P[:, 1]), 5, mode='nearest')
    tx = np.gradient(cx); ty = np.gradient(cy); tn = np.sqrt(tx * tx + ty * ty) + 1e-6
    nx, ny = -ty / tn, tx / tn
    D = np.arange(-EEL_HALF, EEL_HALF + 1)
    X = cx[None, :] + nx[None, :] * D[:, None]; Y = cy[None, :] + ny[None, :] * D[:, None]
    samp = nd.map_coordinates(full.astype(float), [Y, X], order=1, mode='constant') > 0.5
    inb = nd.map_coordinates(body.astype(float), [Y, X], order=0, mode='constant') > 0.5
    c0 = EEL_HALF
    N = len(ss)
    keep = np.zeros_like(samp)
    up_a = np.zeros(N); dn_a = np.zeros(N)
    for j in range(N):
        col = inb[:, j]
        up = c0
        while up > 0 and col[up - 1]:
            up -= 1
        dn = c0
        while dn < len(D) - 1 and col[dn + 1]:
            dn += 1
        up_a[j], dn_a[j] = up, dn
        if ss[j] < EEL_HEAD:
            keep[:, j] = True
        else:
            keep[max(0, up - 3):min(len(D), dn + 4), j] = True
    out = samp & keep
    j0 = int(N * EEL_TAIL_FROM)
    hw_top = c0 - up_a; hw_bot = dn_a - c0
    ref_t = np.median(hw_top[j0 - 20:j0]); ref_b = np.median(hw_bot[j0 - 20:j0])
    ext = N + 25
    tail = np.zeros((len(D), ext), bool)
    tail[:, :N] = out
    tail[:, j0:] = False
    for j in range(j0, ext):
        t = (j - j0) / (ext - 1 - j0)
        k = (1 - t) ** 0.9
        for v in (c0 - ref_t * k, c0 + ref_b * k):
            r = int(round(v))
            tail[max(0, r - 2):min(len(D), r + 3), j] = True
    inner = np.zeros_like(tail)
    for j in range(j0, N):
        t = (j - j0) / (ext - 1 - j0); k = (1 - t) ** 0.9
        a, b = int(c0 - ref_t * k) + 4, int(c0 + ref_b * k) - 4
        if b > a:
            inner[a:b, j] = out[a:b, j]
    tail |= inner
    eu, ev, er = EEL_EYE
    yy, xx = np.mgrid[0:len(D), 0:ext]
    eye = (xx - eu) ** 2 + (yy - (c0 + ev)) ** 2 <= er * er
    tail |= eye
    tail = remove_small_objects(tail, 12, connectivity=2)
    return tail, eye


def runs(v):
    r, s = [], None
    for i, x in enumerate(v):
        if x and s is None:
            s = i
        if not x and s is not None:
            r.append((s, i)); s = None
    if s is not None:
        r.append((s, len(v)))
    return r


def grid_cells(ink):
    cells = {}
    for ri, (y0, y1) in enumerate(runs(ink.any(1))):
        for ci, (x0, x1) in enumerate(runs(ink[y0:y1].any(0))):
            ys = np.where(ink[y0:y1, x0:x1].any(1))[0]
            cells[(ri, ci)] = (x0, y0 + ys.min(), x1, y0 + ys.max() + 1)
    return cells


def row_boxes(ink):
    out = []
    for (y0, y1) in runs(ink.any(1)):
        xs = np.where(ink[y0:y1].any(0))[0]
        out.append((xs.min(), y0, xs.max() + 1, y1))
    return out


def solid_dots(m):
    dist = nd.distance_transform_edt(m)
    sk = skeletonize(m)
    lw = np.median(dist[sk]) if sk.any() else 1.0
    lab, n = nd.label(m, structure=np.ones((3, 3)))
    out = np.zeros_like(m)
    if n == 0:
        return out
    sizes = nd.sum(m, lab, range(1, n + 1))
    mx = nd.maximum(dist, lab, range(1, n + 1))
    for i in range(n):
        if mx[i] > lw * 1.8 and sizes[i] < sizes.max() * 0.2:
            out |= lab == i + 1
    return out


def neon_line(kind, box):
    img = Image.open(os.path.join(LA, 'crab_jelly_neon.png')).convert('RGB')
    x0, y0, x1, y1 = box
    a = np.array(img).astype(float)[y0:y1, x0:x1]
    hsv = np.array(img.convert('HSV')).astype(float)[y0:y1, x0:x1]
    h, s, v = hsv[..., 0], hsv[..., 1], a.max(2)
    yellow = (h > 14) & (h < 60) & (s > 60)
    m = (v > 200) & ~yellow
    eyes = []
    if kind == 'crab':
        white = a.min(2) > 215
        lab, n = nd.label(white)
        sizes = nd.sum(white, lab, range(1, n + 1)) if n else np.array([])
        blobs = [i + 1 for i in range(n) if 3 <= sizes[i] <= 60]
        cs = [nd.center_of_mass(lab == i) for i in blobs]
        eyes = sorted([(ex, ey) for (ey, ex) in cs if ey < v.shape[0] * 0.5])[:2]
        m &= ~nd.binary_dilation(np.isin(lab, blobs), iterations=2)
    m = remove_small_objects(m, 6, 2)
    m = binary_closing(m, disk(1))
    return m, eyes


def crab():
    p = os.path.join(LA, 'crab_big.png')
    big = os.path.exists(p) and Image.open(p).size == (1030, 599)
    if big:
        img = Image.open(p).convert('RGB')
        a = np.array(img).astype(float)
        hsv = np.array(img.convert('HSV')).astype(float)
        h, s, v = hsv[..., 0], hsv[..., 1], a.max(2)
        yellow = (h > 14) & (h < 60) & (s > 60)
        m = (v > 200) & ~yellow
        m[545:] = False
        m = remove_small_objects(m, 200, 2)
        white = a.min(2) > 215
        lab, n = nd.label(white)
        sizes = nd.sum(white, lab, range(1, n + 1))
        eyes = np.isin(lab, [i + 1 for i in range(n) if sizes[i] > 500])
        m |= eyes
        lw, grow, minsz = 13.0, 26, 200
        lab, n = nd.label(eyes)
        ec = sorted([nd.center_of_mass(lab == i + 1)[::-1] for i in range(n)])
        solid = eyes & m
    else:
        print('   [螃蟹] 没有 1030x599 的 crab_big.png, 改用 crab_jelly_neon.png 里的螃蟹')
        m, ec = neon_line('crab', (15, 61, 135, 115))
        lw, grow, minsz = 2.0, 3, 10
        solid = np.zeros_like(m)
    holes = nd.binary_fill_holes(m) & ~m
    lab, n = nd.label(holes)
    sz = nd.sum(holes, lab, range(1, n + 1))
    body = lab == (np.argmax(sz) + 1)
    ys, xs = np.where(body)
    cy, cx = (ys.min() + ys.max()) / 2, (xs.min() + xs.max()) / 2
    ea, eb = (xs.max() - xs.min()) / 2, (ys.max() - ys.min()) / 2
    yy, xx = np.mgrid[0:m.shape[0], 0:m.shape[1]]
    ell = ((xx - cx) / (ea + grow)) ** 2 + ((yy - cy) / (eb + grow)) ** 2 <= 1
    legs = m & ~ell & (yy > cy + (0.25 if big else -0.1) * eb)
    m = remove_small_objects(m & ~legs, minsz, 2)
    return m, solid & m, (cx, cy, ea + lw, eb + lw), ec


def rotate_with_points(m, deg, pts):
    big = Image.fromarray((m * 255).astype(np.uint8)).rotate(deg, resample=Image.BILINEAR, expand=True)
    out = []
    for (px, py) in pts:
        mk = np.zeros_like(m, dtype=np.uint8)
        yy, xx = np.mgrid[0:m.shape[0], 0:m.shape[1]]
        mk[(xx - px) ** 2 + (yy - py) ** 2 <= 36] = 255
        r = np.array(Image.fromarray(mk).rotate(deg, resample=Image.BILINEAR, expand=True)) > 100
        cy, cx = nd.center_of_mass(r)
        out.append((cx, cy))
    return np.array(big) > 127, out


def horseshoe(rot):
    a = np.array(Image.open(os.path.join(LA, 'horseshoe.png')).convert('L'))
    m = a < 128
    yy, xx = np.mgrid[0:m.shape[0], 0:m.shape[1]]
    eye = (xx - HOU_EYE[0]) ** 2 + (yy - HOU_EYE[1]) ** 2 <= 20 ** 2
    m = m | eye
    m2, (pe, pj) = rotate_with_points(m, rot, [HOU_EYE, HOU_JOINT])
    eye2 = np.array(Image.fromarray((eye * 255).astype(np.uint8)).rotate(rot, resample=Image.BILINEAR, expand=True)) > 127
    return m2, eye2 & m2, (pe, pj)


def diver():
    A = np.array(Image.open(os.path.join(LA, 'diver.png')).convert('L')) < 128
    A = remove_small_objects(A, 20, 2)
    pts = [DIVER_HAND, DIVER_REG]
    for (j, (x0, y0, x1, y1)) in DIVER_FINS:
        pts += [j, (x0, y0), (x1, y1)]
    return A, solid_dots(A), tuple(pts)


def angler_rgb(flip, target):
    a = np.array(Image.open(os.path.join(LA, 'angler_teeth.png')).convert('RGB')).astype(float)
    lum0 = a.max(2)
    bgl = nd.median_filter(lum0[::4, ::4], size=31)
    bgl = np.array(Image.fromarray(bgl.astype(np.uint8)).resize((a.shape[1], a.shape[0]), Image.BILINEAR)).astype(float)
    wgt = np.clip((lum0 - bgl - 8) / 60.0, 0, 1)
    light = a * wgt[..., None]
    lum = lum0 - bgl
    ink = remove_small_objects(lum > 40, 50, 2)
    ys, xs = np.where(ink)
    y0, y1, x0, x1 = max(0, ys.min() - 12), min(a.shape[0], ys.max() + 12), max(0, xs.min() - 12), min(a.shape[1], xs.max() + 12)
    light = light[y0:y1, x0:x1]
    keep = nd.binary_dilation(ink[y0:y1, x0:x1], iterations=14)
    light *= keep[..., None]
    lines = lum[y0:y1, x0:x1] > 90
    body = nd.binary_fill_holes(binary_closing(lines, disk(25)))
    W1 = light.shape[1] - 1
    bx, by = ANGLER_BULB[0] - x0, ANGLER_BULB[1] - y0
    if flip:
        light = light[:, ::-1]; body = body[:, ::-1]; bx = W1 - bx
    h, w = body.shape
    tw = int(round(target)); th = int(round(h * target / w))
    chans = [np.array(Image.fromarray(np.clip(light[..., c], 0, 255).astype(np.uint8)).resize((tw, th), Image.LANCZOS)).astype(float) for c in range(3)]
    rgb = np.clip(np.stack(chans, -1) * 1.45, 0, 255)
    F = np.array(Image.fromarray((body * 255).astype(np.uint8)).resize((tw, th), Image.BOX)) > 150
    rgb = np.pad(rgb, ((PAD, PAD), (PAD, PAD), (0, 0))); F = np.pad(F, PAD)
    lamp = (bx * tw / w + PAD, by * th / h + PAD)
    return rgb, F, lamp


def prune_spurs(sk, length):
    k = np.ones((3, 3)); k[1, 1] = 0
    p = sk.copy()
    for _ in range(length):
        nb = nd.convolve(p.astype(int), k, mode='constant')
        ends = p & (nb == 1)
        if not ends.any():
            break
        p[ends] = False
    grow = p.copy()
    for _ in range(length):
        nb = nd.convolve(grow.astype(int), k, mode='constant')
        ends = grow & (nb <= 1)
        grow |= nd.binary_dilation(ends, np.ones((3, 3), bool)) & sk
    return grow


def build(m, rot, flip, target, axis, solid=None, anchors=(), prune=True, crop=True, scale=None):
    if solid is None:
        solid = np.zeros_like(m)
    H0, W0 = m.shape
    pts = [((W0 - 1 - ax) if flip else ax, ay) for (ax, ay) in anchors]
    if flip:
        m = m[:, ::-1]; solid = solid[:, ::-1]
    if rot:
        rr = lambda a: np.array(Image.fromarray((a * 255).astype(np.uint8)).rotate(rot, resample=Image.BILINEAR, expand=True)) > 127
        m = rr(m); solid = rr(solid)
    if crop:
        ys, xs = np.where(m)
        y0, x0, y1, x1 = ys.min(), xs.min(), ys.max() + 1, xs.max() + 1
    else:
        y0, x0, y1, x1 = 0, 0, m.shape[0], m.shape[1]
    m = m[y0:y1, x0:x1]
    solid = solid[y0:y1, x0:x1]
    h, w = m.shape
    s = scale if scale else target / (w if axis == 'w' else h)
    inside = nd.binary_fill_holes(m)
    sk = skeletonize(m & ~solid)
    if prune:
        sk = prune_spurs(sk, max(4, int(2.5 / s)))
    sk = remove_small_objects(sk, max(3, int(1.2 / s)), connectivity=2)
    r = max(1.0, LINE_PX * 0.5 / s)
    dist = nd.distance_transform_edt(~sk)
    line = np.clip(r + 0.5 - dist, 0, 1)
    if solid.any():
        lab, n = nd.label(solid)
        yy, xx = np.mgrid[0:h, 0:w]
        for i in range(1, n + 1):
            cy, cx = nd.center_of_mass(lab == i)
            r0 = np.sqrt((lab == i).sum() / np.pi)
            rad = max(r0, 1.3 / s)
            d = np.sqrt((yy - cy) ** 2 + (xx - cx) ** 2)
            line = np.maximum(line, np.clip(rad + 0.5 - d, 0, 1))
    tw, th = max(1, int(round(w * s))), max(1, int(round(h * s)))
    L = np.array(Image.fromarray((line * 255).astype(np.uint8)).resize((tw, th), Image.BOX)).astype(float) / 255
    L = np.clip(L * 1.6, 0, 1)
    F = np.array(Image.fromarray((inside * 255).astype(np.uint8)).resize((tw, th), Image.BOX)) > 150
    L = np.pad(L, PAD); F = np.pad(F, PAD)
    G = np.clip(nd.gaussian_filter(L, 1.6) * 2.2, 0, 1)
    anc = [((ax - x0) * tw / w + PAD, (ay - y0) * th / h + PAD) for (ax, ay) in pts]
    return L, G, F, anc, tw / w


def shark_frames():
    s = np.array(Image.open(os.path.join(LA, 'shark_eat.png')).convert('RGBA')).astype(int)
    ink = (s[..., :3].mean(2) < 110) & (s[..., 3] > 128)
    cells = []
    for (y0, y1) in SHARK_ROWS:
        for (x0, x1) in SHARK_COLS:
            m = remove_small_objects(ink[y0:y1, x0:x1], 8, 2)
            ys, xs = np.where(m)
            cells.append((m, xs.max(), ys.min()))
    _, rx, ty = cells[0]
    H = max(c[0].shape[0] for c in cells) + 60; W = max(c[0].shape[1] for c in cells) + 60
    al = []
    for (m, x_max, y_min) in cells:
        canvas = np.zeros((H, W), bool)
        dx, dy = rx - x_max + 30, ty - y_min + 30
        canvas[dy:dy + m.shape[0], dx:dx + m.shape[1]] |= m
        al.append(canvas)
    union = np.any(al, 0)
    ys, xs = np.where(union)
    y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    ys0, xs0 = np.where(al[0])
    scale = SHARK_W / (xs0.max() - xs0.min() + 1)
    out = []
    for m in al:
        mm = m[y0:y1, x0:x1]
        out.append(build(mm, 0, False, 0, 'w', solid_dots(mm), (), True, crop=False, scale=scale))
    return out


def emit_mono(out, name, L, G, F):
    q = (np.round(L * 15).astype(np.uint8) << 4) | (np.round(G * 7).astype(np.uint8) << 1) | F.astype(np.uint8)
    h, w = q.shape
    out.append(f'// {name} {w}x{h}')
    out.append(f'static const uint8_t SPR_{name}_d[] = {{' + ','.join(str(v) for v in q.flatten()) + '};')
    out.append(f'static const Sprite SPR_{name} = {{{w}, {h}, SPR_{name}_d, nullptr}};')
    return w, h


def main():
    grid = np.array(Image.open(os.path.join(LA, 'sea_creatures.png')).convert('L')) < 128
    cells = grid_cells(grid)
    lines_img = {}
    chalk = {}
    out = ['// 自动生成: tools/gen_sprites.py  (粉笔画 / 线稿 / 霓虹截图 -> 霓虹精灵)', '#pragma once', '#include <stdint.h>', '',
           '// rgb != nullptr: 彩色精灵 (直接用 RGB565 颜色, d 只用 位0 = 身体内部)',
           'struct Sprite { uint16_t w, h; const uint8_t *d; const uint16_t *rgb; };', '']
    for name, src, ref, box, rot, flip, target, axis in SPRITES:
        solid = None; anchors = (); prune = True
        if src == 'anglerbig':
            rgb, F, lamp = angler_rgb(flip, target)
            h, w = F.shape
            r5 = (np.clip(rgb[..., 0], 0, 255).astype(int) >> 3); g6 = (np.clip(rgb[..., 1], 0, 255).astype(int) >> 2); b5 = (np.clip(rgb[..., 2], 0, 255).astype(int) >> 3)
            px = (r5 << 11) | (g6 << 5) | b5
            out.append(f'// {name} {w}x{h}  (彩色, 原图颜色 + 重画的牙齿)')
            out.append(f'static const uint8_t SPR_{name}_d[] = {{' + ','.join(str(int(v)) for v in F.astype(np.uint8).flatten()) + '};')
            out.append(f'static const uint16_t SPR_{name}_rgb[] = {{' + ','.join(str(int(v)) for v in px.flatten()) + '};')
            out.append(f'static const Sprite SPR_{name} = {{{w}, {h}, SPR_{name}_d, SPR_{name}_rgb}};')
            out.append(f'static const float SPR_{name}_LAMP_X = {lamp[0]:.1f}f, SPR_{name}_LAMP_Y = {lamp[1]:.1f}f;')
            print(f'{name:9s} {w:4d} x {h:4d}  (rgb)')
            continue
        rot_used = rot
        if src == 'horseshoe':
            m, solid, (pe, pj) = horseshoe(rot)
            anchors = (pe, pj)
            rot_used = 0
        elif src == 'diver':
            m, solid, anchors = diver()
        elif src == 'crab':
            m, solid, (cx, cy, ea, eb), ec = crab()
            anchors = ((cx, cy), (cx + ea, cy), (cx, cy + eb)) + tuple(ec)
            prune = False
        elif src == 'chalk':
            if name == 'EEL':
                m, solid = straighten_eel()
            else:
                if ref not in chalk:
                    chalk[ref] = load_chalk(ref)
                x0, y0, x1, y1 = box
                m = clean_mask(stroke_mask(chalk[ref][y0:y1, x0:x1]))
                if name == 'MANTA':
                    yy, xx = np.mgrid[0:m.shape[0], 0:m.shape[1]]
                    solid = np.zeros_like(m)
                    for (ex, ey) in MANTA_EYES:
                        solid |= (xx - ex) ** 2 + (yy - ey) ** 2 <= MANTA_EYE_R ** 2
                    m = m | solid
        elif src == 'grid':
            x0, y0, x1, y1 = cells[ref]
            m = remove_small_objects(grid[y0:y1, x0:x1], 40, 2)
            solid = solid_dots(m)
        elif src == 'neonline':
            m, _ = neon_line(ref, box)
            prune = False
        else:
            if ref not in lines_img:
                lines_img[ref] = np.array(Image.open(os.path.join(LA, ref + '.png')).convert('L')) < 128
            x0, y0, x1, y1 = row_boxes(lines_img[ref])[box] if isinstance(box, int) else box
            m = lines_img[ref][y0:y1, x0:x1]
            m = remove_small_objects(m, 6 if m.shape[1] < 400 else 40, 2)
            solid = solid_dots(m)
            if name == 'LOBSTER':
                anchors = (LOB_GRAB,)
        L, G, F, anc, s = build(m, rot_used, flip, target, axis, solid, anchors, prune)
        w, h = emit_mono(out, name, L, G, F)
        Wi, Hi = w - 2 * PAD, h - 2 * PAD
        nu = lambda x: min(1.0, max(0.0, (x - PAD) / Wi))
        nv = lambda y: min(1.0, max(0.0, (y - PAD) / Hi))
        if name == 'CRAB':
            (cx, cy), (rx, _), (_, by) = anc[:3]
            out.append('// 螃蟹身体椭圆 (精灵像素坐标): 中心, 半宽, 半高 -- 8 条腿由程序画')
            out.append(f'static const float CRAB_BODY_CX = {cx:.1f}f, CRAB_BODY_CY = {cy:.1f}f, CRAB_BODY_A = {rx - cx:.1f}f, CRAB_BODY_B = {by - cy:.1f}f;')
            e1, e2 = anc[3], anc[4]
            out.append(f'static const float CRAB_EYES[2][2] = {{{{{e1[0]:.1f}f, {e1[1]:.1f}f}}, {{{e2[0]:.1f}f, {e2[1]:.1f}f}}}};')
        if name == 'LOBSTER':
            gx, gy = anc[0]
            out.append('// 龙虾: 潜水员抓的位置 = 背上靠后 (精灵像素坐标, 头朝左)')
            out.append(f'static const float LOB_GRAB_X = {gx:.1f}f, LOB_GRAB_Y = {gy:.1f}f;')
        if name == 'HORSESHOE':
            (ex, ey), (jx, jy) = anc
            out.append('// 鲎: 眼睛中心 (精灵像素坐标); 尾刺关节 (归一化坐标)')
            out.append(f'static const float HOU_EYE_X = {ex:.1f}f, HOU_EYE_Y = {ey:.1f}f;')
            out.append(f'static const float HOU_TAIL_PU = {nu(jx):.3f}f, HOU_TAIL_PV = {nv(jy):.3f}f;')
        if name == 'DIVER':
            (hx, hy), (gx, gy) = anc[0], anc[1]
            out.append('// 潜水员 (头朝右): 往前伸的手、呼吸器 (精灵像素坐标)')
            out.append(f'static const float DIVER_HAND_X = {hx:.1f}f, DIVER_HAND_Y = {hy:.1f}f;')
            out.append(f'static const float DIVER_REG_X = {gx:.1f}f, DIVER_REG_Y = {gy:.1f}f;')
            fins = []
            for k in range(2):
                (jx, jy), (ax, ay), (bx, by) = anc[2 + k * 3: 5 + k * 3]
                fins.append(f'{{{nu(ax):.3f}f, {nv(ay):.3f}f, {nu(bx):.3f}f, {nv(by):.3f}f, {nu(jx):.3f}f, {nv(jy):.3f}f}}')
            out.append('// 两只脚蹼的摆动区域 (u0, v0, u1, v1) 和踝关节 (pu, pv), 归一化坐标')
            out.append('static const float DIVER_FIN[2][6] = {' + ', '.join(fins) + '};')
        print(f'{name:9s} {w:4d} x {h:4d}  ({src})')
    frames = shark_frames()
    names = []
    for i, (L, G, F, _, _) in enumerate(frames):
        w, h = emit_mono(out, f'SHARK{i}', L, G, F)
        names.append(f'SPR_SHARK{i}')
    out.append('// 鲨鱼吃灯鱼的 6 帧: 0 闭嘴, 1 微张, 2 大张 (张嘴过程); 3 大张, 4 微张, 5 闭嘴 (合嘴过程)')
    out.append('static const Sprite *const SPR_SHARK_FR[6] = {' + ', '.join('&' + n for n in names) + '};')
    out.append('#define SPR_SHARK SPR_SHARK0')
    open(OUT, 'w', encoding='utf-8').write('\n'.join(out) + '\n')


if __name__ == '__main__':
    main()
