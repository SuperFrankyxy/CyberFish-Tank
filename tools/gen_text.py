# 生成界面中文文字位图 -> ../CyberFishTank/text_assets.h  (4bit 灰度, 抗锯齿)
import os
from PIL import Image, ImageDraw, ImageFont
FONT = '/usr/share/fonts/truetype/noto/NotoSansCJK-VF.ttf.ttc'
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'CyberFishTank', 'text_assets.h')
def font(size, weight=500):
    f = ImageFont.truetype(FONT, size, index=2)
    try: f.set_variation_by_axes([weight])
    except Exception: pass
    return f
NAMES = ['霓虹灯鱼', '紫晶灯鱼', '鮟鱇鱼', '狮子鱼', '水母', '海马', '螃蟹', '寄居蟹', '鲨鱼',
         '电鳗', '小丑鱼', '鲸鱼', '海豚', '章鱼', '鱿鱼', '海龟', '龙虾', '魔鬼鱼', '鲎', '海星']
ITEMS = [('T_TITLE', '赛博鱼缸 · 设置', 22, 700)]
ITEMS += [('T_SP%d' % i, n, 17, 500) for i, n in enumerate(NAMES)]
ITEMS += [('T_BRIGHT', '亮度', 17, 500), ('T_SHAKE', '摇晃投喂', 17, 500),
          ('T_OFF', '关', 17, 600), ('T_LOW', '低', 17, 600), ('T_MID', '中', 17, 600), ('T_HIGH', '高', 17, 600),
          ('T_SAVE', '保存', 19, 700), ('T_CLOSE', '关闭', 19, 700), ('T_DEFAULT', '默认', 19, 700),
          ('T_SAVING', '正在保存, 即将重启…', 22, 600),
          ('T_HINT', '单击投喂 · 双击吓跑 · 摇晃撒饲料 · 长按/BOOT 设置', 15, 500),
          ('T_FOOT', '改动立即生效; 点“保存”后断电也会保留', 14, 400),
          ('T_EMPTY', '鱼缸空了, 长按屏幕添加鱼', 18, 500), ('T_SHAKEN', '摇一摇, 撒饲料!', 18, 600),
          ('T_DIVER', '潜水员', 17, 500), ('T_ON', '开', 17, 600)]
DIGITS = [str(i) for i in range(10)] + ['%']
def render(text, size, weight):
    f = font(size, weight); l, t, r, b = f.getbbox(text)
    im = Image.new('L', (r - l + 2, b - t + 2), 0); ImageDraw.Draw(im).text((1 - l, 1 - t), text, font=f, fill=255); return im
def pack(im):
    w, h = im.size; px = im.load(); out = []
    for y in range(h):
        for x in range(0, w, 2):
            a = (px[x, y] + 8) // 17; b = (px[x + 1, y] + 8) // 17 if x + 1 < w else 0
            out.append((min(a, 15) << 4) | min(b, 15))
    return out
lines = ['// 自动生成: tools/gen_text.py  (Noto Sans CJK SC, 4bit 抗锯齿)', '#pragma once', '#include "render.h"', '']
names = []
for tid, text, size, wt in ITEMS:
    im = render(text, size, wt)
    lines.append(f'// {text}'); lines.append(f'static const uint8_t {tid}_d[] = {{' + ','.join(str(v) for v in pack(im)) + '};')
    names.append((tid, im.size))
f = font(18, 600)
asc_top = min(f.getbbox(d)[1] for d in DIGITS); asc_bot = max(f.getbbox(d)[3] for d in DIGITS)
dig = []
for k, d in enumerate(DIGITS):
    l, t, r, b = f.getbbox(d)
    im = Image.new('L', (r - l + 2, asc_bot - asc_top + 2), 0); ImageDraw.Draw(im).text((1 - l, 1 - asc_top), d, font=f, fill=255)
    lines.append(f'static const uint8_t DG{k}_d[] = {{' + ','.join(str(v) for v in pack(im)) + '};'); dig.append((f'DG{k}', im.size))
lines += ['', 'enum TextId {'] + [f'  {tid},' for tid, _ in names] + ['  T_COUNT', '};', 'static const TextImg TXT[T_COUNT] = {']
lines += [f'  {{{w}, {h}, {tid}_d}},' for tid, (w, h) in names] + ['};', 'static const TextImg DIG[11] = {']
lines += [f'  {{{w}, {h}, {n}_d}},' for n, (w, h) in dig] + ['};', '']
open(OUT, 'w', encoding='utf-8').write('\n'.join(lines)); print('written', OUT)
