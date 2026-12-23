// =====================================================================
//  鱼缸世界: 鱼种表, 个体, 饲料, 气泡, 行为模拟
//  v1.3.x: 双击惊吓; 鲨鱼 6 帧捕食 (修复摇头); 鲎 和 海星; 扬起的沙粒
//  v1.4.0: 潜水员 (每 60 秒抓走一只龙虾, 龙虾 10 秒后补回)
//  v1.4.1: 鲎画在最前面、钻进底砂; 双击潜水员放走龙虾; 章鱼喷墨
//  v1.4.2: 潜水员水平游泳造型; 龙虾/寄居蟹/鲎改小; 鲎在底砂里约 48 秒、约 1 分钟钻出一次
//  v1.4.3: 手碰到龙虾背才抓; 受惊只抖一下; 双击惊吓范围缩小到点击位置附近
//  v1.4.4: 潜水员先选好龙虾, 从龙虾的另一边入水 (龙虾在左 -> 从右边跳下), 一路朝同一方向游,
//          全程不掉头、不翻转, 接近龙虾时也不会变形; 手一碰到龙虾背就直接抓走 (不再抖两下)
// =====================================================================
#pragma once
#include "render.h"

#define TANK_L     0
#define TANK_R     480
#define TANK_T     0
#define TANK_B     480
#define WATER_Y    34
#define SAND_Y     420

static inline float sandY(float x) { return SAND_Y + 2.6f * sinf(x * 0.031f) + 1.6f * sinf(x * 0.077f + 1.3f); }
static float g_sandClip[SCR_W];

// ---------- 双击惊吓: 只影响点击位置附近 ----------
#define SCARE_RADIUS     60.0f     // 惊吓半径 (像素), 再加上生物半身长的 30%
#define SCARE_TIME       1.1f      // 受惊逃跑的最长时间 (秒), 离点击点越远越短
#define RESPAWN_SEC      10.0f
#define SHARK_HUNT_CD    12.0f
#define SHARK_HUNT_RANGE 150.0f
#define SHARK_JAW_OPEN_DIST 70.0f
#define SHARK_BITE_DX    20.0f
#define SHARK_BITE_DY    16.0f
#define SHARK_TURN_DEAD  28.0f
#define SHARK_HUNT_GIVEUP 5.0f

// ---------- 鲎 ----------
#define HOU_UNDER_MIN   44.0f      // 每次在底砂里待多久 (秒)  -> 约 1 分钟钻出沙面一次
#define HOU_UNDER_MAX   52.0f
#define HOU_CRAWL_MIN   6.5f       // 钻出沙面后半埋着爬多久 (秒)
#define HOU_CRAWL_MAX   9.5f
#define HOU_UNDER_SPEED 7.0f       // 在底砂里走的速度 (像素/秒)
#define HOU_DEPTH_MIN   16.0f      // 在底砂里时身体中心在沙面下多深 (像素)
#define HOU_DEPTH_MAX   40.0f
#define HOU_SINK_SEC    2.0f
#define HOU_SINK_FAST   0.6f
#define HOU_RISE_SEC    2.0f
#define HOU_TILT        0.21f
#define HOU_SURF_SINK   0.55f      // 在沙面上爬时: 下半身埋在沙面以下的程度
// ---------- 海星 ----------
#define STAR_CURL_SEC   2.0f
// ---------- 潜水员 ----------
#define DIVER_FIRST     20.0f
#define DIVER_PERIOD    60.0f
#define DIVER_JUMP_SEC  1.4f
#define DIVER_SWIM      48.0f
#define DIVER_TOUCH     4.0f       // 手离龙虾背上的抓取点多近算碰到 (像素), 一碰到就抓走
#define DIVER_SPIN_SEC  1.6f
#define DIVER_DIVE_MAX  20.0f      // 下潜超过这么久还没碰到龙虾: 放弃, 空手离开
#define DIVER_AVOID     80.0f
#define DIVER_MAX_TILT  1.10f      // 身体最大倾斜 (弧度)
#define DIVER_NEAR_TILT 0.30f      // 靠近龙虾 (伸手) 时身体最大倾斜, 保持接近水平 (80 像素内开始逐渐放平)
#define DIVER_LOB_SCALE 0.90f
#define DIVER_HIT_R     46.0f      // 双击离潜水员 (或他的手) 多近算点中
#define DIVER_SHOCK_SEC 0.30f      // 受惊只抖一下 (0.3 秒)
#define DROP_SINK       38.0f
// ---------- 章鱼喷墨 ----------
#define INK_LIFE        3.0f
#define INK_CD          4.0f

enum Species {
  SP_TETRA, SP_VIOLET, SP_ANGLER, SP_LION, SP_JELLY, SP_SEAHORSE, SP_CRAB, SP_HERMIT, SP_SHARK,
  SP_EEL, SP_CLOWN, SP_WHALE, SP_DOLPHIN, SP_OCTO, SP_SQUID, SP_TURTLE, SP_LOBSTER, SP_MANTA,
  SP_HORSESHOE, SP_STARFISH, NSP
};
enum Kind { K_SWIM, K_SCHOOL, K_DRIFT, K_HOVER, K_BOTTOM };

struct SpInfo {
  Col col, col2;               // 主色, 辅色 (眼睛/亮点/吃东西闪光)
  float len, speed, yMin, yMax;// 体长(像素), 速度(像素/秒), 活动高度范围 (0 = 水面, 1 = 沙面)
  uint8_t def, mx, kind, layer;// 默认数量, 最多数量, 运动类型, 绘制层
  float appetite, hh, mu, mv;  // 食量, 半高比例, 嘴的位置 (归一化)
};

static const SpInfo SP[NSP] = {
  /*TETRA  */ {{40, 230, 255}, {120, 255, 255}, 20, 46, 0.05f, 0.45f, 5, 12, K_SCHOOL, 9, 1.0f, 0.2f, 0.45f, 0},
  /*VIOLET */ {{235, 70, 255}, {255, 150, 255}, 18, 44, 0.35f, 0.70f, 5, 12, K_SCHOOL, 9, 1.0f, 0.2f, 0.45f, 0},
  /*ANGLER */ {{60, 140, 255}, {170, 215, 255}, 84, 14, 0.50f, 0.82f, 1, 2, K_SWIM, 5, 0.6f, 0, 0.15f, 0.72f},
  /*LION   */ {{255, 60, 140}, {255, 150, 200}, 49, 16, 0.50f, 0.85f, 1, 2, K_SWIM, 6, 0.7f, 0.6f, 0.42f, 0},
  /*JELLY  */ {{235, 80, 255}, {250, 190, 255}, 30, 8, 0.05f, 0.50f, 1, 4, K_DRIFT, 7, 0.0f, 0, 0.50f, 0.40f},
  /*SEAHRS */ {{255, 200, 40}, {255, 235, 130}, 41, 8, 0.55f, 0.85f, 1, 3, K_HOVER, 8, 0.5f, 0, 0.02f, 0.27f},
  /*CRAB   */ {{255, 70, 120}, {255, 190, 210}, 41, 16, 1.0f, 1.0f, 1, 3, K_BOTTOM, 3, 0.6f, 0, 0.50f, 0.50f},
  /*HERMIT */ {{255, 210, 70}, {255, 240, 160}, 29, 6, 1.0f, 1.0f, 1, 3, K_BOTTOM, 3, 0.4f, 0, 0.20f, 0.70f},
  /*SHARK  */ {{80, 230, 230}, {200, 255, 255}, 117, 34, 0.05f, 0.65f, 1, 2, K_SWIM, 2, 0.7f, 0, 0.06f, 0.62f},
  /*EEL    */ {{100, 170, 255}, {200, 255, 255}, 96, 20, 0.50f, 0.92f, 1, 2, K_SWIM, 4, 0.6f, 0, 0.02f, 0.50f},
  /*CLOWN  */ {{255, 140, 50}, {255, 255, 255}, 20, 30, 0.50f, 0.85f, 2, 6, K_SWIM, 8, 1.0f, 0, 0.03f, 0.55f},
  /*WHALE  */ {{180, 140, 255}, {225, 205, 255}, 194, 12, 0.22f, 0.55f, 1, 1, K_SWIM, 0, 0.3f, 0, 0.02f, 0.40f},
  /*DOLPHN */ {{90, 170, 255}, {190, 225, 255}, 96, 40, 0.05f, 0.70f, 1, 3, K_SWIM, 2, 0.6f, 0, 0.02f, 0.72f},
  /*OCTO   */ {{255, 110, 190}, {255, 180, 225}, 47, 8, 0.45f, 0.80f, 1, 2, K_DRIFT, 6, 0.5f, 0, 0.50f, 0.55f},
  /*SQUID  */ {{255, 220, 70}, {255, 245, 160}, 59, 26, 0.05f, 0.75f, 1, 3, K_SWIM, 5, 0.6f, 0, 0.60f, 0.50f},
  /*TURTLE */ {{130, 240, 90}, {205, 255, 160}, 72, 12, 0.20f, 0.85f, 1, 2, K_SWIM, 4, 0.5f, 0, 0.05f, 0.25f},
  /*LOBSTR */ {{255, 90, 100}, {255, 170, 170}, 48, 10, 1.0f, 1.0f, 1, 2, K_BOTTOM, 3, 0.5f, 0, 0.05f, 0.55f},
  /*MANTA  */ {{200, 120, 255}, {235, 195, 255}, 60, 16, 0.05f, 0.70f, 1, 2, K_SWIM, 4, 0.5f, 0, 0.30f, 0.30f},
  /*HORSE  */ {{80, 235, 200}, {200, 255, 240}, 56, 4, 1.0f, 1.0f, 1, 2, K_BOTTOM, 9, 0.4f, 0, 0.08f, 0.80f},
  /*STAR   */ {{255, 130, 60}, {255, 225, 150}, 34, 2, 1.0f, 1.0f, 1, 3, K_BOTTOM, 3, 0.4f, 0.15f, 0, 0},
};

static const Sprite *const SPRITE_OF[NSP] = {
  nullptr, nullptr, &SPR_ANGLER, nullptr, &SPR_JELLY, &SPR_SEAHORSE, &SPR_CRAB, &SPR_HERMIT, &SPR_SHARK,
  &SPR_EEL, &SPR_CLOWN, &SPR_WHALE, &SPR_DOLPHIN, &SPR_OCTO, &SPR_SQUID, &SPR_TURTLE, &SPR_LOBSTER, &SPR_MANTA,
  &SPR_HORSESHOE, nullptr,
};

struct Settings { uint8_t count[NSP]; uint8_t bright; uint8_t shake; uint8_t diver; };
static Settings g_set;
static void settingsDefault(Settings &s) {
  for (int i = 0; i < NSP; i++) s.count[i] = SP[i].def;
  s.bright = 100; s.shake = 2; s.diver = 1;
}

static uint32_t g_rng = 0x1234567;
static inline uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float frand() { return (rnd() & 0xFFFFFF) / 16777216.0f; }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16; return x; }
static inline float hashf(uint32_t x) { return (hash32(x) & 0xFFFF) / 65536.0f; }

