// #include "oled.h"
// #include <stdio.h>

// static SemaphoreHandle_t s_i2c_mutex = NULL;

// void Oled_Init(SemaphoreHandle_t mutex)
// {
//     s_i2c_mutex = mutex;
//     // ssd1306_128x64_i2c_initEx(22, 21, 0);  // addr=0 表示使用默认地址 0x3C  // SCL=GPIO22, SDA=GPIO21
//     ssd1306_fillScreen(0);
// }

// void Oled_ShowInfo(int angle, int button_state)
// {
//     if(xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) return;
//     char buf[32];

//     ssd1306_setFixedFont(ssd1306xled_font6x8);

//     snprintf(buf, sizeof(buf), "Angle: %d  ", angle);
//     ssd1306_printFixed(0, 0, buf, STYLE_NORMAL);

//     snprintf(buf, sizeof(buf), "Button: %s", button_state ? "OFF" : "ON ");
//     ssd1306_printFixed(0, 16, buf, STYLE_NORMAL);

//     xSemaphoreGive(s_i2c_mutex);
// }
// void Oled_ShowInfo_hc(float dist)
// {
//     if(xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) return;

//     char buf[32];
//     ssd1306_setFixedFont(ssd1306xled_font6x8);
//     snprintf(buf, sizeof(buf), "dist: %f  cm", dist);
//     ssd1306_printFixed(0, 34, buf, STYLE_NORMAL);

//     xSemaphoreGive(s_i2c_mutex);
// }
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "oled.h"
#include <string.h>
#include <stdio.h>

static SemaphoreHandle_t s_i2c_mutex = NULL;

#include "adafruit_ascii5x7.h"

// 从这里开始手敲
static void oled_write_cmd(uint8_t cmd)
{
    i2c_cmd_handle_t handle = i2c_cmd_link_create();
    i2c_master_start(handle);
    i2c_master_write_byte(handle, (OLED_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(handle, 0x00, true);
    i2c_master_write_byte(handle, cmd, true);
    i2c_master_stop(handle);
    i2c_master_cmd_begin(I2C_NUM_0, handle, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(handle);
}

static void oled_write_data(uint8_t data)
{
    i2c_cmd_handle_t handle = i2c_cmd_link_create();
    i2c_master_start(handle);
    i2c_master_write_byte(handle, (OLED_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(handle, 0x40, true);
    i2c_master_write_byte(handle, data, true);
    i2c_master_stop(handle);
    i2c_master_cmd_begin(I2C_NUM_0, handle, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(handle);
}

void Oled_Init(SemaphoreHandle_t mutex)
{
    s_i2c_mutex = mutex;

    // I2C 驱动由 HT3X_Init 统一安装，此处不再重复安装

    oled_write_cmd(0xAE);
    oled_write_cmd(0x20);
    oled_write_cmd(0x10);
    oled_write_cmd(0xB0);
    oled_write_cmd(0xC8);
    oled_write_cmd(0x00);
    oled_write_cmd(0x10);
    oled_write_cmd(0x40);
    oled_write_cmd(0x81);
    oled_write_cmd(0xFF);
    oled_write_cmd(0xA1);
    oled_write_cmd(0xA6);
    oled_write_cmd(0xA8);
    oled_write_cmd(0x3F);
    oled_write_cmd(0xA4);
    oled_write_cmd(0xD3);
    oled_write_cmd(0x00);
    oled_write_cmd(0xD5);
    oled_write_cmd(0xF0);
    oled_write_cmd(0xD9);
    oled_write_cmd(0x22);
    oled_write_cmd(0xDA);
    oled_write_cmd(0x12);
    oled_write_cmd(0xDB);
    oled_write_cmd(0x20);
    oled_write_cmd(0x8D);
    oled_write_cmd(0x14);
    oled_write_cmd(0xAF);
}

void Oled_Clear()
{
    for(int page = 0; page < 8; page++)
    {
        oled_write_cmd(0xB0 + page);
        oled_write_cmd(0x00);
        oled_write_cmd(0x10);
        for(int col = 0; col < 128; col++)
        {
            oled_write_data(0x00);
        }
    }
}

static void oled_show_string(int row, const char *str)
{
    oled_write_cmd(0xB0 + row);
    oled_write_cmd(0x00);
    oled_write_cmd(0x10);
    // One glyph uses five columns and one blank column. Stay within a page.
    for (int remaining = 128 / 6; remaining > 0 && *str; --remaining)
    {
        const unsigned char ch = static_cast<unsigned char>(*str++);
        const unsigned char glyph = (ch >= ' ' && ch <= '~') ? ch : '?';
        for (int col = 0; col < 5; ++col)
        {
            oled_write_data(kAdafruitAscii5x7[glyph - ' '][col]);
        }
        oled_write_data(0x00);
    }
}

void Oled_ShowInfo(int angle, int button_state)
{
    if(xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) return;

    char buf[32];
    snprintf(buf, sizeof(buf), "Angle: %d  ", angle);
    oled_show_string(0, buf);

    snprintf(buf, sizeof(buf), "Button: %s", button_state ? "OFF" : "ON ");
    oled_show_string(1, buf);

    xSemaphoreGive(s_i2c_mutex);
}

void Oled_ShowInfo_hc(float dist)
{
    if(xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) return;

    char buf[32];
    snprintf(buf, sizeof(buf), "Dist: %.1f ", dist);
    oled_show_string(2, buf);

    xSemaphoreGive(s_i2c_mutex);
}

void Oled_ShowInfo_HT(float *HT)
{
    if(xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) return;

    char buf[32];
    snprintf(buf, sizeof(buf), "temperatur: %.1f C", HT[0]);
    oled_show_string(3, buf);
    snprintf(buf, sizeof(buf), "humidity: %.1f C", HT[1]);
    oled_show_string(4, buf);
    xSemaphoreGive(s_i2c_mutex);
}