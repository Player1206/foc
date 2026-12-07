/**
 * @file canopen_app.h
 * @brief CanFestival node startup and polling entry points.
 */

#ifndef CANOPEN_APP_H
#define CANOPEN_APP_H

#ifdef __cplusplus
extern "C" {
#endif

void CANopen_App_Init(void);
void CANopen_App_Process(void);

#ifdef __cplusplus
}
#endif

#endif