#define MAX_ENT 80
struct Ent {
  bool alive, leaving;
  uint8_t sp;
  float x, y, vx, vy, fx;
  float tx, ty, tTimer;
  float phase, walk, gait, walkDir;
  float hunger, dash, zap, zapCd;
  float flee, fdx, fdy;
  float scale, fade, eatFlash, blowCd, pitch;
  float huntCd;
  float huntT;
  float jaw, jawWant;
  float inkCd;
  bool  drop;                                   // 龙虾: 被潜水员松手后正在往下沉
  float bury, bTimer, dustT, trailX;
  float hDepth, hDepthT, hGoalX, hDepthTimer;
  uint8_t bState, bFast;
  int8_t huntLeft, prey;
  uint32_t seed;
};
static Ent E[MAX_ENT];

static inline float halfW(int sp, float scale) {
  const Sprite *s = SPRITE_OF[sp];
  return s ? (s->w * 0.5f - SPR_PAD) * scale : SP[sp].len * 0.5f * scale;
}
static inline float halfH(int sp, float scale) {
  const Sprite *s = SPRITE_OF[sp];
  return s ? (s->h * 0.5f - SPR_PAD) * scale : SP[sp].len * SP[sp].hh * scale;
}
static inline bool spriteFlips(int sp) { return SP[sp].kind != K_DRIFT && sp != SP_CRAB; }

#define MAX_FOOD 60
struct Food { bool alive; float x, y, vx, life, ph; bool rest; };
static Food F[MAX_FOOD];
#define MAX_BUB 40
struct Bub { bool alive; float x, y, r, ph; };
static Bub B[MAX_BUB];
#define MAX_RIP 8
struct Rip { bool alive; float x, y, t; };
static Rip RP[MAX_RIP];
#define MAX_SCARE 4
struct Scare { bool alive; float x, y, t; };
static Scare SC[MAX_SCARE];
#define MAX_BITE 6
struct Bite { bool alive; float x, y, t; Col c; };
static Bite BT[MAX_BITE];
#define MAX_RESPAWN 24
struct Respawn { bool alive; uint8_t sp; float t; };
static Respawn RS[MAX_RESPAWN];
#define MAX_DUST 72
struct Dust { bool alive, under; float x, y, vx, vy, t, life; };
static Dust DS[MAX_DUST];
#define MAX_TRAIL 48
struct Trail { bool alive; float x, y, t; };
static Trail TR[MAX_TRAIL];
#define TRAIL_LIFE 5.0f
#define MAX_INK 3
struct Ink { bool alive; float x, y, t; uint32_t seed; };
static Ink INK[MAX_INK];

enum DiverState { DV_IDLE, DV_JUMP, DV_DIVE, DV_SPIN, DV_RISE, DV_EXIT };
struct Diver {
  uint8_t st;
  float x, y, vx, vy;
  float ang;               // 身体倾斜 (弧度): 0 = 水平
  float face;              // +1 = 头朝右 (原图方向), -1 = 镜像头朝左; v1.4.4: 整趟固定 = side, 不翻转
  float t, kick, bubT;
  float jx0, jy0, jx1, jy1, side;   // side: +1 从左边入水、往右游、从右边离开; -1 反过来
  int8_t prey;
  bool carry, fled;
  float shock;
};
static Diver DV;
static float g_diverT = DIVER_FIRST;
struct Splash { bool on; float x, t; };
static Splash SPL;
static int g_diverTrips = 0, g_lobstersTaken = 0, g_lobstersSaved = 0;
static float g_grabDist = -1;            // 测试用: 最后一次抓住时, 手离抓取点多远

static float g_time = 0, g_slosh = 0, g_shakeMsg = 0, g_hint = 8.0f;
static float g_schoolTx[NSP], g_schoolTy[NSP], g_schoolT[NSP];

static inline float yLevel(const SpInfo &s, float f) { (void)s; return WATER_Y + 22 + (SAND_Y - 26 - WATER_Y - 22) * f; }

static inline void mouthPos(const Ent &e, float &mx, float &my) {
  const SpInfo &s = SP[e.sp];
  const Sprite *spr = SPRITE_OF[e.sp];
  if (spr) {
    float fx = spriteFlips(e.sp) ? e.fx : -1.0f;
    mx = e.x + (s.mu - 0.5f) * (spr->w - 2 * SPR_PAD) * e.scale * (-fx);
    my = e.y + (s.mv - 0.5f) * (spr->h - 2 * SPR_PAD) * e.scale;
  } else {
    float L = s.len * e.scale;
    mx = e.x + e.fx * L * s.mu; my = e.y + L * s.mv;
  }
}

static void spawnBubble(float x, float y, float r) {
  for (int i = 0; i < MAX_BUB; i++) if (!B[i].alive) { B[i] = {true, x, y, r, frand() * 6.28f}; return; }
}
static void spawnRipple(float x, float y) {
  for (int i = 0; i < MAX_RIP; i++) if (!RP[i].alive) { RP[i] = {true, x, y, 0}; return; }
}
static void spawnFood(float x, float y) {
  if (x < TANK_L + 10) x = TANK_L + 10; if (x > TANK_R - 10) x = TANK_R - 10;
  if (y < WATER_Y + 2) y = WATER_Y + 2;
  for (int i = 0; i < MAX_FOOD; i++) if (!F[i].alive) { F[i] = {true, x, y, frange(-6, 6), 25.0f, frand() * 6.28f, false}; return; }
}
static void spawnDust(float x, float spread, int n, float up) {
  for (int k = 0; k < n; k++)
    for (int i = 0; i < MAX_DUST; i++) if (!DS[i].alive) {
      float px = x + frange(-spread, spread);
      DS[i] = {true, false, px, sandY(px) - 1, frange(-10, 10), -frange(up * 0.5f, up), 0, frange(0.6f, 1.3f)};
      break;
    }
}
static void spawnGrain(float cx, float cy, float ax, float ay, float frontX, int n) {
  for (int k = 0; k < n; k++)
    for (int i = 0; i < MAX_DUST; i++) if (!DS[i].alive) {
      float a = frand() * 6.2831853f;
      float ca = cosf(a), sa = sinf(a);
      if (frontX != 0 && frand() < 0.5f && ca * frontX < 0) ca = -ca;
      float px = cx + ax * ca * frange(0.95f, 1.15f), py = cy + ay * sa * frange(0.95f, 1.2f);
      int ix = (int)px; if (ix < 0) ix = 0; if (ix > SCR_W - 1) ix = SCR_W - 1;
      if (py < g_sandClip[ix] + 2) py = g_sandClip[ix] + 2 + frand() * 3;
      float sp = frange(5, 12);
      DS[i] = {true, true, px, py, ca * sp, sa * sp * 0.7f, 0, frange(0.5f, 1.1f)};
      break;
    }
}
static void addTrail(float x, float y) {
  int best = 0; float bt = -1;
  for (int i = 0; i < MAX_TRAIL; i++) {
    if (!TR[i].alive) { best = i; break; }
    if (TR[i].t > bt) { bt = TR[i].t; best = i; }
  }
  TR[best] = {true, x, y, 0};
}
static void spawnInk(float x, float y) {
  int best = 0; float bt = -1;
  for (int i = 0; i < MAX_INK; i++) { if (!INK[i].alive) { best = i; break; } if (INK[i].t > bt) { bt = INK[i].t; best = i; } }
  INK[best] = {true, x, y, 0, rnd()};
}

static void entInit(Ent &e, int sp, bool enterFromSide) {
  memset(&e, 0, sizeof(e));
  const SpInfo &s = SP[sp];
  e.alive = true; e.sp = (uint8_t)sp; e.seed = rnd(); e.prey = -1;
  e.scale = SPRITE_OF[sp] ? frange(0.95f, 1.04f) : frange(0.92f, 1.08f);
  if (sp == SP_WHALE) e.scale = 1.0f;
  e.hunger = frange(0.2f, 0.6f);
  e.zapCd = frange(4, 9); e.blowCd = frange(3, 8); e.dash = frange(6, 14);
  e.huntCd = frange(4, 8);
  e.phase = frand() * 6.28f;
  e.gait = frand(); e.walkDir = frand() < 0.5f ? -1 : 1;
  float hw = halfW(sp, e.scale);
  if (s.kind == K_BOTTOM) {
    e.x = frange(TANK_L + hw + 10, TANK_R - hw - 10);
    e.y = sandY(e.x); e.fx = frand() < 0.5f ? -1 : 1; e.tx = e.x; e.fade = 0;
    e.trailX = e.x;
    if (sp == SP_HORSESHOE) {
      e.bState = 2; e.bury = 1; e.bTimer = frange(8, HOU_UNDER_MAX);
      e.hDepth = e.hDepthT = frange(HOU_DEPTH_MIN, HOU_DEPTH_MAX);
      e.hGoalX = frange(TANK_L + 40, TANK_R - 40); e.hDepthTimer = frange(3, 7);
    }
    return;
  }
  e.y = yLevel(s, frange(s.yMin, s.yMax));
  if (enterFromSide && s.kind != K_DRIFT) {
    bool left = frand() < 0.5f;
    e.x = left ? TANK_L - hw - 4 : TANK_R + hw + 4;
    e.vx = left ? s.speed : -s.speed; e.fx = left ? 1 : -1; e.fade = 1;
    e.tx = left ? frange(150, 300) : frange(180, 330); e.ty = e.y; e.tTimer = 6;
  } else {
    e.x = frange(TANK_L + hw + 10, TANK_R - hw - 10);
    e.fx = frand() < 0.5f ? -1 : 1; e.vx = e.fx * s.speed * 0.5f; e.fade = enterFromSide ? 1 : 0;
    e.tx = e.x; e.ty = e.y; e.tTimer = 0;
  }
  if (sp == SP_SEAHORSE) { e.x = frange(380, 440); e.fx = -1; e.y = yLevel(s, 0.7f); e.tx = e.x; e.ty = e.y; }
  if (sp == SP_CLOWN) { e.tx = 364 + frange(-30, 30); e.ty = 370; }
}

static int countAlive(int sp) { int n = 0; for (int i = 0; i < MAX_ENT; i++) if (E[i].alive && E[i].sp == sp && !E[i].leaving) n++; return n; }
static int countPending(int sp) { int n = 0; for (int i = 0; i < MAX_RESPAWN; i++) if (RS[i].alive && RS[i].sp == sp) n++; return n; }

