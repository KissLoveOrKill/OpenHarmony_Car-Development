#include <stdio.h>
#include <unistd.h>
#include <hi_types_base.h>
#include <hi_io.h>
#include <hi_early_debug.h>
#include <hi_gpio.h>
#include <hi_task.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include <hi_adc.h>
#include <hi_stdlib.h>

#define APP_DEMO_ADC

// 按键事件定义
#define KEY_EVENT_NONE      0
#define KEY_EVENT_S1        1
#define KEY_EVENT_S2        2
#define KEY_EVENT_S3        3

#define ADC_TEST_LENGTH  64
#define VLT_MIN 100

// 添加LED状态定义
#define LED_ON  1
#define LED_OFF 0

hi_u16 g_adc_buf[ADC_TEST_LENGTH] = {0};

int key_status = KEY_EVENT_NONE;
char key_flg = 0;

// 添加全局变量记录LED状态
static int led_state = LED_OFF;

// 添加LED控制函数
void control_led(int state)
{
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO); // 设置GPIO9功能
    hi_gpio_set_dir(HI_GPIO_IDX_9, HI_GPIO_DIR_OUT);           // 设置GPIO9为输出
    
    if (state == LED_ON) {
        hi_gpio_set_ouput_val(HI_GPIO_IDX_9, HI_GPIO_VALUE0); // 低电平点亮LED
    } else {
        hi_gpio_set_ouput_val(HI_GPIO_IDX_9, HI_GPIO_VALUE1); // 高电平熄灭LED
    }
}

int get_key_event(void)
{
    int tmp = key_status;
    key_status = KEY_EVENT_NONE;
    return tmp;
}

/* ADC值转电压 */
hi_void convert_to_voltage(hi_u32 data_len)
{
    hi_u32 i;
    float vlt_max = 0;
    float vlt_min = VLT_MIN;
    float vlt_val = 0;

    hi_u16 vlt;
    for (i = 0; i < data_len; i++) {
        vlt = g_adc_buf[i];
        float voltage = (float)vlt * 1.8 * 4 / 4096.0;
        vlt_max = (voltage > vlt_max) ? voltage : vlt_max;
        vlt_min = (voltage < vlt_min) ? voltage : vlt_min;
    }
    //printf("vlt_min:%.3f, vlt_max:%.3f \n", vlt_min, vlt_max);

    vlt_val = (vlt_min + vlt_max)/2.0;

    if((vlt_val > 0.4) && (vlt_val < 0.6)) // S1按键
    {
        if(key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S1;
        }
    }
    if((vlt_val > 0.8) && (vlt_val < 1.1)) // S2按键
    {
        if(key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S2;
        }
    }
    if((vlt_val > 0.01) && (vlt_val < 0.3)) // S3按键
    {
        if(key_flg == 0)
        {
            key_flg = 1;
            key_status = KEY_EVENT_S3;
        }
    }

    if(vlt_val > 3.0) // 按键释放
    {
        key_flg = 0;
        key_status = KEY_EVENT_NONE;
    }
}

void app_demo_adc_test(void)
{
    hi_u32 ret, i;
    hi_u16 data;

    memset_s(g_adc_buf, sizeof(g_adc_buf), 0x0, sizeof(g_adc_buf));
 
    for (i = 0; i < ADC_TEST_LENGTH; i++) {
        ret = hi_adc_read((hi_adc_channel_index)HI_ADC_CHANNEL_2, &data, 
                         HI_ADC_EQU_MODEL_1, HI_ADC_CUR_BAIS_DEFAULT, 0);
        if (ret != HI_ERR_SUCCESS) {
            printf("ADC Read Fail\n");
            return;
        }
        g_adc_buf[i] = data;
    }
    convert_to_voltage(ADC_TEST_LENGTH);
}

void my_gpio_adc_demo(void *arg)
{
    (void)arg; // 避免未使用参数警告
    hi_u32 ret;

    hi_gpio_init();
    
    // 初始化ADC使用的GPIO
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO);
    ret = hi_gpio_set_dir(HI_GPIO_IDX_5, HI_GPIO_DIR_IN);
    if (ret != HI_ERR_SUCCESS) {
        printf("GPIO set_dir error: %d\n", ret);
        return;
    }

    // 初始化LED
    control_led(LED_OFF); // 初始状态关闭LED
    
    while(1)
    {
        app_demo_adc_test(); // 读取ADC值

        switch(get_key_event())
        {
            case KEY_EVENT_NONE:
                // 无操作
                break;

            case KEY_EVENT_S1: // S1按键：打开LED
                led_state = LED_ON;
                control_led(led_state);
                printf("S1 pressed - LED ON\n");
                break;

            case KEY_EVENT_S2: // S2按键：关闭LED
                led_state = LED_OFF;
                control_led(led_state);
                printf("S2 pressed - LED OFF\n");
                break;

            case KEY_EVENT_S3: // S3按键：切换LED状态
                led_state = !led_state; // 切换状态
                control_led(led_state);
                printf("S3 pressed - LED %s\n", led_state ? "ON" : "OFF");
                break;
        }

        usleep(30000); // 30ms延时
    }
}

void key_demo(void)
{
    osThreadAttr_t attr = {
        .name = "KeyTask",
        .attr_bits = 0U,
        .cb_mem = NULL,
        .cb_size = 0U,
        .stack_mem = NULL,
        .stack_size = 2048,
        .priority = 26
    };

    if (osThreadNew(my_gpio_adc_demo, NULL, &attr) == NULL) {
        printf("Failed to create KeyTask!\n");
    }
}

SYS_RUN(key_demo);