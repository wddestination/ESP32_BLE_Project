package com.esp32sensor.app

import android.Manifest
import android.bluetooth.*
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Intent
import android.content.pm.PackageManager
import android.location.LocationManager
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import android.widget.Button
import android.widget.TextView
import android.widget.Toast
import androidx.activity.result.contract.ActivityResultContracts
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import java.util.UUID

class MainActivity : AppCompatActivity() {

    private val SERVICE_UUID = UUID.fromString("000000ff-0000-1000-8000-00805f9b34fb")
    private val CHAR_TX_UUID = UUID.fromString("0000ff01-0000-1000-8000-00805f9b34fb")
    private val CCCD_UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")

    private var bluetoothAdapter: BluetoothAdapter? = null
    private var bluetoothGatt: BluetoothGatt? = null
    private var txCharacteristic: BluetoothGattCharacteristic? = null
    // Access only on the main handler, once per live connection.
    private var serviceDiscoveryGatt: BluetoothGatt? = null
    private var isConnected = false
    private var isScanning = false
    private val handler = Handler(Looper.getMainLooper())
    private val foundDevices = mutableSetOf<String>()
    private val scanLog = StringBuilder()

    private val SCAN_TIMEOUT_MS = 12000L

    private lateinit var tvStatus: TextView
    private lateinit var tvTemp: TextView
    private lateinit var tvHumi: TextView
    private lateinit var tvDist: TextView
    private lateinit var tvAngle: TextView
    private lateinit var tvBtn: TextView
    private lateinit var tvAlarm: TextView
    private lateinit var tvScanLog: TextView
    private lateinit var btnConnect: Button

