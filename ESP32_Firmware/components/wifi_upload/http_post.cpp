#include <string.h>
#include "sdkconfig.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "http_post.h"

static const char *TAG = "http";

#ifdef CONFIG_SENSOR_ENABLE_WIFI
#define SERVER_URL CONFIG_SENSOR_HTTP_URL

void http_post_json(const char *json_str)
{
    if (!json_str || SERVER_URL[0] == '\0') return;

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
#else
void http_post_json(const char *json_str) { (void)json_str; }
#endif
