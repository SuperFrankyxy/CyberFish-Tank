// =====================================================================
//  应用层: 输入处理, 设置界面, 每帧绘制 (与硬件无关, 可在电脑上模拟)
//  互动: 单击 = 撒饲料; 双击 = 点击位置附近的生物受惊 (双击拎着龙虾的潜水员 = 他抖一下松手);
//        长按 / BOOT = 设置
// =====================================================================
#pragma once
#include "draw.h"
#include "text_assets.h"

static uint16_t *g_bg = nullptr;
static bool g_uiOpen = false, g_saveRequest = false, g_saving = false, g_settingsDirty = false;
static uint8_t g_order[MAX_ENT];
static int g_nOrder = 0;
static uint32_t g_dirtyPrev[SCR_H], g_dirtyCur[SCR_H];

#define UI_X 6
#define UI_Y 4
#define UI_W 468
#define UI_H 472
#define UI_ROWS 10
#define UI_ROW0 48
#define UI_ROWH 29
static inline int cellX(int col) { return col ? 252 : 22; }
static inline int cellY(int row) { return UI_ROW0 + row * UI_ROWH; }
#define ROW_C 14
#define BTN_Y 406
#define BTN_H 34
static const int BTN_X[3] = {32, 184, 336};
#define BTN_W 112
#define PM_R 11
#define HIT_R 14

