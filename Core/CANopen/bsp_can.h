/**
 * @file UserFoc.h
 * @brief Application-level entry points for the FOC project.
 */

#ifndef BSP_CAN_H
#define BSP_CAN_H

#include "main.h"
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

HAL_StatusTypeDef BSP_CAN_Send(uint32_t id, uint8_t *data, uint8_t len);

void BSP_CAN_Init(void);

void CAN_Application_OnReceive(uint32_t id, uint8_t *data, uint8_t len);

#ifdef __cplusplus
}
#endif

#endif