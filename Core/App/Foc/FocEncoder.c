#include "FocEncoder.h"

#include "FOC_math.h"
#include "Motor.h"
#include "bsp_spi1.h"

#include <math.h>
#include <stdio.h>

extern TIM_HandleTypeDef htim1;

float elec_zero_offset = 0.0f;
float enc_direction = SPEED_DIRECTION;

/* RPM conversion: 60 x 10^6 / 16384, with period_sum measured in us. */
#define MT6701_PULSE_TO_RPM (60.0e6f / (float)MT6701_COUNTER_MAX)

static void Encoder_ApplyVoltageTheta(float theta_e, float vq)
{
    float s = sinf(theta_e);
    float c = cosf(theta_e);
    float duty_u;
    float duty_v;
    float duty_w;

    SVPWM_calc(-vq * s, vq * c, &duty_u, &duty_v, &duty_w);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint16_t)(duty_u * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint16_t)(duty_v * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint16_t)(duty_w * MOTOR_PWM_ARR));
}

void Encoder_CalibOffset(void)
{
    float sin_sum = 0.0f;
    float cos_sum = 0.0f;
    float duty_u;
    float duty_v;
    float duty_w;

    /* Calibration owns the output stage and suspends the 20 kHz current loop. */
    motor_state = 0;
    foc_calibrating = 1;

    /* Pull the rotor to electrical angle zero. */
    SVPWM_calc(0.55f, 0.0f, &duty_u, &duty_v, &duty_w);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint16_t)(duty_u * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint16_t)(duty_v * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint16_t)(duty_w * MOTOR_PWM_ARR));

    HAL_Delay(1500);

    for (int i = 0; i < 100; i++)
    {
        float angle = MT6701_GetAngle();
        sin_sum += sinf(angle);
        cos_sum += cosf(angle);
        HAL_Delay(2);
    }

    /* Circular mean avoids the wrap-around error of an arithmetic average. */
    elec_zero_offset = atan2f(sin_sum, cos_sum);
    if (elec_zero_offset < 0.0f)
    {
        elec_zero_offset += TWO_PI;
    }

    SVPWM_calc(0.0f, 0.0f, &duty_u, &duty_v, &duty_w);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint16_t)(duty_u * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint16_t)(duty_v * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint16_t)(duty_w * MOTOR_PWM_ARR));

    foc_calibrating = 0;
    printf("elec_zero_offset: %f\r\n", elec_zero_offset);
}

float Encoder_GetElecAngle(void)
{
    float theta_e = (MT6701_GetAngle() - elec_zero_offset)
                    * MOTOR_POLE_PAIRS * enc_direction;

    theta_e = fmodf(theta_e, TWO_PI);
    if (theta_e < 0.0f)
    {
        theta_e += TWO_PI;
    }

    return theta_e;
}

static float Encoder_CalcSpeedRaw(void)
{
    int32_t pulse;
    int32_t period;

    MT6701_GetSpeedSum(&pulse, &period);
    MT6701_ClearSpeedSum();

    if (period <= 0)
    {
        return 0.0f;
    }

    return ((float)pulse * MT6701_PULSE_TO_RPM) / (float)period;
}

float motor_rad(void)
{
    static float rpm_out = 0.0f;
    static uint16_t win_cnt = 0;

    win_cnt++;
    if (win_cnt >= SPEED_MEAS_WINDOW_MS)
    {
        float rpm_new;

        win_cnt = 0;
        rpm_new = Encoder_CalcSpeedRaw() * enc_direction;
        rpm_out = rpm_out * (1.0f - FILTER_COEFF) + rpm_new * FILTER_COEFF;
    }

    return rpm_out;
}

void Encoder_CalibDirection(void)
{
    const int steps = 1000;
    const float vq_calib = 0.35f;
    int32_t first_pulse = 0;
    int32_t second_pulse = 0;
    int32_t period = 0;
    float vq = 0.0f;

    foc_calibrating = 1;
    MT6701_ClearSpeedSum();

    for (int i = 1; i <= steps; i++)
    {
        if (vq < vq_calib)
        {
            vq += 0.0005f;
        }
        Encoder_ApplyVoltageTheta((float)i / (float)steps * TWO_PI, vq);
        HAL_Delay(1);
    }
    MT6701_GetSpeedSum(&first_pulse, &period);

    for (int i = steps; i >= 0; i--)
    {
        Encoder_ApplyVoltageTheta((float)i / (float)steps * TWO_PI, vq);
        HAL_Delay(1);
    }
    MT6701_GetSpeedSum(&second_pulse, &period);

    if (first_pulse == second_pulse)
    {
        printf("[DIR] calib FAIL: rotor did not move (first=%ld second=%ld), keep dir=%.0f\r\n",
               (long)first_pulse, (long)second_pulse, enc_direction);
    }
    else if (first_pulse < second_pulse)
    {
        enc_direction = -1.0f;
        printf("[DIR] encoder direction == CCW (first=%ld, second=%ld) -> dir=-1\r\n",
               (long)first_pulse, (long)second_pulse);
    }
    else
    {
        enc_direction = 1.0f;
        printf("[DIR] encoder direction == CW (first=%ld, second=%ld) -> dir=+1\r\n",
               (long)first_pulse, (long)second_pulse);
    }

    Encoder_ApplyVoltageTheta(0.0f, 0.0f);
    foc_calibrating = 0;
}
