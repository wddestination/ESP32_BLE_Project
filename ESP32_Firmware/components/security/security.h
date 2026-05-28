#pragma once
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define HALL_PIN    GPIO_NUM_34
#define SOUND_PIN   GPIO_NUM_4

void Security_Init();
int  Hall_Read();
int  Sound_Read();