static void syncPopulation(bool initial) {
  for (int sp = 0; sp < NSP; sp++) {
    int want = g_set.count[sp], have = countAlive(sp) + countPending(sp);
    while (have < want) {
      int slot = -1; for (int i = 0; i < MAX_ENT; i++) if (!E[i].alive) { slot = i; break; }
      if (slot < 0) break;
      entInit(E[slot], sp, !initial && SP[sp].kind != K_BOTTOM && SP[sp].kind != K_HOVER);
      if (SP[sp].kind == K_SCHOOL && initial) {
        int lead = -1; for (int i = 0; i < MAX_ENT; i++) if (i != slot && E[i].alive && E[i].sp == sp) { lead = i; break; }
        if (lead >= 0) { E[slot].x = E[lead].x + frange(-25, 25); E[slot].y = E[lead].y + frange(-14, 14); E[slot].fx = E[lead].fx; }
      }
      have++;
    }
    for (int i = 0; i < MAX_RESPAWN && have > want; i++) if (RS[i].alive && RS[i].sp == sp) { RS[i].alive = false; have--; }
    while (have > want) {
      for (int i = MAX_ENT - 1; i >= 0; i--) if (E[i].alive && E[i].sp == sp && !E[i].leaving) {
        E[i].leaving = true; E[i].fade = 0;
        E[i].tx = (E[i].x < 240) ? TANK_L - 250 : TANK_R + 250; E[i].ty = E[i].y; break;
      }
      have--;
    }
  }
}

static void worldInit() {
  memset(E, 0, sizeof(E)); memset(F, 0, sizeof(F)); memset(B, 0, sizeof(B)); memset(RP, 0, sizeof(RP));
  memset(SC, 0, sizeof(SC)); memset(BT, 0, sizeof(BT)); memset(RS, 0, sizeof(RS)); memset(DS, 0, sizeof(DS));
  memset(TR, 0, sizeof(TR)); memset(INK, 0, sizeof(INK));
  memset(&DV, 0, sizeof(DV)); DV.prey = -1; DV.face = 1; memset(&SPL, 0, sizeof(SPL));
  g_diverT = DIVER_FIRST;
  for (int x = 0; x < SCR_W; x++) g_sandClip[x] = sandY(x + 0.5f) - 0.5f;
  for (int i = 0; i < NSP; i++) { g_schoolTx[i] = frange(80, 400); g_schoolTy[i] = yLevel(SP[i], frange(SP[i].yMin, SP[i].yMax)); g_schoolT[i] = 0; }
  g_schoolTx[SP_TETRA] = 60; g_schoolTy[SP_TETRA] = 90;
  g_schoolTx[SP_VIOLET] = 290; g_schoolTy[SP_VIOLET] = 300;
  syncPopulation(true);
  int k[NSP] = {0};
  for (int i = 0; i < MAX_ENT; i++) if (E[i].alive) {
    Ent &e = E[i]; int n = k[e.sp]++;
    switch (e.sp) {
      case SP_TETRA:  e.x = 36 + (n % 3) * 22 + frange(-4, 4); e.y = 76 + (n / 3) * 16 + (n % 2) * 7; e.fx = (n % 2) ? 1 : -1; break;
      case SP_VIOLET: e.x = 280 + (n % 3) * 16; e.y = 296 + (n / 3) * 13 + (n % 2) * 6; e.fx = -1; break;
      case SP_ANGLER: if (!n) { e.x = 76; e.y = 296; e.fx = 1; } break;
      case SP_LION:   if (!n) { e.x = 214; e.y = 330; e.fx = -1; } break;
      case SP_JELLY:  if (!n) { e.x = 140; e.y = 80; } break;
      case SP_SEAHORSE: if (!n) { e.x = 446; e.y = 318; e.fx = -1; } break;
      case SP_CRAB:   if (!n) { e.x = 258; } break;
      case SP_HERMIT: if (!n) { e.x = 196; } break;
      case SP_LOBSTER: if (!n) { e.x = 320; e.fx = -1; } break;
      case SP_SHARK:  if (!n) { e.x = 372; e.y = 76; e.fx = -1; } break;
      case SP_EEL:    if (!n) { e.x = 200; e.y = 386; e.fx = 1; } break;
      case SP_CLOWN:  e.x = 352 + n * 18; e.y = 372 - n * 10; e.fx = n % 2 ? 1 : -1; break;
      case SP_WHALE:  if (!n) { e.x = 150; e.y = 182; e.fx = 1; } break;
      case SP_DOLPHIN: if (!n) { e.x = 380; e.y = 270; e.fx = -1; } break;
      case SP_OCTO:   if (!n) { e.x = 405; e.y = 360; } break;
      case SP_SQUID:  if (!n) { e.x = 248; e.y = 84; e.fx = -1; } break;
      case SP_TURTLE: if (!n) { e.x = 290; e.y = 205; e.fx = 1; } break;
      case SP_MANTA:  if (!n) { e.x = 400; e.y = 160; e.fx = -1; } break;
      case SP_HORSESHOE: if (!n) { e.x = 150; e.fx = 1; e.walkDir = 1; } break;
      case SP_STARFISH:  if (!n) { e.x = 290; } break;
    }
    if (SP[e.sp].kind == K_BOTTOM) { e.y = sandY(e.x); e.trailX = e.x; }
    e.tx = e.x; e.ty = e.y; e.vx = e.fx * SP[e.sp].speed * 0.4f;
  }
}

static void feedAt(float x, float y) {
  int n = 3 + (rnd() % 3);
  float yy = y < WATER_Y + 4 ? WATER_Y + 4 : y;
  if (yy > SAND_Y - 20) yy = WATER_Y + 4;
  for (int i = 0; i < n; i++) spawnFood(x + frange(-12, 12), yy + frange(-4, 4));
  spawnRipple(x, WATER_Y);
}
static void diverRelease();
static bool diverHit(float x, float y);
// 双击惊吓: 只吓到点击位置附近 (SCARE_RADIUS + 生物半身长 30%) 的生物, 离得越远逃得越短
static int scareAt(float x, float y) {
  for (int i = 0; i < MAX_SCARE; i++) if (!SC[i].alive) { SC[i] = {true, x, y, 0}; break; }
  int n = 0;
  if (DV.carry && !DV.fled && diverHit(x, y)) { diverRelease(); n++; }     // 拎着龙虾: 抖一下松手
  for (int i = 0; i < MAX_ENT; i++) {
    Ent &e = E[i];
    if (!e.alive || e.leaving || e.drop) continue;
    if (DV.st != DV_IDLE && i == DV.prey) continue;
    float rx = e.x - x, ry = e.y - y;
    float r = sqrtf(rx * rx + ry * ry);
    float reach = SCARE_RADIUS + halfW(e.sp, e.scale) * 0.3f;
    if (r > reach) continue;
    if (r < 1) { rx = frand() < 0.5f ? -1 : 1; ry = -0.3f; r = 1.05f; }
    e.fdx = rx / r; e.fdy = ry / r;
    if (SP[e.sp].kind == K_BOTTOM) e.fdy = 0;
    e.flee = SCARE_TIME * (1.0f - 0.6f * r / reach) + 0.25f;
    if (e.sp == SP_STARFISH) e.flee = STAR_CURL_SEC;
    if (e.sp == SP_OCTO) {
      e.flee = 2.0f;
      if (e.inkCd <= 0) { spawnInk(e.x - e.fdx * 6, e.y + halfH(SP_OCTO, e.scale) * 0.55f); e.inkCd = INK_CD; }
    }
    e.tTimer = 0; e.prey = -1; e.jawWant = 0;
    n++;
  }
  return n;
}
static void feedShake(float strength) {
  int n = 8 + (int)(strength * 6); if (n > 18) n = 18;
  for (int i = 0; i < n; i++) spawnFood(frange(TANK_L + 30, TANK_R - 30), WATER_Y + frange(2, 10));
  g_slosh = 6.0f; g_shakeMsg = 1.6f;
  for (int i = 0; i < MAX_ENT; i++) if (E[i].alive && SP[E[i].sp].kind != K_BOTTOM) { E[i].flee = 0.8f; E[i].fdx = E[i].fdy = 0; }
  for (int i = 0; i < 4; i++) spawnRipple(frange(40, 440), WATER_Y);
}
static inline void fleeDir(const Ent &e, float &dx, float &dy) {
  if (e.fdx != 0 || e.fdy != 0) { dx = e.fdx; dy = e.fdy; return; }
  dx = cosf((float)(e.seed & 1023)); dy = sinf((float)(e.seed & 255));
}
static int nearestFood(float x, float y, float range, bool restOnly) {
  int best = -1; float bd = range * range;
  for (int i = 0; i < MAX_FOOD; i++) if (F[i].alive) {
    if (restOnly != F[i].rest) continue;
    float dx = F[i].x - x, dy = F[i].y - y, d = dx * dx + dy * dy;
    if (d < bd) { bd = d; best = i; }
  }
  return best;
}
static inline void eat(Ent &e, int fi, float amount) { F[fi].alive = false; e.hunger -= amount; e.eatFlash = 0.35f; if (e.hunger < 0) e.hunger = 0; }

static inline void avoidDiver(const Ent &e, float spd, float &dvx, float &dvy) {
  if (DV.st == DV_IDLE || DV.st == DV_JUMP || DV.y < WATER_Y) return;
  float rx = e.x - DV.x, ry = e.y - DV.y, r2 = rx * rx + ry * ry;
  if (r2 < DIVER_AVOID * DIVER_AVOID) {
    float r = sqrtf(r2) + 1, k = 1.0f - r / DIVER_AVOID;
    dvx += rx / r * spd * 2.0f * k; dvy += ry / r * spd * 1.6f * k;
  }
}

static void sharkBite(Ent &shark, int pi) {
  Ent &p = E[pi];
  for (int i = 0; i < MAX_BITE; i++) if (!BT[i].alive) { BT[i] = {true, p.x, p.y, 0, SP[p.sp].col}; break; }
  for (int i = 0; i < MAX_RESPAWN; i++) if (!RS[i].alive) { RS[i] = {true, p.sp, RESPAWN_SEC}; break; }
  p.alive = false;
  shark.eatFlash = 0.5f; shark.hunger = 0;
  shark.huntLeft--; shark.prey = -1;
  shark.jawWant = 0;
  if (shark.huntLeft <= 0) shark.huntCd = SHARK_HUNT_CD + frange(0, 6);
  for (int i = 0; i < MAX_ENT; i++) {
    Ent &o = E[i];
    if (!o.alive || SP[o.sp].kind != K_SCHOOL) continue;
    float rx = o.x - shark.x, ry = o.y - shark.y, r = sqrtf(rx * rx + ry * ry) + 1;
    if (r < 130) { o.flee = 1.2f; o.fdx = rx / r; o.fdy = ry / r; }
  }
}

