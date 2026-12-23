// =====================================================================
//  赛博鱼缸 CyberFish Tank  v1.4.4 (基于 v1.4.3)
//  Waveshare ESP32-S3-Touch-LCD-4B (480x480 ST7701 RGB + GT911 + QMI8658)
//
//  玩法: 单击屏幕撒饲料 / 快速双击屏幕吓走点击位置附近的生物 / 摇晃设备撒饲料 /
//        长按屏幕或按 BOOT 打开设置
//  v1.4.4: 潜水员从龙虾的另一边入水, 一路朝同一方向游, 不掉头、不变形; 手一碰到龙虾背就直接抓走
//  依赖库: GFX Library for Arduino (1.6.x / 1.7.x)
//  开发板: ESP32S3 Dev Module, Flash 16MB, PSRAM = OPI PSRAM
//
//  任务分工: inputTask (核1, 每10ms) 读触摸+加速度计 -> 事件队列
//            loop (核1) 更新世界 + 画上半屏 + 刷屏;  renderTask (核0) 画下半屏
// =====================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Arduino_GFX_Library.h>
#include "esp_system.h"
#include "esp_heap_caps.h"

#include "board_config.h"
#include "hw.h"
#include "app.h"

SET_LOOP_TASK_STACK_SIZE(16 * 1024);

Arduino_XCA9554SWSPI *expander = new Arduino_XCA9554SWSPI(
  EXIO_LCD_RST, EXIO_LCD_CS, EXIO_LCD_SCK, EXIO_LCD_MOSI, &Wire, TCA9554_ADDR);
Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
  17 /* DE */, 3 /* VSYNC */, 46 /* HSYNC */, 9 /* PCLK */,
  10, 11, 12, 13, 14,
  21, 8, 18, 45, 38, 39,
  40, 41, 42, 2, 1,
  1, 10, 8, 50,
  1, 10, 8, 20,
  0, RGB_PCLK_HZ, false, 0, 0, RGB_BOUNCE_PX);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(
  LCD_W, LCD_H, rgbpanel, 0, true,
  expander, GFX_NOT_DEFINED, st7701_type1_init_operations, sizeof(st7701_type1_init_operations));

static uint16_t *g_back = nullptr;

// 设置保存 (和 v1.4.0 起相同的结构, 已保存的设置可以继续用)
//   点"保存"后不直接写 flash (RGB 屏在写 flash 时会花屏), 而是把设置放进 RTC 内存再重启, 开机时写入
#define SET_KEY   "set4"
#define SET_MAGIC 0xF15A7A14u
struct PendingSave { uint32_t magic; Settings s; uint32_t chk; };
RTC_NOINIT_ATTR PendingSave g_pending;
static uint32_t chkOf(const Settings &s) {
  const uint8_t *p = (const uint8_t *)&s; uint32_t h = 2166136261u;
  for (size_t i = 0; i < sizeof(Settings); i++) { h ^= p[i]; h *= 16777619u; }
  return h;
}
static bool settingsValid(const Settings &s) {
  for (int i = 0; i < NSP; i++) if (s.count[i] > SP[i].mx) return false;
  return s.bright >= 10 && s.bright <= 100 && s.shake <= 3 && s.diver <= 1;
}
static void settingsBootSync() {
  Preferences pref;
  if (g_pending.magic == SET_MAGIC && g_pending.chk == chkOf(g_pending.s) && settingsValid(g_pending.s)) {
    pref.begin("cfish", false); pref.putBytes(SET_KEY, &g_pending.s, sizeof(Settings)); pref.end();
    Serial.println("[SET] saved to flash");
  }
  g_pending.magic = 0;
  settingsDefault(g_set);
  Settings s;
  pref.begin("cfish", true);
  size_t n = pref.getBytes(SET_KEY, &s, sizeof(Settings));
  pref.end();
  if (n == sizeof(Settings) && settingsValid(s)) { g_set = s; Serial.println("[SET] loaded"); }
  else Serial.println("[SET] defaults");
}
static void saveAndRestart() {
  g_pending.s = g_set; g_pending.chk = chkOf(g_set); g_pending.magic = SET_MAGIC;
  Serial.println("[SET] restart to save..."); Serial.flush();
  delay(400);
  esp_restart();
}

struct InEvent { uint8_t type; int16_t x, y; };
static QueueHandle_t g_evq = nullptr;
static void pushEvent(int ev, int x, int y) {
  InEvent e = {(uint8_t)ev, (int16_t)x, (int16_t)y};
  xQueueSend(g_evq, &e, 0);
#if TOUCH_DEBUG
  static const char *nm[] = {"", "rawtap", "TAP", "DOUBLE", "LONG", "SHAKE"};
  Serial.printf("[GEST] %lu ms %s (%d,%d)\n", (unsigned long)millis(), nm[ev], x, y);
#endif
}
static void inputTask(void *) {
  float gx = 0, gy = 0, gz = 1; bool gInit = false;
  uint32_t shakeMs = 0, touchMs = 0;
  for (;;) {
    uint32_t now = millis();
    int tx = 0, ty = 0;
    bool down = touchRead(tx, ty);
    if (down) touchMs = now;
    gestureSample(down, tx, ty, now, pushEvent);
    float ax, ay, az;
    if (imuRead(ax, ay, az)) {
      if (!gInit) { gx = ax; gy = ay; gz = az; gInit = true; }
      gx += (ax - gx) * 0.03f; gy += (ay - gy) * 0.03f; gz += (az - gz) * 0.03f;
      float dx = ax - gx, dy = ay - gy, dz = az - gz;
      float dyn = sqrtf(dx * dx + dy * dy + dz * dz);
      if (dyn > shakeThreshold() && now - shakeMs > 1200 && now - touchMs > 400) { shakeMs = now; pushEvent(EV_SHAKE, (int)(dyn * 100), 0); }
    }
    vTaskDelay(pdMS_TO_TICKS(INPUT_POLL_MS));
  }
}

