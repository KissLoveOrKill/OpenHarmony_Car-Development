#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"

//HC-SR04 超声波测距模块通过GPIO7和8连接到3861
#define GPIO_8 8
#define GPIO_7 7

#define GPIO_FUNC 0

//测距功能实现
float GetDistance(void) {
    static unsigned long start_time = 0, time = 0;
    float distance = 0.0;
    IotGpioValue value = IOT_GPIO_VALUE0;
    unsigned int flag = 0;
    unsigned int timeout = 0;  // 超时计数器

    IoTWatchDogDisable();

    // 发送触发信号
    IoTGpioSetOutputVal(GPIO_7, IOT_GPIO_VALUE1);
    hi_udelay(20);
    IoTGpioSetOutputVal(GPIO_7, IOT_GPIO_VALUE0);

    // 等待回响信号（添加超时，防止无限阻塞）
    while (1) {
        IoTGpioGetInputVal(GPIO_8, &value);
        if (value == IOT_GPIO_VALUE1 && flag == 0) {
            start_time = hi_get_us();
            flag = 1;
        }
        if (value == IOT_GPIO_VALUE0 && flag == 1) {
            time = hi_get_us() - start_time;
            break;
        }
        // 超时处理（约30ms，对应最大测距~5米）
        timeout++;
        if (timeout > 30000) {  // 30ms超时
            time = 0;  // 超时视为无障碍物
            break;
        }
        hi_udelay(1);
    }

    distance = (time == 0) ? 100.0 : (time * 0.034 / 2);  // 超时返回100cm（无障碍物）
    return distance;
}

