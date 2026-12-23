// =====================================================================
//  场景与生物绘制 (v1.4.4)
//  - 海龟/海马/魔鬼鱼/电鳗/珊瑚/章鱼/鱿鱼: 粉笔画精灵
//  - 鲸鱼/海豚/寄居蟹/小丑鱼/龙虾: 线稿精灵;  水母: 霓虹截图精灵
//  - 鲨鱼: 6 帧张嘴/合嘴;  螃蟹: 8 条拱形单线腿;  鮟鱇鱼: 原图颜色 + 重画的牙齿
//  - 鲎: 画在最前面 (从鱼缸玻璃侧面看), 钻进底砂后整只看得到; 甲壳里面压暗; 身后隧道
//  - 海星: 3D 投影, 平趴在沙面上
//  - 潜水员: 水平游泳造型, 浅蓝色, 96 像素长; 整趟朝向固定 (镜像系数只取 +1 / -1, 不会被压扁变形);
//    拎着的龙虾头朝前、尾巴对着潜水员; 受惊只抖一下
//  - 章鱼: 受惊喷墨 —— 墨团中间压暗、边缘淡紫色光
//  - 灯鱼/狮子鱼/脑珊瑚/水草: 程序化霓虹线条
// =====================================================================
#pragma once
#include "world.h"

static const float PI_F = 3.14159265f;
static const Col WHITE_C = {255, 255, 255};
static const Col DIVER_COL = {90, 180, 255};          // 潜水员: 浅蓝色霓虹
#define HOU_FILL_DIM 70                                // 鲎甲壳里面: 背景亮度 x 70/256

#define BG_LIGHT_BANDS 1

// 局部动画表 {类型, u0, v0, u1, v1, 支点u, 支点v, 幅度, 相位系数k, 速度, 相位偏移, 渐变长度}
static const Warp WP_DOLPHIN[] = {{W_TAIL, 0, 0, 1, 1, 0.82f, 0.52f, 0.30f, 0, 1.0f, 0, 0.14f}};
static const Warp WP_WHALE[]   = {{W_TAIL, 0, 0, 1, 0.75f, 0.80f, 0.48f, 0.22f, 0, 1.0f, 0, 0.10f}};
static const Warp WP_SHARK[]   = {{W_TAIL, 0, 0, 1, 1, 0.80f, 0.45f, 0.28f, 0, 1.0f, 0, 0.12f}};
static const Warp WP_CLOWN[]   = {{W_TAIL, 0, 0, 1, 1, 0.80f, 0.50f, 0.40f, 0, 1.3f, 0, 0.10f}};
static const Warp WP_ANGLER[]  = {{W_TAIL, 0, 0.25f, 1, 1, 0.80f, 0.58f, 0.32f, 0, 1.0f, 0, 0.08f},
                                  {W_ROT, 0, 0, 0.36f, 0.30f, 0.33f, 0.30f, 0.08f, 0, 0.45f, 0.7f, 0}};
static const Warp WP_EEL[]     = {{W_WAVEV, 0.12f, 0, 1.0f, 1, 0, 0, 0.045f, 9.0f, 1.6f, 0, 0}};
static const Warp WP_SQUID[]   = {{W_WAVEV, 0.62f, 0, 1.0f, 1, 0, 0, 0.035f, 9.0f, 1.5f, 0, 0}};
static const Warp WP_TURTLE[]  = {{W_SHEAR, 0.05f, 0.58f, 1.0f, 1.0f, 0, 0, 0.06f, 5.0f, 1.0f, 0, 0},
                                  {W_SHEAR, 0.28f, 0.34f, 1.0f, 0.0f, 0, 0, 0.06f, 5.0f, 1.0f, PI_F, 0}};
static const Warp WP_SEAHORSE[] = {{W_ROT, 0.66f, 0.36f, 1.0f, 0.64f, 0.68f, 0.50f, 0.22f, 0, 4.0f, 0, 0},
                                   {W_WAVEU, 0, 0.72f, 1, 1.0f, 0, 0, 0.05f, 3.0f, 0.8f, 0, 0}};
static const Warp WP_JELLY[]   = {{W_SPREAD, 0, 0.42f, 1, 1.0f, 0.50f, 0, 0.18f, 2.0f, 1.0f, 0.6f, 0},
                                  {W_WAVEU, 0, 0.42f, 1, 1.0f, 0, 0, 0.10f, 5.0f, 2.0f, 0, 0}};
static const Warp WP_MANTA[]   = {{W_FLAPV, 0.50f, 0.0f, 1.0f, 0.50f, 0.50f, 0, 0.09f, 0, 1.0f, 0, 0},
                                  {W_FLAPV, 0.0f, 0.90f, 0.44f, 0.40f, 0.44f, 0, 0.09f, 0, 1.0f, 0, 0},
                                  {W_WAVEU, 0.60f, 0.72f, 1.0f, 1.0f, 0, 0, 0.05f, 4.0f, 1.2f, 0, 0}};
static const Warp WP_CRAB[]    = {{W_ROT, 0, 0, 0.30f, 0.80f, 0.27f, 0.70f, 0.12f, 0, 0.5f, 0, 0},
                                  {W_ROT, 0.70f, 0, 1.0f, 0.80f, 0.73f, 0.70f, -0.12f, 0, 0.5f, 0, 0}};
static const Warp WP_LOBSTER[] = {{W_SHEAR, 0.36f, 0.66f, 0.70f, 1.0f, 0, 0, 0.06f, 14.0f, 1.0f, 0, 0},
                                  {W_ROT, 0.84f, 0.25f, 1.0f, 0.85f, 0.84f, 0.55f, 0.10f, 0, 0.6f, 0, 0},
                                  {W_ROT, 0, 0.35f, 0.32f, 0.90f, 0.32f, 0.58f, 0.08f, 0, 0.5f, 1.5f, 0},
                                  {W_ROT, 0, 0, 0.46f, 0.32f, 0.40f, 0.34f, 0.06f, 0, 0.4f, 0.5f, 0}};
