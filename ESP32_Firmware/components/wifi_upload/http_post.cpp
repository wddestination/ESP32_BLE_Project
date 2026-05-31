#include <string.h>
#include "esp_http_client.h"
#include "esp_log.h"
#include "http_post.h"

static const char *TAG = "http";

#define SERVER_URL "http://192.168.1.103:5000/data"

void http_post_json(const char *json_str)
{
    esp_http_client_config_t config = {};
    config.url    = SERVER_URL;
    config.method = HTTP_METHOD_POST;

    esp_http_client_handle_t client = esp_http_client_init(&config);

    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, json_str, strlen(json_str));

    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "发送成功，状态码: %d",
                 esp_http_client_get_status_code(client));
    } else {
        ESP_LOGE(TAG, "发送失败: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
}