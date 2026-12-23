// =====================================================================
//  霓虹渲染器 (RGB565, 软件绘制)
//  - 线条: 抗锯齿亮芯 + 柔和辉光, "取最大值" 混合
//  - 精灵: 单线轮廓生物 (sprites.h), 支持翻转/缩放/旋转, 以及"局部变形"动画
//    彩色精灵 (rgb != nullptr, 如鮟鱇鱼): 直接用原图颜色, 同样支持局部变形
//  - RC.clipY (每列一个 y): 精灵在这条线以下的部分不画; nullptr = 不裁剪
//  - RC.fillDim: 精灵身体内部画成 "背景 x fillDim/256" (鲎在底砂前面时, 甲壳里面是暗的)
//  - darkDot(): 把一小块圆形区域压暗 (鲎钻过的隧道, 章鱼墨团)
//  - 脏矩形: 每个绘制操作记录自己碰过的区域 (16 像素一块), 下一帧只擦除/刷新这些块
//  - 抖动 (dither): 背景渐变转成 RGB565 时加 4x4 Bayer 抖动, 消除色阶横条
// =====================================================================
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "sprites.h"

#define SCR_W 480
#define SCR_H 480
#define SPR_PAD 4
#define DIRTY_CHUNK 16
#define DIRTY_ALL 0x3FFFFFFFu