static const Warp WP_HERMIT[]  = {{W_SHEAR, 0, 0.60f, 0.62f, 1.0f, 0, 0, 0.06f, 12.0f, 1.0f, 0, 0}};
static const Warp WP_HORSESHOE[] = {{W_ROT, HOU_TAIL_PU, HOU_TAIL_PV - 0.06f, 1.0f, 1.0f, HOU_TAIL_PU, HOU_TAIL_PV, 0.10f, 0, 1.0f, 0, 0}};
static const Warp WP_DIVER[] = {
  {W_ROT, DIVER_FIN[0][0], DIVER_FIN[0][1], DIVER_FIN[0][2], DIVER_FIN[0][3], DIVER_FIN[0][4], DIVER_FIN[0][5], 0.30f, 0, 1.0f, 0, 0},
  {W_ROT, DIVER_FIN[1][0], DIVER_FIN[1][1], DIVER_FIN[1][2], DIVER_FIN[1][3], DIVER_FIN[1][4], DIVER_FIN[1][5], 0.30f, 0, 1.0f, PI_F, 0}};

static void drawBrainCoral(RC &rc, float cx, float by) {
  Col c = mkCol(255, 60, 160), c2 = mkCol(255, 120, 200);
  Path p; p.clear();
  for (int i = 0; i <= 24; i++) { float a = PI_F + PI_F * i / 24; p.add(cx + 38 * cosf(a), by + 30 * sinf(a)); }
  Path f = p; f.add(cx + 38, by + 1); f.add(cx - 38, by + 1);
  fillPath(rc, f, colScale(c, 0.16f));
  strokePath(rc, p, false, c, BR_BOLD);
  for (int r = 0; r < 3; r++) {
    float rx = 30 - r * 9, ry = 23 - r * 7;
    Path q; q.clear();
    for (int i = 0; i <= 28; i++) {
      float a = PI_F + PI_F * i / 28; float w = 1.0f + 0.09f * sinf(i * 1.9f + r);
      q.add(cx + rx * w * cosf(a), by - 2 + ry * w * sinf(a));
    }
    strokePath(rc, q, false, c2, BR_THIN, 0.85f);
  }
}

static void renderBackground(uint16_t *buf) {
  RC rc = {buf, 0, 0, SCR_W, SCR_H, 0, nullptr, nullptr, nullptr, 0};
  for (int y = 0; y < SCR_H; y++) {
    for (int x = 0; x < SCR_W; x++) {
      float r, g, b;
      if (y < WATER_Y) {
        float band = 0.5f + 0.5f * sinf(y * 0.21f) * sinf(x * 0.013f + 1.0f);
        r = 10 + 5 * band; g = 14 + 6 * band; b = 28 + 8 * band;
      } else if (y < SAND_Y + 8) {
        float t = (float)(y - WATER_Y) / (SAND_Y - WATER_Y);
        r = 4 + 3 * (1 - t); g = 13 + 9 * (1 - t); b = 40 + 16 * (1 - t);
        float ray = sinf((x + y * 0.35f) * 0.018f) * sinf((x - y * 0.2f) * 0.007f + 2.0f);
        if (ray > 0.55f) { float k = (ray - 0.55f) * 2.2f * (1 - t); r += 4 * k; g += 9 * k; b += 14 * k; }
#if BG_LIGHT_BANDS
        float hb = expf(-((y - 220) * (y - 220)) / 600.0f) * 0.6f + expf(-((y - 310) * (y - 310)) / 300.0f) * 0.5f;
        r += 5 * hb; g += 8 * hb; b += 12 * hb;
#endif
      } else {
        float t = (float)(y - SAND_Y) / (SCR_H - SAND_Y);
        r = 26 - 12 * t; g = 15 - 7 * t; b = 8 - 4 * t;
      }
      buf[y * SCR_W + x] = rgb565Dither(r, g, b, x, y);
    }
  }
  uint32_t s = 99;
  for (int i = 0; i < 1000; i++) {
    s = hash32(s + i);
    int x = (int)(s % SCR_W);
    float sy = sandY((float)x);
    int y = (int)(sy + 4 + ((s >> 12) % (int)(SCR_H - sy - 5)));
    int br = 90 + ((s >> 20) % 140);
    if (y < SCR_H) buf[y * SCR_W + x] = rgb565(br, br * 55 / 100, br / 6);
    if (((s >> 8) & 7) == 0 && x + 1 < SCR_W && y < SCR_H) buf[y * SCR_W + x + 1] = rgb565(br / 2, br / 4, br / 12);
  }
  float cx = 112, cby = sandY(cx) + 3;
  drawSprite(rc, SPR_CORAL, cx, cby - (SPR_CORAL.h * 0.5f - SPR_PAD), 1.0f, 1.0f, 0, mkCol(255, 110, 170), 1.0f);
  drawBrainCoral(rc, 364, sandY(364) + 1);
  const float peb[] = {200, 214, 318, 470, 10};
  for (float px : peb) dot(rc, px, sandY(px) + 6, mkCol(120, 90, 60), BR_THIN, 0.6f);
  Path sp; sp.clear();
  for (int x = -8; x <= SCR_W + 8; x += 6) sp.add((float)x, sandY((float)x));
  strokePath(rc, sp, false, mkCol(255, 165, 30), BR_BOLD);
}

