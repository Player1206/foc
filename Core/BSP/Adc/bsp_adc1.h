/**
  ******************************************************************************
  * @file           : bsp_adc1.h
  * @brief          : Header for bsp_adc1.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * 初始化ADC1 BSP 触发JEOG注入采集电流
  *
  ******************************************************************************
  */

  #ifndef __BSP_ADC1_H
  #define __BSP_ADC1_H

  #include "main.h"
  #include <stdio.h>

    #ifdef __cplusplus
    extern "C" {
    #endif

    #define ADC1_VREF 3.3f /*参考电压*/
    #define ADC1_VBIAS_V 1.65f /*偏置电压*/
    #define ADC1_Rshunt 0.005f /*采样电阻5毫欧*/
    #define ADC1_GAIN 50.0f /*运放增益   k = Rf/R = 50kΩ / 1kΩ = 50*/
    #define ADC1_LSB  (ADC1_VREF / 4095.0f / (ADC1_Rshunt * ADC1_GAIN))
    /*换算系数 3.3 / 4095 / (Rshunt * GAIN)*/
    #define LOG_len 1000

    extern volatile float current_a; // 校准后的电流A值
    extern volatile float current_b; // 校准后的电流B值
    extern volatile float current_c; // 校准后的电流C值

    extern int32_t log_iu[LOG_len];   /* 电流日志缓冲，单位 mA */
    extern int32_t log_iv[LOG_len];
    extern int32_t log_iw[LOG_len];
    extern volatile int32_t log_index_i;

    void BSP_ADC1_Init(void);
    uint8_t BSP_ADC1_ProcessInjected(ADC_HandleTypeDef *hadc);

    #ifdef __cplusplus
   }
#endif

#endif