    private val permLauncher = registerForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
    ) { results ->
        if (results.values.all { it }) checkLocationAndScan()
        else {
            Toast.makeText(this, "蓝牙权限被拒绝", Toast.LENGTH_LONG).show()
            updateStatus("权限被拒绝")
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        tvStatus  = findViewById(R.id.tvStatus)
        tvTemp    = findViewById(R.id.tvTemp)
        tvHumi    = findViewById(R.id.tvHumi)
        tvDist    = findViewById(R.id.tvDist)
        tvAngle   = findViewById(R.id.tvAngle)
        tvBtn     = findViewById(R.id.tvBtn)
        tvAlarm   = findViewById(R.id.tvAlarm)
        tvScanLog = findViewById(R.id.tvScanLog)
        btnConnect = findViewById(R.id.btnConnect)

        val bm = getSystemService(BLUETOOTH_SERVICE) as? BluetoothManager
        bluetoothAdapter = bm?.adapter

        if (bluetoothAdapter == null) {
            tvStatus.text = "设备不支持蓝牙"
            btnConnect.isEnabled = false
            return
        }

        btnConnect.setOnClickListener {
            if (isConnected) disconnect() else startScanFlow()
        }
    }

    private fun startScanFlow() {
        if (bluetoothAdapter?.isEnabled != true) {
            Toast.makeText(this, "请先开启蓝牙", Toast.LENGTH_SHORT).show()
            updateStatus("蓝牙未开启")
            return
        }

        val perms = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            arrayOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT)
        } else {
            arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)
        }
        val missing = perms.filter {
            ContextCompat.checkSelfPermission(this, it) != PackageManager.PERMISSION_GRANTED
        }
        if (missing.isNotEmpty()) {
            permLauncher.launch(missing.toTypedArray())
            return
        }
        checkLocationAndScan()
    }

    private fun checkLocationAndScan() {
        if (Build.VERSION.SDK_INT <= Build.VERSION_CODES.P) {
            val lm = getSystemService(LOCATION_SERVICE) as? LocationManager
            if (lm != null && !lm.isProviderEnabled(LocationManager.GPS_PROVIDER) &&
                !lm.isProviderEnabled(LocationManager.NETWORK_PROVIDER)) {
                Toast.makeText(this, "请开启位置服务", Toast.LENGTH_LONG).show()
                startActivity(Intent(Settings.ACTION_LOCATION_SOURCE_SETTINGS))
                updateStatus("需要开启位置服务")
                return
            }
        }
        doStartScan()
    }

    private fun doStartScan() {
        if (isScanning) return
        isScanning = true
        foundDevices.clear()
        scanLog.clear()
        appendLog("开始扫描...")

        val scanner = bluetoothAdapter?.bluetoothLeScanner
        if (scanner == null) {
            updateStatus("扫描器不可用")
            isScanning = false
            return
        }

        handler.postDelayed({
            if (isScanning) {
                appendLog("\n扫描结束 (${foundDevices.size} 个设备)")
                if (foundDevices.isEmpty()) {
                    appendLog("⚠ 未发现任何 BLE 设备！")
                    appendLog("请确认:")
                    appendLog("  1. 手机蓝牙已开启")
                    appendLog("  2. 位置权限已授予")
                    appendLog("  3. 位置服务已开启")
                }
                appendLog("\n目标: ESP32_Sensor (含 ESP32 的)")
                scanner.stopScan(scanCallback)
                isScanning = false
                if (!isConnected) {
                    updateStatus("超时，未找到 ESP32 设备")
                }
            }
        }, SCAN_TIMEOUT_MS)

        val settings = ScanSettings.Builder()
            .setScanMode(ScanSettings.SCAN_MODE_BALANCED)
            .build()

        try {
            scanner.startScan(null, settings, scanCallback)
            appendLog("扫描已启动，等待设备...")
        } catch (e: SecurityException) {
            appendLog("✗ 权限异常: ${e.message}")
            updateStatus("权限不足")
            isScanning = false
        }
    }

    private val scanCallback = object : ScanCallback() {
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            val device = result.device
            val addr = device.address ?: "??:??:??"
            val rssi = result.rssi

            // 从多个来源尝试获取设备名
            val scanName = result.scanRecord?.deviceName
            val devName = device.name
            val name = scanName ?: devName ?: "(无名称)"

            // 去重
            if (!foundDevices.add(addr)) return

            // 打印到日志（无论是什么设备都显示）
            val flag = if (name.contains("ESP32", ignoreCase = true)) " ✓✓✓" else ""
            appendLog("$name  RSSI:$rssi$flag")

            // 匹配
            if (scanName != null && scanName.contains("ESP32", ignoreCase = true) ||
                devName != null && devName.contains("ESP32", ignoreCase = true)) {
                appendLog("\n>>> 匹配！正在连接 $name ...")
                if (isScanning) {
                    bluetoothAdapter?.bluetoothLeScanner?.stopScan(this)
                    isScanning = false
                }
                connectDevice(device)
            }
        }

        override fun onBatchScanResults(results: MutableList<ScanResult>) {
            for (r in results) onScanResult(0, r)
        }

        override fun onScanFailed(errorCode: Int) {
            isScanning = false
            appendLog("\n✗ 扫描失败，错误码: $errorCode")
            handler.post { updateStatus("扫描失败 ($errorCode)") }
        }
    }

    private var autoReconnect = false
    private var targetDevice: BluetoothDevice? = null

    private fun connectDevice(device: BluetoothDevice) {
        updateStatus("连接中...")
        appendLog("正在连接 ${device.name ?: device.address} ...")
        handler.removeCallbacksAndMessages(null)
        targetDevice = device
        autoReconnect = true

        try {
            bluetoothGatt = device.connectGatt(this, false, gattCallback)
        } catch (e: SecurityException) {
            updateStatus("连接失败：权限不足")
            appendLog("✗ 权限异常")
        }
    }

    private fun startServiceDiscovery(gatt: BluetoothGatt) {
        if (gatt !== bluetoothGatt || serviceDiscoveryGatt === gatt) return
        updateStatus("发现服务中...")
        try {
            if (gatt.discoverServices()) {
                serviceDiscoveryGatt = gatt
            } else {
                appendLog("无法启动服务发现")
            }
        } catch (_: SecurityException) {
            appendLog("无法发现服务：权限不足")
        }
    }

    private val gattCallback = object : BluetoothGattCallback() {

        override fun onConnectionStateChange(gatt: BluetoothGatt, status: Int, newState: Int) {
            appendLog("连接状态变化: status=$status newState=$newState ${stateName(newState)}")

            if (newState == BluetoothProfile.STATE_CONNECTED) {
                if (status == BluetoothGatt.GATT_SUCCESS) {
                    handler.post {
                        if (gatt !== bluetoothGatt) return@post
                        serviceDiscoveryGatt = null
                        val requested = try { gatt.requestMtu(64) } catch (_: SecurityException) { false }
                        if (requested) {
                            handler.postDelayed({ startServiceDiscovery(gatt) }, 2000)
                        } else {
                            startServiceDiscovery(gatt)
                        }
                    }
                } else {
                    appendLog("⚠ 连接异常 status=$status, 重试中...")
                    handler.postDelayed({ tryReconnect() }, 1500)
                }
                return
            }

            if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                handler.post {
                    isConnected = false
                    val reason = when (status) {
                        0    -> "正常断开"
                        8    -> "连接超时"
                        19   -> "ESP32 主动断开"
                        22   -> "手机主动断开"
                        62   -> "连接失败"
                        133  -> "GATT 错误"
                        257  -> "连接建立失败"
                        else -> "断开 (code=$status)"
                    }
                    updateStatus(reason)
                    appendLog("断开: $reason")
                }
                // 自动重连
                if (autoReconnect && status != 0) {
                    handler.postDelayed({ tryReconnect() }, 2000)
                }
                return
            }
        }

        override fun onMtuChanged(gatt: BluetoothGatt, mtu: Int, status: Int) {
            handler.post {
                if (gatt !== bluetoothGatt) return@post
                if (status == BluetoothGatt.GATT_SUCCESS) appendLog("BLE MTU: $mtu")
                startServiceDiscovery(gatt)
            }
        }

        override fun onServicesDiscovered(gatt: BluetoothGatt, status: Int) {
            if (status != BluetoothGatt.GATT_SUCCESS) {
                appendLog("服务发现失败 status=$status")
                return
            }

            val service = gatt.getService(SERVICE_UUID)
            if (service == null) {
                appendLog("✗ 未找到 Service: $SERVICE_UUID")
                handler.post { updateStatus("UUID 不匹配") }
                return
            }

            val char = service.getCharacteristic(CHAR_TX_UUID)
            if (char == null) {
                appendLog("✗ 未找到 TX Characteristic")
                handler.post { updateStatus("UUID 不匹配") }
                return
            }

            txCharacteristic = char
            try {
                gatt.setCharacteristicNotification(char, true)
            } catch (_: SecurityException) {
                appendLog("✗ 无法设置通知")
                return
            }

            val descriptor = char.getDescriptor(CCCD_UUID)
            if (descriptor != null) {
                try {
                    descriptor.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                    gatt.writeDescriptor(descriptor)
                } catch (_: SecurityException) {
                    appendLog("✗ 写入 CCCD 失败")
                    return
                }
            }

            isConnected = true
            handler.post { updateStatus("已连接 ESP32_Sensor") }
            appendLog("✓ 连接成功，等待数据...")
        }

        override fun onDescriptorWrite(
            gatt: BluetoothGatt,
            descriptor: BluetoothGattDescriptor,
            status: Int
        ) {
            appendLog("CCCD写入: ${if (status == 0) "成功" else "失败($status)"}")
        }

        override fun onCharacteristicChanged(
            gatt: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic
        ) {
            val data = characteristic.value?.toString(Charsets.UTF_8) ?: return
            handler.post { parseData(data) }
        }
    }

    private fun tryReconnect() {
        if (isConnected) return
        val device = targetDevice ?: return
        appendLog("尝试重连...")
        updateStatus("重连中...")
        try {
            bluetoothGatt?.close()
            bluetoothGatt = device.connectGatt(this, false, gattCallback)
        } catch (e: SecurityException) {
            appendLog("✗ 重连失败")
        }
    }

    private fun stateName(state: Int) = when (state) {
        BluetoothProfile.STATE_CONNECTED -> "已连接"
        BluetoothProfile.STATE_CONNECTING -> "连接中"
        BluetoothProfile.STATE_DISCONNECTED -> "已断开"
        BluetoothProfile.STATE_DISCONNECTING -> "断开中"
        else -> "未知"
    }

    private fun parseData(data: String) {
        val parts = data.split(",")
        if (parts.size >= 6) {
            tvTemp.text  = "温度: ${parts[0]} °C"
            tvHumi.text  = "湿度: ${parts[1]} %"
            tvDist.text  = "距离: ${parts[2]} cm"
            tvAngle.text = "角度: ${parts[3]} °"
            tvBtn.text   = "按键: ${if (parts[4] == "0") "按下" else "松开"}"
            tvAlarm.text = "报警: ${if (parts[5] == "1") "警报!" else "正常"}"
        }
    }

    private fun updateStatus(msg: String) {
        tvStatus.text = msg
        btnConnect.text = if (isConnected) "断开连接" else "连接 ESP32"
    }

    private fun appendLog(msg: String) {
        if (Looper.myLooper() != handler.looper) {
            handler.post { appendLog(msg) }
            return
        }
        scanLog.append(msg).append("\n")
        tvScanLog.text = scanLog.toString()
    }

    private fun disconnect() {
        autoReconnect = false
        handler.removeCallbacksAndMessages(null)
        try {
            bluetoothGatt?.disconnect()
            bluetoothGatt?.close()
        } catch (_: Exception) {}
        bluetoothGatt = null
        serviceDiscoveryGatt = null
        targetDevice = null
        isConnected = false
        isScanning = false
        updateStatus("未连接")
    }

    override fun onDestroy() {
        super.onDestroy()
        disconnect()
    }
}
