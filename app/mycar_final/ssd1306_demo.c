/*
 * Copyright (c) 2020, HiHope Community.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "iot_i2c.h"
#include "iot_errno.h"
#include "adc_key.h"

#include "ssd1306.h"
#include "ssd1306_fonts.h"

#include "hi_io.h"

// 添加全局变量，用于线程间共享状态
static int g_current_speed = 60;
static int g_current_status = 0;
static int g_display_running = 0;  // 屏幕更新线程控制标志

#define OLED_I2C_BAUDRATE 400*1000
void Ssd1306StartTask(void* arg, int* speed,int *mode)
{
    (void) arg;

    IoTGpioInit(HI_IO_NAME_GPIO_13);
    IoTGpioInit(HI_IO_NAME_GPIO_14);

    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);
    
    IoTI2cInit(0, OLED_I2C_BAUDRATE);

    usleep(20*1000);
    ssd1306_Init();
    
    // 显示欢迎信息
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ssd1306_DrawString("Smart Car System", Font_7x10, White);
    ssd1306_SetCursor(0, 15);
    ssd1306_DrawString("S1:Select S2:OK", Font_7x10, White);
    ssd1306_UpdateScreen();
    osDelay(200);
    
    // 模式选择
    int selectedMode = 1; // 0=WIFI, 1=Trace
    int key=0;
    
    while(1) {
        // 清屏并显示模式选择菜单
        ssd1306_Fill(Black);
        ssd1306_SetCursor(0, 0);
        ssd1306_DrawString("Choose Mode:", Font_7x10, White);
        
        if(selectedMode == 0) {
            ssd1306_SetCursor(0, 15);
            ssd1306_DrawString(">WIFI Control", Font_7x10, White);
            ssd1306_SetCursor(0, 30);
            ssd1306_DrawString(" Trace Mode", Font_7x10, White);
        } else {
            ssd1306_SetCursor(0, 15);
            ssd1306_DrawString(" WIFI Control", Font_7x10, White);
            ssd1306_SetCursor(0, 30);
            ssd1306_DrawString(">Trace Mode", Font_7x10, White);
        }
        
        ssd1306_SetCursor(0, 50);
        ssd1306_DrawString("S1:Select S2:OK", Font_7x10, White);
        ssd1306_UpdateScreen();
        
        // 等待按键输入
        key = get_key_event();
        printf("Key event: %d\r\n", key);  // 添加这一行

        
        if(key == KEY_EVENT_S3) {
            // 按键S1：切换选择
            selectedMode = !selectedMode;
            osDelay(50); // 防抖
            continue;
        } else if(key == KEY_EVENT_S2) {
            // 按键S2：确认选择
            break;
        }
        osDelay(20);
    }
    
    // 根据选择的模式执行相应功能
    if(selectedMode == 0) {
        // WIFI模式
        *mode = 0; // 设置模式为WIFI
        ssd1306_Fill(Black);
        ssd1306_SetCursor(0, 0);
        ssd1306_DrawString("WIFI Mode", Font_7x10, White);
        ssd1306_SetCursor(0, 15);
        ssd1306_DrawString("Not Implemented", Font_7x10, White);
        ssd1306_UpdateScreen();
        *speed = 0; // WIFI模式不需要速度设置
    } else {
        osDelay(200);
        SpeedSettingInterface(speed);
        // Trace模式 - 进入速度设置
        printf("Selected Trace Mode with speed: %d%%\n", *speed);
        *mode = 1; // 设置模式为Trace
    }
}

// 三档速度设置界面函数
void SpeedSettingInterface(int* speed) {
    int speedLevels[3] = {50, 80, 100}; // 三档速度
    char* speedNames[3] = {"Low", "Medium", "High"}; // 速度档位名称
    int selectedSpeed = 1; // 默认选择第一档（50）
    int key;
    
    while(1) {
        // 显示速度设置界面
        ssd1306_Fill(Black);
        ssd1306_SetCursor(0, 0);
        ssd1306_DrawString("Speed Setting", Font_7x10, White);
        
        // 显示三档速度选项
        for(int i = 0; i < 3; i++) {
            char speedOption[20];
            if(i == selectedSpeed) {
                snprintf(speedOption, sizeof(speedOption), ">%s:%d%%", speedNames[i], speedLevels[i]);
            } else {
                snprintf(speedOption, sizeof(speedOption), " %s:%d%%", speedNames[i], speedLevels[i]);
            }
            ssd1306_SetCursor(0, 15 + i * 12);
            ssd1306_DrawString(speedOption, Font_7x10, White);
        }
        
        ssd1306_SetCursor(0, 50);
        ssd1306_DrawString("S1:Select S2:OK", Font_7x10, White);
        ssd1306_UpdateScreen();
        
        // 等待按键输入

        key = get_key_event();
        
        if(key == KEY_EVENT_S3) {
            // 按键S1：切换速度档位
            selectedSpeed++;
            if(selectedSpeed >= 3) {
                selectedSpeed = 0; // 循环回到第一档
            }
            osDelay(50); // 防抖
        } else if(key == KEY_EVENT_S2) {
            // 按键S2：确认速度设置
            *speed = speedLevels[selectedSpeed];
            break;
        }
        osDelay(20); // 防抖
    }
    
    // 显示确认信息
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ssd1306_DrawString("Settings Saved!", Font_7x10, White);
    
    char confirmMsg[25];
    snprintf(confirmMsg, sizeof(confirmMsg), "Speed: %s(%d%%)", 
             speedNames[selectedSpeed], *speed);
    ssd1306_SetCursor(0, 15);
    ssd1306_DrawString(confirmMsg, Font_7x10, White);
    
    ssd1306_SetCursor(0, 30);
    ssd1306_DrawString("Starting Trace", Font_7x10, White);
    ssd1306_SetCursor(0, 45);
    ssd1306_DrawString("Mode...", Font_7x10, White);
    ssd1306_UpdateScreen();
    
    osDelay(200);
}

// 屏幕更新线程函数
void DisplayUpdateTask(void* arg)
{
    (void)arg;
    printf("Display update thread started\r\n");
    
    // 线程运行标志
    g_display_running = 1;
    
    while(g_display_running) {
        // 更新屏幕显示
        ssd1306_Fill(Black);
        ssd1306_SetCursor(0, 0);
        ssd1306_DrawString("Trace Mode", Font_7x10, White);
        
        // 显示速度档位
        char speedInfo[20];
        if(g_current_speed == 30) {
            snprintf(speedInfo, sizeof(speedInfo), "Speed: Low(50%%)");
        } else if(g_current_speed == 60) {
            snprintf(speedInfo, sizeof(speedInfo), "Speed: Med(80%%)");
        } else if(g_current_speed == 90) {
            snprintf(speedInfo, sizeof(speedInfo), "Speed: High(100%%)");
        } else {
            snprintf(speedInfo, sizeof(speedInfo), "Speed: %d%%", g_current_speed);
        }
        
        ssd1306_SetCursor(0, 15);
        ssd1306_DrawString(speedInfo, Font_7x10, White);
        
        ssd1306_SetCursor(0, 30);
        ssd1306_DrawString("Status:", Font_7x10, White);
        ssd1306_SetCursor(0, 45);
        
        char statusMsg[20];
        switch(g_current_status) {
            case 0: snprintf(statusMsg, sizeof(statusMsg), "Forward"); break;
            case 1: snprintf(statusMsg, sizeof(statusMsg), "Backward"); break;
            case 2: snprintf(statusMsg, sizeof(statusMsg), "Turn Left"); break;
            case 3: snprintf(statusMsg, sizeof(statusMsg), "Turn Right"); break;
            case 4: snprintf(statusMsg, sizeof(statusMsg), "Stop"); break;
            case 5: snprintf(statusMsg, sizeof(statusMsg), "Quit"); break;
            default: snprintf(statusMsg, sizeof(statusMsg), "Unknown"); break;
        }
        
        ssd1306_DrawString(statusMsg, Font_7x10, White);
        ssd1306_UpdateScreen();
        
        // 200ms刷新一次，减少资源占用
        osDelay(30);
    }
}

// 初始化显示更新线程
void StartDisplayUpdateThread(int speed, int* status)
{
    // 初始化全局变量
    g_current_speed = speed;
    g_current_status = *status;
    
    // 创建线程
    osThreadAttr_t attr;
    attr.name = "DisplayUpdate";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096;
    attr.priority = osPriorityNormal;
    
    if (osThreadNew((osThreadFunc_t)DisplayUpdateTask, NULL, &attr) == NULL) {
        printf("Failed to create display update thread!\n");
    }
}

// 更新显示数据的函数 - 由控制线程调用
void UpdateDisplayData(int speed, int status)
{
    g_current_speed = speed;
    g_current_status = status;
}

// 停止显示线程
void StopDisplayThread(void)
{
    g_display_running = 0;
}

void DisplayWifiConnectingScreen(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ssd1306_DrawString("WiFi Connecting...", Font_7x10, White);
    ssd1306_UpdateScreen();
}

void DisplayWifiConnectedScreen(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ssd1306_DrawString("SUCCESS", Font_7x10, White);
    ssd1306_SetCursor(0, 15);
    ssd1306_DrawString("WiFi Connected", Font_7x10, White);
    ssd1306_UpdateScreen();
}