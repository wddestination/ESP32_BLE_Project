# 第三方许可 / Third-party notices

根目录 MIT 许可仅适用于本仓库的自有源代码。下列内容不在此授权范围内：
The root MIT License applies only to original project source code. It does not relicense the following items.

| 内容 / Material | 来源与许可 / Source and license |
|---|---|
| SSD1306 第三方组件：`ESP32_Firmware/components/ssd1306/` | [lexus2k/ssd1306](https://github.com/lexus2k/ssd1306)；保留[组件原许可证](ESP32_Firmware/components/ssd1306/LICENSE)及目录内其他声明。 |
| OLED ASCII 字库：`ESP32_Firmware/components/oled_ssd1306/adafruit_ascii5x7.h` | [Adafruit GFX 1.11.11: glcdfont.c](https://github.com/adafruit/Adafruit-GFX-Library/blob/d4720987895bc49bdb38beb9d3e288de8bd59078/glcdfont.c) 的可打印 ASCII 子集；Adafruit Industries © 2012，保留 [BSD 许可证](ESP32_Firmware/components/oled_ssd1306/LICENSE.Adafruit-GFX.txt)。重新分发固件二进制时请一并附上其声明。 |
| Android Gradle Wrapper：`ESP32Sensor/gradlew*`、`ESP32Sensor/gradle/wrapper/` | Gradle 8.5；保留发行版的 [LICENSE](ESP32Sensor/gradle/wrapper/LICENSE.gradle.txt) 与 [NOTICE](ESP32Sensor/gradle/wrapper/NOTICE.gradle.txt)。 |
| Android 启动图标：`ESP32Sensor/app/src/main/res/drawable/ic_launcher_*.xml` 与 `ESP32Sensor/app/src/main/res/mipmap-*` | 未在本仓库新增授权；请勿依据根 MIT 许可证再分发图标素材。 |

ESP-IDF、Android SDK 与 Gradle 下载的依赖各自遵循其上游许可证。本项目没有为它们重新授权。