// 鲨鱼捕食 (猎物在身前就保持朝向; 嘴前后上下一定范围都能咬到; 追 5 秒没咬到就放弃)
static float sharkFace(const Ent &e) { return e.fx >= 0 ? 1.0f : -1.0f; }
static bool sharkHunt(Ent &e, float dt, float &tx, float &ty, float &spd) {
  if (e.huntCd > 0) { e.huntCd -= dt; e.jawWant = 0; e.prey = -1; return false; }
  if (e.flee > 0 || e.leaving) { e.jawWant = 0; e.prey = -1; return false; }
  float mx, my; mouthPos(e, mx, my);
  if (e.prey >= 0 && (!E[e.prey].alive || SP[E[e.prey].sp].kind != K_SCHOOL)) e.prey = -1;
  if (e.prey < 0) {
    float bd = SHARK_HUNT_RANGE * SHARK_HUNT_RANGE;
    for (int i = 0; i < MAX_ENT; i++) {
      const Ent &o = E[i];
      if (!o.alive || o.leaving || SP[o.sp].kind != K_SCHOOL || o.fade > 0.3f) continue;
      float dx = o.x - mx, dy = o.y - my, d = dx * dx + dy * dy;
      if (d < bd) { bd = d; e.prey = (int8_t)i; }
    }
    if (e.prey < 0) { e.jawWant = 0; return false; }
    if (e.huntLeft <= 0) e.huntLeft = (int8_t)(1 + (rnd() & 1));
    e.huntT = 0;
  }
  e.huntT += dt;
  if (e.huntT > SHARK_HUNT_GIVEUP) {
    e.prey = -1; e.huntLeft = 0; e.jawWant = 0; e.huntCd = frange(3, 6); e.tTimer = 0;
    return false;
  }
  const Ent &p = E[e.prey];
  float face = sharkFace(e);
  float front = (p.x - e.x) * face;
  bool ahead = front > -SHARK_TURN_DEAD;
  float mox = mx - e.x, moy = my - e.y;
  float dmx = p.x - mx, dmy = p.y - my;
  if (ahead) {
    tx = p.x - mox; ty = p.y - moy;
    if ((tx - e.x) * face < 6.0f) tx = e.x + face * 6.0f;
  } else {
    tx = p.x + face * fabsf(mox); ty = p.y - moy;
  }
  float d2 = dmx * dmx + dmy * dmy;
  spd = SP[SP_SHARK].speed * (d2 < 60 * 60 ? 4.2f : 2.8f);
  e.jawWant = (ahead && d2 < SHARK_JAW_OPEN_DIST * SHARK_JAW_OPEN_DIST) ? 1.0f : 0.0f;
  if (ahead && fabsf(dmx) < SHARK_BITE_DX && fabsf(dmy) < SHARK_BITE_DY && e.jaw > 0.5f) sharkBite(e, e.prey);
  return true;
}

static void updateSwimmer(Ent &e, float dt) {
  const SpInfo &s = SP[e.sp];
  float L = s.len * e.scale;
  float spd = s.speed;
  float hH = halfH(e.sp, e.scale), hW = halfW(e.sp, e.scale);
  float yTop = WATER_Y + 8 + hH, yBot = SAND_Y - 6 - hH;
  if (yTop > yBot) { float m = (yTop + yBot) * 0.5f; yTop = yBot = m; }
  float xL = TANK_L + hW + 4, xR = TANK_R - hW - 4;
  float mx, my; mouthPos(e, mx, my);
  float mox = mx - e.x, moy = my - e.y;
  bool chasing = false, hunting = false;
  if (e.sp == SP_SHARK) {
    float htx, hty, hsp;
    if (sharkHunt(e, dt, htx, hty, hsp)) { hunting = chasing = true; e.tx = htx; e.ty = hty; spd = hsp; }
  }
  if (!e.leaving && !hunting) {
    int fi = -1;
    if (e.hunger > 0.15f && s.appetite > 0 && e.flee <= 0) fi = nearestFood(e.x, e.y, e.sp == SP_WHALE ? 170 : 260, false);
    if (fi >= 0) {
      float side = F[fi].x > e.x ? 1.0f : -1.0f;
      e.tx = F[fi].x - side * fabsf(mox); e.ty = F[fi].y - moy; chasing = true;
      spd *= (e.sp == SP_WHALE ? 1.6f : 2.0f);
      float rr = e.sp == SP_WHALE ? 26 : (L * 0.15f + 6);
      for (int i = 0; i < MAX_FOOD; i++) if (F[i].alive && !F[i].rest) {
        float dx = F[i].x - mx, dy = F[i].y - my;
        if (dx * dx + dy * dy < rr * rr) eat(e, i, 0.12f + 0.1f / s.appetite);
      }
    } else {
      e.tTimer -= dt;
      float dx = e.tx - e.x, dy = e.ty - e.y;
      if (e.tTimer <= 0 || dx * dx + dy * dy < 20 * 20) {
        e.tx = frange(xL, xR); e.ty = yLevel(s, frange(s.yMin, s.yMax)); e.tTimer = frange(4, 10);
        if (e.sp == SP_CLOWN) { e.tx = 364 + frange(-40, 40); e.ty = frange(345, 392); e.tTimer = frange(2, 4); }
        if (e.fdx != 0 || e.fdy != 0) {
          e.tx = e.x + e.fdx * frange(40, 90); e.ty = e.y + e.fdy * frange(20, 50);
          if (e.tx < xL) e.tx = xL; if (e.tx > xR) e.tx = xR;
          e.fdx = e.fdy = 0;
        }
      }
    }
  }
  if (e.sp == SP_SHARK && !e.leaving && !hunting) {
    e.dash -= dt;
    if (e.dash < 0) { spd *= 2.6f; if (e.dash < -1.2f) e.dash = frange(7, 15); }
  }
  if (e.sp == SP_SQUID && !e.leaving) { float c = sinf(e.phase * 0.6f); spd *= c > 0.6f ? 2.4f : 0.6f; }
  if (e.sp == SP_DOLPHIN && !e.leaving) {
    e.dash -= dt;
    if (e.dash < 0 && e.dash > -2.2f) {
      e.ty = WATER_Y - 30; spd *= 2.2f;
      if (e.y < WATER_Y + hH + 6 && e.eatFlash <= 0) {
        spawnRipple(e.x, WATER_Y);
        for (int k = 0; k < 4; k++) spawnBubble(e.x + frange(-14, 14), WATER_Y + frange(6, 20), frange(1.5f, 3));
        e.eatFlash = 0.6f; e.dash = frange(10, 18); e.ty = yLevel(s, 0.6f);
      }
    }
    if (e.dash <= -2.2f) e.dash = frange(10, 18);
  }
  if (e.sp == SP_EEL) { e.zapCd -= dt; if (e.zapCd < 0) { e.zap = 0.9f; e.zapCd = frange(6, 12); } if (e.zap > 0) e.zap -= dt; }
  if (e.sp == SP_WHALE) {
    e.blowCd -= dt;
    if (e.blowCd < 0) { e.blowCd = frange(6, 11); for (int k = 0; k < 4; k++) spawnBubble(e.x + e.fx * L * 0.15f + frange(-3, 3), e.y - hH - k * 7, frange(1.5f, 3.2f)); }
  }
  float dx = e.tx - e.x, dy = e.ty - e.y;
  float d = sqrtf(dx * dx + dy * dy) + 1e-3f;
  float slow = d < 40 ? (0.35f + 0.65f * d / 40) : 1.0f;
  if (chasing) slow = slow < 0.6f ? 0.6f : slow;
  float dvx = dx / d * spd * slow, dvy = dy / d * spd * slow * (hunting ? 1.0f : 0.6f);
  if (L < 70) {
    for (int i = 0; i < MAX_ENT; i++) if (E[i].alive && (E[i].sp == SP_SHARK || E[i].sp == SP_EEL)) {
      const Ent &p = E[i];
      if (p.sp == SP_EEL && p.zap <= 0) continue;
      float rx = e.x - p.x, ry = e.y - p.y, r2 = rx * rx + ry * ry;
      if (r2 < 95 * 95) { float r = sqrtf(r2) + 1; dvx += rx / r * spd * 2.2f; dvy += ry / r * spd * 1.6f; }
    }
  }
  if (!hunting) avoidDiver(e, s.speed > 20 ? s.speed : 20, dvx, dvy);
  if (e.flee > 0) {
    e.flee -= dt;
    float fdx, fdy; fleeDir(e, fdx, fdy);
    float k = e.flee > 0.5f ? 1.0f : e.flee / 0.5f;
    dvx = dvx * (1 - k) + fdx * s.speed * 2.6f * k; dvy = dvy * (1 - k) + fdy * s.speed * 2.0f * k;
  }
  for (int i = 0; i < MAX_ENT; i++) {
    const Ent &o = E[i];
    if (!o.alive || &o == &e || SP[o.sp].kind != K_SWIM || o.leaving) continue;
    float ow = halfW(o.sp, o.scale), oh = halfH(o.sp, o.scale);
    float rx = (e.x - o.x) / (hW + ow + 4), ry = (e.y - o.y) / (hH + oh + 4);
    float r2 = rx * rx + ry * ry;
    if (r2 < 1.0f && r2 > 1e-4f) {
      float r = sqrtf(r2), k = 1.0f - r;
      float w = (L < SP[o.sp].len * o.scale) ? 1.0f : 0.5f;
      if (hunting) w *= 0.3f;
      float f = (spd > 30 ? spd : 30) * 2.4f * k * w;
      if (f > 200) f = 200;
      dvx += rx / r * f; dvy += ry / r * f;
    }
  }
  if (!e.leaving) { if (e.x < xL) dvx += (xL - e.x) * 3; if (e.x > xR) dvx -= (e.x - xR) * 3; }
  if (e.y < yTop && !(e.sp == SP_DOLPHIN && e.dash < 0)) dvy += (yTop - e.y) * 3;
  if (e.y > yBot) dvy -= (e.y - yBot) * 3;
  float steer = chasing ? 2.2f : 1.2f;
  if (hunting) steer = 3.0f;
  if (e.flee > 0) steer = 3.5f;
  if (e.sp == SP_WHALE) steer = e.flee > 0 ? 1.5f : 0.5f;
  e.vx += (dvx - e.vx) * (steer * dt > 1 ? 1 : steer * dt); e.vy += (dvy - e.vy) * (steer * dt > 1 ? 1 : steer * dt);
  e.x += e.vx * dt; e.y += e.vy * dt;
  if (e.y < WATER_Y - 20) e.y = WATER_Y - 20;
  if (e.y > SAND_Y - 4) e.y = SAND_Y - 4;
  if (e.sp == SP_SHARK) { float rate = e.jawWant > e.jaw ? 3.5f : 4.5f; e.jaw += (e.jawWant - e.jaw) * (rate * dt > 1 ? 1 : rate * dt); }
}

