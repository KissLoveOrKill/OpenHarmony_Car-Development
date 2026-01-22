#include <stdio.h>            // 标准输入输出头文件
#include "ohos_init.h"        // 用于初始化服务(service)和功能(feature)的头文件
#include "cmsis_os2.h"        // CMSIS-RTOS2 头文件
#include "iot_gpio.h"         // OpenHarmony HAL API：IoT 硬件设备操作接口中的 GPIO 接口头文件
#include "hi_io.h"            // 海思 Pegasus SDK API：IoT 硬件设备操作接口中的 IO 接口头文件

// 定义 GPIO 引脚
#define LED_GPIO    9        
#define BUTTON_GPIO 5         

// 主线程函数
static void GpioTask(void *arg) 
{ 
    (void)arg; 

    // 初始化 GPIO 模块
    IoTGpioInit(LED_GPIO); 
    IoTGpioInit(BUTTON_GPIO); 

    // 设置引脚功能复用为 GPIO
    hi_io_set_func(LED_GPIO, HI_IO_FUNC_GPIO_9_GPIO); 
    hi_io_set_func(BUTTON_GPIO, HI_IO_FUNC_GPIO_5_GPIO); 

    // 设置 LED 引脚为输出模式
    IoTGpioSetDir(LED_GPIO, IOT_GPIO_DIR_OUT); 

    // 设置按键引脚为输入模式并启用上拉
    IoTGpioSetDir(BUTTON_GPIO, IOT_GPIO_DIR_IN); 
    hi_io_set_pull(BUTTON_GPIO, HI_IO_PULL_UP); 

    // 存储当前和上一次的按键状态
    IotGpioValue currentValue = IOT_GPIO_VALUE1;  // 默认上拉，初始为高电平
    IotGpioValue lastValue = IOT_GPIO_VALUE1;     

    // 工作循环
    while (1) 
    { 
        // 获取按键引脚的输入电平
        IoTGpioGetInputVal(BUTTON_GPIO, &currentValue); 

        // 检测按键状态变化（按下或抬起）
        if (currentValue != lastValue) {
            // 延时防抖（按键机械抖动通常在10-20ms）
            osDelay(10);  // 100ms（参数单位为10ms）
            
            // 再次读取确认状态
            IoTGpioGetInputVal(BUTTON_GPIO, &currentValue); 
            
            // 确认状态确实发生变化
            if (currentValue != lastValue) {
                if (currentValue == IOT_GPIO_VALUE0) {
                    // 按键按下（低电平）：LED亮，串口输出"HI_GPIO_VALUE_1"
                    IoTGpioSetOutputVal(LED_GPIO, IOT_GPIO_VALUE0); 
                    printf("HI_GPIO_VALUE_1\n"); 
                } else {
                    // 按键抬起（高电平）：LED灭，串口不输出
                    IoTGpioSetOutputVal(LED_GPIO, IOT_GPIO_VALUE1); 
                }
                
                // 更新上一次状态
                lastValue = currentValue; 
            }
        }

        // 延时降低CPU占用
        osDelay(1);  // 10ms（参数单位为10ms）
    } 
} 

// 入口函数
static void GpioEntry(void) 
{ 
    osThreadAttr_t attr = {0}; 
    attr.name = "GpioTask"; 
    attr.stack_size = 4096; 
    attr.priority = osPriorityNormal; 

    if (osThreadNew(GpioTask, NULL, &attr) == NULL) {
        printf("[GpioDemo] Create GpioTask failed!\n"); 
    } 
} 

// 运行入口函数
SYS_RUN(GpioEntry);