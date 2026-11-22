/**
  ******************************************************************************
  * @file           : PID.h
  * @brief          : Header for PID.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * 初始化PID结构体
  *
  ******************************************************************************
  */

  #ifndef __PID_H
  #define __PID_H

  #include "main.h"
  #include <stdio.h>

    #ifdef __cplusplus
    extern "C" {
    #endif

    typedef struct {
    float Kp;                  // 比例系数
    float Ki;                  // 积分系数
    float Kd;                  // 微分系数
    float Target;            // 目标值
    float error;               // 当前误差
    float last_error;          // 上一次误差
    float integral;            // 积分项
    float derivative;          // 微分项
    float output;              // 输出值
    float integral_limit;      // 积分限幅
    float output_limit;        // 输出限幅
} PID_Init;


    #ifdef __cplusplus
   }
#endif

#endif
