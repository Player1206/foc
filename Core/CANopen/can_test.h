/**
 * @file UserFoc.h
 * @brief Application-level entry points for the FOC project.
 */

#ifndef CAN_TEST_H
#define CAN_TEST_H

#include "main.h"
#include "bsp_can.h"
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize PWM, current sampling, encoder, calibration and speed loop. */
void CAN_Test_Init(void);

void CAN_Test_Process(void);

#ifdef __cplusplus
}
#endif

#endif
