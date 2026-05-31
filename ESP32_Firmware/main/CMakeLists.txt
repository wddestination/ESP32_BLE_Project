# idf_component_register(SRCS "my_freertos_project.cpp"
#                     INCLUDE_DIRS ".")
# idf_component_register(SRCS "my_freertos_project.cpp"
#                         INCLUDE_DIRS "."
#                         REQUIRES gpio_devices)

idf_component_register(SRCS "my_freertos_project.cpp"
                        INCLUDE_DIRS "."
                        REQUIRES gpio_devices servo_devices oled_ssd1306 hc_sr04 ht3x security ble_service wifi_upload)