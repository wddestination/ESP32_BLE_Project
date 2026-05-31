#include "hc_sr04.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void HC_SR04_Init()
{
    gpio_reset_pin(TRIG_PIN);
    gpio_set_direction(TRIG_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(TRIG_PIN, 0);

    gpio_reset_pin(ECHO_PIN);
    gpio_set_direction(ECHO_PIN, GPIO_MODE_INPUT);
}

float HC_SR04_GetDistance()
{
    // 关中断，防止 BLE 打断 HC-SR04 的微秒级时序
    portDISABLE_INTERRUPTS();

    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(10);
    gpio_set_level(TRIG_PIN, 0);

    int64_t start = 0, end = 0;
    int64_t timeout = esp_timer_get_time() + 30000;

    while(gpio_get_level(ECHO_PIN) == 0)
    {
        start = esp_timer_get_time();
        if(start > timeout) { portENABLE_INTERRUPTS(); return -1; }
    }
    timeout = esp_timer_get_time() + 30000;

    while(gpio_get_level(ECHO_PIN) == 1)
    {
        end = esp_timer_get_time();
        if(end > timeout) { portENABLE_INTERRUPTS(); return -1; }
    }

    portENABLE_INTERRUPTS();

    // 距离 = 时间(us) * 声速(340m/s) / 2
    float distance = (end - start) * 0.034 / 2.0;
    return distance;
}