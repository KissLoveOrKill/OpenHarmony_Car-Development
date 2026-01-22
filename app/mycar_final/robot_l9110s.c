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

#define GPIO0 0
#define GPIO1 1
#define GPIO9 9
#define GPIO10 10
#define GPIOFUNC 0

// 通过查询机器人板硬件原理图可知，机器人板上电机驱动芯片使用的是L9110S。此器件能够驱动一个直流无刷电机，集成了电机正转/反转/停止/刹车四个功能。
// 左右两轮电机各由一个L9110S驱动,GPOI0和GPIO1控制左轮,GPIO9和GPIO10控制右轮。通过输入GPIO的电平高低控制车轮正转/反转/停止/刹车

void pwm_init(void)
{
    hi_gpio_init();
    //引脚复用
    hi_io_set_func(HI_IO_NAME_GPIO_0, HI_IO_FUNC_GPIO_0_PWM3_OUT);
    hi_io_set_func(HI_IO_NAME_GPIO_1, HI_IO_FUNC_GPIO_1_PWM4_OUT);
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_PWM0_OUT);
    hi_io_set_func(HI_IO_NAME_GPIO_10, HI_IO_FUNC_GPIO_10_PWM1_OUT);
    //初始化 pwm
    hi_pwm_init(HI_PWM_PORT_PWM3);
    hi_pwm_init(HI_PWM_PORT_PWM4);
    hi_pwm_init(HI_PWM_PORT_PWM0);
    hi_pwm_init(HI_PWM_PORT_PWM1);
}

// 小车后退
// GPIO0为低电平，GPIO1为高电平，左轮反转
// GPIO9为低电平，GPIO10为高电平，右轮反转
void car_backward(int speed) {
    hi_pwm_stop(HI_PWM_PORT_PWM3);
    hi_pwm_stop(HI_PWM_PORT_PWM4);
    hi_pwm_stop(HI_PWM_PORT_PWM0);
    hi_pwm_stop(HI_PWM_PORT_PWM1);
    //启动 A 路 PWM
    hi_pwm_start(HI_PWM_PORT_PWM4,speed*50, 5000);
    hi_pwm_start(HI_PWM_PORT_PWM1,speed*50, 5000);
}

// 小车前进
// GPIO0为高电平，GPIO1为低电平，左轮正转
// GPIO9为高电平，GPIO10为低电平，右轮正转
void car_forward(int speed) {
    //先停止 PWM
    hi_pwm_stop(HI_PWM_PORT_PWM3);
    hi_pwm_stop(HI_PWM_PORT_PWM4);
    hi_pwm_stop(HI_PWM_PORT_PWM0);
    hi_pwm_stop(HI_PWM_PORT_PWM1);
    //启动 A 路 PWM
    hi_pwm_start(HI_PWM_PORT_PWM3, speed*50, 5000);
    hi_pwm_start(HI_PWM_PORT_PWM0, speed*50, 5000);
}

// 小车左转
// GPIO0和1为低电平,左轮停止
// GPIO9为高电平，GPIO10为低电平，右轮正转
void car_right(int speed) {
    //先停止 PWM
    hi_pwm_stop(HI_PWM_PORT_PWM3);
    hi_pwm_stop(HI_PWM_PORT_PWM4);
    hi_pwm_stop(HI_PWM_PORT_PWM0);
    hi_pwm_stop(HI_PWM_PORT_PWM1);
    //启动 A 路 PWM
    hi_pwm_start(HI_PWM_PORT_PWM3, speed*50, 5000);
    hi_pwm_start(HI_PWM_PORT_PWM0, speed*15, 5000);
}

// 小车右转
// GPIO0为高电平，GPIO1为低电平，左轮正转
// GPIO9和10为低电平,右轮停止
void car_left(int speed) {
    //先停止 PWM
    hi_pwm_stop(HI_PWM_PORT_PWM3);
    hi_pwm_stop(HI_PWM_PORT_PWM4);
    hi_pwm_stop(HI_PWM_PORT_PWM0);
    hi_pwm_stop(HI_PWM_PORT_PWM1);
    //启动 A 路 PWM
    hi_pwm_start(HI_PWM_PORT_PWM0, speed*50, 5000);
    hi_pwm_start(HI_PWM_PORT_PWM3, speed*15, 5000);
}

// 小车停止
// GPIO0和1为高电平,左轮刹车
// GPIO9和10为高电平,右边轮刹车
void car_stop(void) {
    //先停止 PWM
    hi_pwm_stop(HI_PWM_PORT_PWM3);
    hi_pwm_stop(HI_PWM_PORT_PWM4);
    hi_pwm_stop(HI_PWM_PORT_PWM0);
    hi_pwm_stop(HI_PWM_PORT_PWM1);
}

// 原地左转圈
// GPIO0为低电平，GPIO1为高电平，左轮反转
// GPIO9为高电平，GPIO10为低电平，右轮正转
void car_spin_left(int speed) {
    //先停止 PWM
    hi_pwm_stop(HI_PWM_PORT_PWM3);
    hi_pwm_stop(HI_PWM_PORT_PWM4);
    hi_pwm_stop(HI_PWM_PORT_PWM0);
    hi_pwm_stop(HI_PWM_PORT_PWM1);
    //启动PWM，左轮反转，右轮正转
    hi_pwm_start(HI_PWM_PORT_PWM4, speed*50, 5000);  // 左轮反转
    hi_pwm_start(HI_PWM_PORT_PWM0, speed*50, 5000);  // 右轮正转
}

// 原地右转圈
// GPIO0为高电平，GPIO1为低电平，左轮正转
// GPIO9为低电平，GPIO10为高电平，右轮反转
void car_spin_right(int speed) {
    //先停止 PWM
    hi_pwm_stop(HI_PWM_PORT_PWM3);
    hi_pwm_stop(HI_PWM_PORT_PWM4);
    hi_pwm_stop(HI_PWM_PORT_PWM0);
    hi_pwm_stop(HI_PWM_PORT_PWM1);
    //启动PWM，左轮正转，右轮反转
    hi_pwm_start(HI_PWM_PORT_PWM3, speed*50, 5000);  // 左轮正转
    hi_pwm_start(HI_PWM_PORT_PWM1, speed*50, 5000);  // 右轮反转
}


