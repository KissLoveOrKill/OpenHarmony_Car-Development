#ifndef ROBOT_L9110S_H
#define ROBOT_L9110S_H

// GPIO引脚定义
#define GPIO0 0     // 左轮电机控制引脚1
#define GPIO1 1     // 左轮电机控制引脚2
#define GPIO9 9     // 右轮电机控制引脚1
#define GPIO10 10   // 右轮电机控制引脚2
#define GPIOFUNC 0  // GPIO功能定义

/**
 * @brief PWM初始化函数
 * 初始化GPIO引脚复用和PWM端口，配置L9110S电机驱动所需的PWM通道
 */
void pwm_init(void);

/**
 * @brief 小车后退
 * @param speed 电机速度参数 (0-100)
 * 左右轮均反转，实现小车后退运动
 */
void car_backward(int speed);

/**
 * @brief 小车前进
 * @param speed 电机速度参数 (0-100)
 * 左右轮均正转，实现小车前进运动
 */
void car_forward(int speed);

/**
 * @brief 小车左转
 * @param speed 电机速度参数 (0-100)
 * 右轮正转，左轮停止，实现原地左转
 */
void car_left(int speed);

/**
 * @brief 小车右转
 * @param speed 电机速度参数 (0-100)
 * 左轮正转，右轮停止，实现原地右转
 */
void car_right(int speed);

/**
 * @brief 小车停止
 * 停止所有PWM输出，实现小车刹车停止
 */
void car_stop(void);
void car_spin_left(int speed);
void car_spin_right(int speed);
#endif // ROBOT_L9110S_H