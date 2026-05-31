idf_component_register(
    SRCS "http_post.cpp" "json_test.c" "wifi_connect.c"
    INCLUDE_DIRS "."
    REQUIRES json  esp_wifi esp_event nvs_flash esp_netif     esp_http_client  # 加这一行
)