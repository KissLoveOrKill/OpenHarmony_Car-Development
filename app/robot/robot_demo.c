#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_pwm.h"
#include "hi_pwm.h"

// 引脚定义（保持不变）
#define GPIO11 11
#define GPIO12 12
#define GPIO_8 8
#define GPIO_7 7
#define GPIO0 0
#define GPIO1 1
#define GPIO9 9
#define GPIO10 10
#define GPIO3 3
#define BUTTON_GPIO 5

// 车速定义（保持不变）
#define SPEED_LOW 100
#define SPEED_MEDIUM 200
#define SPEED_HIGH 300
int current_speed = SPEED_MEDIUM;

#define PWM_LEFT  HI_PWM_PORT_PWM0
#define PWM_RIGHT HI_PWM_PORT_PWM1
#define PWM_FREQ  40000  // 40kHz，实际可根据电机特性调整

void pwm_init(void) {
    IoTPwmInit(PWM_LEFT);
    IoTPwmInit(PWM_RIGHT);
    // 默认中速
    IoTPwmStart(PWM_LEFT, PWM_FREQ, current_speed);
    IoTPwmStart(PWM_RIGHT, PWM_FREQ, current_speed);
}

// 新增：设置左右轮速度
void set_car_speed(int speed) {
    // speed范围建议100~40000，越大越快
    IoTPwmStart(PWM_LEFT, PWM_FREQ, speed);
    IoTPwmStart(PWM_RIGHT, PWM_FREQ, speed);
}

// GPIO初始化函数（新增）
void gpio_init(void) {
    // 电机控制GPIO初始化
    hi_io_set_func(GPIO0, 0);
    IoTGpioSetDir(GPIO0, IOT_GPIO_DIR_OUT);
    hi_io_set_func(GPIO1, 0);
    IoTGpioSetDir(GPIO1, IOT_GPIO_DIR_OUT);
    hi_io_set_func(GPIO9, 0);
    IoTGpioSetDir(GPIO9, IOT_GPIO_DIR_OUT);
    hi_io_set_func(GPIO10, 0);
    IoTGpioSetDir(GPIO10, IOT_GPIO_DIR_OUT);

    // 红外传感器GPIO初始化（设置为输入）
    hi_io_set_func(GPIO11, 0);
    IoTGpioSetDir(GPIO11, IOT_GPIO_DIR_IN);
    hi_io_set_func(GPIO12, 0);
    IoTGpioSetDir(GPIO12, IOT_GPIO_DIR_IN);
    hi_io_set_func(GPIO3, 0);
    IoTGpioSetDir(GPIO3, IOT_GPIO_DIR_OUT);

    // 按键GPIO初始化（设置为输入）
    hi_io_set_func(BUTTON_GPIO, 0);
    IoTGpioSetDir(BUTTON_GPIO, IOT_GPIO_DIR_IN);

    // 超声波传感器GPIO初始化
    hi_io_set_func(GPIO_7, 0);  // 触发引脚
    IoTGpioSetDir(GPIO_7, IOT_GPIO_DIR_OUT);
    hi_io_set_func(GPIO_8, 0);  // 回响引脚
    IoTGpioSetDir(GPIO_8, IOT_GPIO_DIR_IN);
}




// 按键检测函数（保持不变）
void check_button(void) {
    IotGpioValue button_status;
    IoTGpioGetInputVal(BUTTON_GPIO, &button_status);
    if (button_status == IOT_GPIO_VALUE0) {
        osDelay(20);  // 消抖
        IoTGpioGetInputVal(BUTTON_GPIO, &button_status);
        if (button_status == IOT_GPIO_VALUE0) {
            current_speed = (current_speed == SPEED_LOW) ? SPEED_MEDIUM :
                           (current_speed == SPEED_MEDIUM) ? SPEED_HIGH : SPEED_LOW;
            while (button_status == IOT_GPIO_VALUE0) {
                IoTGpioGetInputVal(BUTTON_GPIO, &button_status);
            }
        }
    }
}

// 主任务函数（先初始化，简化逻辑优先测试运动）
static void RobotTask(void* parame) {
    (void)parame;
    int left, right,mid;
    float distance;
    const char *status = "Stop";

    // 初始化所有GPIO（关键！）
    gpio_init();
    printf("Start robot task\r\n");


    while (1) {
        check_button();

        // 检测障碍物
        distance = GetDistance();
        if (distance < 5) {  // <5cm停车
            car_stop();
            status = "Stop";
        } else {
            
            get_tcrt5000_value(&left, &right,&mid);//黑为1
            if (mid && !left && !right) {  
                car_forward();
                status = "Forward";
            } else if (!left && right) {  
                car_left();
                status = "Left";
            } else if (left && !right) {  
                car_right();
                status = "Right";
            } else if (left && right && mid) {  
                car_stop();
                status = "Stop";
            }
        }

        osDelay(50);  // 缩短延迟，提高响应速度（原current_speed可能过大）
    }
}

// 入口函数（保持不变）
static void RobotDemo(void) {
    osThreadAttr_t attr;
    attr.name = "RobotTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 10240;
    attr.priority = osPriorityNormal;
    if (osThreadNew(RobotTask, NULL, &attr) == NULL) {
        printf("[RobotDemo] Failed to create RobotTask!\n");
    }
}
APP_FEATURE_INIT(RobotDemo);