static void drawNumber(RC &rc, int v, int cx, int y, Col c, bool pct = false) {
  char buf[6]; int n = 0;
  if (v >= 100) buf[n++] = '0' + v / 100;
  if (v >= 10) buf[n++] = '0' + (v / 10) % 10;
  buf[n++] = '0' + v % 10;
  if (pct) buf[n++] = '%';
  int w = 0; for (int i = 0; i < n; i++) w += DIG[buf[i] == '%' ? 10 : buf[i] - '0'].w - 1;
  int x = cx - w / 2;
  for (int i = 0; i < n; i++) { const TextImg &g = DIG[buf[i] == '%' ? 10 : buf[i] - '0']; blitText(rc, g, x, y, c); x += g.w - 1; }
}
static void drawPlusMinus(RC &rc, int cx, int cy, bool plus, Col c, bool enabled) {
  float k = enabled ? 1.0f : 0.3f;
  Path p; p.clear();
  for (int i = 0; i <= 16; i++) { float a = i * 2 * PI_F / 16; p.add(cx + PM_R * cosf(a), cy + PM_R * sinf(a)); }
  strokePath(rc, p, false, c, BR_THIN, 0.8f * k);
  seg(rc, cx - 5.0f, (float)cy, cx + 5.0f, (float)cy, c, BR_THIN, k);
  if (plus) seg(rc, (float)cx, cy - 5.0f, (float)cx, cy + 5.0f, c, BR_THIN, k);
}
static void drawUI(RC &rc) {
  Col cyan = mkCol(60, 220, 255), white = mkCol(235, 245, 255), dimw = mkCol(150, 170, 190), opt = mkCol(255, 240, 160);
  dimRect(rc, UI_X, UI_Y, UI_W, UI_H, 56, mkCol(0, 6, 18));
  neonRoundRect(rc, UI_X + 2, UI_Y + 2, UI_W - 4, UI_H - 4, 14, cyan, BR_NORM);
  blitText(rc, TXT[T_TITLE], 240 - TXT[T_TITLE].w / 2, UI_Y + 9, white);
  seg(rc, 40, UI_Y + 39, 440, UI_Y + 39, mkCol(40, 120, 200), BR_HAIR, 0.7f);
  for (int i = 0; i < NSP; i++) {
    int col = i / UI_ROWS, row = i % UI_ROWS;
    int x = cellX(col), y = cellY(row);
    const TextImg &t = TXT[T_SP0 + i];
    blitText(rc, t, x, y + ROW_C - t.h / 2, SP[i].col);
    int v = g_set.count[i];
    drawPlusMinus(rc, x + 112, y + ROW_C, false, cyan, v > 0);
    drawNumber(rc, v, x + 144, y + ROW_C - 9, white);
    drawPlusMinus(rc, x + 176, y + ROW_C, true, cyan, v < SP[i].mx);
  }
  int y = cellY(UI_ROWS);
  blitText(rc, TXT[T_BRIGHT], cellX(0), y + ROW_C - TXT[T_BRIGHT].h / 2, opt);
  drawPlusMinus(rc, cellX(0) + 100, y + ROW_C, false, cyan, g_set.bright > 10);
  drawNumber(rc, g_set.bright, cellX(0) + 144, y + ROW_C - 9, white, true);
  drawPlusMinus(rc, cellX(0) + 188, y + ROW_C, true, cyan, g_set.bright < 100);
  blitText(rc, TXT[T_SHAKE], cellX(1), y + ROW_C - TXT[T_SHAKE].h / 2, opt);
  drawPlusMinus(rc, cellX(1) + 112, y + ROW_C, false, cyan, g_set.shake > 0);
  const TextImg &lv = TXT[T_OFF + g_set.shake];
  blitText(rc, lv, cellX(1) + 144 - lv.w / 2, y + ROW_C - lv.h / 2, white);
  drawPlusMinus(rc, cellX(1) + 176, y + ROW_C, true, cyan, g_set.shake < 3);
  y = cellY(UI_ROWS + 1);
  blitText(rc, TXT[T_DIVER], cellX(0), y + ROW_C - TXT[T_DIVER].h / 2, DIVER_COL);
  drawPlusMinus(rc, cellX(0) + 112, y + ROW_C, false, cyan, g_set.diver > 0);
  const TextImg &dv = g_set.diver ? TXT[T_ON] : TXT[T_OFF];
  blitText(rc, dv, cellX(0) + 144 - dv.w / 2, y + ROW_C - dv.h / 2, white);
  drawPlusMinus(rc, cellX(0) + 176, y + ROW_C, true, cyan, g_set.diver < 1);
  const int ids[3] = {T_DEFAULT, T_SAVE, T_CLOSE};
  const Col bc[3] = {mkCol(255, 170, 60), mkCol(60, 255, 140), mkCol(60, 220, 255)};
  for (int i = 0; i < 3; i++) {
    neonRoundRect(rc, BTN_X[i], BTN_Y, BTN_W, BTN_H, 10, bc[i], BR_NORM);
    const TextImg &t = TXT[ids[i]];
    blitText(rc, t, BTN_X[i] + BTN_W / 2 - t.w / 2, BTN_Y + BTN_H / 2 - t.h / 2, white);
  }
  blitText(rc, TXT[T_FOOT], 240 - TXT[T_FOOT].w / 2, BTN_Y + BTN_H + 10, dimw);
}
static inline bool hitCircle(int x, int y, int cx, int cy, int r) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r; }
static bool uiTap(int x, int y) {
  for (int i = 0; i < NSP; i++) {
    int cx = cellX(i / UI_ROWS), cy = cellY(i % UI_ROWS) + ROW_C;
    if (hitCircle(x, y, cx + 112, cy, HIT_R) && g_set.count[i] > 0) { g_set.count[i]--; g_settingsDirty = true; syncPopulation(false); return false; }
    if (hitCircle(x, y, cx + 176, cy, HIT_R) && g_set.count[i] < SP[i].mx) { g_set.count[i]++; g_settingsDirty = true; syncPopulation(false); return false; }
  }
  int cy = cellY(UI_ROWS) + ROW_C;
  if (hitCircle(x, y, cellX(0) + 100, cy, HIT_R) && g_set.bright > 10) { g_set.bright -= 10; g_settingsDirty = true; return true; }
  if (hitCircle(x, y, cellX(0) + 188, cy, HIT_R) && g_set.bright < 100) { g_set.bright += 10; g_settingsDirty = true; return true; }
  if (hitCircle(x, y, cellX(1) + 112, cy, HIT_R) && g_set.shake > 0) { g_set.shake--; g_settingsDirty = true; return false; }
  if (hitCircle(x, y, cellX(1) + 176, cy, HIT_R) && g_set.shake < 3) { g_set.shake++; g_settingsDirty = true; return false; }
  cy = cellY(UI_ROWS + 1) + ROW_C;
  if (hitCircle(x, y, cellX(0) + 112, cy, HIT_R) && g_set.diver > 0) { g_set.diver = 0; g_settingsDirty = true; return false; }
  if (hitCircle(x, y, cellX(0) + 176, cy, HIT_R) && g_set.diver < 1) { g_set.diver = 1; g_settingsDirty = true; g_diverT = 3.0f; return false; }
  for (int i = 0; i < 3; i++) {
    if (x >= BTN_X[i] && x < BTN_X[i] + BTN_W && y >= BTN_Y - 4 && y < BTN_Y + BTN_H + 4) {
      if (i == 0) { uint8_t b = g_set.bright; settingsDefault(g_set); g_set.bright = b; g_settingsDirty = true; syncPopulation(false); }
      if (i == 1) { g_saving = true; g_saveRequest = true; }
      if (i == 2) g_uiOpen = false;
      return false;
    }
  }
  return false;
}

// 手势识别 (按毫秒时间判断, 与帧率无关)
#define TAP_MAX_MS      350
#define TAP_MOVE_MAX    40
#define DOUBLE_TAP_MS   400
#define DOUBLE_TAP_DIST 70
#define LONG_PRESS_MS   800
#define DEBOUNCE_UP_MS  12

