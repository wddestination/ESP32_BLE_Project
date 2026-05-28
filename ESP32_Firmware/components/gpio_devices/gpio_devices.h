#pragma once
#include "driver/gpio.h"
#define LED_PIN GPIO_NUM_2
#define BUTTON_PIN GPIO_NUM_12
#define BUZZER_PIN GPIO_NUM_5
#define LED_RED_PIN GPIO_NUM_27

void Led_Init();
void Led_On();
void Led_Off();

void Led_Red_Off();
void Led_Red_On();

void Button_Init();
int Button_Read();

void Buzzer_Init();
void Buzzer_Off();
void Buzzer_On();