#pragma once
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#define OLED_SDA_PIN    GPIO_NUM_21
#define OLED_SCL_PIN    GPIO_NUM_22
#define OLED_I2C_ADDR   0x3C

void Oled_Init(SemaphoreHandle_t mutex);
void Oled_Clear();
void Oled_ShowInfo(int angle, int button_state);
void Oled_ShowInfo_hc(float dist);
void Oled_ShowInfo_HT(float *HT);