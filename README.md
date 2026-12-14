# ESP32 BLE 传感器监控

用 ESP32 读取传感器，再通过蓝牙把数据发给 Kotlin Android App。默认的 BLE 演示不需要 Wi-Fi、云服务器或公网账号。

| 目录 | 用途 |
|---|---|
| `ESP32_Firmware/` | ESP-IDF / FreeRTOS 固件：采样、OLED 显示和 BLE 外设 |
| `ESP32Sensor/` | Android 客户端：扫描、连接、订阅和显示数据 |

## 1. 编译 ESP32 固件

下面按经典 ESP32（`esp32` 目标）编写。如果手里的芯片是 S3、C3 等，请先检查 GPIO 和组件支持，不要直接沿用此接线。用已配置的 ESP-IDF 终端，在仓库根目录运行：

```powershell
cd ESP32_Firmware
idf.py --version
idf.py set-target esp32
idf.py build
```

`sdkconfig.defaults` 为新构建启用 Bluedroid BLE/GATT 服务端。使用旧 `sdkconfig` 时，先备份它，再检查 `idf.py menuconfig` 里的 Bluetooth 选项；已有配置可以覆盖默认值。本项目仍使用旧式 I²C 驱动 API，暂不承诺所有 ESP-IDF 版本都能构建。

仅在确认串口对应你的实验板后烧录。把 `COMx` 换成设备管理器中的实际端口：

```powershell
idf.py -p COMx flash monitor
```

## 2. 接线参考

| 模块 | 固件中的 GPIO / 地址 |
|---|---|
| SHT3x 温湿度与 SSD1306 OLED | 共用 I²C：SDA 21，SCL 22；地址分别为 `0x44`、`0x3C` |
| HC-SR04 | TRIG 18，ECHO 19 |
| 舵机 PWM | GPIO 23 |
| 按键 | GPIO 12 |

模块与 ESP32 需要共地。如果 HC-SR04 的 ECHO 是 5 V，先做电平转换，不能直接接 ESP32 的 GPIO。舵机按其规格独立供电并共地。没有传感器时，可以检查 BLE 广播，但不应把未接传感器的数值当成测量结果。

## 3. 编译和验证 Android 客户端

用 Android Studio 打开 `ESP32Sensor/`，配置 JDK 17（或兼容版本）和 Android SDK Platform 34。项目自带 Gradle 8.5 Wrapper，首次构建需要下载 Gradle 和依赖。在 Windows PowerShell 中，从仓库根目录运行：

```powershell
cd ESP32Sensor
.\gradlew.bat :app:assembleDebug
```

调试 APK 输出在 `app/build/outputs/apk/debug/`。Linux/macOS 上改用 `./gradlew :app:assembleDebug`。

1. 使用带 BLE 的实体安卓手机，打开蓝牙并安装 App。
2. 点击「连接 ESP32」，按系统提示给 App 附近设备权限；旧版 Android 可能需要位置权限。
3. 串口应能看到 BLE 初始化日志；App 查询服务并订阅通知后，固件应打印 `Notify 开启`。
4. 用手改变感应条件，确认 App 的温湿度或距离随实际输入变化。板子没连路由器，也应能被手机扫描。

如果能连接但没有数据，先看 `Notify 开启` 是否出现。App 连接时会请求更大的 BLE MTU（单次传输允许的长度），ESP32 端配置为 64；在 App 日志中可看到成功协商的 MTU。若通知只有部分字段，再核对 MTU 与实际负载长度，不要只凭“已连接”就判定链路正常。

## 构建验证

已在 Windows 上构建 ESP32 固件（ESP-IDF 5.4.4，目标 `esp32`）和 Android 调试 APK（Gradle 8.5，SDK 34）。这验证了编译和打包；开发板没有烧录，BLE 广播、手机连接及传感器实测仍按上面的清单验证。

## BLE 数据格式

| 用途 | UUID |
|---|---|
| 广播设备名 | `ESP32_Sensor` |
| GATT 服务 | `000000ff-0000-1000-8000-00805f9b34fb` |
| TX 通知 | `0000ff01-0000-1000-8000-00805f9b34fb` |
| RX 写入 | `0000ff02-0000-1000-8000-00805f9b34fb` |

TX 大约每秒尝试发送一次 UTF-8 CSV，例如 `24.5,58.0,32.1,90,1,0`（示例，不是实测）。字段顺序：温度 °C、湿度 %、距离 cm、舵机角度、按键（`0` 按下）、报警。当前 BLE 任务将报警字段固定为 `0`，不要把它当成真实报警结果。

## 可选 Wi-Fi 调试

默认关闭。需要调试时，在 `idf.py menuconfig` 的 **Component config → ESP32 Sensor demo** 设置本地 Wi-Fi。Wi-Fi 等待最多约 5 秒后继续启动 BLE，连接逻辑仍可在后台重连。HTTP 客户端是实验代码，BLE 演示不会自动调用它；串口打印的调试 JSON 也是模拟值。不提交含 Wi-Fi 密码的 `sdkconfig`，不要把真实凭据写进源码。

## 第三方代码与许可

`ESP32_Firmware/components/ssd1306/` 来自 [lexus2k/ssd1306](https://github.com/lexus2k/ssd1306)，保留[原组件许可证](ESP32_Firmware/components/ssd1306/LICENSE)。该许可证不自动覆盖本仓库的自有代码或该组件随附的其他素材。本仓库没有项目级许可证；在确认代码及其他文件的来源、权利和许可前，不应将其视为可自由再分发的开源发布。

Android 项目中的 Gradle Wrapper 来自官方 Gradle 8.5，附有 Gradle 发行版的 [LICENSE](ESP32Sensor/gradle/wrapper/LICENSE.gradle.txt) 和 [NOTICE](ESP32Sensor/gradle/wrapper/NOTICE.gradle.txt)。这些文件不为本项目授予开源许可。