static inline float waterY(float x) {
  return WATER_Y + 1.6f * sinf(x * 0.045f + g_time * 1.5f) + 1.0f * sinf(x * 0.12f - g_time * 2.2f)
         + g_slosh * sinf(x * 0.022f + g_time * 7.0f);
}
static void drawWater(RC &rc) {
  Path p; p.clear();
  for (int x = -8; x <= SCR_W + 8; x += 6) p.add((float)x, waterY((float)x));
  strokePath(rc, p, false, mkCol(50, 110, 255), BR_BOLD);
}
static void drawBlade(RC &rc, float bx, float h, float w, float ph, float sway) {
  const int N = 16;
  float cx[N + 1], cy[N + 1];
  float by = sandY(bx) + 1;
  for (int i = 0; i <= N; i++) {
    float t = (float)i / N;
    float sw = sway * t * t * sinf(g_time * 0.8f + ph) + 3.0f * t * sinf(t * 7.0f + g_time * 1.6f + ph);
    cx[i] = bx + sw; cy[i] = by - h * t;
  }
  Path L, R; L.clear(); R.clear();
  for (int i = 0; i <= N; i++) {
    float t = (float)i / N;
    int a = i > 0 ? i - 1 : 0, b = i < N ? i + 1 : N;
    float dx = cx[b] - cx[a], dy = cy[b] - cy[a], d = sqrtf(dx * dx + dy * dy) + 1e-3f;
    float nx = -dy / d, ny = dx / d;
    float wid = w * (t < 0.12f ? 0.45f + 4.5f * t : 1.0f) * (1.0f - powf(t, 2.2f));
    wid *= 1.0f + 0.18f * sinf(t * 19.0f + ph);
    L.add(cx[i] + nx * wid, cy[i] + ny * wid);
    R.add(cx[i] - nx * wid, cy[i] - ny * wid);
  }
  Path O; O.clear();
  for (int i = 0; i < L.n; i++) O.add(L.x[i], L.y[i]);
  for (int i = R.n - 1; i >= 0; i--) O.add(R.x[i], R.y[i]);
  Col c = mkCol(40, 255, 110);
  fillPath(rc, O, colScale(c, 0.10f));
  strokePath(rc, O, false, c, BR_NORM);
  Path M; M.clear(); for (int i = 1; i < N - 1; i++) M.add(cx[i], cy[i]);
  strokePath(rc, M, false, mkCol(30, 200, 90), BR_HAIR, 0.6f);
}
static void drawPlantsBack(RC &rc) {
  drawBlade(rc, 22, 160, 6.5f, 0.0f, 10);
  drawBlade(rc, 48, 104, 5.5f, 1.7f, 8);
  drawBlade(rc, 428, 124, 5.5f, 2.6f, 8);
}
static void drawPlantsFront(RC &rc) { drawBlade(rc, 458, 230, 7.0f, 4.1f, 14); }

static void drawBubbles(RC &rc) {
  Col c = mkCol(140, 220, 255);
  for (int i = 0; i < MAX_BUB; i++) if (B[i].alive) {
    const Bub &b = B[i];
    Path p; p.clear();
    for (int k = 0; k <= 8; k++) { float a = k * 2 * PI_F / 8; p.add(b.x + b.r * cosf(a), b.y + b.r * sinf(a)); }
    strokePath(rc, p, false, c, BR_HAIR, 0.85f);
  }
}
static void drawFood(RC &rc) {
  for (int i = 0; i < MAX_FOOD; i++) if (F[i].alive) {
    const Food &f = F[i];
    float k = f.rest ? (f.life < 4 ? f.life / 4 : 1.0f) : 1.0f;
    float tw = 0.85f + 0.15f * sinf(f.ph * 3);
    dot(rc, f.x, f.y, mkCol(255, 185, 70), BR_FOOD, k * tw);
  }
}
static void drawDust(RC &rc) {
  Col c = mkCol(255, 185, 105), cu = mkCol(255, 195, 115);
  for (int i = 0; i < MAX_DUST; i++) if (DS[i].alive) {
    const Dust &d = DS[i];
    float k = 1.0f - d.t / d.life; if (k < 0) k = 0;
    if (d.under) dot(rc, d.x, d.y, cu, BR_GRAIN, 0.45f + 0.55f * k);
    else dot(rc, d.x, d.y, c, BR_DUST, 0.35f + 0.65f * k);
  }
}
static void drawTrails(RC &rc) {
  for (int i = 0; i < MAX_TRAIL; i++) if (TR[i].alive) {
    float k = 0.55f * (1.0f - TR[i].t / TRAIL_LIFE);
    darkDot(rc, TR[i].x, TR[i].y, 8.0f, k, g_sandClip);
  }
}
static void drawInk(RC &rc) {
  for (int i = 0; i < MAX_INK; i++) if (INK[i].alive) {
    const Ink &k = INK[i];
    float t = k.t / INK_LIFE, grow = 0.35f + 0.65f * sqrtf(t);
    float dark = t < 0.15f ? t / 0.15f : 1.0f - (t - 0.15f) / 0.85f;
    if (dark <= 0.01f) continue;
    float R = 34.0f * grow;
    for (int j = 0; j < 6; j++) {
      float ox = (hashf(k.seed + j * 7) - 0.5f) * R * 1.1f, oy = (hashf(k.seed + j * 7 + 3) - 0.5f) * R * 0.8f + t * 6;
      float r = R * (0.45f + 0.3f * hashf(k.seed + j * 7 + 5));
      darkDot(rc, k.x + ox, k.y + oy, r, 0.9f * dark, nullptr);
    }
    Path p; p.clear();
    for (int a = 0; a <= 24; a++) {
      float th = a * 2 * PI_F / 24, wob = 1.0f + 0.18f * sinf(th * 3 + k.seed) + 0.1f * sinf(th * 5 + t * 4);
      p.add(k.x + R * 0.95f * wob * cosf(th), k.y + t * 6 + R * 0.7f * wob * sinf(th));
    }
    strokePath(rc, p, true, mkCol(140, 80, 210), BR_HAIR, 0.8f * dark);
  }
}
static void drawRipples(RC &rc) {
  for (int i = 0; i < MAX_RIP; i++) if (RP[i].alive) {
    const Rip &r = RP[i];
    float rx = 5 + r.t * 34, ry = rx * 0.22f, k = 1.0f - r.t / 1.2f;
    Path p; p.clear();
    for (int j = 0; j <= 18; j++) { float a = j * 2 * PI_F / 18; p.add(r.x + rx * cosf(a), waterY(r.x) + ry * sinf(a)); }
    strokePath(rc, p, false, mkCol(120, 190, 255), BR_THIN, k);
  }
}
static void drawSplash(RC &rc) {
  if (!SPL.on) return;
  float t = SPL.t / 0.7f, k = 1.0f - t;
  float wy = waterY(SPL.x);
  for (int i = 0; i < 7; i++) {
    float a = PI_F * (1.12f + i * 0.127f);
    float L0 = 4 + 10 * t, L1 = L0 + (8 + 5 * (i & 1)) * (0.6f + 0.6f * sinf(PI_F * t));
    seg(rc, SPL.x + L0 * cosf(a), wy + L0 * sinf(a), SPL.x + L1 * cosf(a), wy + L1 * sinf(a), mkCol(160, 215, 255), BR_THIN, k);
  }
}
// 双击的惊吓波纹: 最大约 60 像素, 和实际的惊吓范围一致
static void drawScares(RC &rc) {
  for (int i = 0; i < MAX_SCARE; i++) if (SC[i].alive) {
    const Scare &s = SC[i];
    for (int ring = 0; ring < 2; ring++) {
      float t = s.t - ring * 0.10f; if (t < 0) continue;
      float r = 6 + t * (SCARE_RADIUS - 6) / 0.5f, k = 1.0f - t / 0.5f; if (k <= 0) continue;
      Path p; p.clear();
      int n = (int)(r * 0.3f) + 12; if (n > POLY_MAX - 1) n = POLY_MAX - 1;
      for (int j = 0; j <= n; j++) { float a = j * 2 * PI_F / n; p.add(s.x + r * cosf(a), s.y + r * sinf(a)); }
      strokePath(rc, p, false, mkCol(160, 230, 255), BR_THIN, k * (ring ? 0.5f : 0.9f));
    }
  }
}
static void drawBites(RC &rc) {
  for (int i = 0; i < MAX_BITE; i++) if (BT[i].alive) {
    const Bite &b = BT[i];
    float k = 1.0f - b.t / 0.5f, r = 3 + b.t * 30;
    for (int j = 0; j < 6; j++) { float a = j * PI_F / 3 + 0.4f; dot(rc, b.x + r * cosf(a), b.y + r * sinf(a), b.c, BR_DOT2, k); }
  }
}