static void updateSchool(Ent &e, float dt) {
  const SpInfo &s = SP[e.sp];
  float spd = s.speed;
  float cx = 0, cy = 0, ax = 0, ay = 0, sx = 0, sy = 0; int n = 0;
  for (int i = 0; i < MAX_ENT; i++) {
    const Ent &o = E[i];
    if (!o.alive || &o == &e || o.sp != e.sp || o.leaving) continue;
    float dx = o.x - e.x, dy = o.y - e.y, d2 = dx * dx + dy * dy;
    if (d2 < 90 * 90) { cx += o.x; cy += o.y; ax += o.vx; ay += o.vy; n++; }
    if (d2 < 15 * 15 && d2 > 0.01f) { float d = sqrtf(d2); sx -= dx / d * (15 - d); sy -= dy / d * (15 - d); }
  }
  float tx = g_schoolTx[e.sp], ty = g_schoolTy[e.sp];
  bool chasing = false;
  if (e.hunger > 0.1f && !e.leaving && e.flee <= 0) {
    int fi = nearestFood(e.x, e.y, 220, false);
    if (fi >= 0) {
      tx = F[fi].x; ty = F[fi].y; chasing = true; spd *= 2.0f;
      float mx, my; mouthPos(e, mx, my);
      float ddx = F[fi].x - mx, ddy = F[fi].y - my;
      if (ddx * ddx + ddy * ddy < 7 * 7) eat(e, fi, 0.3f);
    }
  }
  if (e.leaving) { tx = e.tx; ty = e.ty; }
  float dvx = 0, dvy = 0;
  float dx = tx - e.x, dy = ty - e.y, d = sqrtf(dx * dx + dy * dy) + 1e-3f;
  dvx += dx / d * spd * (chasing ? 1.0f : 0.55f); dvy += dy / d * spd * (chasing ? 0.8f : 0.4f);
  if (n > 0 && !chasing) { cx /= n; cy /= n; ax /= n; ay /= n; dvx += (cx - e.x) * 0.5f + ax * 0.45f; dvy += (cy - e.y) * 0.5f + ay * 0.45f; }
  dvx += sx * 3.0f; dvy += sy * 3.0f;
  dvx += sinf(g_time * 1.3f + (e.seed & 63)) * 8; dvy += cosf(g_time * 1.1f + (e.seed & 31)) * 5;
  for (int i = 0; i < MAX_ENT; i++) if (E[i].alive && SP[E[i].sp].kind == K_SWIM && SP[E[i].sp].len > 55 && E[i].sp != SP_EEL) {
    float rx = e.x - E[i].x, ry = e.y - E[i].y, r2 = rx * rx + ry * ry;
    bool shark = E[i].sp == SP_SHARK;
    float rad = shark ? halfW(E[i].sp, E[i].scale) * 0.8f : halfW(E[i].sp, E[i].scale) + 14;
    if (r2 < rad * rad) { float r = sqrtf(r2) + 1; float k = shark ? 1.6f : 2.5f; dvx += rx / r * spd * k; dvy += ry / r * spd * k * 0.8f; }
  }
  for (int i = 0; i < MAX_ENT; i++) if (E[i].alive && E[i].sp == SP_EEL && E[i].zap > 0) {
    float rx = e.x - E[i].x, ry = e.y - E[i].y, r2 = rx * rx + ry * ry;
    if (r2 < 90 * 90) { float r = sqrtf(r2) + 1; dvx += rx / r * spd * 2.5f; dvy += ry / r * spd * 2.0f; }
  }
  avoidDiver(e, spd, dvx, dvy);
  if (e.flee > 0) {
    e.flee -= dt;
    float fdx, fdy; fleeDir(e, fdx, fdy);
    float k = e.flee > 0.5f ? 1.0f : e.flee / 0.5f;
    dvx = dvx * (1 - k) + fdx * spd * 2.4f * k; dvy = dvy * (1 - k) + fdy * spd * 2.0f * k;
    if (e.flee <= 0) e.fdx = e.fdy = 0;
  }
  float yTop = WATER_Y + 12, yBot = SAND_Y - 14;
  if (!e.leaving) { if (e.x < TANK_L + 14) dvx += 60; if (e.x > TANK_R - 14) dvx -= 60; }
  if (e.y < yTop) dvy += (yTop - e.y) * 3; if (e.y > yBot) dvy -= (e.y - yBot) * 3;
  float mx = sqrtf(dvx * dvx + dvy * dvy), lim = spd * 3.0f;
  if (mx > lim) { dvx *= lim / mx; dvy *= lim / mx; }
  e.vx += (dvx - e.vx) * 2.5f * dt; e.vy += (dvy - e.vy) * 2.5f * dt;
  e.x += e.vx * dt; e.y += e.vy * dt;
}

static void updateDrift(Ent &e, float dt) {
  const SpInfo &s = SP[e.sp];
  bool octo = e.sp == SP_OCTO;
  float pr = e.flee > 0 ? 3.0f : 1.0f;
  e.phase += dt * (octo ? 2.4f : 1.6f) * pr;
  float c = sinf(e.phase);
  float thrust = c > 0.3f ? (c - 0.3f) * (octo ? 30 : 22) : 0;
  e.vy += (-thrust + 5.0f - e.vy * 0.9f) * dt;
  e.tTimer -= dt;
  int fi = (octo && e.hunger > 0.2f && !e.leaving && e.flee <= 0) ? nearestFood(e.x, e.y, 120, false) : -1;
  if (fi >= 0) e.tx = F[fi].x;
  else if (e.tTimer <= 0) { e.tx = frange(TANK_L + 40, TANK_R - 40); e.tTimer = frange(8, 16); }
  float push = octo ? (c > 0.3f ? 1.6f : 0.25f) : 1.0f;
  if (e.leaving) e.vx += (e.tx > 240 ? 12 : -12) * dt; else e.vx += ((e.tx - e.x) * (fi >= 0 ? 0.08f : 0.03f) * push - e.vx) * 0.5f * dt;
  if (e.inkCd > 0) e.inkCd -= dt;
  if (e.flee > 0) {
    e.flee -= dt;
    float fdx, fdy; fleeDir(e, fdx, fdy);
    float fs = octo ? 2.2f : 1.0f;
    e.vx += (fdx * 45 * fs - e.vx) * 3 * dt; e.vy += (fdy * 35 * fs - e.vy) * 3 * dt;
    if (e.flee <= 0) { e.tx = e.x + e.fdx * 60; e.fdx = e.fdy = 0; }
  }
  e.x += e.vx * dt; e.y += e.vy * dt;
  float half = halfH(e.sp, e.scale);
  float top = yLevel(s, s.yMin), bot = yLevel(s, s.yMax);
  if (top < WATER_Y + half + 4) top = WATER_Y + half + 4;
  if (bot > SAND_Y - half - 4) bot = SAND_Y - half - 4;
  if (e.y < top) { e.y = top; e.vy = 3; }
  if (e.y > bot) e.vy -= 24 * dt;
  if (e.y > SAND_Y - half) e.y = SAND_Y - half;
  if (!e.leaving) { float hw = halfW(e.sp, e.scale); if (e.x < hw) e.x = hw; if (e.x > TANK_R - hw) e.x = TANK_R - hw; }
  if (fi >= 0) { float dx = F[fi].x - e.x, dy = F[fi].y - e.y; if (dx * dx + dy * dy < half * half) eat(e, fi, 0.3f); }
}

static void updateHover(Ent &e, float dt) {
  e.tTimer -= dt;
  e.phase += dt * (e.flee > 0 ? 8.0f : 2.5f);
  int fi = (e.hunger > 0.2f && !e.leaving && e.flee <= 0) ? nearestFood(e.x, e.y, 110, false) : -1;
  float mx, my; mouthPos(e, mx, my);
  if (fi >= 0) { e.tx = F[fi].x - (mx - e.x); e.ty = F[fi].y - (my - e.y); }
  else if (e.tTimer <= 0 && !e.leaving) { e.tx = frange(330, 455); e.ty = frange(280, 375); e.tTimer = frange(6, 12); }
  float dx = e.tx - e.x, dy = e.ty - e.y;
  float sp = SP[SP_SEAHORSE].speed * (fi >= 0 ? 1.8f : 1.0f) * (e.leaving ? 4 : 1);
  float d = sqrtf(dx * dx + dy * dy) + 1;
  float k = d > 4 ? 1 : d / 4;
  float tvx = dx / d * sp * k, tvy = dy / d * sp * k;
  if (e.flee > 0) {
    e.flee -= dt;
    float fdx, fdy; fleeDir(e, fdx, fdy);
    tvx = fdx * 32; tvy = fdy * 24;
    if (e.flee <= 0) { e.tx = e.x; e.ty = e.y; e.fdx = e.fdy = 0; }
  }
  e.vx += (tvx - e.vx) * 1.5f * dt * (e.flee > 0 ? 3 : 1);
  e.vy += (tvy - e.vy) * 1.5f * dt * (e.flee > 0 ? 3 : 1);
  e.x += e.vx * dt; e.y += e.vy * dt + sinf(g_time * 1.4f + e.seed) * 4 * dt;
  if (fabsf(e.vx) > 1.5f) e.fx += ((e.vx > 0 ? 1 : -1) - e.fx) * 2 * dt;
  if (e.fx > 1) e.fx = 1; if (e.fx < -1) e.fx = -1;
  float hh = halfH(SP_SEAHORSE, e.scale), hw = halfW(SP_SEAHORSE, e.scale);
  float top = WATER_Y + hh + 4, bot = SAND_Y - hh - 2;
  if (e.y < top) e.y = top; if (e.y > bot) e.y = bot;
  if (!e.leaving) { if (e.x < hw) e.x = hw; if (e.x > TANK_R - hw) e.x = TANK_R - hw; }
  if (fi >= 0) { mouthPos(e, mx, my); float ddx = F[fi].x - mx, ddy = F[fi].y - my; if (ddx * ddx + ddy * ddy < 9 * 9) eat(e, fi, 0.3f); }
}

