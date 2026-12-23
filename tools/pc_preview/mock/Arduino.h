#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define INPUT_PULLUP 2
#define RTC_NOINIT_ATTR
#define SET_LOOP_TASK_STACK_SIZE(x)
inline uint32_t millis(){return 0;} inline uint32_t micros(){return 0;} inline void delay(uint32_t){}
inline void pinMode(int,int){} inline int digitalRead(int){return 1;}
inline bool ledcAttach(uint8_t,uint32_t,uint8_t){return true;} inline bool ledcWrite(uint8_t,uint32_t){return true;}
inline bool psramFound(){return true;}
struct SerialC{ void begin(int){} void println(const char*s=""){(void)s;} void printf(const char*,...){} void flush(){} };
static SerialC Serial;
typedef void* SemaphoreHandle_t; inline void* xSemaphoreCreateBinary(){return 0;} inline int xSemaphoreGive(void*){return 1;} inline int xSemaphoreTake(void*,uint32_t){return 1;}
typedef void* QueueHandle_t; inline void* xQueueCreate(int,int){return 0;} inline int xQueueSend(void*,const void*,int){return 1;} inline int xQueueReceive(void*,void*,int){return 0;}
#define pdTRUE 1
#define pdMS_TO_TICKS(x) (x)
inline void vTaskDelay(int){}
#define portMAX_DELAY 0xffffffff
inline int xTaskCreatePinnedToCore(void(*)(void*),const char*,uint32_t,void*,int,void*,int){return 1;}
