#include <stdio.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio_devices.h"
#include "freertos/semphr.h"
#include "servo.h"
#include "oled.h"
#include "hc_sr04.h"
#include"ht3x.h"
#include"security.h"
#include<ble_service.h>
#include"json_test.h"
#include"http_post.h"
#include"wifi_connect.h"

QueueHandle_t xServoQueue;
QueueHandle_t xDistanceQueue;
SemaphoreHandle_t xI2CMutex;
QueueHandle_t  xHTQueue;
int g_servo_angle = 0;
int g_button_state = 1;


//发送数据
float g_temperature = 0;
float g_humidity    = 0;
float g_distance    = 0;
// float g_angle       = 0;

void Button_Task(void *param)
{
    int last_state = 1;
    int current_state;
    while (1)
    {
        current_state = Button_Read();
        if (current_state != last_state)
        {
            if (current_state  == 0)
            {
                printf("按键按下\n");
                g_button_state = 0;
                Led_On();
            }
            else
            {
                printf("按键松开\n");
                g_button_state = 1;
                Led_Off();
            }
            last_state = current_state;
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

void Monitor_Task(void *param)
{
    int count = 0;
    while (1)
    {
        count++;
        printf("系统已经运行 %d 秒\n", count);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void Servo_Task(void *param)
{
    int angle;
    while (1)
    {
        if (xQueueReceive(xServoQueue, &angle, portMAX_DELAY) == pdTRUE)
        {
            g_servo_angle = angle;
            Servo_SetAngle(angle);
            printf("舵机转到：%d度\n", angle);
        }
    }
}

void Oled_Task(void *param)
{
    Oled_Init(xI2CMutex);
    Oled_Clear();  // 启动时先清屏
    float dist;
    float HT[2];
    int count = 0;
    while (1)
    {
        xQueueReceive(xDistanceQueue, &dist, pdMS_TO_TICKS(100));
        xQueueReceive(xHTQueue, HT, pdMS_TO_TICKS(200));
        
        count++;
        if(count == 50)
        {
            Oled_Clear();
        }
        Oled_ShowInfo(g_servo_angle, g_button_state);
        Oled_ShowInfo_hc(dist);
        Oled_ShowInfo_HT(HT);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void HC_SR04_Task(void *param)
{
    HC_SR04_Init();
    
    while(1)
    {
        float dist = HC_SR04_GetDistance();

        if(dist > 0 )
        {
            g_distance = dist;
            xQueueSend(xDistanceQueue, &dist, pdMS_TO_TICKS(100));
            printf("距离：%f cm\n", dist);

            // 根据距离决定舵机角度
            int angle = (dist < 20.0) ? 180 : 0;
            xQueueSend(xServoQueue, &angle, pdMS_TO_TICKS(100));
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void HT3X_Task(void *param)
{
    float temperature, humidity;
    while(1)
    {
        if(HT3X_GetData(&temperature, &humidity))
        {
            float HT[2] = {temperature, humidity};

            g_temperature = temperature;
            g_humidity    = humidity;

            xQueueSend(xHTQueue, HT, pdMS_TO_TICKS(100));
            printf("温度: %.1f°C  湿度: %.1f%%\n", temperature, humidity);
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void Security_Task(void *param)
{
    Security_Init();
    Buzzer_Init();
    while(1)
    {
        int hall = Hall_Read();
        int sound = Sound_Read();
        
        if(hall == 0 || sound == 1)
        {
            printf("警告！检测到异常！hall = %d sound = %d \n", hall, sound);
            Led_Red_On();
            Buzzer_On();
            vTaskDelay(pdMS_TO_TICKS(500));
            Led_Red_Off();
            Buzzer_Off();
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void BLE_Task(void *param)
{
    BLE_Init();
    while(1)
    {
        BLE_SendData(g_temperature, g_humidity, g_distance, g_servo_angle, g_button_state, 0);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

extern "C" void app_main()
{
    Led_Init();
    Button_Init();
    Servo_Init();
#ifdef CONFIG_SENSOR_ENABLE_WIFI
    wifi_connect_init();
#endif

    xI2CMutex      = xSemaphoreCreateMutex();
    xServoQueue = xQueueCreate(5, sizeof(int));
    xDistanceQueue = xQueueCreate(10, sizeof(float) );
    xHTQueue       = xQueueCreate(5, sizeof(float)* 2);


    HT3X_Init(xI2CMutex);

    xTaskCreate(HC_SR04_Task, "hc_sr04_task", 4096, NULL, 1, NULL);
    xTaskCreate(Button_Task, "button_task", 4096, NULL, 1, NULL);
    xTaskCreate(Monitor_Task, "monitor_task", 4096, NULL, 1, NULL);
    xTaskCreate(Servo_Task, "servo_task", 4096, NULL, 1, NULL);
    xTaskCreate(Oled_Task, "oled_task", 4096, NULL, 1, NULL);
    xTaskCreate(HT3X_Task, "ht3x_task", 4096, NULL, 1, NULL);
    xTaskCreate(Security_Task, "security_task", 4096, NULL, 2, NULL);
    xTaskCreate(BLE_Task, "ble_task", 4096, NULL, 1, NULL);
    // int angle = 0;
    // xQueueSend(xServoQueue, &angle, portMAX_DELAY);
    // vTaskDelay(pdMS_TO_TICKS(1000));
    // angle = 90;
    // xQueueSend(xServoQueue, &angle, portMAX_DELAY);
    // vTaskDelay(pdMS_TO_TICKS(1000));
    // angle = 180;
    // xQueueSend(xServoQueue, &angle, portMAX_DELAY);

#ifdef CONFIG_SENSOR_ENABLE_WIFI
    while (1) {
        test_json();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
#endif
}
