#ifndef ROBOT_HCSR04_H
#define ROBOT_HCSR04_H

// GPIO引脚定义
#define GPIO_8 8    // 超声波模块回响信号输入引脚
#define GPIO_7 7    // 超声波模块触发信号输出引脚

#define GPIO_FUNC 0

// 测量当前距离（直接测量方式）
float GetDistance(void);

// 获取最新测量的距离（无需重新测量，从全局变量获取）
float GetCurrentDistance(void);

// 初始化距离监测线程
void InitDistanceMonitor(void);

#endif // ROBOT_HCSR04_H