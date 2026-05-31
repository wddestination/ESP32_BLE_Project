#include <stdio.h>
#include "cJSON.h"
#include<stdbool.h>

void test_json(void)
{
    // 模拟传感器数据（先用假数据测试）
    float temperature = 28.5f;
    float humidity    = 65.2f;
    float distance    = 35.0f;
    int   servo_angle = 90;
    bool  alarm       = false;

    // 1. 创建一个 JSON 对象（就是最外层的 {} ）
    cJSON *root = cJSON_CreateObject();

    // 2. 往对象里添加键值对
    cJSON_AddStringToObject(root, "device",      "esp32");
    cJSON_AddNumberToObject(root, "temperature", temperature);
    cJSON_AddNumberToObject(root, "humidity",    humidity);
    cJSON_AddNumberToObject(root, "distance",    distance);
    cJSON_AddNumberToObject(root, "servo_angle", servo_angle);
    cJSON_AddBoolToObject  (root, "alarm",       alarm);

    // 3. 把 JSON 对象转换成字符串
    char *json_str = cJSON_PrintUnformatted(root);

    // 4. 打印出来验证
    printf("JSON: %s\n", json_str);

    // 5. 释放内存（重要！）
    cJSON_free(json_str);
    cJSON_Delete(root);
}