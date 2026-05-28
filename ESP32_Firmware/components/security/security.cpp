#include "security.h"

void Security_Init()
{
    gpio_reset_pin(HALL_PIN);
    gpio_set_direction(HALL_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(HALL_PIN, GPIO_PULLUP_ONLY);

    gpio_reset_pin(SOUND_PIN);
    gpio_set_direction(SOUND_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(SOUND_PIN, GPIO_PULLUP_ONLY);
}

int Hall_Read()
{
    return gpio_get_level(HALL_PIN);
}

int Sound_Read()
{
    return gpio_get_level(SOUND_PIN);
}