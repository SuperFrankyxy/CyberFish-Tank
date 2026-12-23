// =====================================================================
//  Waveshare ESP32-S3-Touch-LCD-4B  板级配置 (赛博鱼缸)
//  引脚来源: 微雪官方 Arduino 示例 02_GFX_AsciiTable
// =====================================================================
#pragma once
#include <stdint.h>

#define LCD_W            480
#define LCD_H            480
#define RGB_PCLK_HZ      12000000      // 画面左右抽动/漂移时改成 10000000
#define RGB_BOUNCE_PX    (LCD_W * 10)  // 编译报错改为 0

#define PIN_LCD_BL       4
#define BL_ENABLE        1
#define BL_PWM_FREQ      300000
#define BL_PWM_BITS      6
#define BL_ACTIVE_LOW    1             // 若调高亮度反而变暗, 改为 0
#define BL_MIN           10

#define PIN_I2C_SDA      47
#define PIN_I2C_SCL      48
#define I2C_FREQ         400000

#define TCA9554_ADDR     0x20
#define EXIO_LCD_CS      0
#define EXIO_LCD_MOSI    1
#define EXIO_LCD_SCK     2
#define EXIO_TP_RST      5
#define EXIO_TP_INT      6
#define EXIO_LCD_RST     7

#define GT911_ADDR1      0x14
#define GT911_ADDR2      0x5D
#define QMI_ADDR1        0x6B
#define QMI_ADDR2        0x6A

#define PIN_BOOT         0

#define TARGET_FPS       30
#define DUAL_CORE_RENDER 1
#define DIRTY_FLUSH      1             // 1 = 只刷新变化的区域; 0 = 每帧整屏刷新 (排查残影时用)

#define INPUT_POLL_MS    10
#define TOUCH_DEBUG      0             // 1 = 串口打印每次按下/抬起和识别出的手势

#define TOUCH_SWAP_XY    0
#define TOUCH_INV_X      0
#define TOUCH_INV_Y      0