// ---------------------------------------------------------------------
//  鲎: 底砂里走 (约 48 秒) -> 斜着钻出 -> 半埋着在沙面爬 (约 8 秒) -> 斜着钻回 -> ...
//   bState: 0 沙面上半埋着爬  1 钻进底砂  2 在底砂里走  3 钻出沙面
// ---------------------------------------------------------------------
static inline float houSurfSink(const Ent &e) { return (SPR_HORSESHOE.h - SPR_PAD - HOU_EYE_Y) * HOU_SURF_SINK * e.scale; }
static inline float houBodyCY(const Ent &e) {
  float surf = e.y - halfH(SP_HORSESHOE, e.scale) + 2 + houSurfSink(e);
  float under = e.y + e.hDepth;
  return surf + (under - surf) * e.bury;
}
static bool horseshoeBurrow(Ent &e, float dt) {
  if (e.leaving) return false;
  float hw = halfW(e.sp, e.scale), hh = halfH(e.sp, e.scale);
  if (e.flee > 0) {
    e.flee = 0; e.fdx = e.fdy = 0;
    if (e.bState == 0 || e.bState == 3) { e.bState = 1; e.bFast = 1; e.hDepthT = HOU_DEPTH_MAX; if (e.hDepth < HOU_DEPTH_MIN) e.hDepth = HOU_DEPTH_MIN; }
    else if (e.bState == 2) { e.hDepthT = HOU_DEPTH_MAX; e.bTimer += 3.0f; }
  }
  float tiltWant = 0, spd = 0;
  switch (e.bState) {
    case 0:
      e.bTimer -= dt;
      if (e.bTimer <= 0) {
        e.bState = 1; e.bFast = 0; e.walkDir = e.fx >= 0 ? 1 : -1;
        e.hDepth = e.hDepthT = frange(HOU_DEPTH_MIN, HOU_DEPTH_MAX);
      }
      e.pitch += (0 - e.pitch) * (dt * 4 > 1 ? 1 : dt * 4);
      return false;
    case 1: {
      e.bury += dt / (e.bFast ? HOU_SINK_FAST : HOU_SINK_SEC);
      tiltWant = HOU_TILT; spd = HOU_UNDER_SPEED * (e.bFast ? 2.0f : 1.0f);
      e.dustT -= dt;
      if (e.dustT <= 0) {
        e.dustT = e.bFast ? 0.05f : 0.10f;
        if (e.bury < 0.6f) spawnDust(e.x + e.walkDir * hw * 0.6f, hw * 0.5f, 1, 26);
        spawnGrain(e.x, houBodyCY(e), hw * 0.85f, hh * 0.85f, e.walkDir, 1);
      }
      if (e.bury >= 1) {
        e.bury = 1; e.bState = 2; e.bFast = 0; e.bTimer = frange(HOU_UNDER_MIN, HOU_UNDER_MAX);
        e.hGoalX = frange(TANK_L + 40, TANK_R - 40); e.hDepthTimer = frange(3, 7);
      }
    } break;
    case 2: {
      e.bTimer -= dt;
      if (fabsf(e.hGoalX - e.x) < 6) e.hGoalX = frange(TANK_L + 40, TANK_R - 40);
      float want = e.hGoalX > e.x ? 1.0f : -1.0f;
      if (want != e.walkDir) e.walkDir = want;
      e.hDepthTimer -= dt;
      if (e.hDepthTimer <= 0) { e.hDepthTimer = frange(3, 8); e.hDepthT = frange(HOU_DEPTH_MIN, HOU_DEPTH_MAX); }
      float dd = e.hDepthT - e.hDepth, step = 3.0f * dt;
      e.hDepth += dd > step ? step : (dd < -step ? -step : dd);
      tiltWant = (dd > 0.5f ? 0.10f : (dd < -0.5f ? -0.10f : 0.0f)) + 0.03f * sinf(g_time * 1.3f + e.seed);
      spd = HOU_UNDER_SPEED;
      e.dustT -= dt;
      if (e.dustT <= 0) { e.dustT = frange(0.12f, 0.22f); spawnGrain(e.x, houBodyCY(e), hw * 0.85f, hh * 0.85f, e.walkDir, 2); }
      if (e.bTimer <= 0) e.bState = 3;
    } break;
    case 3: {
      e.bury -= dt / HOU_RISE_SEC;
      tiltWant = -HOU_TILT; spd = HOU_UNDER_SPEED;
      e.dustT -= dt;
      if (e.dustT <= 0) {
        e.dustT = 0.08f;
        if (e.bury < 0.5f) spawnDust(e.x + e.walkDir * hw * 0.5f, hw * 0.6f, 2, 34);
        else spawnGrain(e.x, houBodyCY(e), hw * 0.85f, hh * 0.85f, e.walkDir, 1);
      }
      if (e.bury <= 0) {
        e.bury = 0; e.bState = 0; e.bTimer = frange(HOU_CRAWL_MIN, HOU_CRAWL_MAX);
        e.tTimer = 0;
        spawnDust(e.x, hw * 0.8f, 4, 30);
      }
    } break;
  }
  e.pitch += (tiltWant - e.pitch) * (dt * 3 > 1 ? 1 : dt * 3);
  float oldX = e.x;
  e.x += e.walkDir * spd * dt;
  if (e.x < TANK_L + hw + 2) { e.x = TANK_L + hw + 2; e.walkDir = 1; e.hGoalX = frange(200, TANK_R - 40); }
  if (e.x > TANK_R - hw - 2) { e.x = TANK_R - hw - 2; e.walkDir = -1; e.hGoalX = frange(TANK_L + 40, 280); }
  e.fx = e.walkDir; e.vx = e.walkDir * spd;
  e.y = sandY(e.x);
  float moved = fabsf(e.x - oldX);
  e.phase += moved * 0.45f + dt * 0.4f;
  e.walk += (1 - e.walk) * (dt * 6 > 1 ? 1 : dt * 6);
  if (e.bury > 0.45f && fabsf(e.x - e.trailX) > 4) { e.trailX = e.x; addTrail(e.x, houBodyCY(e) + 2); }
  return true;
}

static float crabStride(const Ent &e);
static void updateBottom(Ent &e, float dt) {
  if (e.drop) {                                     // 被潜水员松手的龙虾: 平着慢慢沉回海底
    float gy = sandY(e.x);
    e.vy += (DROP_SINK - e.vy) * (dt * 2 > 1 ? 1 : dt * 2);
    e.y += e.vy * dt; e.x += e.vx * dt; e.vx *= (1 - dt);
    e.pitch = 0.12f * sinf(g_time * 5.0f + e.seed);
    e.phase += dt * 6;
    if (e.x < TANK_L + 20) e.x = TANK_L + 20; if (e.x > TANK_R - 20) e.x = TANK_R - 20;
    if (e.y >= gy) {
      e.y = gy; e.drop = false; e.pitch = 0; e.vy = 0;
      spawnDust(e.x, 14, 8, 28);
      e.tx = e.x + (frand() < 0.5f ? -1 : 1) * frange(60, 120); e.tTimer = 8;
    }
    return;
  }
  if (e.sp == SP_HORSESHOE && horseshoeBurrow(e, dt)) return;
  if (e.sp == SP_STARFISH && e.flee > 0 && !e.leaving) {
    e.flee -= dt; if (e.flee < 0) e.flee = 0;
    e.vx += (0 - e.vx) * (dt * 6 > 1 ? 1 : dt * 6);
    e.walk += (0 - e.walk) * (dt * 6 > 1 ? 1 : dt * 6);
    if (e.flee <= 0) { e.tTimer = frange(1, 3); e.tx = e.x; }
    return;
  }
  float sp = SP[e.sp].speed;
  int fi = (!e.leaving && e.flee <= 0) ? nearestFood(e.x, e.y, 170, true) : -1;
  e.tTimer -= dt;
  if (fi >= 0) e.tx = F[fi].x;
  else if (e.tTimer <= 0 && !e.leaving) {
    if (e.sp == SP_STARFISH) {
      if (frand() < 0.5f) { e.tx = e.x; e.tTimer = frange(2, 6); }
      else { e.tx = e.x + (frand() < 0.5f ? -1 : 1) * frange(20, 80); e.tTimer = frange(8, 20); }
      if (e.tx < TANK_L + 30) e.tx = TANK_L + 30; if (e.tx > TANK_R - 30) e.tx = TANK_R - 30;
    } else if (frand() < 0.25f) { e.tx = e.x; e.tTimer = frange(1.5f, 4); }
    else { e.tx = frange(TANK_L + 30, TANK_R - 30); e.tTimer = e.sp == SP_CRAB ? frange(3, 7) : frange(6, 16); }
  }
  float dx = e.tx - e.x;
  float v = 0;
  if (fabsf(dx) > 2) v = (dx > 0 ? 1 : -1) * sp * (fi >= 0 ? 1.5f : 1.0f);
  if (e.flee > 0) {
    e.flee -= dt;
    float fdx, fdy; fleeDir(e, fdx, fdy);
    v = (fdx >= 0 ? 1 : -1) * sp * 3.0f;
    if (e.flee <= 0) { e.tx = e.x; e.tTimer = frange(1, 3); e.fdx = e.fdy = 0; }
  }
  e.vx += (v - e.vx) * (e.flee > 0 ? 8 : 3) * dt;
  float oldX = e.x;
  e.x += e.vx * dt;
  float myHW = halfW(e.sp, e.scale);
  if (e.x < TANK_L + myHW) { e.x = TANK_L + myHW; e.tTimer = 0; }
  if (e.x > TANK_R - myHW) { e.x = TANK_R - myHW; e.tTimer = 0; }
  e.y = sandY(e.x);
  float moved = fabsf(e.x - oldX);
  if (e.sp != SP_CRAB && e.sp != SP_STARFISH && fabsf(e.vx) > 0.5f) e.fx = e.vx > 0 ? 1 : -1;
  if (fabsf(e.vx) > 0.3f) e.walkDir = e.vx > 0 ? 1 : -1;
  float spd = fabsf(e.vx);
  float wantWalk = spd > (e.sp == SP_STARFISH ? 0.4f : 0.8f) ? 1.0f : 0.0f;
  e.walk += (wantWalk - e.walk) * (dt * 6 > 1 ? 1 : dt * 6);
  if (e.sp == SP_CRAB) e.gait += moved * 0.6f / crabStride(e);
  else if (e.sp == SP_STARFISH) e.phase += moved * 0.9f + dt * 0.15f;
  else if (e.sp == SP_HORSESHOE) e.phase += moved * 0.45f + dt * 0.4f;
  else e.phase += moved * 0.75f + dt * 0.3f;
  if (e.sp == SP_HORSESHOE && e.walk > 0.5f) {
    e.dustT -= dt;
    if (e.dustT <= 0) { e.dustT = frange(0.35f, 0.7f); spawnDust(e.x + e.fx * myHW * 0.85f, 3, 1, 14); }
  }
  if (fi >= 0 && fabsf(F[fi].x - e.x) < myHW * 0.6f + 4) eat(e, fi, 1.0f);
  if (e.leaving) { e.fade += dt; if (e.fade > 1) e.alive = false; }
}

