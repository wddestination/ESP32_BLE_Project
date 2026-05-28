#include "gpio_devices.h"

void Led_Init()
{
    gpio_reset_pin(LED_PIN);
    gpio_reset_pin(LED_RED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(LED_RED_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_PIN, 1);  
}

void Led_On()
{
    gpio_set_level(LED_PIN, 1);  
}

void Led_Red_On()
{
    gpio_set_level(LED_RED_PIN, 1);  
}

void Led_Off()
{
    gpio_set_level(LED_PIN, 0);  
}

void Led_Red_Off()
{
    gpio_set_level(LED_RED_PIN, 0);  
}

void Button_Init()
{
    gpio_reset_pin(BUTTON_PIN);
    gpio_set_direction(BUTTON_PIN,GPIO_MODE_INPUT);
    gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY);

}
int Button_Read()
{
    return gpio_get_level(BUTTON_PIN);
}

void Buzzer_Init()
{
    gpio_reset_pin(BUZZER_PIN);
    gpio_set_direction(BUZZER_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(BUZZER_PIN, 1);

}

void Buzzer_Off()
{
    gpio_set_level(BUZZER_PIN, 1);
}
void Buzzer_On()
{
    gpio_set_level(BUZZER_PIN, 0);
}