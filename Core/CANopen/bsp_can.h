/**
 * @file BSP_CAN.h
 * @brief Board Support Package for CAN communication.
 */

#ifndef BSP_CAN_H
#define BSP_CAN_H

#include "main.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t Id;
    uint8_t Data[8];
    uint8_t Length;
} BSP_CAN_FrameTypeDef;

void BSP_CAN_Init(void);

HAL_StatusTypeDef BSP_CAN_Send(uint32_t id, uint8_t *data, uint8_t len);

bool BSP_CAN_Read(BSP_CAN_FrameTypeDef *frame);

uint32_t BSP_CAN_GetRxDropCount(void);

#ifdef __cplusplus
}
#endif

#endif