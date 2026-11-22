/**
  ******************************************************************************
  * @file           : bsp_tim2.h
  * @brief          : Header for bsp_tim2.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * 20khz节拍定时器，注册回调函数后每 50us 调用一次
  *
  ******************************************************************************
  */

#ifndef __BSP_TIM2_H
#define __BSP_TIM2_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 回调函数的类型约定：无参数、无返回值 */
typedef void (*tim2_tick_cb_t)(void);

/* 注册回调：把函数挂到 TIM2 的 20kHz 节拍上 */
void BSP_TIM2_RegisterCallback(tim2_tick_cb_t cb);

/* 触发一次回调（由 HAL_TIM_PeriodElapsedCallback 调用） */
void BSP_TIM2_InvokeTick(void);

#ifdef __cplusplus
}
#endif

#endif

