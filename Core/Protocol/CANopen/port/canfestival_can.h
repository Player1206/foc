/**
 * @file canfestival_can.h
 * @brief STM32 FDCAN transport for CanFestival.
 */

#ifndef CANFESTIVAL_CAN_H
#define CANFESTIVAL_CAN_H

#include <stdint.h>
#include "canfestival.h"
#include "bsp_can.h"

#ifdef __cplusplus
extern "C" {
#endif


/* 由主循环调用。 */
void CanFestival_CAN_Process(void);

#ifdef __cplusplus
}
#endif

#endif