static inline float bodyAngle(const Ent &e, float k = 1.0f) { return e.pitch * (e.fx >= 0 ? 1 : -1) * k; }
static void setFishPen(Pen &p, RC &rc, const Ent &e) {
  const SpInfo &s = SP[e.sp];
  float fx = e.fx; if (fabsf(fx) < 0.12f) fx = fx < 0 ? -0.12f : 0.12f;
  p.set(&rc, e.x, e.y, s.len * e.scale, fx, bodyAngle(e));
}
static inline float entInten(const Ent &e) { return 1.0f - (e.fade > 1 ? 1 : e.fade); }
static void eatSpark(RC &rc, const Ent &e, Col c) {
  if (e.eatFlash <= 0) return;
  float mx, my; mouthPos(e, mx, my);
  float k = e.eatFlash / 0.35f; if (k > 1) k = 1;
  float r = 3 + (1 - k) * 5;
  for (int i = 0; i < 4; i++) { float a = i * PI_F / 2 + 0.6f; dot(rc, mx + r * cosf(a), my + r * sinf(a), c, BR_HAIR, k); }
}
static inline float sprSX(const Ent &e) {
  float fx = e.fx; if (fabsf(fx) < 0.12f) fx = fx < 0 ? -0.12f : 0.12f;
  return -fx * e.scale;
}
static inline float swimAmp(const Ent &e) {
  float sp = sqrtf(e.vx * e.vx + e.vy * e.vy) / (SP[e.sp].speed + 1e-3f);
  if (sp > 1.5f) sp = 1.5f;
  return 0.45f + 0.45f * sp;
}