enum GestureEv { EV_NONE = 0, EV_RAWTAP, EV_TAP, EV_DOUBLE, EV_LONG, EV_SHAKE };
typedef void (*GestureEmit)(int ev, int x, int y);
struct Gesture {
  bool down = false, longFired = false, moved = false;
  uint32_t downMs = 0, upMs = 0;
  int x0 = 0, y0 = 0, x = 0, y = 0;
  bool pending = false; uint32_t pendUpMs = 0; int pendX = 0, pendY = 0;
  bool upCandidate = false; uint32_t upCandMs = 0;
};
static Gesture g_gest;
static void gestureSample(bool down, int x, int y, uint32_t ms, GestureEmit emit) {
  Gesture &g = g_gest;
  if (!down && g.down) {
    if (!g.upCandidate) { g.upCandidate = true; g.upCandMs = ms; }
    if (ms - g.upCandMs < DEBOUNCE_UP_MS) down = true;
  } else if (down) g.upCandidate = false;
  if (down) {
    if (!g.down) { g.down = true; g.longFired = false; g.moved = false; g.downMs = ms; g.x0 = g.x = x; g.y0 = g.y = y; }
    else {
      g.x = x; g.y = y;
      if (abs(x - g.x0) + abs(y - g.y0) > TAP_MOVE_MAX) g.moved = true;
      if (!g.longFired && !g.moved && ms - g.downMs >= LONG_PRESS_MS) { g.longFired = true; g.pending = false; emit(EV_LONG, g.x0, g.y0); }
    }
  } else if (g.down) {
    g.down = false; g.upCandidate = false;
    uint32_t up = g.upCandMs;
    bool isTap = !g.longFired && !g.moved && (up - g.downMs) <= TAP_MAX_MS;
    if (isTap) {
      emit(EV_RAWTAP, g.x0, g.y0);
      if (g.pending && (g.downMs - g.pendUpMs) <= DOUBLE_TAP_MS && abs(g.x0 - g.pendX) + abs(g.y0 - g.pendY) <= DOUBLE_TAP_DIST) {
        g.pending = false;
        emit(EV_DOUBLE, (g.x0 + g.pendX) / 2, (g.y0 + g.pendY) / 2);
      } else {
        if (g.pending) emit(EV_TAP, g.pendX, g.pendY);
        g.pending = true; g.pendUpMs = up; g.pendX = g.x0; g.pendY = g.y0;
      }
    }
  }
  if (g.pending && !g.down && ms - g.pendUpMs > DOUBLE_TAP_MS) { g.pending = false; emit(EV_TAP, g.pendX, g.pendY); }
}
static int g_lastScared = 0;
static bool appEvent(int ev, int x, int y) {
  if (g_saving) return false;
  switch (ev) {
    case EV_RAWTAP: if (g_uiOpen) return uiTap(x, y); break;
    case EV_TAP:    if (!g_uiOpen) { feedAt((float)x, (float)y); g_hint = 0; } break;
    case EV_DOUBLE: if (!g_uiOpen) { g_lastScared = scareAt((float)x, (float)y); g_hint = 0; } break;
    case EV_LONG:   if (!g_uiOpen) g_uiOpen = true; break;
    case EV_SHAKE:  if (!g_uiOpen && g_set.shake > 0) { feedShake(x / 100.0f); g_hint = 0; } break;
  }
  return false;
}
static void appButton() { if (!g_saving) { g_uiOpen = !g_uiOpen; g_gest.pending = false; } }
static float shakeThreshold() { const float th[4] = {99, 1.2f, 0.8f, 0.5f}; return th[g_set.shake]; }

