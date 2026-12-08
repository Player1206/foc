#include "canopen_outputs.h"
#include "Cia402.h"
#include "FOC_math.h"
#include "FocSlave.h"
#include "pdo.h"

#include <math.h>

static uint32_t last_time = 0;

void CANopen_Outputs_Process(void)
{
    uint32_t now_time = HAL_GetTick();

    ActualSpeed_RPM = Actual_speed;
    ActualIq_mA = foc_iq_meas * 1000.0f;

    Velocity_actual_value = (INTEGER32)Actual_speed;
    Current_actual_value = (INTEGER16)(foc_iq_meas * 1000.0f);

    Statusword = Cia402_GetStatusword();
    Modes_of_operation_display = Cia402_GetModeDisplay();

    if (Cia402_IsOperationEnabled() &&
        (fabsf(Actual_speed - Target_speed) < 5.0f))
    {
        Statusword |= CIA402_SW_TARGET_REACHED;
    }

    if(getState(&FocSlave_Data) != Operational)
    {
        return;
    }

    if((uint32_t)(now_time - last_time) >= 20U)
    {
        last_time = now_time;
        //立即检查并发送当前允许事件触发的 TPDO
        (void)sendPDOevent(&FocSlave_Data);
    }
    
    
}
