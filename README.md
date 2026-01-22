# Hi3861 智能小车项目 (Smart Car)

本项目是基于 OpenHarmony (LiteOS-M) 和 Hi3861 WiFi 开发板构建的智能小车应用。集成了自动循迹、超声波避障、WiFi/MQTT 远程控制以及 OLED 状态显示等功能。

## 📌 项目功能

1.  **多模式运行**
    *   **自动循迹模式 (Mode 1)**: 利用 TCRT5000 红外传感器识别黑线进行自动行驶，并结合 HC-SR04 超声波传感器检测障碍物实现自动避障/停止。
    *   **WiFi 遥控模式 (Mode 0)**: 连接 WiFi 热点，通过 MQTT 协议订阅主题，接收远程指令控制小车的前进、后退、转向和停止。

2.  **硬件驱动集成**
    *   **电机控制**: L9110S 电机驱动模块，支持 PWM 调速。
    *   **显示输出**: SSD1306 OLED 屏幕 (I2C接口)，实时显示当前车速、模式和运行状态。
    *   **传感器输入**:
        *   HC-SR04 超声波测距
        *   TCRT5000 红外循迹
        *   ADC 按键检测

## 📂 目录结构

```
app/mycar_final/
├── mycar_demo.c        # 主程序入口 (MainTask)
├── BUILD.gn            # GN 构建脚本
├── robot_l9110s.c/.h   # L9110S 电机驱动
├── robot_hcsr04.c/.h   # HC-SR04 超声波驱动
├── robot_tcrt5000.c    # TCRT5000 循迹模块 (注意: 头文件可能在 include 路径或同级)
├── adc_key.c/.h        # ADC 按键驱动
├── mqtt_entry.c/.h     # MQTT 任务入口及 WiFi 连接
├── mqtt_test.c/.h      # MQTT 协议实现
└── ssd1306/            # OLED 显示驱动库
```

## 🛠️ 硬件接线说明 (参考)

*   **电机驱动 (L9110S)**: 连接至 Hi3861 的 PWM 输出引脚。
*   **OLED 屏幕**: I2C 接口 (SCL, SDA)。
*   **循迹模块**: GPIO 输入引脚。
*   **超声波模块**: Trig (输出), Echo (输入)。

## 🚀 编译与运行

1.  **环境准备**: 确保已搭建好 OpenHarmony / Hi3861 的编译环境 (hb 工具)。
2.  **配置构建**:
    确保在工程根目录的 `BUILD.gn` 或 `applications` 配置中包含了本应用 `app/mycar_final`。
3.  **编译**:
    ```bash
    hb set  # 选择 wifiiot_hispark_pegasus (或其他 Hi3861 目标)
    hb build -f
    ```
4.  **烧录**: 将生成的固件烧录至 Hi3861 开发板。

## ⚙️ 配置说明

在 `mycar_demo.c` 中可以修改以下默认参数：
*   `mode`: 启动模式 (0 = WiFi遥控, 1 = 自动循迹)
*   `speed`: 默认初始速度

在 `mqtt_entry.c` (或相关网络配置文件) 中配置 WiFi热点信息及 MQTT Broker 地址。

## 📝 依赖库
*   Half-float 版本的 Paho MQTT 库 (`pahomqtt_static`)
*   Hi3861 SDK 组件 (WiFi, GPIO, PWM, I2C, ADC)
