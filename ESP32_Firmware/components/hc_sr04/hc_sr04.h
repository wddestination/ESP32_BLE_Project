#pragma once
#include "driver/gpio.h"

#define TRIG_PIN    GPIO_NUM_18
#define ECHO_PIN    GPIO_NUM_19

void HC_SR04_Init();
float HC_SR04_GetDistance();