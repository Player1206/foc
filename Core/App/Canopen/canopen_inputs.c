#include "canopen_inputs.h"
#include "Cia402.h"

#define CANOPEN_MIN_SPEED_RPM   (-3000.0f)
#define CANOPEN_MAX_SPEED_RPM   3000.0f

static float CANopen_ClampFloat(float value, float min, float max)
{
    if (value < min)
    {
        return min;
    }
    if (value > max)
    {
        return max;
    }
    return value;
}

static void CANopen_StopDrive(void)
{
    motor_state = 0U;
    Target_speed = 0.0f;
    foc_IF_iq = 0.0f;
}

static void CANopen_UpdateCia402Objects(void)
{
    Statusword = Cia402_GetStatusword();
    Modes_of_operation_display = Cia402_GetModeDisplay();
}

void CANopen_Inputs_Process(void)
{
    float speed_setpoint;

    /* NMT only enables communication. CiA402 separately enables the drive. */
    if (getState(&FocSlave_Data) != Operational)
    {
        Cia402_ForceDisabled();
        CANopen_UpdateCia402Objects();
        CANopen_StopDrive();
        return;
    }

    Cia402_Update(Controlword, Modes_of_operation);

    /* Calibration takes priority and requires a new CiA402 enable sequence. */
    if (foc_calibrating)
    {
        Cia402_ForceDisabled();
        CANopen_UpdateCia402Objects();
        CANopen_StopDrive();
        return;
    }

    CANopen_UpdateCia402Objects();

    if (!Cia402_IsOperationEnabled())
    {
        CANopen_StopDrive();
        return;
    }

    /* Ctrl bit8 Halt keeps the drive enabled while forcing zero speed. */
    if ((Controlword & 0x0100U) != 0U)
    {
        motor_state = 1U;
        Target_speed = 0.0f;
        foc_IF_iq = 0.0f;
        return;
    }

    speed_setpoint = CANopen_ClampFloat(
        (float)Target_velocity,
        CANOPEN_MIN_SPEED_RPM,
        CANOPEN_MAX_SPEED_RPM);

    motor_state = 1U;
    Target_speed = speed_setpoint;
    foc_IF_iq = 0.0f;
}
