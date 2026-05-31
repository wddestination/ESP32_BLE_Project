#include "ht3x.h"

static SemaphoreHandle_t s_i2c_mutex = NULL;

void HT3X_Init(SemaphoreHandle_t mutex)
{
    s_i2c_mutex = mutex;

    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = GPIO_NUM_21;
    conf.scl_io_num = GPIO_NUM_22;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = 400000;
    i2c_param_config(I2C_NUM_0, &conf);
    i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0);
}

bool HT3X_GetData(float *temperatur, float *humidity)
{
    if (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        return false; // 拿不到就在1秒后放弃
    }

    // 发送测量指令（持锁期间只做 I2C 通信）
    uint8_t cmd[2] = {0x2C, 0x06}; // 单次测量，高精度
    i2c_cmd_handle_t handle = i2c_cmd_link_create();
    i2c_master_start(handle);
    i2c_master_write_byte(handle, (HT3X_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(handle, cmd, 2, true);
    i2c_master_stop(handle);
    i2c_master_cmd_begin(I2C_NUM_0, handle, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(handle);

    xSemaphoreGive(s_i2c_mutex); // 先释放锁，等待期间让 OLED 能用 I2C

    vTaskDelay(pdMS_TO_TICKS(80)); // 等待测量完成（不持锁）

    // 读取6字节数据（重新拿锁）
    if (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(1000)) != pdTRUE)
        return false;

    uint8_t data[6] = {0};
    handle = i2c_cmd_link_create();
    i2c_master_start(handle);
    i2c_master_write_byte(handle, (HT3X_I2C_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read(handle, data, 6, I2C_MASTER_LAST_NACK);
    i2c_master_stop(handle);
    i2c_master_cmd_begin(I2C_NUM_0, handle, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(handle);

    xSemaphoreGive(s_i2c_mutex); // 释放锁

    // SHT3x 解析
    uint16_t raw_temperature = ((uint16_t)data[0] << 8) | data[1];
    uint16_t raw_humidity = ((uint16_t)data[3] << 8) | data[4];

    *temperatur = -45.0f + 175.0f * (float)raw_temperature / 65535.0f;
    *humidity = 100.0f * (float)raw_humidity / 65535.0f;

    return true;
}