static void drawTetra(RC &rc, const Ent &e) {
  const SpInfo &s = SP[e.sp]; float I = entInten(e);
  Pen p; setFishPen(p, rc, e); p.wA = 0.10f; p.wK = 6; p.wP = e.phase * 2.2f; p.wU = 0.15f;
  Path P; P.clear();
  pBez(P, p, 0.50f, 0.02f, 0.40f, -0.22f, 0.02f, -0.26f, -0.27f, -0.07f, 7, true);
  pAdd(P, p, -0.48f, -0.25f); pAdd(P, p, -0.40f, 0.0f); pAdd(P, p, -0.48f, 0.25f); pAdd(P, p, -0.27f, 0.07f);
  pBez(P, p, -0.27f, 0.07f, 0.02f, 0.26f, 0.40f, 0.22f, 0.50f, 0.02f, 7);
  fillPath(rc, P, colScale(s.col, 0.14f * I));
  strokePath(rc, P, true, s.col, BR_THIN, I);
  pDot(p, 0.30f, -0.05f, s.col2, BR_DOT2, I);
  pLine(p, 0.16f, 0.03f, -0.16f, 0.03f, s.col2, BR_HAIR, 0.8f * I);
  pArcS(p, 0.20f, 0.0f, 0.05f, 0.11f, -1.3f, 1.3f, s.col, BR_HAIR, 5, 0.7f * I);
  eatSpark(rc, e, s.col2);
}
static void drawLion(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_LION]; float I = entInten(e);
  Pen p; setFishPen(p, rc, e); p.wA = 0.04f; p.wK = 4; p.wP = e.phase * 1.5f; p.wU = -0.05f;
  Col c = s.col, c2 = s.col2, w = mkCol(255, 230, 240);
  float fl = sinf(g_time * 1.7f + e.seed) * 0.05f;
  for (int i = 0; i < 9; i++) {
    float a = 1.05f + i * 0.20f + fl;
    float r = 0.52f - fabsf(i - 4) * 0.025f;
    float u1 = 0.10f + r * cosf(a + 0.9f) * 0.95f, v1 = 0.06f + r * sinf(a + 0.2f);
    pLine(p, 0.10f, 0.06f, u1, v1, c2, BR_HAIR, 0.9f * I);
    pDot(p, u1, v1, w, BR_HAIR, I);
  }
  for (int i = 0; i < 11; i++) {
    float u = 0.24f - i * 0.045f;
    float h = 0.16f * sqrtf(fmaxf(0.f, 1 - ((u - 0.08f) / 0.34f) * ((u - 0.08f) / 0.34f)));
    float len = 0.50f - i * 0.022f + 0.04f * sinf(i * 2.3f);
    float tu = u - 0.10f - i * 0.012f + fl * 0.5f, tv = -h - len;
    pLine(p, u, -h, tu, tv, c, BR_HAIR, I);
    pDot(p, tu, tv, w, BR_HAIR, 0.9f * I);
  }
  Path P; P.clear();
  pBez(P, p, 0.42f, 0.02f, 0.36f, -0.15f, 0.06f, -0.19f, -0.22f, -0.07f, 8, true);
  pAdd(P, p, -0.25f, 0.0f);
  pBez(P, p, -0.22f, 0.07f, 0.06f, 0.19f, 0.36f, 0.15f, 0.42f, 0.02f, 8);
  fillPath(rc, P, colScale(c, 0.16f * I));
  for (int i = 0; i < 6; i++) {
    float u = 0.30f - i * 0.09f;
    float h = 0.17f * sqrtf(fmaxf(0.f, 1 - ((u - 0.08f) / 0.33f) * ((u - 0.08f) / 0.33f)));
    pBezS(p, u + 0.02f, -h, u - 0.02f, -h * 0.3f, u - 0.02f, h * 0.3f, u + 0.02f, h, c2, BR_HAIR, 4, 0.9f * I);
  }
  strokePath(rc, P, true, c, BR_NORM, I);
  Path T; T.clear();
  for (int i = 0; i <= 6; i++) { float a = PI_F - 0.65f + i * 0.217f; pAdd(T, p, -0.24f + 0.24f * cosf(a), 0.24f * sinf(a)); }
  strokePath(rc, T, false, c, BR_THIN, I);
  for (int i = 0; i <= 6; i += 2) { float a = PI_F - 0.65f + i * 0.217f; pLine(p, -0.24f, 0, -0.24f + 0.22f * cosf(a), 0.22f * sinf(a), c2, BR_HAIR, 0.8f * I); }
  pLine(p, -0.08f, 0.14f, -0.20f, 0.30f, c, BR_HAIR, I);
  pLine(p, -0.02f, 0.15f, -0.12f, 0.32f, c, BR_HAIR, I);
  pDot(p, 0.31f, -0.04f, w, BR_DOT2, I);
  pLine(p, 0.42f, 0.02f, 0.36f, 0.05f, c, BR_HAIR, I);
  eatSpark(rc, e, c2);
}

#define WN(a) ((uint8_t)(sizeof(a) / sizeof(a[0])))

