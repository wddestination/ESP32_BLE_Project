#pragma once
#include "driver/ledc.h"

#define SERVO_PIN       GPIO_NUM_23
#define SERVO_CHANNEL   LEDC_CHANNEL_0
#define SERVO_TIMER     LEDC_TIMER_0

void Servo_Init();
void Servo_SetAngle(int angle);