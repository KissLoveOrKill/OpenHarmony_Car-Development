#include <stdio.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_pwm.h"
#include "hi_pwm.h"

// 定义硬件引脚（根据实际硬件调整，这里假设 LED 接在 GPIO_9，复用为 PWM0）
#define LED_GPIO       HI_IO_NAME_GPIO_9
#define PWM_PORT       HI_PWM_PORT_PWM0
// PWM 基础参数（频率固定，通过占空比控制亮度）
#define PWM_FREQ_HZ    4000       // PWM 频率（4000Hz，可根据需求调整）
#define PWM_MAX_DUTY   100        // 占空比范围：0 ~ 100（简化计算，实际底层可能需要换算）
#define BREATH_STEP    1          // 占空比每次变化的步长（控制呼吸速度）
#define BREATH_DELAY   5        // 每次调整占空比后的延时（单位：ms，控制呼吸节奏）

// 线程函数：实现呼吸灯逻辑
static void LedBreathTask(void *arg)
{
    (void)arg;

    // 1. 初始化 GPIO 并配置为 PWM 功能
    IoTGpioInit(LED_GPIO);
    hi_io_set_func(LED_GPIO, HI_IO_FUNC_GPIO_9_PWM0_OUT);
    IoTGpioSetDir(LED_GPIO, IOT_GPIO_DIR_OUT);

    // 2. 初始化 PWM 模块
    IoTPwmInit(PWM_PORT);

    int duty = 0;        // 当前占空比（0 ~ 100）
    int direction = 1;   // 占空比变化方向：1=递增（渐亮），-1=递减（渐灭）

    while (1) {
        // 3. 设置 PWM 占空比（实际底层可能需要根据频率换算，这里用简化逻辑）
        //    注意：不同平台 PWM 占空比的 API 可能需要“频率 + 占空比数值”或“周期 + 脉宽”
        //    这里假设 IoTPwmStart 的参数是“占空比百分比”，实际需根据 SDK 调整！
        IoTPwmStart(PWM_PORT, duty, PWM_FREQ_HZ);

        // 4. 延时控制呼吸节奏
        osDelay(BREATH_DELAY);

        // 5. 调整占空比，实现“渐亮→渐灭”循环
        duty += direction * BREATH_STEP;
        // 边界判断：占空比不能超过 0~100
        if (duty >= PWM_MAX_DUTY) {
            duty = PWM_MAX_DUTY;
            direction = -1;  // 触顶，开始渐灭
        } else if (duty <= 0) {
            duty = 0;
            direction = 1;
            osDelay(100);   // 触底，开始渐亮
        }
    }
}

// 入口函数：创建呼吸灯线程
static void LedBreathEntry(void)
{
    osThreadAttr_t attr;
    attr.name = "LedBreathTask";
    attr.stack_size = 4096;
    attr.priority = osPriorityNormal;

    if (osThreadNew(LedBreathTask, NULL, &attr) == NULL) {
        printf("[LedBreathExample] Failed to create LedBreathTask!\n");
    }
}

// 注册并启动入口函数
SYS_RUN(LedBreathEntry);