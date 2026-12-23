#pragma once
#include <stdint.h>
typedef int esp_reset_reason_t; inline esp_reset_reason_t esp_reset_reason(){return 0;} inline void esp_restart(){} inline uint32_t esp_random(){return 1;}