// =====================================================================
//  潜水员 (v1.4.4)
//   出场前先选好目标龙虾, 从龙虾的另一边入水: 龙虾在左半边 -> 从右边跳下、往左游、从左边离开;
//   龙虾在右半边 -> 从左边跳下、往右游、从右边离开。
//   整趟身体朝向固定 (face = side), 不掉头、不翻转; 身体只上下倾斜, 靠近龙虾时保持接近水平。
//   流程: JUMP 跳水 -> DIVE 游到龙虾后上方, 手一碰到龙虾背就抓走 -> RISE 拎着上浮 -> EXIT 游出屏幕
// =====================================================================
static inline float diverSX() { return DV.face >= 0 ? 1.0f : -1.0f; }
static inline void diverPoint(float spx, float spy, float &ox, float &oy) {
  sprPoint(SPR_DIVER, DV.x, DV.y, diverSX(), 1.0f, DV.ang, spx, spy, ox, oy);
}
static inline void diverHand(float &hx, float &hy) { diverPoint(DIVER_HAND_X, DIVER_HAND_Y, hx, hy); }
static inline float wrapPi(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
// 鱼缸里龙虾背上靠后的位置 (和 drawBottomSprite 的画法一致)
static inline void lobGrabPoint(const Ent &L, float &gx, float &gy) {
  const Sprite &s = SPR_LOBSTER;
  float sxs = -(L.fx >= 0 ? 1.0f : -1.0f) * L.scale;
  float cy = L.y - (s.h * 0.5f - SPR_PAD) * L.scale + 2;
  sprPoint(s, L.x, cy, sxs, L.scale, 0, LOB_GRAB_X, LOB_GRAB_Y, gx, gy);
}

static int diverPickLobster() {                     // 随机挑一只在海底的龙虾
  int list[MAX_ENT]; int n = 0;
  for (int i = 0; i < MAX_ENT; i++) {
    const Ent &e = E[i];
    if (e.alive && !e.leaving && !e.drop && e.sp == SP_LOBSTER) list[n++] = i;
  }
  return n ? list[rnd() % n] : -1;
}
static void diverStart() {
  memset(&DV, 0, sizeof(DV));
  DV.prey = (int8_t)diverPickLobster();
  if (DV.prey >= 0) {
    Ent &L = E[DV.prey];
    DV.side = L.x < 240 ? -1.0f : 1.0f;             // 龙虾在左 -> 从右边入水往左游; 龙虾在右 -> 从左边入水往右游
    L.tx = L.x; L.tTimer = 1.0f;                    // 被盯上的龙虾停下来
    L.fx = DV.side;                                  // 背对潜水员 (头朝潜水员游的方向)
  } else {
    DV.side = frand() < 0.5f ? 1.0f : -1.0f;
  }
  DV.st = DV_JUMP;
  DV.jx0 = DV.side > 0 ? -60.0f : 540.0f; DV.jy0 = -20.0f;
  DV.jx1 = DV.side > 0 ? frange(50, 80) : frange(400, 430); DV.jy1 = WATER_Y + 46.0f;
  DV.x = DV.jx0; DV.y = DV.jy0; DV.face = DV.side;
  g_diverTrips++;
}
static void diverSteer(float tx, float ty, float spd, float dt, float stiff = 2.5f) {
  float dx = tx - DV.x, dy = ty - DV.y, d = sqrtf(dx * dx + dy * dy) + 1e-3f;
  float sl = d < 30 ? (0.35f + 0.65f * d / 30) : 1.0f;
  float dvx = dx / d * spd * sl, dvy = dy / d * spd * sl;
  float k = stiff * dt > 1 ? 1 : stiff * dt;
  DV.vx += (dvx - DV.vx) * k; DV.vy += (dvy - DV.vy) * k;
}
// 身体倾斜: 朝向固定, 只按上下速度倾斜 (水平速度取绝对值, 往后退时也不会翻过去)
static void diverOrient(float dt, float maxTilt, float rate = 3.0f) {
  float sp = sqrtf(DV.vx * DV.vx + DV.vy * DV.vy);
  float f = diverSX();
  float want = sp > 4 ? atan2f(DV.vy * f, fabsf(DV.vx) + 6.0f) : 0.0f;
  if (want > maxTilt) want = maxTilt; if (want < -maxTilt) want = -maxTilt;
  float k = rate * dt > 1 ? 1 : rate * dt;
  DV.ang += (want - DV.ang) * k;
  float lim = maxTilt + 0.15f;                       // 倾斜跟不上时也不会超出上限太多
  if (DV.ang > lim) DV.ang += (lim - DV.ang) * (k * 2 > 1 ? 1 : k * 2);
  if (DV.ang < -lim) DV.ang += (-lim - DV.ang) * (k * 2 > 1 ? 1 : k * 2);
}
// 手碰到龙虾背: 龙虾从海底消失, 变成潜水员手里拎着的龙虾 (10 秒后补回一只)
static void diverTakeLobster(int li) {
  Ent &L = E[li];
  float gx, gy; lobGrabPoint(L, gx, gy);
  for (int i = 0; i < MAX_BITE; i++) if (!BT[i].alive) { BT[i] = {true, gx, gy, 0, SP[SP_LOBSTER].col}; break; }
  for (int i = 0; i < MAX_RESPAWN; i++) if (!RS[i].alive) { RS[i] = {true, SP_LOBSTER, RESPAWN_SEC}; break; }
  L.alive = false;
  spawnDust(L.x, 10, 5, 26);
  DV.carry = true; DV.prey = -1; DV.st = DV_RISE; DV.t = 0; DV.vy = -14;
  g_lobstersTaken++;
}
// 拎着的龙虾画在哪: 抓取点在手的位置, 龙虾头朝前 (和潜水员同方向), 身体接近水平
static inline void carriedLobster(float &cx, float &cy, float &sxs, float &ang) {
  const Sprite &ls = SPR_LOBSTER;
  float hx, hy; diverHand(hx, hy);
  float f = diverSX();
  sxs = -f * DIVER_LOB_SCALE;
  ang = DV.ang * 0.6f + 0.10f * sinf(g_time * 9.0f);
  float lx = (LOB_GRAB_X - ls.w * 0.5f) * sxs, ly = (LOB_GRAB_Y - ls.h * 0.5f) * DIVER_LOB_SCALE;
  float ca = cosf(ang), sa = sinf(ang);
  cx = hx - (lx * ca - ly * sa); cy = hy - (lx * sa + ly * ca);
}
static bool diverHit(float x, float y) {
  if (DV.st == DV_IDLE || DV.st == DV_JUMP) return false;
  float dx = x - DV.x, dy = y - DV.y;
  if (dx * dx + dy * dy < DIVER_HIT_R * DIVER_HIT_R) return true;
  float hx, hy; diverHand(hx, hy); dx = x - hx; dy = y - hy;
  return dx * dx + dy * dy < DIVER_HIT_R * DIVER_HIT_R;
}
// 拎着龙虾时受惊: 抖一下, 松手; 龙虾从手里的位置平着沉回海底; 取消 10 秒后的补充
static void diverRelease() {
  float cx, cy, sxs, ang; carriedLobster(cx, cy, sxs, ang);
  for (int k = 0; k < MAX_ENT; k++) if (!E[k].alive) {
    entInit(E[k], SP_LOBSTER, false);
    Ent &L = E[k];
    L.scale = DIVER_LOB_SCALE;
    L.fx = diverSX();
    L.x = cx; L.y = cy + (SPR_LOBSTER.h * 0.5f - SPR_PAD) * L.scale - 2;
    L.drop = true; L.vy = 6; L.vx = DV.vx * 0.3f; L.tx = L.x; L.tTimer = 5;
    break;
  }
  int last = -1;
  for (int i = 0; i < MAX_RESPAWN; i++) if (RS[i].alive && RS[i].sp == SP_LOBSTER && (last < 0 || RS[i].t > RS[last].t)) last = i;
  if (last >= 0) RS[last].alive = false;
  DV.carry = false; DV.fled = true; DV.shock = DIVER_SHOCK_SEC;
  DV.st = DV_RISE; DV.t = 0; DV.vy = -20;
  float bx, by; diverPoint(DIVER_REG_X, DIVER_REG_Y, bx, by);
  for (int k = 0; k < 6; k++) spawnBubble(bx + frange(-4, 4), by - k * 6, frange(1.5f, 3.2f));
  g_lobstersSaved++;
}
static void diverUpdate(float dt) {
  g_diverT -= dt;
  if (g_diverT <= 0) { g_diverT = DIVER_PERIOD; if (g_set.diver && DV.st == DV_IDLE) diverStart(); }
  if (SPL.on) { SPL.t += dt; if (SPL.t > 0.7f) SPL.on = false; }
  if (DV.st == DV_IDLE) return;
  DV.t += dt;
  if (DV.shock > 0) DV.shock -= dt;
  DV.face = DV.side;                                 // 整趟朝向固定
  float swimK = sqrtf(DV.vx * DV.vx + DV.vy * DV.vy) / DIVER_SWIM;
  DV.kick += dt * (3.0f + 5.0f * (swimK > 1.2f ? 1.2f : swimK));
  bool held = false, near = false; float tiltCap = DIVER_MAX_TILT;
  // 被盯上的龙虾: 一直停着、背对潜水员
  if (DV.prey >= 0 && E[DV.prey].alive && E[DV.prey].sp == SP_LOBSTER && !E[DV.prey].drop) {
    Ent &L = E[DV.prey]; L.tx = L.x; L.tTimer = 1.0f; L.flee = 0; L.vx = 0; L.fx = DV.side;
  }
  switch (DV.st) {
    case DV_JUMP: {                                   // 抛物线跳进水里, 头朝下
      float t = DV.t / DIVER_JUMP_SEC; if (t > 1) t = 1;
      float nx = DV.jx0 + (DV.jx1 - DV.jx0) * t;
      float ny = DV.jy0 + (DV.jy1 - DV.jy0) * t * t - 30.0f * t * (1 - t);
      float idt = 1.0f / (dt > 1e-4f ? dt : 1e-4f);
      DV.vx = (nx - DV.x) * idt; DV.vy = (ny - DV.y) * idt;
      float oldY = DV.y;
      DV.x = nx; DV.y = ny;
      float a = atan2f(DV.vy * DV.side, fabsf(DV.vx) + 1.0f);
      if (a > DIVER_MAX_TILT) a = DIVER_MAX_TILT; if (a < -DIVER_MAX_TILT) a = -DIVER_MAX_TILT;
      DV.ang = a;
      if (oldY < WATER_Y && DV.y >= WATER_Y) {
        SPL.on = true; SPL.x = DV.x; SPL.t = 0;
        spawnRipple(DV.x, WATER_Y); spawnRipple(DV.x + 10, WATER_Y);
        for (int k = 0; k < 6; k++) spawnBubble(DV.x + frange(-12, 12), WATER_Y + frange(10, 40), frange(1.5f, 3.2f));
      }
      if (t >= 1) { DV.st = DV_DIVE; DV.t = 0; }
      held = true;
    } break;
    case DV_DIVE: {
      if (DV.prey >= 0 && (!E[DV.prey].alive || E[DV.prey].sp != SP_LOBSTER || E[DV.prey].leaving || E[DV.prey].drop)) {
        DV.prey = -1; DV.st = DV_RISE; DV.t = 0; break;   // 目标没了: 空手离开 (不掉头去找别的)
      }
      if (DV.prey >= 0) {
        Ent &L = E[DV.prey];
        float gx, gy; lobGrabPoint(L, gx, gy);
        float hx, hy; diverHand(hx, hy);
        float ddx = gx - hx, ddy = gy - hy, dd = sqrtf(ddx * ddx + ddy * ddy);
        if (dd < DIVER_TOUCH) { g_grabDist = dd; DV.vx = DV.vy = 0; diverTakeLobster(DV.prey); DV.vy = 0; held = true; break; }   // 一碰到就抓走 (这一帧手不动)
        if (dd < 80) tiltCap = DIVER_NEAR_TILT + (DIVER_MAX_TILT - DIVER_NEAR_TILT) * (dd - 20) / 60;   // 越靠近龙虾身体越放平
        if (tiltCap < DIVER_NEAR_TILT) tiltCap = DIVER_NEAR_TILT;
        if (dd > 20) {                                 // 远处: 游到龙虾的后上方 (手对准龙虾背)
          float tx = gx + (DV.x - hx), ty = gy - 4 + (DV.y - hy);
          if ((tx - DV.x) * DV.side < 0 && dd > 40) tx = DV.x;   // 不往回游
          if (ty > SAND_Y - 22) ty = SAND_Y - 22;
          diverSteer(tx, ty, DIVER_SWIM * (dd < 80 ? 0.6f + 0.4f * dd / 80 : 1.0f), dt);
        } else {                                       // 近处: 平稳地把手伸过去
          near = true;
          float sp = 16.0f + dd * 1.5f;
          float k = dt * 6 > 1 ? 1 : dt * 6;
          DV.vx += (ddx / (dd + 1e-3f) * sp - DV.vx) * k;
          DV.vy += (ddy / (dd + 1e-3f) * sp - DV.vy) * k;
        }
        if (DV.t > DIVER_DIVE_MAX) { DV.prey = -1; DV.st = DV_RISE; DV.t = 0; }
      } else {                                         // 没有龙虾: 潜到海底附近翻一圈
        float tx = 240, ty = SAND_Y - 60;
        diverSteer(tx, ty, DIVER_SWIM, dt);
        if ((tx - DV.x) * (tx - DV.x) + (ty - DV.y) * (ty - DV.y) < 18 * 18 || DV.t > DIVER_DIVE_MAX) { DV.st = DV_SPIN; DV.t = 0; }
      }
    } break;
    case DV_SPIN:
      DV.vx *= (1 - 3 * dt); DV.vy *= (1 - 3 * dt);
      DV.ang = wrapPi(DV.ang + 6.2831853f * dt / DIVER_SPIN_SEC);
      if (DV.t > DIVER_SPIN_SEC) { DV.st = DV_RISE; DV.t = 0; DV.ang = 0; }
      break;
    case DV_RISE: {                                   // 往前方斜着上浮 (不掉头)
      float room = DV.side > 0 ? (TANK_R - 50) - DV.x : DV.x - (TANK_L + 50);   // 前方离屏幕边还有多远
      float fwd = room < 20 ? 20 : (room > 140 ? 140 : room);
      float tx = DV.x + DV.side * fwd, ty = WATER_Y + 34.0f;                   // 在屏幕内浮到水面附近
      if (DV.shock > 0) { DV.vx *= (1 - 4 * dt); DV.vy *= (1 - 2 * dt); break; }
      diverSteer(tx, ty, DIVER_SWIM * (DV.fled ? 1.5f : 1.0f), dt);
      if (DV.y < WATER_Y + 40 || DV.t > 18) { DV.st = DV_EXIT; DV.t = 0; }
    } break;
    case DV_EXIT: {
      float tx = DV.side > 0 ? 640.0f : -160.0f, ty = WATER_Y + 32.0f;
      diverSteer(tx, ty, DIVER_SWIM * (DV.fled ? 1.6f : 1.1f), dt);
      if (DV.x > TANK_R + 110 || DV.x < TANK_L - 110 || DV.t > 15) { DV.st = DV_IDLE; DV.carry = false; }
    } break;
  }
  if (!held && DV.st != DV_IDLE) {
    DV.x += DV.vx * dt; DV.y += DV.vy * dt + (near ? 0 : sinf(DV.kick * 0.5f) * 3 * dt);
    if (DV.y < WATER_Y + 24) { DV.y = WATER_Y + 24; if (DV.vy < 0) DV.vy = 0; }
    if (DV.y > SAND_Y - 18) { DV.y = SAND_Y - 18; if (DV.vy > 0) DV.vy = 0; }
    if (DV.st != DV_SPIN) diverOrient(dt, near ? DIVER_NEAR_TILT : tiltCap, 3.0f);
  }
  if (DV.st != DV_IDLE && DV.st != DV_JUMP) {
    DV.bubT -= dt;
    if (DV.bubT <= 0) {
      DV.bubT = frange(0.25f, 0.55f);
      float bx, by; diverPoint(DIVER_REG_X, DIVER_REG_Y, bx, by);
      if (by > WATER_Y + 6) spawnBubble(bx + frange(-1.5f, 1.5f), by, frange(1.2f, 2.4f));
    }
  }
}

static void worldUpdate(float dt) {
  g_time += dt;
  if (g_slosh > 0) { g_slosh -= dt * 2.5f; if (g_slosh < 0) g_slosh = 0; }
  if (g_shakeMsg > 0) g_shakeMsg -= dt;
  if (g_hint > 0) g_hint -= dt;
  for (int sp = 0; sp < NSP; sp++) if (SP[sp].kind == K_SCHOOL) {
    g_schoolT[sp] -= dt;
    if (g_schoolT[sp] <= 0) { g_schoolT[sp] = frange(5, 10); g_schoolTx[sp] = frange(TANK_L + 50, TANK_R - 50); g_schoolTy[sp] = yLevel(SP[sp], frange(SP[sp].yMin, SP[sp].yMax)); }
  }
  diverUpdate(dt);
  for (int i = 0; i < MAX_ENT; i++) {
    Ent &e = E[i]; if (!e.alive) continue;
    const SpInfo &s = SP[e.sp];
    e.hunger += dt / 90.0f * s.appetite; if (e.hunger > 1) e.hunger = 1;
    if (e.eatFlash > 0) e.eatFlash -= dt;
    if (s.kind != K_BOTTOM && e.fade > 0 && !e.leaving) { e.fade -= dt * 0.8f; if (e.fade < 0) e.fade = 0; }
    switch (s.kind) {
      case K_SWIM: updateSwimmer(e, dt); break;
      case K_SCHOOL: updateSchool(e, dt); break;
      case K_DRIFT: updateDrift(e, dt); break;
      case K_HOVER: updateHover(e, dt); break;
      case K_BOTTOM: updateBottom(e, dt); break;
    }
    if (!e.alive) continue;
    if (s.kind == K_SWIM || s.kind == K_SCHOOL) {
      float want = e.fx;
      if (fabsf(e.vx) > 2.0f) want = e.vx > 0 ? 1.0f : -1.0f;
      if (e.sp == SP_SHARK && e.prey >= 0 && E[e.prey].alive) {
        float face = e.fx >= 0 ? 1.0f : -1.0f;
        float front = (E[e.prey].x - e.x) * face;
        want = front > -SHARK_TURN_DEAD ? face : -face;
      }
      float rate = s.kind == K_SCHOOL ? 6.0f : (e.sp == SP_WHALE ? 1.2f : 2.8f);
      if (e.flee > 0) rate *= 2.0f;
      if (want > e.fx) { e.fx += rate * dt; if (e.fx > want) e.fx = want; }
      else if (want < e.fx) { e.fx -= rate * dt; if (e.fx < want) e.fx = want; }
      float sp2 = sqrtf(e.vx * e.vx + e.vy * e.vy);
      e.phase += dt * (2.5f + sp2 * (e.sp == SP_WHALE ? 0.10f : 0.14f));
      float a = atan2f(e.vy, fabsf(e.vx) + 8.0f);
      if (a > 0.35f) a = 0.35f; if (a < -0.35f) a = -0.35f;
      e.pitch += (a - e.pitch) * (dt * 3 > 1 ? 1 : dt * 3);
    }
    if (e.leaving && s.kind != K_BOTTOM) {
      float Lw = halfW(e.sp, e.scale) * 2;
      if (e.x < TANK_L - Lw || e.x > TANK_R + Lw) e.alive = false;
      if (s.kind == K_DRIFT || s.kind == K_HOVER) { e.fade += dt * 0.7f; if (e.fade > 1) e.alive = false; }
    }
  }
  for (int i = 0; i < MAX_RESPAWN; i++) if (RS[i].alive) {
    RS[i].t -= dt;
    if (RS[i].t > 0) continue;
    RS[i].alive = false;
    int sp = RS[i].sp;
    if (countAlive(sp) >= g_set.count[sp]) continue;
    for (int k = 0; k < MAX_ENT; k++) if (!E[k].alive) {
      entInit(E[k], sp, true);
      if (SP[sp].kind == K_BOTTOM) {
        bool left = frand() < 0.5f;
        float hw = halfW(sp, E[k].scale);
        E[k].x = left ? TANK_L + hw : TANK_R - hw; E[k].y = sandY(E[k].x);
        E[k].fx = left ? 1 : -1; E[k].walkDir = E[k].fx;
        E[k].tx = left ? frange(120, 220) : frange(260, 360); E[k].tTimer = 10;
        E[k].vx = E[k].fx * SP[sp].speed;
      } else {
        float sx = 0; int n = 0;
        for (int j = 0; j < MAX_ENT; j++) if (j != k && E[j].alive && E[j].sp == sp) { sx += E[j].x; n++; }
        bool left = n ? (sx / n < 240) : (frand() < 0.5f);
        E[k].x = left ? TANK_L - 12 : TANK_R + 12;
        E[k].vx = left ? SP[sp].speed : -SP[sp].speed; E[k].fx = left ? 1 : -1;
        E[k].y = g_schoolTy[sp] + frange(-20, 20);
      }
      break;
    }
  }
  for (int i = 0; i < MAX_FOOD; i++) if (F[i].alive) {
    Food &f = F[i];
    f.ph += dt * 2.2f;
    if (!f.rest) {
      f.y += 22 * dt; f.x += (f.vx + sinf(f.ph) * 7) * dt; f.vx *= (1 - dt * 0.6f);
      float sy = sandY(f.x) + 2;
      if (f.y >= sy) { f.y = sy; f.rest = true; }
    } else { f.life -= dt; if (f.life <= 0) f.alive = false; }
  }
  for (int i = 0; i < MAX_BUB; i++) if (B[i].alive) {
    Bub &b = B[i]; b.ph += dt * 3; b.y -= (24 + b.r * 6) * dt; b.x += sinf(b.ph) * 10 * dt;
    if (b.y < WATER_Y + 2) b.alive = false;
  }
  static float bubT = 0; bubT -= dt;
  if (bubT <= 0) {
    bubT = frange(0.4f, 1.4f);
    const float xs[4] = {24, 52, 420, 452};
    spawnBubble(xs[rnd() & 3] + frange(-4, 4), SAND_Y - frange(5, 30), frange(1.2f, 2.6f));
  }
  for (int i = 0; i < MAX_DUST; i++) if (DS[i].alive) {
    Dust &d = DS[i];
    d.t += dt;
    if (d.under) {
      d.vx *= (1 - dt * 2.5f); d.vy *= (1 - dt * 2.5f);
      d.x += d.vx * dt; d.y += d.vy * dt;
      int ix = (int)d.x;
      if (d.t > d.life || ix < 0 || ix >= SCR_W || d.y < g_sandClip[ix] + 1 || d.y > SCR_H - 1) d.alive = false;
    } else {
      d.vy += 30 * dt; d.vx *= (1 - dt * 2); d.vy *= (1 - dt * 1.5f);
      d.x += d.vx * dt; d.y += d.vy * dt;
      if (d.t > d.life || (d.vy > 0 && d.x >= 0 && d.x < SCR_W && d.y > g_sandClip[(int)d.x])) d.alive = false;
    }
  }
  for (int i = 0; i < MAX_TRAIL; i++) if (TR[i].alive) { TR[i].t += dt; if (TR[i].t > TRAIL_LIFE) TR[i].alive = false; }
  for (int i = 0; i < MAX_INK; i++) if (INK[i].alive) { INK[i].t += dt; if (INK[i].t > INK_LIFE) INK[i].alive = false; }
  for (int i = 0; i < MAX_RIP; i++) if (RP[i].alive) { RP[i].t += dt; if (RP[i].t > 1.2f) RP[i].alive = false; }
  for (int i = 0; i < MAX_SCARE; i++) if (SC[i].alive) { SC[i].t += dt; if (SC[i].t > 0.5f) SC[i].alive = false; }
  for (int i = 0; i < MAX_BITE; i++) if (BT[i].alive) { BT[i].t += dt; if (BT[i].t > 0.5f) BT[i].alive = false; }
}