static void drawSwimSprite(RC &rc, const Ent &e, const Sprite &spr, const Warp *w, uint8_t nw, float pitchK) {
  const SpInfo &s = SP[e.sp];
  SprAnim an = {w, nw, e.phase, swimAmp(e)};
  drawSpriteA(rc, spr, e.x, e.y, sprSX(e), e.scale, bodyAngle(e, pitchK), &an, s.col, entInten(e));
  eatSpark(rc, e, s.col2);
}
static int sharkFrame(const Ent &e) {
  bool closing = e.jawWant < e.jaw - 0.01f;
  if (!closing) return e.jaw < 0.22f ? 0 : (e.jaw < 0.62f ? 1 : 2);
  return e.jaw > 0.62f ? 3 : (e.jaw > 0.22f ? 4 : 5);
}
static void drawShark(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_SHARK];
  const Sprite &spr = *SPR_SHARK_FR[sharkFrame(e)];
  SprAnim an = {WP_SHARK, WN(WP_SHARK), e.phase, swimAmp(e)};
  drawSpriteA(rc, spr, e.x, e.y, sprSX(e), e.scale, bodyAngle(e), &an, s.col, entInten(e));
  eatSpark(rc, e, s.col2);
}
static void drawAngler(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_ANGLER];
  SprAnim an = {WP_ANGLER, WN(WP_ANGLER), e.phase, swimAmp(e)};
  drawSpriteA(rc, SPR_ANGLER, e.x, e.y, sprSX(e), e.scale, bodyAngle(e), &an, s.col, entInten(e));
  eatSpark(rc, e, s.col2);
}
static void drawEel(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_EEL]; float I = entInten(e);
  bool zap = e.zap > 0;
  Col c = zap ? colMix(s.col, s.col2, 0.6f) : s.col;
  float bodyI = I * (zap ? (0.85f + 0.15f * sinf(g_time * 60)) : 1.0f);
  float sxs = sprSX(e), ang = bodyAngle(e, 0.5f);
  SprAnim an = {WP_EEL, WN(WP_EEL), e.phase, swimAmp(e)};
  drawSpriteA(rc, SPR_EEL, e.x, e.y, sxs, e.scale, ang, &an, c, bodyI);
  if (zap) {
    const Sprite &sp = SPR_EEL;
    uint32_t fr = (uint32_t)(g_time * 24.0f);
    for (int k = 0; k < 6; k++) {
      uint32_t h = hash32(e.seed + fr * 131 + k * 7919);
      int iu = 0, iv = 0; bool ok = false;
      for (int t = 0; t < 16 && !ok; t++) {
        iu = (int)(hashf(h + t * 3) * sp.w); iv = (int)(hashf(h + t * 3 + 1) * sp.h);
        ok = (sp.d[iv * sp.w + iu] & 1) != 0;
      }
      if (!ok) continue;
      float ax, ay; sprPoint(sp, e.x, e.y, sxs, e.scale, ang, (float)iu, (float)iv, ax, ay);
      float a = hashf(h + 77) * 2 * PI_F, len = 12 + hashf(h + 78) * 18;
      Path Z; Z.clear(); Z.add(ax, ay);
      for (int q = 1; q <= 4; q++) {
        float t = q / 4.0f;
        Z.add(ax + cosf(a) * len * t + (hashf(h + 10 + q) - 0.5f) * 8, ay + sinf(a) * len * t + (hashf(h + 20 + q) - 0.5f) * 8);
      }
      strokePath(rc, Z, false, mkCol(150, 230, 255), BR_SPARK, I);
    }
  }
  eatSpark(rc, e, s.col2);
}
static void drawJelly(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_JELLY];
  float k = sinf(e.phase);
  float spd = sqrtf(e.vx * e.vx + e.vy * e.vy);
  float ampK = 0.8f + spd * 0.025f; if (ampK > 1.6f) ampK = 1.6f;
  SprAnim an = {WP_JELLY, WN(WP_JELLY), e.phase, ampK};
  drawSpriteA(rc, SPR_JELLY, e.x, e.y, e.scale * (1 - 0.04f * k), e.scale * (1 + 0.04f * k), 0, &an, s.col, entInten(e));
}
static void drawOcto(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_OCTO]; float I = entInten(e);
  float c = sinf(e.phase);
  float open = (1.0f - c) * 0.5f;
  open = open * open * (3 - 2 * open);
  if (e.flee > 0) open *= 0.15f;                    // 受惊逃走: 触手并拢、身体拉长
  float drag = -e.vx * 0.006f;
  if (drag > 0.14f) drag = 0.14f; if (drag < -0.14f) drag = -0.14f;
  Warp w[4] = {
    {W_STRETCHV, 0, 0.45f, 1, 1.0f, 0, 0, 0.30f * (1 - open) - 0.06f * open, 0, 0, PI_F * 0.5f, 0},
    {W_SPREAD,   0, 0.42f, 1, 1.0f, 0.50f, 0, -0.30f + 0.48f * open, 0, 0, PI_F * 0.5f, 0},
    {W_WAVEU,    0, 0.45f, 1, 1.0f, 0, 0, drag, 0, 0, PI_F * 0.5f, 0},
    {W_WAVEU,    0, 0.55f, 1, 1.0f, 0, 0, 0.035f, 7.0f, 1.4f, 0, 0},
  };
  SprAnim an = {w, 4, e.phase, 1.0f};
  float sq = 0.05f * (1 - open);
  drawSpriteA(rc, SPR_OCTO, e.x, e.y, e.scale * (1 - sq), e.scale * (1 + sq), 0, &an, s.col, I);
  eatSpark(rc, e, s.col2);
}
static void drawSeahorse(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_SEAHORSE];
  SprAnim an = {WP_SEAHORSE, WN(WP_SEAHORSE), e.phase, 1.0f};
  drawSpriteA(rc, SPR_SEAHORSE, e.x, e.y, sprSX(e), e.scale, 0.04f * sinf(g_time * 0.9f + e.seed), &an, s.col, entInten(e));
  eatSpark(rc, e, s.col2);
}

#define CRAB_LEG_H 0.70f
static float crabStride(const Ent &e) { return CRAB_BODY_A * 0.40f * e.scale; }
static void crabLeg(RC &rc, float rx, float ry, float tx, float ty, float side, float archH, Col c, float I) {
  float out = fabsf(tx - rx);
  float x1 = rx + side * out * 0.55f, y1 = ry - archH;
  float x2 = tx, y2 = ry - archH * 0.85f;
  float px = rx, py = ry;
  for (int k = 1; k <= 8; k++) {
    float t = k / 8.0f, it = 1 - t;
    float a0 = it * it * it, a1 = 3 * it * it * t, a2 = 3 * it * t * t, a3 = t * t * t;
    float x = a0 * rx + a1 * x1 + a2 * x2 + a3 * tx, y = a0 * ry + a1 * y1 + a2 * y2 + a3 * ty;
    seg(rc, px, py, x, y, c, BR_NORM, I);
    px = x; py = y;
  }
}
static void drawCrab(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_CRAB]; float I = entInten(e);
  const Sprite &spr = SPR_CRAB;
  float sc = e.scale;
  float A = CRAB_BODY_A * sc, Bh = CRAB_BODY_B * sc;
  float ground = e.y + 1;
  float bob = 0.4f * e.walk * fabsf(sinf(e.gait * 2 * PI_F));
  float bcy = ground - Bh * CRAB_LEG_H - Bh - bob, bcx = e.x;
  float scx = bcx - (CRAB_BODY_CX - spr.w * 0.5f) * sc, scy = bcy - (CRAB_BODY_CY - spr.h * 0.5f) * sc;
  static const float ROOT_A[4] = {0.30f, 0.48f, 0.66f, 0.84f};
  static const float TIP_X[4]  = {1.60f, 1.38f, 1.16f, 0.94f};
  static const float ARCH[4]   = {0.75f, 0.62f, 0.50f, 0.38f};
  static const float GAIT_OFF[2][4] = {{0.0f, 0.5f, 0.0f, 0.5f}, {0.5f, 0.0f, 0.5f, 0.0f}};
  float stride = crabStride(e), dir = e.walkDir;
  for (int sd = 0; sd < 2; sd++) {
    float side = sd ? 1.0f : -1.0f;
    for (int i = 0; i < 4; i++) {
      float a = ROOT_A[i] * PI_F * 0.5f;
      float rx = bcx + side * A * 0.95f * cosf(a), ry = bcy + Bh * 0.95f * sinf(a);
      float restX = bcx + side * A * TIP_X[i];
      float p = e.gait + GAIT_OFF[sd][i]; p -= floorf(p);
      float off, lift = 0;
      if (p < 0.6f) off = dir * stride * (0.5f - p / 0.6f);
      else { float w = (p - 0.6f) / 0.4f; off = dir * stride * (-0.5f + w); lift = sinf(PI_F * w) * Bh * 0.7f * e.walk; }
      float tx = restX + off, ty = ground - lift;
      crabLeg(rc, rx, ry, tx, ty, side, Bh * ARCH[i], s.col, I);
    }
  }
  float pinch = e.eatFlash > 0 ? 3.0f : 1.0f;
  SprAnim an = {WP_CRAB, WN(WP_CRAB), g_time * 2.0f * pinch + (e.seed & 15), 1.0f};
  drawSpriteA(rc, spr, scx, scy, sc, sc, 0, &an, s.col, I);
  for (int k = 0; k < 2; k++) {
    float ex = scx + (CRAB_EYES[k][0] - spr.w * 0.5f) * sc, ey = scy + (CRAB_EYES[k][1] - spr.h * 0.5f) * sc;
    dot(rc, ex, ey, WHITE_C, BR_DOT2, I);
  }
  if (e.eatFlash > 0) {
    float k = e.eatFlash / 0.35f; if (k > 1) k = 1;
    for (int i = 0; i < 4; i++) { float a = i * PI_F / 2 + 0.6f; dot(rc, e.x + 7 * cosf(a), e.y - 5 + 7 * sinf(a), s.col2, BR_HAIR, k); }
  }
}

