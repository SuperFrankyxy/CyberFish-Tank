// =====================================================================
//  硬件驱动: TCA9554 IO 扩展 / GT911 触摸 / QMI8658 加速度计 / 背光 PWM
//  setup() 之后只有输入任务访问 I2C
// =====================================================================
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "board_config.h"

static bool i2cProbe(uint8_t addr) { Wire.beginTransmission(addr); return Wire.endTransmission() == 0; }
static bool i2cW8(uint8_t addr, uint8_t reg, uint8_t v) { Wire.beginTransmission(addr); Wire.write(reg); Wire.write(v); return Wire.endTransmission() == 0; }
static bool i2cR(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(addr); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)addr, (int)n) != n) return false;
  for (int i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}
static void exioMode(uint8_t pin, bool output) {
  uint8_t cfg = 0xFF; i2cR(TCA9554_ADDR, 0x03, &cfg, 1);
  if (output) cfg &= ~(1 << pin); else cfg |= (1 << pin);
  i2cW8(TCA9554_ADDR, 0x03, cfg);
}
static void exioWrite(uint8_t pin, bool level) {
  uint8_t out = 0xFF; i2cR(TCA9554_ADDR, 0x01, &out, 1);
  if (level) out |= (1 << pin); else out &= ~(1 << pin);
  i2cW8(TCA9554_ADDR, 0x01, out);
}
static bool g_blOk = false;
static void blSet(int pct) {
#if BL_ENABLE
  if (!g_blOk) return;
  if (pct < BL_MIN) pct = BL_MIN; if (pct > 100) pct = 100;
  const int maxd = (1 << BL_PWM_BITS) - 1;
  int duty = pct * maxd / 100;
  if (BL_ACTIVE_LOW) duty = maxd - duty;
  ledcWrite(PIN_LCD_BL, duty);
#else
  (void)pct;
#endif
}
static void blInit(int pct) {
#if BL_ENABLE
  g_blOk = ledcAttach(PIN_LCD_BL, BL_PWM_FREQ, BL_PWM_BITS);
  Serial.printf("[BL] PWM %s\n", g_blOk ? "OK" : "FAIL");
  blSet(pct);
#else
  (void)pct;
#endif
}
static uint8_t g_gtAddr = 0;
static bool gtR(uint16_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(g_gtAddr); Wire.write(reg >> 8); Wire.write(reg & 0xFF);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)g_gtAddr, (int)n) != n) return false;
  for (int i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}
static bool gtW8(uint16_t reg, uint8_t v) {
  Wire.beginTransmission(g_gtAddr); Wire.write(reg >> 8); Wire.write(reg & 0xFF); Wire.write(v);
  return Wire.endTransmission() == 0;
}
static bool touchInit() {
  exioMode(EXIO_TP_RST, true); exioMode(EXIO_TP_INT, true);
  exioWrite(EXIO_TP_INT, 1); exioWrite(EXIO_TP_RST, 0); delay(12);
  exioWrite(EXIO_TP_RST, 1); delay(8);
  exioWrite(EXIO_TP_INT, 1); delay(55);
  exioMode(EXIO_TP_INT, false); delay(50);
  const uint8_t addrs[2] = {GT911_ADDR1, GT911_ADDR2};
  for (int i = 0; i < 2; i++) if (i2cProbe(addrs[i])) {
    g_gtAddr = addrs[i];
    uint8_t id[4] = {0}; gtR(0x8140, id, 4);
    Serial.printf("[TOUCH] GT911 OK 0x%02X id=%c%c%c\n", g_gtAddr, id[0], id[1], id[2]);
    gtW8(0x814E, 0);
    return true;
  }
  Serial.println("[TOUCH] GT911 not found");
  return false;
}
static bool g_lastDown = false; static int g_lastX = 0, g_lastY = 0;
static bool touchRead(int &x, int &y) {
  if (!g_gtAddr) return false;
  uint8_t st = 0;
  if (!gtR(0x814E, &st, 1)) { x = g_lastX; y = g_lastY; return g_lastDown; }
  if (!(st & 0x80)) { x = g_lastX; y = g_lastY; return g_lastDown; }
  int n = st & 0x0F;
  bool down = false;
  if (n > 0 && n <= 5) {
    uint8_t d[8];
    if (gtR(0x814F, d, 8)) {
      int tx = d[1] | (d[2] << 8), ty = d[3] | (d[4] << 8);
#if TOUCH_SWAP_XY
      int t = tx; tx = ty; ty = t;
#endif
#if TOUCH_INV_X
      tx = LCD_W - 1 - tx;
#endif
#if TOUCH_INV_Y
      ty = LCD_H - 1 - ty;
#endif
      if (tx < 0) tx = 0; if (tx >= LCD_W) tx = LCD_W - 1;
      if (ty < 0) ty = 0; if (ty >= LCD_H) ty = LCD_H - 1;
      g_lastX = tx; g_lastY = ty; down = true;
    }
  }
  gtW8(0x814E, 0);
  g_lastDown = down; x = g_lastX; y = g_lastY;
  return down;
}
static uint8_t g_qmiAddr = 0;
static bool imuInit() {
  const uint8_t addrs[2] = {QMI_ADDR1, QMI_ADDR2};
  for (int i = 0; i < 2; i++) {
    uint8_t who = 0;
    if (i2cR(addrs[i], 0x00, &who, 1) && who == 0x05) {
      g_qmiAddr = addrs[i];
      i2cW8(g_qmiAddr, 0x02, 0x40); i2cW8(g_qmiAddr, 0x03, 0x25); i2cW8(g_qmiAddr, 0x08, 0x01);
      delay(20);
      Serial.printf("[IMU] QMI8658 OK 0x%02X\n", g_qmiAddr);
      return true;
    }
  }
  Serial.println("[IMU] QMI8658 not found (摇晃投喂不可用)");
  return false;
}
static bool imuRead(float &ax, float &ay, float &az) {
  if (!g_qmiAddr) return false;
  uint8_t d[6];
  if (!i2cR(g_qmiAddr, 0x35, d, 6)) return false;
  ax = (int16_t)(d[0] | (d[1] << 8)) / 4096.0f;
  ay = (int16_t)(d[2] | (d[3] << 8)) / 4096.0f;
  az = (int16_t)(d[4] | (d[5] << 8)) / 4096.0f;
  return true;
}
