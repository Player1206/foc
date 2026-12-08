/**
 * @file canopen_outputs.h
 * @brief CanFestival node startup and polling entry points.
 */

#ifndef CANOPEN_OUTPUTS_H
#define CANOPEN_OUTPUTS_H

#include "FocSlave.h"
#include "FOC_math.h"
#include "Motor.h"
#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

void CANopen_Outputs_Process(void);

#ifdef __cplusplus
}
#endif

#endif
