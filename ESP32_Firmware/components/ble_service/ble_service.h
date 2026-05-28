#pragma once
#include <stdint.h>




#define GATTS_SERVICE_UUID   0x00FF
#define GATTS_CHAR_UUID_TX   0xFF01  // 发送数据（Notify）
#define GATTS_CHAR_UUID_RX   0xFF02  // 接收指令（Write）
#define GATTS_NUM_HANDLE     8
void BLE_Init();
void BLE_SendData(float temperature, float humidity, float distance, int angle, int button, int alarm);