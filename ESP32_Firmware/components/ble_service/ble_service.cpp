#include "ble_service.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_gatt_common_api.h"
#include "esp_bt_main.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>

#define TAG "BLE"

static uint16_t s_gatts_if = 0;
static uint16_t s_conn_id = 0;
static uint16_t s_tx_char_handle = 0;
static uint16_t s_cccd_handle = 0;
static bool s_connected = false;
static bool s_notify_enabled = false;

// 广播数据
static esp_ble_adv_data_t adv_data = {
    .set_scan_rsp = false,
    .include_name = true,
    .include_txpower = false,
    .min_interval = 0x0006,
    .max_interval = 0x0010,
    .appearance = 0x00,
    .manufacturer_len = 0,
    .p_manufacturer_data = NULL,
    .service_data_len = 0,
    .p_service_data = NULL,
    .service_uuid_len = 0,
    .p_service_uuid = NULL,
    .flag = (ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT),
};

static esp_ble_adv_params_t adv_params = {
    .adv_int_min = 0x20,
    .adv_int_max = 0x40,
    .adv_type = ADV_TYPE_IND,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    // .peer_addr         = {0},
    .channel_map = ADV_CHNL_ALL,
    .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

static void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    if (event == ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT)
    {
        esp_ble_gap_start_advertising(&adv_params);
    }
}

static void gatts_event_handler(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if, esp_ble_gatts_cb_param_t *param)
{
    switch (event)
    {
        case ESP_GATTS_REG_EVT:
        {
            s_gatts_if = gatts_if;
            esp_ble_gap_set_device_name("ESP32_Sensor");
            esp_ble_gap_config_adv_data(&adv_data);

            esp_gatt_srvc_id_t service_id = {};
            service_id.is_primary = true;
            service_id.id.inst_id = 0;
            service_id.id.uuid.len = ESP_UUID_LEN_16;
            service_id.id.uuid.uuid.uuid16 = GATTS_SERVICE_UUID;
            esp_ble_gatts_create_service(gatts_if, &service_id, GATTS_NUM_HANDLE);
            break;
        }
        case ESP_GATTS_CREATE_EVT:
        {
            esp_ble_gatts_start_service(param->create.service_handle);

            // 添加 TX 特征值（Notify）
            esp_bt_uuid_t tx_uuid = {.len = ESP_UUID_LEN_16, .uuid = {.uuid16 = GATTS_CHAR_UUID_TX}};
            esp_ble_gatts_add_char(param->create.service_handle, &tx_uuid,
                                ESP_GATT_PERM_READ,
                                ESP_GATT_CHAR_PROP_BIT_NOTIFY,
                                NULL, NULL);
            break;
        }
        case ESP_GATTS_ADD_CHAR_EVT:
        {
            if (param->add_char.char_uuid.uuid.uuid16 == GATTS_CHAR_UUID_TX)
            {
                s_tx_char_handle = param->add_char.attr_handle;
                ESP_LOGI(TAG, "TX handle: %d", s_tx_char_handle);
                // 添加 CCCD
                esp_bt_uuid_t cccd_uuid = {};
                cccd_uuid.len = ESP_UUID_LEN_16;
                cccd_uuid.uuid.uuid16 = ESP_GATT_UUID_CHAR_CLIENT_CONFIG;
                esp_ble_gatts_add_char_descr(param->add_char.service_handle, &cccd_uuid,
                                            ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, NULL, NULL);

                // 添加 RX 特征值
                esp_bt_uuid_t rx_uuid = {};
                rx_uuid.len = ESP_UUID_LEN_16;
                rx_uuid.uuid.uuid16 = GATTS_CHAR_UUID_RX;
                esp_ble_gatts_add_char(param->add_char.service_handle, &rx_uuid,
                                    ESP_GATT_PERM_WRITE,
                                    ESP_GATT_CHAR_PROP_BIT_WRITE,
                                    NULL, NULL);
            }
            break;
        }
        case ESP_GATTS_ADD_CHAR_DESCR_EVT:
        {
            s_cccd_handle = param->add_char_descr.attr_handle;
            break;
        }
        case ESP_GATTS_CONNECT_EVT:
        {
            s_connected = true;
            s_conn_id = param->connect.conn_id;
            ESP_LOGI(TAG, "手机已连接");
            break;
        }
        case ESP_GATTS_DISCONNECT_EVT:
        {
            s_connected = false;
            s_notify_enabled = false;
            esp_ble_gap_start_advertising(&adv_params);
            ESP_LOGI(TAG, "手机已断开，重新广播");
            break;
        }
        case ESP_GATTS_WRITE_EVT:
        {
            if (!param->write.is_prep)
            {
                if (param->write.handle == s_cccd_handle && param->write.len == 2)
                {
                    uint16_t cccd_val = param->write.value[0] | (param->write.value[1] << 8);
                    s_notify_enabled = (cccd_val == 0x0001);
                    ESP_LOGI(TAG, "Notify %s", s_notify_enabled ? "开启" : "关闭");
                }
                else if (param->write.handle != s_cccd_handle)
                {
                    // 解析舵机角度指令
                    char buf[16] = {0};
                    int len = param->write.len < 15 ? param->write.len : 15;
                    memcpy(buf, param->write.value, len);
                    int angle = atoi(buf);
                    if (angle >= 0 && angle <= 180)
                    {
                        extern QueueHandle_t xServoQueue;
                        xQueueSend(xServoQueue, &angle, 0);
                        printf("BLE指令: 舵机转到 %d 度\n", angle);
                    }
                    else
                    {
                        printf("收到未知指令: %.*s\n", param->write.len, param->write.value);
                    }
                }
            }

            if (param->write.need_rsp)
            {
                esp_ble_gatts_send_response(gatts_if, param->write.conn_id,
                                            param->write.trans_id, ESP_GATT_OK, NULL);
            }
            break;
        }
        default:
            break;
    }
}
void BLE_Init()
{
    nvs_flash_init();
    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    esp_bt_controller_init(&bt_cfg);
    esp_bt_controller_enable(ESP_BT_MODE_BLE);
    esp_bluedroid_init();
    esp_bluedroid_enable();
    esp_err_t mtu_result = esp_ble_gatt_set_local_mtu(64);
    if (mtu_result != ESP_OK) {
        ESP_LOGW(TAG, "BLE MTU configuration failed: %s", esp_err_to_name(mtu_result));
    }
    esp_ble_gatts_register_callback(gatts_event_handler);
    esp_ble_gap_register_callback(gap_event_handler);
    esp_ble_gatts_app_register(0);
    ESP_LOGI(TAG, "BLE 初始化完成");
}

void BLE_SendData(float temperature, float humidity, float distance, int angle, int button, int alarm)
{
    if (!s_connected || !s_notify_enabled)
        return;
    if (s_tx_char_handle == 0)
    {
        ESP_LOGE(TAG, "TX handle 未初始化");
        return;
    }
    char buf[128];
    snprintf(buf, sizeof(buf),
            "%.1f,%.1f,%.1f,%d,%d,%d",
             temperature, humidity, distance, angle, button, alarm);

    esp_ble_gatts_send_indicate(s_gatts_if, s_conn_id, s_tx_char_handle,
                                strlen(buf), (uint8_t *)buf, false);
}