static void appInit() {
  brushesInit();
  worldInit();
  if (g_bg) renderBackground(g_bg);
  for (int y = 0; y < SCR_H; y++) { g_dirtyPrev[y] = DIRTY_ALL; g_dirtyCur[y] = 0; }
}
static void appUpdate(float dt) {
  if (dt > 0.06f) dt = 0.06f;
  worldUpdate(dt);
  g_nOrder = 0;
  for (int layer = 0; layer <= 9; layer++)
    for (int i = 0; i < MAX_ENT; i++) if (E[i].alive && SP[E[i].sp].layer == layer) g_order[g_nOrder++] = (uint8_t)i;
}
static void restoreRows(uint16_t *fb, int y0, int y1, bool full) {
  for (int y = y0; y < y1; y++) {
    uint32_t m = full ? DIRTY_ALL : g_dirtyPrev[y];
    if (!m) continue;
    uint16_t *dst = fb + y * SCR_W; const uint16_t *src = g_bg + y * SCR_W;
    int c = 0;
    while (c < 30) {
      if (!(m & (1u << c))) { c++; continue; }
      int c0 = c; while (c < 30 && (m & (1u << c))) c++;
      memcpy(dst + c0 * DIRTY_CHUNK, src + c0 * DIRTY_CHUNK, (size_t)(c - c0) * DIRTY_CHUNK * 2);
    }
  }
}
// 绘制顺序: 背景(含底砂) -> 后景水草 -> 鲎的隧道 -> 底栖生物 -> 沙粒 -> 饲料 -> 游泳/漂浮的生物
//          -> 章鱼墨团 -> 潜水员 -> 前景水草 -> 气泡 -> 闪光 -> 惊吓波纹 -> 水面 -> 水花 -> 涟漪 -> 文字/设置
static void appRender(uint16_t *fb, int y0, int y1, uint32_t *ops = nullptr, bool full = false) {
  restoreRows(fb, y0, y1, full);
  for (int y = y0; y < y1; y++) g_dirtyCur[y] = 0;
  RC rc = {fb, 0, y0, SCR_W, y1, 0, g_bg, g_dirtyCur, nullptr, 0};
  drawPlantsBack(rc);
  drawTrails(rc);
  for (int k = 0; k < g_nOrder; k++) { const Ent &e = E[g_order[k]]; if (SP[e.sp].kind == K_BOTTOM) drawEnt(rc, e); }
  drawDust(rc);
  drawFood(rc);
  for (int k = 0; k < g_nOrder; k++) { const Ent &e = E[g_order[k]]; if (SP[e.sp].kind != K_BOTTOM) drawEnt(rc, e); }
  drawInk(rc);
  drawDiver(rc);
  drawPlantsFront(rc);
  drawBubbles(rc);
  drawBites(rc);
  drawScares(rc);
  drawWater(rc);
  drawSplash(rc);
  drawRipples(rc);
  if (g_hint > 0 && !g_uiOpen) {
    int a = g_hint > 1 ? 256 : (int)(g_hint * 256);
    const TextImg &t = TXT[T_HINT];
    blitText(rc, t, 240 - t.w / 2, 452, mkCol(200, 225, 255), a);
  }
  bool anyFish = false; for (int i = 0; i < NSP; i++) if (g_set.count[i]) anyFish = true;
  if (!anyFish && !g_uiOpen) { const TextImg &t = TXT[T_EMPTY]; blitText(rc, t, 240 - t.w / 2, 220, mkCol(200, 225, 255)); }
  if (g_shakeMsg > 0 && !g_uiOpen) {
    int a = g_shakeMsg > 0.5f ? 256 : (int)(g_shakeMsg * 512);
    const TextImg &t = TXT[T_SHAKEN]; blitText(rc, t, 240 - t.w / 2, 6, mkCol(255, 220, 120), a);
  }
  if (g_uiOpen) drawUI(rc);
  if (g_saving) {
    dimRect(rc, 0, 0, SCR_W, SCR_H, 60, mkCol(0, 0, 0));
    const TextImg &t = TXT[T_SAVING]; blitText(rc, t, 240 - t.w / 2, 228, mkCol(120, 255, 180));
  }
  if (ops) *ops = rc.ops;
}
typedef void (*BlitFn)(int x, int y, int w, int h, const uint16_t *px);
#define FLUSH_ROWS 8
static uint16_t g_flushTmp[SCR_W * FLUSH_ROWS];
static uint32_t appFlush(const uint16_t *fb, BlitFn blit) {
  uint32_t total = 0;
  for (int y0 = 0; y0 < SCR_H; y0 += FLUSH_ROWS) {
    int y1 = y0 + FLUSH_ROWS > SCR_H ? SCR_H : y0 + FLUSH_ROWS;
    uint32_t m = 0;
    for (int y = y0; y < y1; y++) m |= g_dirtyPrev[y] | g_dirtyCur[y];
    int c = 0;
    while (c < 30) {
      if (!(m & (1u << c))) { c++; continue; }
      int c0 = c; while (c < 30 && (m & (1u << c))) c++;
      int x = c0 * DIRTY_CHUNK, w = (c - c0) * DIRTY_CHUNK, h = y1 - y0;
      for (int y = y0; y < y1; y++) memcpy(g_flushTmp + (y - y0) * w, fb + y * SCR_W + x, (size_t)w * 2);
      blit(x, y0, w, h, g_flushTmp);
      total += (uint32_t)(w * h);
    }
  }
  for (int y = 0; y < SCR_H; y++) { g_dirtyPrev[y] = g_dirtyCur[y]; g_dirtyCur[y] = 0; }
  return total;
}
