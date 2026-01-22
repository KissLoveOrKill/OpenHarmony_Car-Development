#ifndef SSD1306_DEMO_H
#define SSD1306_DEMO_H

// I2C通信波特率定义
#define OLED_I2C_BAUDRATE (400*1000)


// 初始化OLED并显示选择界面
void Ssd1306StartTask(void* arg, int* speed, int* mode);

// 速度设置界面
void SpeedSettingInterface(int* speed);

// 开始屏幕更新线程
void StartDisplayUpdateThread(int speed, int* status);

// 更新屏幕显示数据
void UpdateDisplayData(int speed, int status);

// 停止屏幕更新线程
void StopDisplayThread(void);
void DisplayWifiConnectingScreen(void);
void DisplayWifiConnectedScreen(void);

#endif // SSD1306_DEMO_H