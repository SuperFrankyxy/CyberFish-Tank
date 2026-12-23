#pragma once
#include <stdint.h>
#include <stddef.h>
#include "Wire.h"
#define GFX_NOT_DEFINED -1
static const uint8_t st7701_type1_init_operations[] = {0};
struct Arduino_DataBus{};
struct Arduino_XCA9554SWSPI: Arduino_DataBus { Arduino_XCA9554SWSPI(int8_t,int8_t,int8_t,int8_t,TwoWire* =&Wire,uint8_t=0x20){} };
struct Arduino_ESP32RGBPanel { Arduino_ESP32RGBPanel(int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,int8_t,
 uint16_t,uint16_t,uint16_t,uint16_t,uint16_t,uint16_t,uint16_t,uint16_t,uint16_t=0,int32_t=GFX_NOT_DEFINED,bool=false,uint16_t=0,uint16_t=0,size_t=0){} };
struct Arduino_RGB_Display { Arduino_RGB_Display(int16_t,int16_t,Arduino_ESP32RGBPanel*,uint8_t=0,bool=true,Arduino_DataBus* =NULL,int8_t=GFX_NOT_DEFINED,const uint8_t* =NULL,size_t=0){}
 bool begin(int32_t=GFX_NOT_DEFINED){return true;} void fillScreen(uint16_t){} void draw16bitRGBBitmap(int16_t,int16_t,uint16_t*,int16_t,int16_t){} };
