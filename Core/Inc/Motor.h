/**
  ******************************************************************************
  * @file           : Motor.h
  * @brief          : Header for Motor.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * 计算正弦波以及电机的PWM的CCR更新
  *
  ******************************************************************************
  */

  #ifndef __MOTOR_H
  #define __MOTOR_H

  #include "main.h"
  
    #ifdef __cplusplus
    extern "C" {
    #endif

    #define MOTOR_SINE_SIZE 256
    #define MOTOR_PWM_FREQ 20000
    #define MOTOR_POLE_PAIRS 7
    #define MOTOR_PWM_CENTER 2125
    #define MOTOR_PWM_ARR 4249
    #define LOG_len 1000
    #define MOTOR_RAMP_STEP 0.001f
    #define MOTOR_SVPWM_MODULATION (0.6f)   /* SVPWM 调制比，此归一化下线性区上限 0.866 */

    /* SVPWM 数学常量（全部带 f 后缀，防止 double 提升，M4F 无双精度硬件） */
    #define PI              (3.14159265f)
    #define TWO_PI          (6.28318531f)
    #define SQRT3           (1.73205081f)
    #define SQRT3_BY_2      (0.86602540f)   /* √3/2 = sin60° */
    #define TWO_BY_SQRT3    (1.15470054f)   /* 2/√3，宏名不能以数字开头 */
    #define ONE_BY_SQRT3    (0.57735027f)   /* 1/√3，Clarke β 分量系数 */

    

    extern uint16_t motor_state;
    extern volatile float target_frequency;
    extern uint16_t motor_sector;
    /* 日志缓冲（Motor.c 定义，ISR 写入，主循环读取打印） */
    extern int32_t log_u[LOG_len];
    extern int32_t log_v[LOG_len];
    extern int32_t log_w[LOG_len];
    extern volatile int32_t log_index;

    void Motor_Update(void);

    void Motor_Update_SVPWM(float V_alpha, float V_beta);
    void SVPWM_calc(float V_alpha, float V_beta, float *duty_u, float *duty_v, float *duty_w);
    uint8_t SVPWM_GetSector(float V_alpha, float V_beta);

    #ifdef __cplusplus
   }
#endif

#endif