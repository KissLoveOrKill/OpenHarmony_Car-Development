#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "iot_errno.h"
#include "hi_errno.h"
#include "hi_io.h"
#include "ssd1306_demo.h"
#include "robot_l9110s.h"
#include "robot_tcrt5000.h"
#include "robot_hcsr04.h"
#include "adc_key.h"
#include "mqtt_test.h"
#include "mqtt_entry.h"





// 主任务
static void MainTask(void)
{
    printf("MyCar Demo Start\n");
    int speed=60;
    int status = 0; // 0=直行, 1=后退，2=左转, 3=右转, 4=停止
    int mode = 1; // 0=WIFI控制, 1=循迹模式
    int *pStatus = &status;
    int *pSpeed = &speed;
    int *pMode = &mode;
    // 初始化ADC按键检测
    ADCKeyInit();
    osDelay(100);  // 给ADC线程一些初始化时间
    // 初始化OLED显示
    Ssd1306StartTask(NULL, pSpeed, pMode);
    pwm_init();
    if(mode==0){
        wifi_sta_task(NULL); // 启动WIFI连接任务
    }
    else if(mode==1){
        status=4; // 停止状态
        StartDisplayUpdateThread(speed, pStatus); // 启动显示更新线程
        tcrt5000_gpio_init();
        // 初始化距离监测
        InitDistanceMonitor();
        osDelay(300); // 等待传感器稳定
        trace(speed,pStatus); // 执行循迹任务

        
    }

   
    
}

// 程序入口
static void MyCar_Demo(void)
{
    osThreadAttr_t attr;
    attr.name = "MainTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096;
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)MainTask, NULL, &attr) == NULL) {
        printf("Failed to create MainTask!\n");
    }
}

APP_FEATURE_INIT(MyCar_Demo);