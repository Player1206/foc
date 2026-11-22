/**
  ******************************************************************************
  * @file           : bsp_tim1.h
  * @brief          : Header for bsp_tim1.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * 初始化六路PWM输出
  *
  ******************************************************************************
  */

  #ifndef __BSP_TIM1_H
  #define __BSP_TIM1_H

  #include "main.h"

    #ifdef __cplusplus
    extern "C" {
    #endif

    void BSP_TIM_PWM_Start(TIM_HandleTypeDef *htim);

    #ifdef __cplusplus
   }
#endif

#endif
