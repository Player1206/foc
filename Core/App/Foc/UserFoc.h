/**
 * @file UserFoc.h
 * @brief Application-level entry points for the FOC project.
 */

#ifndef USER_FOC_H
#define USER_FOC_H

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize PWM, current sampling, encoder, calibration and speed loop. */
void UserFoc_Init(void);

/* Process one application-loop iteration. This function may block briefly. */
void UserFoc_Process(void);

#ifdef __cplusplus
}
#endif

#endif
