#include "UserFoc.h"

#include "main.h"
#include "Motor.h"
#include "FOC_math.h"
#include "FocEncoder.h"
#include "Cia402.h"
#include "bsp_adc1.h"
#include "bsp_key.h"
#include "bsp_spi1.h"
#include "bsp_tim1.h"
#include "bsp_tim3.h"

#include <stdio.h>

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim3;

void UserFoc_Init(void)
{
    /* Start the three complementary PWM channels and the ADC trigger channel. */
    BSP_TIM_PWM_Start(&htim1);

    /* Start injected current sampling before calibrating current offsets. */
    BSP_ADC1_Init();
    MT6701_Init();

    /* Allow the ADC offset calibration to collect its samples. */
    HAL_Delay(100);

    BSP_TIM3_RegisterCallback(Speed_Loop_Tick);
    HAL_TIM_Base_Start_IT(&htim3);

    Encoder_CalibOffset();
    Encoder_CalibDirection();
    (void)Encoder_GetElecAngle();

    Cia402_Init();
}

/*
 * The ADC interrupt starts the FOC pipeline in application space:
 * sample/convert currents -> current loop -> trigger the next encoder read.
 */
void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (!BSP_ADC1_ProcessInjected(hadc))
    {
        return;
    }

    if (!foc_calibrating)
    {
        ElectricityPID_Calculate();
    }

    MT6701_TriggerRead();
}

void UserFoc_Process(void)
{
    Key_Event_t key_ev = BSP_Key_GetEvent();

    switch (key_ev)
    {
        case KEY1_PRESS:                  /* K1: current/speed loop enable */
            motor_state = !motor_state;
            break;

        case KEY2_PRESS:                  /* K2: recalibrate zero and direction */
            printf("[IQ] recalibration start\r\n");
            Encoder_CalibOffset();
            Encoder_CalibDirection();
            printf("[IQ] recalibration done, dir=%.0f offset=%.3f\r\n",
                   enc_direction, elec_zero_offset);
            break;

        case KEY3_PRESS:                  /* K3: legacy Iq +0.1 A, speed +50 RPM */
            foc_IF_iq += 0.1f;
            Target_speed += 50.0f;
            if (Target_speed > 1000.0f)
            {
                Target_speed = 1000.0f;
            }
            if (foc_IF_iq > 0.8f)
            {
                foc_IF_iq = 0.80f;
            }
            printf("[IQ] target=%.3f\r\n", foc_IF_iq);
            break;

        case KEY4_PRESS:                  /* K4: legacy Iq -0.1 A, speed -50 RPM */
            foc_IF_iq -= 0.1f;
            Target_speed -= 50.0f;
            if (Target_speed < -1000.0f)
            {
                Target_speed = -1000.0f;
            }
            if (foc_IF_iq < -0.80f)
            {
                foc_IF_iq = -0.80f;
            }
            printf("[IQ] target=%.3f\r\n", foc_IF_iq);
            break;

        default:
            break;
    }

    if (log_index >= LOG_len)
    {
        log_index = 0;
    }

    if (log_index_i >= LOG_len)
    {
        log_index_i = 0;
    }

    /* printf("%.3f, %.3f, %.3f, %.3f, %.3f\r\n",
           Target_speed,
           Actual_speed,
           foc_iq_ref,
           foc_iq_meas,
           SpeedPID.integral); */

}