static SemaphoreHandle_t semGo = nullptr, semDone = nullptr;
static volatile uint32_t g_opsBottom = 0;
static void renderTask(void *) {
  for (;;) {
    xSemaphoreTake(semGo, portMAX_DELAY);
    uint32_t ops = 0;
    appRender(g_back, LCD_H / 2, LCD_H, &ops);
    g_opsBottom = ops;
    xSemaphoreGive(semDone);
  }
}
static void blitToPanel(int x, int y, int w, int h, const uint16_t *px) { gfx->draw16bitRGBBitmap(x, y, (uint16_t *)px, w, h); }
static uint32_t g_flushPx = 0;
static void renderFrame() {
#if DUAL_CORE_RENDER
  xSemaphoreGive(semGo);
  appRender(g_back, 0, LCD_H / 2);
  xSemaphoreTake(semDone, portMAX_DELAY);
#else
  appRender(g_back, 0, LCD_H);
#endif
#if DIRTY_FLUSH
  g_flushPx = appFlush(g_back, blitToPanel);
#else
  for (int y = 0; y < SCR_H; y++) { g_dirtyPrev[y] = DIRTY_ALL; g_dirtyCur[y] = 0; }
  gfx->draw16bitRGBBitmap(0, 0, g_back, LCD_W, LCD_H);
  g_flushPx = LCD_W * LCD_H;
#endif
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n== CyberFish Tank v1.4.4 / ESP32-S3-Touch-LCD-4B ==");
  Serial.printf("[BOOT] reset reason %d\n", (int)esp_reset_reason());
  pinMode(PIN_BOOT, INPUT_PULLUP);
  settingsBootSync();
  if (!psramFound()) Serial.println("[ERR] PSRAM not found! Tools -> PSRAM -> OPI PSRAM");
  g_back = (uint16_t *)heap_caps_malloc(LCD_W * LCD_H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  g_bg = (uint16_t *)heap_caps_malloc(LCD_W * LCD_H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!g_back || !g_bg) { Serial.println("[ERR] buffer alloc failed"); while (1) delay(1000); }
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_FREQ);
  if (!gfx->begin(RGB_PCLK_HZ)) Serial.println("[ERR] gfx->begin() failed");
  gfx->fillScreen(0x0000);
  blInit(g_set.bright);
  touchInit();
  imuInit();
  g_rng ^= (uint32_t)esp_random();
  uint32_t t0 = millis();
  appInit();
  Serial.printf("[APP] init %lu ms, free PSRAM %u, internal %u\n", (unsigned long)(millis() - t0),
                heap_caps_get_free_size(MALLOC_CAP_SPIRAM), heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  g_evq = xQueueCreate(16, sizeof(InEvent));
  xTaskCreatePinnedToCore(inputTask, "input", 4096, nullptr, 3, nullptr, 1);
#if DUAL_CORE_RENDER
  semGo = xSemaphoreCreateBinary(); semDone = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(renderTask, "render0", 16384, nullptr, 2, nullptr, 0);
#endif
}

void loop() {
  static uint32_t lastUs = micros();
  static uint32_t statT = millis(); static int frames = 0;
  static uint32_t renderUs = 0;
  static bool bootPrev = true; static uint32_t bootT = 0;
  uint32_t now = micros();
  float dt = (now - lastUs) / 1e6f; lastUs = now;
  if (dt > 0.1f) dt = 0.1f;
  InEvent ev;
  while (xQueueReceive(g_evq, &ev, 0) == pdTRUE)
    if (appEvent(ev.type, ev.x, ev.y)) blSet(g_set.bright);
  bool boot = digitalRead(PIN_BOOT);
  if (bootPrev && !boot && millis() - bootT > 250) { appButton(); bootT = millis(); }
  bootPrev = boot;
  appUpdate(dt);
  uint32_t r0 = micros();
  renderFrame();
  renderUs += micros() - r0;
  if (g_saveRequest) { renderFrame(); saveAndRestart(); }
  frames++;
  if (millis() - statT >= 5000) {
    Serial.printf("[FPS] %.1f  render %lu us/frame  flush %u px  diver trips %d taken %d saved %d\n",
                  frames * 1000.0f / (millis() - statT), (unsigned long)(renderUs / frames),
                  (unsigned)g_flushPx, g_diverTrips, g_lobstersTaken, g_lobstersSaved);
    frames = 0; renderUs = 0; statT = millis();
  }
  uint32_t spent = micros() - now, budget = 1000000 / TARGET_FPS;
  if (spent < budget) delay((budget - spent) / 1000);
  else delay(1);
}
