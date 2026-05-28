#pragma once
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#define HT3X_I2C_ADDR   0x44

void HT3X_Init(SemaphoreHandle_t mutex);
bool HT3X_GetData(float *temperature, float *humidity);