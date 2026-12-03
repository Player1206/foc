/**
  ******************************************************************************
  * @file           : FOC_math.h
  * @brief          : Header for FOC_math.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * FOC 克拉克变换 Park变换 反Park变换 PI
  *
  ******************************************************************************
  */

  #ifndef __FOC_MATH_H
  #define __FOC_MATH_H

  #include "main.h"
  #include <stdio.h>
  #include "PID.h"
  
    #ifdef __cplusplus
    extern "C" {
    #endif


    

    extern volatile float Target_speed;     /* 速度环给定 (RPM)，主循环写/100Hz ISR读 */
    extern volatile float Actual_speed;     /* 实测转速 (RPM，低通后) */
    extern volatile float foc_iq_ref;       /* 速度环输出 = 电流环 iq 给定 (A) */
    extern volatile float foc_IF_iq;                /* 开环电流输入 = 电流环 iq 实际 (A) */
    extern volatile float foc_iq_meas;      /* 实测 i_q (A)，20kHz 更新 */
    extern volatile float foc_id_meas;      /* 实测 i_d (A)，20kHz 更新 */


    extern volatile uint8_t foc_calibrating; /* 零偏标定门控：1=电流环挂起，保护标定对齐矢量 */

    float SpeedPID_Calculate(float target_rpm);   /* 100Hz 速度环，TIM3 回调调用 */
    void Speed_Loop_Tick(void);                   /* 无参包装，注册到 TIM3 节拍 */
    void ElectricityPID_Calculate(void);          /* 20kHz 电流环，ADC 回调调用 */


    #ifdef __cplusplus
   }
#endif

#endif
