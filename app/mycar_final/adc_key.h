#ifndef ADC_KEY_H
#define ADC_KEY_H

#include <hi_types_base.h>

// 按键事件定义
#define KEY_EVENT_NONE  0
#define KEY_EVENT_S1    1
#define KEY_EVENT_S2    2
#define KEY_EVENT_S3    3
#define KEY_EVENT_S4    4

// 函数声明
int get_key_event(void);
void app_demo_adc_test(void);
void my_gpio_adc_demo(void *arg);
// 新增：按键检测初始化函数
void ADCKeyInit(void);


#endif // ADC_KEY_H