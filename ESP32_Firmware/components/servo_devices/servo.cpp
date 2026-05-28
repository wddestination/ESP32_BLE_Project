#include "servo.h"

void Servo_Init()
{
    ledc_timer_config_t timer = {};
    timer.speed_mode       = LEDC_LOW_SPEED_MODE;
    timer.timer_num        = SERVO_TIMER;
    timer.duty_resolution  = LEDC_TIMER_14_BIT;
    timer.freq_hz          = 50;
    timer.clk_cfg          = LEDC_AUTO_CLK;
    ledc_timer_config(&timer);

    ledc_channel_config_t channel = {};
    channel.speed_mode  = LEDC_LOW_SPEED_MODE;
    channel.channel     = SERVO_CHANNEL;
    channel.timer_sel   = SERVO_TIMER;
    channel.gpio_num    = SERVO_PIN;
    channel.duty        = 0;
    channel.hpoint      = 0;
    ledc_channel_config(&channel);
}

void Servo_SetAngle(int angle)
{
    int duty = (int)((0.5 + (angle / 180.0) * 2.0) / 20.0 * 16384);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, SERVO_CHANNEL, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, SERVO_CHANNEL);

}