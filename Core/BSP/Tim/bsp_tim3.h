/**
  ******************************************************************************
  * @file           : bsp_tim3.h
  * @brief          : Header for bsp_tim3.c file.
  ******************************************************************************
  * @attention
  *
  * 1kHz 节拍定时器（速度环），注册回调函数后每 1ms 调用一次
  *
  ******************************************************************************
  */

#ifndef __BSP_TIM3_H
#define __BSP_TIM3_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 回调函数的类型约定：无参数、无返回值 */
typedef void (*tim3_tick_cb_t)(void);

/* 注册回调：把函数挂到 TIM3 的 1kHz 节拍上 */
void BSP_TIM3_RegisterCallback(tim3_tick_cb_t cb);

/* 触发一次回调（由 HAL_TIM_PeriodElapsedCallback 调用） */
void BSP_TIM3_InvokeTick(void);

#ifdef __cplusplus
}
#endif

#endif
