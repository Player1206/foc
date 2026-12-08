/**
 * @file canopen_inputs.h
 * @brief CanFestival node startup and polling entry points.
 */

#ifndef CANOPEN_INPUTS_H
#define CANOPEN_INPUTS_H

#include "FocSlave.h"
#include "FOC_math.h"
#include "Motor.h"

#ifdef __cplusplus
extern "C" {
#endif

void CANopen_Inputs_Process(void);

#ifdef __cplusplus
}
#endif

#endif
