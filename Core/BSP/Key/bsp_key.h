/**
  ******************************************************************************
  * @file           : bsp_key.h
  * @brief          : 非阻塞按键扫描驱动（4键，低电平有效，10ms 去抖）
  * @attention
  *
  * 使用方法：
  *   1. 主循环里周期调用 BSP_Key_Scan()（内部按 10ms 节流，可随便调用）
  *   2. 需要响应按键的地方轮询 BSP_Key_GetEvent() 弹出事件
  *
  ******************************************************************************
  */

#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "main.h"

/* 按键事件：按下沿 / 松开沿 */
typedef enum
{
    KEY_EVENT_NONE = 0,
    KEY1_PRESS, KEY2_PRESS, KEY3_PRESS, KEY4_PRESS,
    KEY1_RELEASE, KEY2_RELEASE, KEY3_RELEASE, KEY4_RELEASE,
} Key_Event_t;

/* 非阻塞扫描：主循环每次迭代调用，内部按 10ms 节流 */
void BSP_Key_Scan(void);

/* 弹出一个按键事件，无事件时返回 KEY_EVENT_NONE */
Key_Event_t BSP_Key_GetEvent(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_KEY_H */