static void bottomEatSpark(RC &rc, const Ent &e, float cy, Col c) {
  if (e.eatFlash <= 0) return;
  float k = e.eatFlash / 0.35f; if (k > 1) k = 1;
  for (int i = 0; i < 4; i++) { float a = i * PI_F / 2 + 0.6f; dot(rc, e.x + 7 * cosf(a), cy + 7 * sinf(a), c, BR_HAIR, k); }
}
static void drawBottomSprite(RC &rc, const Ent &e, const Sprite &spr, const Warp *w, uint8_t nw, bool flips) {
  const SpInfo &s = SP[e.sp];
  float sxs = flips ? sprSX(e) : e.scale;
  float cy = e.y - (spr.h * 0.5f - SPR_PAD) * e.scale + 2;
  SprAnim an = {w, nw, e.phase, e.drop ? 1.0f : 0.12f + 0.88f * e.walk};
  drawSpriteA(rc, spr, e.x, cy, sxs, e.scale, e.drop ? e.pitch : 0, &an, s.col, entInten(e));
  bottomEatSpark(rc, e, e.y - 5, s.col2);
}

static void drawHorseshoe(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_HORSESHOE]; float I = entInten(e);
  const Sprite &spr = SPR_HORSESHOE;
  float sc = e.scale, sxs = sprSX(e);
  float cy = houBodyCY(e);
  float ang = (e.fx >= 0 ? 1.0f : -1.0f) * e.pitch;
  SprAnim an = {WP_HORSESHOE, WN(WP_HORSESHOE), e.phase, 0.30f + 0.70f * e.walk};
  RC r2 = rc; r2.fillDim = HOU_FILL_DIM;
  drawSpriteA(r2, spr, e.x, cy, sxs, sc, ang, &an, s.col, I);
  float ex, ey; sprPoint(spr, e.x, cy, sxs, sc, ang, HOU_EYE_X, HOU_EYE_Y, ex, ey);
  dot(r2, ex, ey, WHITE_C, BR_DOT2, I);
  rc.ops = r2.ops;
  bottomEatSpark(rc, e, e.y - 6, s.col2);
}

#define STAR_SIN_E 0.42f
#define STAR_COS_E 0.906f
static void drawStarfish(RC &rc, const Ent &e) {
  const SpInfo &s = SP[SP_STARFISH]; float I = entInten(e);
  static const float BASE[5] = {0.10f, -0.08f, 0.10f, -0.10f, 0.06f};
  static const float SS[6] = {0.28f, 0.42f, 0.56f, 0.70f, 0.84f, 1.0f};
  static const float BS[3] = {0.42f, 0.60f, 0.78f};
  float R = s.len * 0.5f * e.scale;
  float thick = 1.6f * e.scale;
  float curlAll = e.flee > 0 ? (e.flee * 2.0f > 1 ? 1 : e.flee * 2.0f) : 0;
  float mv = 0.35f + 0.65f * e.walk;
  float ph = e.phase;
  float yaw = 0.17f + (e.seed & 63) * 0.02f + 0.07f * sinf(ph) * e.walk;
  float cx = e.x, cy = e.y - R * STAR_SIN_E * 0.95f + 1.0f;
  Path P; P.clear();
  float bx[5][3], by[5][3];
  for (int i = 0; i < 5; i++) {
    float th0 = yaw + i * 2 * PI_F / 5;
    float wave = sinf(ph - i * 1.2566f);
    float bend = BASE[i] + 0.16f * wave * mv + curlAll * 0.15f;
    float curl = (wave > 0 ? wave : 0) * 0.35f * e.walk + curlAll * 0.55f;
    float cxs[6], czs[6], chs[6], nxs[6], nzs[6], ws[6];
    for (int k = 0; k < 6; k++) {
      float sv = SS[k], th = th0 + bend * sv * sv;
      cxs[k] = cosf(th) * sv * R; czs[k] = sinf(th) * sv * R;
      chs[k] = thick + curl * 0.45f * R * powf(sv, 2.2f);
      nxs[k] = -sinf(th); nzs[k] = cosf(th);
      ws[k] = (0.20f * powf(1 - sv, 0.85f) + 0.045f) * R;
    }
    for (int k = 0; k < 6; k++)
      P.add(cx + cxs[k] - nxs[k] * ws[k], cy + (czs[k] - nzs[k] * ws[k]) * STAR_SIN_E - chs[k] * STAR_COS_E);
    float thT = th0 + bend;
    P.add(cx + cxs[5] + cosf(thT) * 0.045f * R, cy + (czs[5] + sinf(thT) * 0.045f * R) * STAR_SIN_E - chs[5] * STAR_COS_E);
    for (int k = 5; k >= 0; k--)
      P.add(cx + cxs[k] + nxs[k] * ws[k], cy + (czs[k] + nzs[k] * ws[k]) * STAR_SIN_E - chs[k] * STAR_COS_E);
    float thN = th0 + PI_F / 5;
    P.add(cx + cosf(thN) * 0.22f * R, cy + sinf(thN) * 0.22f * R * STAR_SIN_E - thick * STAR_COS_E);
    for (int k = 0; k < 3; k++) {
      float sv = BS[k], th = th0 + bend * sv * sv;
      float h = thick + curl * 0.45f * R * powf(sv, 2.2f);
      bx[i][k] = cx + cosf(th) * sv * R; by[i][k] = cy + sinf(th) * sv * R * STAR_SIN_E - (h + 0.4f * e.scale) * STAR_COS_E;
    }
  }
  fillPath(rc, P, colScale(s.col, 0.20f * I));
  strokePath(rc, P, true, s.col, BR_NORM, I);
  const Brush &bb = R > 30 ? BR_DOT2 : BR_BUMP;
  for (int i = 0; i < 5; i++) for (int k = 0; k < 3; k++) dot(rc, bx[i][k], by[i][k], s.col2, bb, I);
  bottomEatSpark(rc, e, e.y - 4, s.col2);
}