struct Col { uint8_t r, g, b; };
static inline Col mkCol(int r, int g, int b) {
  Col c; c.r = (uint8_t)(r < 0 ? 0 : r > 255 ? 255 : r);
  c.g = (uint8_t)(g < 0 ? 0 : g > 255 ? 255 : g);
  c.b = (uint8_t)(b < 0 ? 0 : b > 255 ? 255 : b); return c;
}
static inline Col colScale(Col c, float k) { return mkCol((int)(c.r * k), (int)(c.g * k), (int)(c.b * k)); }
static inline Col colMix(Col a, Col b, float t) {
  return mkCol((int)(a.r + (b.r - a.r) * t), (int)(a.g + (b.g - a.g) * t), (int)(a.b + (b.b - a.b) * t));
}
static inline uint16_t rgb565(int r, int g, int b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
static inline uint16_t rgb565Dither(float r, float g, float b, int x, int y) {
  static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  float d = (BAYER[y & 3][x & 3] + 0.5f) / 16.0f;
  int r5 = (int)(r / 8.0f + d), g6 = (int)(g / 4.0f + d), b5 = (int)(b / 8.0f + d);
  if (r5 > 31) r5 = 31; if (g6 > 63) g6 = 63; if (b5 > 31) b5 = 31;
  if (r5 < 0) r5 = 0; if (g6 < 0) g6 = 0; if (b5 < 0) b5 = 0;
  return (uint16_t)((r5 << 11) | (g6 << 5) | b5);
}
static inline uint16_t px565Scale(uint16_t p, int k) {
  int r = ((p >> 11) * k) >> 8, g = (((p >> 5) & 63) * k) >> 8, b = ((p & 31) * k) >> 8;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

struct RC {
  uint16_t *fb;
  int x0, y0, x1, y1;     // 裁剪 [x0,x1) x [y0,y1)
  uint32_t ops;
  const uint16_t *bg;     // 静态背景 (精灵身体遮挡用), 可为 nullptr
  uint32_t *dirty;        // 每行一个脏块掩码, 可为 nullptr
  const float *clipY;     // 每列一个 y: 精灵在这条线以下的像素不画; nullptr = 不裁剪
  uint16_t fillDim;       // 0 = 身体内部显示原背景; 1..255 = 显示 背景 x fillDim/256
};

static inline void markRect(RC &rc, int xa, int ya, int xb, int yb) {
  if (!rc.dirty || xa > xb || ya > yb) return;
  int ca = xa / DIRTY_CHUNK, cb = xb / DIRTY_CHUNK;
  uint32_t bits = (cb >= 31 ? 0xFFFFFFFFu : ((1u << (cb + 1)) - 1)) & ~((1u << ca) - 1);
  for (int y = ya; y <= yb; y++) rc.dirty[y] |= bits;
}

// ---------- 笔刷 ----------
#define BR_N 112
struct Brush { float R, R2, k; uint8_t ig[BR_N]; uint8_t ic[BR_N]; };
static void brushMake(Brush &b, float hw, float R, float glow0 = 0.40f, float white = 0.50f, float fall = 2.0f) {
  if (R < hw + 1.0f) R = hw + 1.0f;
  b.R = R; b.R2 = R * R; b.k = (BR_N - 1) / b.R2;
  for (int i = 0; i < BR_N; i++) {
    float d = sqrtf(i / b.k);
    float cov = hw + 0.5f - d;  cov = cov < 0 ? 0 : cov > 1 ? 1 : cov;
    if (hw < 0.5f) cov *= (hw * 2.0f);
    float gl = 0;
    if (d > hw) { float t = 1.0f - (d - hw) / (R - hw); if (t < 0) t = 0; gl = glow0 * (fall == 2.0f ? t * t : powf(t, fall)); }
    float g = cov > gl ? cov : gl;
    float tc = d / (hw + 0.5f); float c = white * cov * (1.0f - 0.45f * tc * tc);
    if (c < 0) c = 0;
    b.ig[i] = (uint8_t)(g * 255.0f + 0.5f);
    b.ic[i] = (uint8_t)(c * 255.0f + 0.5f);
  }
}
static Brush BR_HAIR, BR_THIN, BR_NORM, BR_BOLD, BR_DOT2, BR_DOT3, BR_BULB, BR_HALO, BR_FOOD, BR_SPARK, BR_DUST, BR_BUMP, BR_GRAIN;
static void brushesInit() {
  brushMake(BR_HAIR, 0.45f, 2.6f, 0.34f, 0.15f);
  brushMake(BR_THIN, 0.65f, 3.6f, 0.45f, 0.25f);
  brushMake(BR_NORM, 0.95f, 5.0f, 0.50f, 0.30f);
  brushMake(BR_BOLD, 1.25f, 6.4f, 0.55f, 0.35f);
  brushMake(BR_DOT2, 1.30f, 3.6f, 0.50f, 0.80f);
  brushMake(BR_DOT3, 1.90f, 5.0f, 0.50f, 0.85f);
  brushMake(BR_BULB, 2.60f, 8.0f, 0.80f, 0.75f);
  brushMake(BR_HALO, 2.00f, 18.0f, 1.00f, 0.0f, 0.9f);
  brushMake(BR_FOOD, 1.40f, 4.6f, 0.60f, 0.50f);
  brushMake(BR_SPARK, 0.60f, 5.0f, 0.55f, 0.85f);
  brushMake(BR_DUST, 0.70f, 2.4f, 0.35f, 0.20f);
  brushMake(BR_BUMP, 0.80f, 2.6f, 0.45f, 0.55f);
  brushMake(BR_GRAIN, 0.95f, 2.6f, 0.30f, 0.25f);
}

static inline void pxMax(uint16_t &p, int r, int g, int b) {
  int pr = p >> 11, pg = (p >> 5) & 63, pb = p & 31;
  int nr = r >> 3, ng = g >> 2, nb = b >> 3;
  if (nr > pr) pr = nr; if (ng > pg) pg = ng; if (nb > pb) pb = nb;
  p = (uint16_t)((pr << 11) | (pg << 5) | pb);
}

static void seg(RC &rc, float x0, float y0, float x1, float y1, Col c, const Brush &b, float inten = 1.0f) {
  float R = b.R;
  int xa = (int)floorf((x0 < x1 ? x0 : x1) - R), xb = (int)ceilf((x0 > x1 ? x0 : x1) + R);
  int ya = (int)floorf((y0 < y1 ? y0 : y1) - R), yb = (int)ceilf((y0 > y1 ? y0 : y1) + R);
  if (xa < rc.x0) xa = rc.x0; if (xb > rc.x1 - 1) xb = rc.x1 - 1;
  if (ya < rc.y0) ya = rc.y0; if (yb > rc.y1 - 1) yb = rc.y1 - 1;
  if (xa > xb || ya > yb) return;
  int ki = (int)(inten * 256.0f); if (ki > 256) ki = 256; if (ki <= 0) return;
  markRect(rc, xa, ya, xb, yb);
  float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy;
  float inv = L2 > 1e-5f ? 1.0f / L2 : 0.0f;
  const int cr = c.r, cg = c.g, cb = c.b;
  const int wr = 255 - cr, wg = 255 - cg, wb = 255 - cb;
  const float R2 = b.R2, kk = b.k;
  const float L = sqrtf(L2);
  uint32_t cnt = 0;
  for (int y = ya; y <= yb; y++) {
    float py = y + 0.5f - y0;
    float lo = 1e9f, hi = -1e9f;
    float q = R2 - py * py;
    if (q > 0) { float h = sqrtf(q); lo = -h; hi = h; }
    float py1 = py - dy; q = R2 - py1 * py1;
    if (q > 0) { float h = sqrtf(q); if (dx - h < lo) lo = dx - h; if (dx + h > hi) hi = dx + h; }
    if (L > 1e-3f) {
      float sa, sb;
      if (fabsf(dy) > 1e-4f) { sa = (py * dx - R * L) / dy; sb = (py * dx + R * L) / dy; if (sa > sb) { float t = sa; sa = sb; sb = t; } }
      else { if (fabsf(py) < R) { sa = -1e9f; sb = 1e9f; } else { sa = 1; sb = 0; } }
      float ta, tb;
      if (fabsf(dx) > 1e-4f) { ta = (-py * dy) / dx; tb = (L2 - py * dy) / dx; if (ta > tb) { float t = ta; ta = tb; tb = t; } }
      else { float tt = py * dy; if (tt >= 0 && tt <= L2) { ta = -1e9f; tb = 1e9f; } else { ta = 1; tb = 0; } }
      float a = sa > ta ? sa : ta, bnd = sb < tb ? sb : tb;
      if (a <= bnd) { if (a < lo) lo = a; if (bnd > hi) hi = bnd; }
    }
    if (lo > hi) continue;
    int xs = (int)floorf(x0 + lo - 0.5f), xe = (int)ceilf(x0 + hi - 0.5f);
    if (xs < xa) xs = xa; if (xe > xb) xe = xb;
    uint16_t *row = rc.fb + y * SCR_W;
    cnt += (uint32_t)(xe - xs + 1 > 0 ? xe - xs + 1 : 0);
    for (int x = xs; x <= xe; x++) {
      if (rc.clipY && y > rc.clipY[x]) continue;
      float px = x + 0.5f - x0;
      float t = (px * dx + py * dy) * inv;
      t = t < 0 ? 0 : (t > 1 ? 1 : t);
      float ex = px - t * dx, ey = py - t * dy;
      float d2 = ex * ex + ey * ey;
      if (d2 >= R2) continue;
      int i = (int)(d2 * kk);
      int ig = (b.ig[i] * ki) >> 8, ic = (b.ic[i] * ki) >> 8;
      if (!ig && !ic) continue;
      pxMax(row[x], (cr * ig + wr * ic) >> 8, (cg * ig + wg * ic) >> 8, (cb * ig + wb * ic) >> 8);
    }
  }
  rc.ops += cnt;
}
static inline void dot(RC &rc, float x, float y, Col c, const Brush &b, float inten = 1.0f) { seg(rc, x, y, x, y, c, b, inten); }

static void darkDot(RC &rc, float x, float y, float r, float k, const float *yMin) {
  int xa = (int)floorf(x - r), xb = (int)ceilf(x + r), ya = (int)floorf(y - r), yb = (int)ceilf(y + r);
  if (xa < rc.x0) xa = rc.x0; if (xb > rc.x1 - 1) xb = rc.x1 - 1;
  if (ya < rc.y0) ya = rc.y0; if (yb > rc.y1 - 1) yb = rc.y1 - 1;
  if (xa > xb || ya > yb || k <= 0.01f) return;
  markRect(rc, xa, ya, xb, yb);
  float ir = 1.0f / r;
  for (int yy = ya; yy <= yb; yy++) {
    uint16_t *row = rc.fb + yy * SCR_W;
    for (int xx = xa; xx <= xb; xx++) {
      if (yMin && yy < yMin[xx] + 3) continue;
      float dx = (xx + 0.5f - x) * ir, dy = (yy + 0.5f - y) * ir, d2 = dx * dx + dy * dy;
      if (d2 >= 1) continue;
      float w = k * (1 - d2);
      row[xx] = px565Scale(row[xx], (int)(256 * (1 - w)));
    }
  }
  rc.ops += (uint32_t)((xb - xa + 1) * (yb - ya + 1));
}

#define POLY_MAX 100
static void fillPoly(RC &rc, const float *xs, const float *ys, int n, Col c) {
  if (n < 3) return;
  float ymin = ys[0], ymax = ys[0], xmin = xs[0], xmax = xs[0];
  for (int i = 1; i < n; i++) {
    if (ys[i] < ymin) ymin = ys[i]; if (ys[i] > ymax) ymax = ys[i];
    if (xs[i] < xmin) xmin = xs[i]; if (xs[i] > xmax) xmax = xs[i];
  }
  int ya = (int)ceilf(ymin - 0.5f), yb = (int)floorf(ymax - 0.5f);
  if (ya < rc.y0) ya = rc.y0; if (yb > rc.y1 - 1) yb = rc.y1 - 1;
  int mxa = (int)floorf(xmin), mxb = (int)ceilf(xmax);
  if (mxa < rc.x0) mxa = rc.x0; if (mxb > rc.x1 - 1) mxb = rc.x1 - 1;
  markRect(rc, mxa, ya, mxb, yb);
  float xsec[48];
  for (int y = ya; y <= yb; y++) {
    float sy = y + 0.5f; int m = 0;
    for (int i = 0, j = n - 1; i < n; j = i++) {
      float yi = ys[i], yj = ys[j];
      if ((yi <= sy && yj > sy) || (yj <= sy && yi > sy)) {
        if (m < 48) xsec[m++] = xs[i] + (sy - yi) * (xs[j] - xs[i]) / (yj - yi);
      }
    }
    for (int a = 1; a < m; a++) { float v = xsec[a]; int b = a - 1; while (b >= 0 && xsec[b] > v) { xsec[b + 1] = xsec[b]; b--; } xsec[b + 1] = v; }
    uint16_t *row = rc.fb + y * SCR_W;
    for (int k = 0; k + 1 < m; k += 2) {
      int xa = (int)ceilf(xsec[k] - 0.5f), xb = (int)floorf(xsec[k + 1] - 0.5f);
      if (xa < rc.x0) xa = rc.x0; if (xb > rc.x1 - 1) xb = rc.x1 - 1;
      for (int x = xa; x <= xb; x++) pxMax(row[x], c.r, c.g, c.b);
      if (xb >= xa) rc.ops += (uint32_t)(xb - xa + 1);
    }
  }
}

struct Pen {
  RC *rc;
  float ox, oy, s, fx, ca, sa;
  float wA, wK, wP, wU;
  void set(RC *r, float x, float y, float scale, float facing, float ang) {
    rc = r; ox = x; oy = y; s = scale; fx = facing; ca = cosf(ang); sa = sinf(ang);
    wA = 0; wK = 0; wP = 0; wU = 0.2f;
  }
  inline void P(float u, float v, float &x, float &y) const {
    if (wA != 0.0f) { float w = wU - u; if (w > 0) v += wA * w * sinf(wP - wK * u); }
    float lx = u * s * fx, ly = v * s;
    x = ox + lx * ca - ly * sa; y = oy + lx * sa + ly * ca;
  }
};
struct Path {
  float x[POLY_MAX], y[POLY_MAX]; int n;
  void clear() { n = 0; }
  void add(float px, float py) { if (n < POLY_MAX) { x[n] = px; y[n] = py; n++; } }
};
static inline void pAdd(Path &p, const Pen &pen, float u, float v) { float x, y; pen.P(u, v, x, y); p.add(x, y); }
static void pBez(Path &p, const Pen &pen, float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3, int n, bool first = false) {
  for (int i = first ? 0 : 1; i <= n; i++) {
    float t = (float)i / n, it = 1 - t;
    float a = it * it * it, b = 3 * it * it * t, c = 3 * it * t * t, d = t * t * t;
    pAdd(p, pen, a * u0 + b * u1 + c * u2 + d * u3, a * v0 + b * v1 + c * v2 + d * v3);
  }
}
static void pArc(Path &p, const Pen &pen, float cu, float cv, float ru, float rv, float a0, float a1, int n, bool first = true) {
  for (int i = first ? 0 : 1; i <= n; i++) { float a = a0 + (a1 - a0) * i / n; pAdd(p, pen, cu + ru * cosf(a), cv + rv * sinf(a)); }
}
static void strokePath(RC &rc, const Path &p, bool closed, Col c, const Brush &b, float inten = 1.0f) {
  int n = p.n; if (n < 1) return;
  if (n == 1) { dot(rc, p.x[0], p.y[0], c, b, inten); return; }
  int m = closed ? n : n - 1;
  for (int i = 0; i < m; i++) {
    float x0 = p.x[i], y0 = p.y[i], x1 = p.x[(i + 1) % n], y1 = p.y[(i + 1) % n];
    float dx = x1 - x0, dy = y1 - y0; float L = sqrtf(dx * dx + dy * dy);
    int k = (int)(L / 10.0f) + 1;
    for (int j = 0; j < k; j++) {
      float t0 = (float)j / k, t1 = (float)(j + 1) / k;
      seg(rc, x0 + dx * t0, y0 + dy * t0, x0 + dx * t1, y0 + dy * t1, c, b, inten);
    }
  }
}
static inline void fillPath(RC &rc, const Path &p, Col c) { fillPoly(rc, p.x, p.y, p.n, c); }
static void pLine(const Pen &pen, float u0, float v0, float u1, float v1, Col c, const Brush &b, float inten = 1.0f) {
  Path p; p.clear();
  float L = sqrtf((u1 - u0) * (u1 - u0) + (v1 - v0) * (v1 - v0)) * pen.s;
  int k = (int)(L / 9.0f) + 1; if (k > 20) k = 20;
  for (int i = 0; i <= k; i++) { float t = (float)i / k; pAdd(p, pen, u0 + (u1 - u0) * t, v0 + (v1 - v0) * t); }
  strokePath(*pen.rc, p, false, c, b, inten);
}
static inline void pDot(const Pen &pen, float u, float v, Col c, const Brush &b, float inten = 1.0f) {
  float x, y; pen.P(u, v, x, y); dot(*pen.rc, x, y, c, b, inten);
}
static void pBezS(const Pen &pen, float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3, Col c, const Brush &b, int n = 8, float inten = 1.0f) {
  Path p; p.clear(); pBez(p, pen, u0, v0, u1, v1, u2, v2, u3, v3, n, true); strokePath(*pen.rc, p, false, c, b, inten);
}
static void pArcS(const Pen &pen, float cu, float cv, float ru, float rv, float a0, float a1, Col c, const Brush &b, int n = 10, float inten = 1.0f) {
  Path p; p.clear(); pArc(p, pen, cu, cv, ru, rv, a0, a1, n, true); strokePath(*pen.rc, p, false, c, b, inten);
}

// =====================================================================
//  精灵局部变形 (反向映射: 屏幕像素 -> 精灵坐标 -> 变形前的精灵坐标)
//  区域/支点用归一化精灵坐标 (0..1, 不含 PAD), 精灵统一头朝左
// =====================================================================
enum WarpType {
  W_TAIL = 1,   // 尾巴绕尾柄摆动
  W_WAVEV,      // 按列上下波动 (鳗鱼/鱿鱼)
  W_WAVEU,      // 按行左右偏移 (触须飘动)
  W_ROT,        // 矩形区域绕支点转动 (钳子/鳍/灯杆/尾刺/脚蹼)
  W_LEGROT,     // 放射状一排腿交替迈步
  W_SHEAR,      // 左右错动 (腿交替前后摆)
  W_FLAPV,      // 翅膀上下扇动 (魔鬼鱼)
  W_SPREAD,     // 触手张合
  W_STRETCHV,   // 往下拉长/缩短
};
struct Warp { uint8_t t; float u0, v0, u1, v1, pu, pv, amp, k, sp, ph, ramp; };
struct SprAnim { const Warp *w; uint8_t n; float phase, ampK; };
#define WARP_MAX 4
#define WARP_TAB 260

static inline int clampi(int j, int n) { return j < 0 ? 0 : (j >= n ? n - 1 : j); }

static void drawSpriteA(RC &rc, const Sprite &s, float x, float y, float sxs, float sy, float ang,
                        const SprAnim *an, Col c, float I) {
  if (I <= 0.01f) return;
  const int W = s.w, H = s.h;
  const float Wi = (float)(W - 2 * SPR_PAD), Hi = (float)(H - 2 * SPR_PAD);
  struct WT { uint8_t t; float U0, V0, U1, V1, RU0, RV0, RU1, RV1, PU, PV; float c, sn, k; int nc, nr; float colA[WARP_TAB], colB[WARP_TAB]; };
  WT wt[WARP_MAX]; int nw = 0;
  float margin = 1;
  const float BIG = 1e5f;
  if (an) {
    for (int i = 0; i < an->n && nw < WARP_MAX; i++) {
      const Warp &w = an->w[i]; WT &T = wt[nw];
      T.t = w.t;
      float ua = w.u0 < w.u1 ? w.u0 : w.u1, ub = w.u0 < w.u1 ? w.u1 : w.u0;
      float va = w.v0 < w.v1 ? w.v0 : w.v1, vb = w.v0 < w.v1 ? w.v1 : w.v0;
      T.U0 = SPR_PAD + ua * Wi; T.U1 = SPR_PAD + ub * Wi; T.V0 = SPR_PAD + va * Hi; T.V1 = SPR_PAD + vb * Hi;
      T.RU0 = ua <= 0.001f ? -BIG : T.U0; T.RU1 = ub >= 0.999f ? BIG : T.U1;
      T.RV0 = va <= 0.001f ? -BIG : T.V0; T.RV1 = vb >= 0.999f ? BIG : T.V1;
      T.PU = SPR_PAD + w.pu * Wi; T.PV = SPR_PAD + w.pv * Hi;
      float A = w.amp * an->ampK, ph = an->phase * w.sp + w.ph;
      int nc = W < WARP_TAB ? W : WARP_TAB, nr = H < WARP_TAB ? H : WARP_TAB;
      T.nc = nc; T.nr = nr;
      float vs = SPR_PAD + w.v0 * Hi, ve = SPR_PAD + w.v1 * Hi;
      switch (w.t) {
        case W_TAIL: {
          float S = A * sinf(ph), rampPx = w.ramp * Wi;
          for (int j = 0; j < nc; j++) {
            float d = (j + 0.5f - T.PU) / rampPx; d = d < 0 ? 0 : d > 1 ? 1 : d;
            float a = S * d * d * (3 - 2 * d);
            T.colA[j] = cosf(a); T.colB[j] = sinf(a);
          }
          float m = fabsf(A) * (W - T.PU); if (m > margin) margin = m;
        } break;
        case W_WAVEV: {
          float span = T.U1 - T.U0 + 1e-3f;
          for (int j = 0; j < nc; j++) {
            float r = (j + 0.5f - T.U0) / span; r = r < 0 ? 0 : r > 1 ? 1 : r;
            T.colA[j] = A * Wi * r * sinf(ph - w.k * r);
          }
          if (fabsf(A) * Wi > margin) margin = fabsf(A) * Wi;
        } break;
        case W_WAVEU: {
          float span = T.V1 - T.V0 + 1e-3f;
          for (int j = 0; j < nr; j++) {
            float r = (j + 0.5f - T.V0) / span; r = r < 0 ? 0 : r > 1 ? 1 : r;
            T.colA[j] = A * Wi * r * sinf(ph - w.k * r);
          }
          if (fabsf(A) * Wi > margin) margin = fabsf(A) * Wi;
        } break;
        case W_ROT: {
          float a = A * sinf(ph); T.c = cosf(a); T.sn = sinf(a);
          float m = fabsf(a) * (Wi > Hi ? Wi : Hi) * 0.6f; if (m > margin) margin = m;
        } break;
        case W_LEGROT: {
          T.c = A; T.sn = ph; T.k = w.k;
          float m = fabsf(A) * (Wi > Hi ? Wi : Hi) * 0.5f; if (m > margin) margin = m;
        } break;
        case W_SHEAR: {
          for (int j = 0; j < nc; j++) {
            float un = (j + 0.5f - SPR_PAD) / Wi;
            T.colA[j] = A * Wi * sinf(ph + w.k * un);
          }
          for (int j = 0; j < nr; j++) {
            float r = (j + 0.5f - vs) / (ve - vs + 1e-3f); r = r < 0 ? 0 : r > 1 ? 1 : r;
            T.colB[j] = r;
          }
          if (fabsf(A) * Wi > margin) margin = fabsf(A) * Wi;
        } break;
        case W_FLAPV: {
          float S = A * Hi * sinf(ph);
          float ext = fabsf(T.U0 - T.PU) > fabsf(T.U1 - T.PU) ? fabsf(T.U0 - T.PU) : fabsf(T.U1 - T.PU);
          for (int j = 0; j < nc; j++) {
            float r = fabsf(j + 0.5f - T.PU) / (ext + 1e-3f); r = r > 1 ? 1 : r;
            T.colA[j] = S * r * sqrtf(r);
          }
          for (int j = 0; j < nr; j++) {
            float r = (j + 0.5f - ve) / (vs - ve + 1e-3f); r = r < 0 ? 0 : r > 1 ? 1 : r;
            T.colB[j] = r * r * (3 - 2 * r);
          }
          if (fabsf(S) + 2 > margin) margin = fabsf(S) + 2;
        } break;
        case W_SPREAD: {
          float span = T.V1 - T.V0 + 1e-3f;
          for (int j = 0; j < nr; j++) {
            float r = (j + 0.5f - T.V0) / span; r = r < 0 ? 0 : r > 1 ? 1 : r;
            float sc = 1.0f + A * r * sinf(ph - w.k * r);
            if (sc < 0.3f) sc = 0.3f;
            T.colA[j] = 1.0f / sc;
          }
          float m = fabsf(A) * Wi * 0.5f; if (m > margin) margin = m;
        } break;
        case W_STRETCHV: {
          float sc = 1.0f + A * sinf(ph); if (sc < 0.4f) sc = 0.4f;
          T.c = 1.0f / sc;
          float m = (sc - 1.0f) * (Hi - (T.V0 - SPR_PAD)); if (m > margin) margin = m;
        } break;
        default: continue;
      }
      nw++;
    }
  }
  float asx = fabsf(sxs); if (asx < 0.05f) asx = 0.05f;
  float hw = (W * 0.5f + margin) * asx + 1;
  float hh = (H * 0.5f + margin) * sy + 1;
  float ca = cosf(ang), sa = sinf(ang);
  float ex = fabsf(ca) * hw + fabsf(sa) * hh, ey = fabsf(sa) * hw + fabsf(ca) * hh;
  int xa = (int)floorf(x - ex), xb = (int)ceilf(x + ex), ya = (int)floorf(y - ey), yb = (int)ceilf(y + ey);
  if (xa < rc.x0) xa = rc.x0; if (xb > rc.x1 - 1) xb = rc.x1 - 1;
  if (ya < rc.y0) ya = rc.y0; if (yb > rc.y1 - 1) yb = rc.y1 - 1;
  if (xa > xb || ya > yb) return;
  markRect(rc, xa, ya, xb, yb);
  float isx = 1.0f / (fabsf(sxs) < 0.05f ? (sxs < 0 ? -0.05f : 0.05f) : sxs), isy = 1.0f / sy;
  int ki = (int)(I * 256); if (ki > 256) ki = 256;
  const bool occlude = rc.bg && I > 0.6f;
  const int fdim = rc.fillDim;
  const int cr = c.r, cg = c.g, cb = c.b, wr = 255 - cr, wg = 255 - cg, wb = 255 - cb;
  const float cxs = W * 0.5f, cys = H * 0.5f;
  float dux = ca * isx, duy = -sa * isy;
  const float bx0 = -1.0f - margin, bx1 = W + margin, by0 = -1.0f - margin, by1 = H + margin;
  const uint16_t *RGB = s.rgb;
  const float *clipY = rc.clipY;
  for (int py = ya; py <= yb; py++) {
    float ry = py + 0.5f - y;
    float rx0 = xa + 0.5f - x;
    float u = (rx0 * ca + ry * sa) * isx + cxs;
    float v = (-rx0 * sa + ry * ca) * isy + cys;
    uint16_t *row = rc.fb + py * SCR_W;
    const uint16_t *brow = occlude ? rc.bg + py * SCR_W : nullptr;
    for (int px = xa; px <= xb; px++, u += dux, v += duy) {
      if (u < bx0 || v < by0 || u >= bx1 || v >= by1) continue;
      if (clipY && py > clipY[px]) continue;
      float uu = u, vv = v;
      for (int i = 0; i < nw; i++) {
        const WT &T = wt[i];
        bool inR = uu >= T.RU0 && uu <= T.RU1 && vv >= T.RV0 && vv <= T.RV1;
        switch (T.t) {
          case W_TAIL:
            if (uu > T.PU && vv >= T.RV0 && vv <= T.RV1) {
              int j = clampi((int)uu, T.nc);
              float du = uu - T.PU, dv = vv - T.PV, c0 = T.colA[j], s0 = T.colB[j];
              uu = T.PU + du * c0 + dv * s0; vv = T.PV - du * s0 + dv * c0;
            } break;
          case W_WAVEV: if (inR) vv -= T.colA[clampi((int)uu, T.nc)]; break;
          case W_WAVEU: if (inR) uu -= T.colA[clampi((int)vv, T.nr)]; break;
          case W_ROT:
            if (inR) {
              float du = uu - T.PU, dv = vv - T.PV;
              uu = T.PU + du * T.c + dv * T.sn; vv = T.PV - du * T.sn + dv * T.c;
            } break;
          case W_LEGROT:
            if (inR) {
              float du = uu - T.PU, dv = vv - T.PV;
              float a = T.c * sinf(T.sn + T.k * atan2f(dv, fabsf(du)));
              float s0 = a, c0 = 1.0f - 0.5f * a * a;
              uu = T.PU + du * c0 + dv * s0; vv = T.PV - du * s0 + dv * c0;
            } break;
          case W_SHEAR: if (inR) uu -= T.colA[clampi((int)uu, T.nc)] * T.colB[clampi((int)vv, T.nr)]; break;
          case W_FLAPV: if (inR) vv -= T.colA[clampi((int)uu, T.nc)] * T.colB[clampi((int)vv, T.nr)]; break;
          case W_SPREAD: if (vv >= T.V0) uu = T.PU + (uu - T.PU) * T.colA[clampi((int)vv, T.nr)]; break;
          case W_STRETCHV: if (vv >= T.V0) vv = T.V0 + (vv - T.V0) * T.c; break;
        }
      }
      float fu = uu - 0.5f, fv = vv - 0.5f;
      if (fu < -1 || fv < -1 || fu >= W || fv >= H) continue;
      int u0 = (int)floorf(fu), v0 = (int)floorf(fv);
      int wu = (int)((fu - u0) * 256), wv = (int)((fv - v0) * 256);
      bool inU0 = u0 >= 0, inU1 = u0 + 1 < W, inV0 = v0 >= 0, inV1 = v0 + 1 < H;
      int i00 = v0 * W + u0;
      uint8_t b00 = (inV0 && inU0) ? s.d[i00] : 0, b10 = (inV0 && inU1) ? s.d[i00 + 1] : 0;
      uint8_t b01 = (inV1 && inU0) ? s.d[i00 + W] : 0, b11 = (inV1 && inU1) ? s.d[i00 + W + 1] : 0;
      int w00 = (256 - wu) * (256 - wv), w10 = wu * (256 - wv), w01 = (256 - wu) * wv, w11 = wu * wv;
      int fillW = ((b00 & 1) ? w00 : 0) + ((b10 & 1) ? w10 : 0) + ((b01 & 1) ? w01 : 0) + ((b11 & 1) ? w11 : 0);
      if (occlude && fillW > 32768) row[px] = fdim ? px565Scale(brow[px], fdim) : brow[px];
      if (RGB) {
        uint16_t c00 = (inV0 && inU0) ? RGB[i00] : 0, c10 = (inV0 && inU1) ? RGB[i00 + 1] : 0;
        uint16_t c01 = (inV1 && inU0) ? RGB[i00 + W] : 0, c11 = (inV1 && inU1) ? RGB[i00 + W + 1] : 0;
        if (!(c00 | c10 | c01 | c11)) continue;
        int r = ((c00 >> 11) * w00 + (c10 >> 11) * w10 + (c01 >> 11) * w01 + (c11 >> 11) * w11) >> 16;
        int g = (((c00 >> 5) & 63) * w00 + ((c10 >> 5) & 63) * w10 + ((c01 >> 5) & 63) * w01 + ((c11 >> 5) & 63) * w11) >> 16;
        int b = ((c00 & 31) * w00 + (c10 & 31) * w10 + (c01 & 31) * w01 + (c11 & 31) * w11) >> 16;
        pxMax(row[px], ((r * 255 / 31) * ki) >> 8, ((g * 255 / 63) * ki) >> 8, ((b * 255 / 31) * ki) >> 8);
        continue;
      }
      if (!(b00 | b10 | b01 | b11)) continue;
      int L = ((b00 >> 4) * w00 + (b10 >> 4) * w10 + (b01 >> 4) * w01 + (b11 >> 4) * w11) * 17 >> 16;
      int G = (((b00 >> 1) & 7) * w00 + ((b10 >> 1) & 7) * w10 + ((b01 >> 1) & 7) * w01 + ((b11 >> 1) & 7) * w11) * 18 >> 16;
      if (!L && !G) continue;
      int ig = L > G ? L : G, ic = (L * 110) >> 8;
      ig = (ig * ki) >> 8; ic = (ic * ki) >> 8;
      pxMax(row[px], (cr * ig + wr * ic) >> 8, (cg * ig + wg * ic) >> 8, (cb * ig + wb * ic) >> 8);
    }
  }
  rc.ops += (uint32_t)((xb - xa + 1) * (yb - ya + 1));
}
static inline void drawSprite(RC &rc, const Sprite &s, float x, float y, float sxs, float sy, float ang, Col c, float I) {
  drawSpriteA(rc, s, x, y, sxs, sy, ang, nullptr, c, I);
}
static inline void sprPoint(const Sprite &s, float x, float y, float sxs, float sy, float ang, float spx, float spy, float &ox, float &oy) {
  float lx = (spx - s.w * 0.5f) * sxs, ly = (spy - s.h * 0.5f) * sy;
  float ca = cosf(ang), sa = sinf(ang);
  ox = x + lx * ca - ly * sa; oy = y + lx * sa + ly * ca;
}
static inline float sprU(const Sprite &s, float un) { return SPR_PAD + un * (s.w - 2 * SPR_PAD); }
static inline float sprV(const Sprite &s, float vn) { return SPR_PAD + vn * (s.h - 2 * SPR_PAD); }

static void dimRect(RC &rc, int x, int y, int w, int h, int keep, Col tint) {
  int xa = x < rc.x0 ? rc.x0 : x, xb = x + w > rc.x1 ? rc.x1 : x + w;
  int ya = y < rc.y0 ? rc.y0 : y, yb = y + h > rc.y1 ? rc.y1 : y + h;
  markRect(rc, xa, ya, xb - 1, yb - 1);
  int tr = tint.r >> 3, tg = tint.g >> 2, tb = tint.b >> 3;
  for (int yy = ya; yy < yb; yy++) {
    uint16_t *r = rc.fb + yy * SCR_W;
    for (int xx = xa; xx < xb; xx++) {
      uint16_t p = r[xx];
      int pr = ((p >> 11) * keep >> 8) + tr, pg = (((p >> 5) & 63) * keep >> 8) + tg, pb = ((p & 31) * keep >> 8) + tb;
      if (pr > 31) pr = 31; if (pg > 63) pg = 63; if (pb > 31) pb = 31;
      r[xx] = (uint16_t)((pr << 11) | (pg << 5) | pb);
    }
  }
}
static void neonRoundRect(RC &rc, float x, float y, float w, float h, float r, Col c, const Brush &b, float inten = 1.0f) {
  Path p; p.clear();
  const int n = 5; const float PI_ = 3.14159265f;
  const float cx[4] = {x + r, x + w - r, x + w - r, x + r};
  const float cy[4] = {y + r, y + r, y + h - r, y + h - r};
  const float a0[4] = {PI_, 1.5f * PI_, 0.0f, 0.5f * PI_};
  for (int k = 0; k < 4; k++)
    for (int i = 0; i <= n; i++) { float a = a0[k] + 0.5f * PI_ * i / n; p.add(cx[k] + r * cosf(a), cy[k] + r * sinf(a)); }
  strokePath(rc, p, true, c, b, inten);
}

struct TextImg { uint16_t w, h; const uint8_t *a; };
static void blitText(RC &rc, const TextImg &t, int x, int y, Col c, int alpha = 256) {
  int xa = x < rc.x0 ? rc.x0 : x, xb = x + t.w > rc.x1 ? rc.x1 - 1 : x + t.w - 1;
  int ya = y < rc.y0 ? rc.y0 : y, yb = y + t.h > rc.y1 ? rc.y1 - 1 : y + t.h - 1;
  markRect(rc, xa, ya, xb, yb);
  int rowBytes = (t.w + 1) >> 1;
  for (int j = 0; j < t.h; j++) {
    int yy = y + j; if (yy < rc.y0 || yy >= rc.y1) continue;
    uint16_t *row = rc.fb + yy * SCR_W; const uint8_t *src = t.a + j * rowBytes;
    for (int i = 0; i < t.w; i++) {
      int xx = x + i; if (xx < rc.x0 || xx >= rc.x1) continue;
      int a = (i & 1) ? (src[i >> 1] & 15) : (src[i >> 1] >> 4);
      if (!a) continue;
      a = (a * 17 * alpha) >> 8;
      uint16_t p = row[xx];
      int pr = (p >> 11) << 3, pg = ((p >> 5) & 63) << 2, pb = (p & 31) << 3;
      pr += ((c.r - pr) * a) >> 8; pg += ((c.g - pg) * a) >> 8; pb += ((c.b - pb) * a) >> 8;
      row[xx] = rgb565(pr, pg, pb);
    }
  }
}
