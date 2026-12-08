/**
 * @file FocEncoder.h
 * @brief Application-level encoder calibration, electrical angle and speed.
 */

#ifndef FOC_ENCODER_H
#define FOC_ENCODER_H

#ifdef __cplusplus
extern "C" {
#endif

/* 100 Hz speed-loop sample window. */
#define SPEED_MEAS_WINDOW_MS    (1U)

/* Optional first-order speed filter. 1.0 disables it. */
#define FILTER_COEFF            0.15f

/* Initial direction; overwritten by Encoder_CalibDirection(). */
#define SPEED_DIRECTION         (1.0f)

extern float elec_zero_offset;
extern float enc_direction;

void Encoder_CalibOffset(void);
void Encoder_CalibDirection(void);
float Encoder_GetElecAngle(void);
float motor_rad(void);

#ifdef __cplusplus
}
#endif

#endif