// 潜水员: 朝向固定, 只按倾斜角转; 受惊只抖一下; 拎着的龙虾头朝前
static void drawDiver(RC &rc) {
  if (DV.st == DV_IDLE) return;
  const Sprite &spr = SPR_DIVER;
  float sxs = diverSX();
  float kickK = DV.st == DV_JUMP ? 0.15f : (DV.st == DV_SPIN ? 0.3f : 1.0f);
  SprAnim an = {WP_DIVER, WN(WP_DIVER), DV.kick, kickK};
  float jit = 0;
  if (DV.shock > 0) { float t = 1.0f - DV.shock / DIVER_SHOCK_SEC; jit = 0.22f * sinf(PI_F * t); }
  drawSpriteA(rc, spr, DV.x, DV.y, sxs, 1.0f, DV.ang + jit, &an, DIVER_COL, 1.0f);
  if (DV.shock > 0) {
    float hx, hy; diverPoint(DIVER_REG_X, SPR_PAD + 1, hx, hy);
    float k = DV.shock / DIVER_SHOCK_SEC;
    for (int i = -1; i <= 1; i++) { float a = -PI_F * 0.5f + i * 0.5f; seg(rc, hx + 7 * cosf(a), hy + 7 * sinf(a), hx + 13 * cosf(a), hy + 13 * sinf(a), mkCol(255, 240, 160), BR_THIN, k); }
  }
  if (DV.carry) {
    float cx, cy, lsx, la; carriedLobster(cx, cy, lsx, la);
    SprAnim la_an = {WP_LOBSTER, WN(WP_LOBSTER), g_time * 9.0f, 1.0f};
    RC r2 = rc; r2.bg = nullptr;
    drawSpriteA(r2, SPR_LOBSTER, cx, cy, lsx, DIVER_LOB_SCALE, la, &la_an, SP[SP_LOBSTER].col, 1.0f);
    rc.ops = r2.ops;
  }
}

static void drawEnt(RC &rc, const Ent &e) {
  switch (e.sp) {
    case SP_TETRA: case SP_VIOLET: drawTetra(rc, e); break;
    case SP_LION:     drawLion(rc, e); break;
    case SP_ANGLER:   drawAngler(rc, e); break;
    case SP_EEL:      drawEel(rc, e); break;
    case SP_JELLY:    drawJelly(rc, e); break;
    case SP_OCTO:     drawOcto(rc, e); break;
    case SP_SEAHORSE: drawSeahorse(rc, e); break;
    case SP_CRAB:     drawCrab(rc, e); break;
    case SP_LOBSTER:  drawBottomSprite(rc, e, SPR_LOBSTER, WP_LOBSTER, WN(WP_LOBSTER), true); break;
    case SP_HERMIT:   drawBottomSprite(rc, e, SPR_HERMIT, WP_HERMIT, WN(WP_HERMIT), true); break;
    case SP_HORSESHOE: drawHorseshoe(rc, e); break;
    case SP_STARFISH: drawStarfish(rc, e); break;
    case SP_SHARK:    drawShark(rc, e); break;
    case SP_CLOWN:    drawSwimSprite(rc, e, SPR_CLOWN, WP_CLOWN, WN(WP_CLOWN), 1.0f); break;
    case SP_WHALE:    drawSwimSprite(rc, e, SPR_WHALE, WP_WHALE, WN(WP_WHALE), 0.7f); break;
    case SP_DOLPHIN:  drawSwimSprite(rc, e, SPR_DOLPHIN, WP_DOLPHIN, WN(WP_DOLPHIN), 1.0f); break;
    case SP_SQUID:    drawSwimSprite(rc, e, SPR_SQUID, WP_SQUID, WN(WP_SQUID), 0.6f); break;
    case SP_TURTLE:   drawSwimSprite(rc, e, SPR_TURTLE, WP_TURTLE, WN(WP_TURTLE), 0.6f); break;
    case SP_MANTA:    drawSwimSprite(rc, e, SPR_MANTA, WP_MANTA, WN(WP_MANTA), 0.6f); break;
  }
}
