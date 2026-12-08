#include "canopen_inputs.h"

#define CANOPEN_MIN_SPEED_RPM 0.0f
#define CANOPEN_MAX_SPEED_RPM 3000.0f
#define CANOPEN_MIN_CURRENT_MA 0.0f
#define CANOPEN_MAX_CURRENT_MA 1000.0f

// 限制浮点数的范围
static float CANopen_ClampFloat(float value, float min, float max)
{
    if (value < min)
    {
        return min;
    }
    else if (value > max)
    {
        return max;
    }
    else
    {
        return value;
    }
}

void CANopen_Inputs_Process(void)
{
    float target_speed_rpm;
    float target_current_ma;
    float target_current_a;

    /* Only Operational nodes may enable the drive. */
    if(getState(&FocSlave_Data) != Operational)
    {
        motor_state = 0U;
        Target_speed = 0.0f;
        foc_IF_iq = 0.0f;
        return;
    }

    /* Never enable the power stage while encoder calibration is active. */
    if (foc_calibrating)
    {
        motor_state = 0U;
        return;
    }

    if (Motor_Enable == 0U)
    {
        motor_state = 0U;
        Target_speed = 0.0f;
        foc_IF_iq = 0.0f;
        return;
    }

    motor_state = 1U;

    target_speed_rpm = TargetSpeed_RPM;
    target_speed_rpm = CANopen_ClampFloat(
        target_speed_rpm,
        CANOPEN_MIN_SPEED_RPM,
        CANOPEN_MAX_SPEED_RPM);
    Target_speed = target_speed_rpm;

    target_current_ma = TargetIq_mA;
    target_current_ma = CANopen_ClampFloat(
        target_current_ma,
        CANOPEN_MIN_CURRENT_MA,
        CANOPEN_MAX_CURRENT_MA);

    /* FOC current-loop interface uses A; CANopen interface uses mA. */
    target_current_a = target_current_ma / 1000.0f;
    foc_IF_iq = target_current_a;
}
