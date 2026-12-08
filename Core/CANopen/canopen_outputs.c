#include "canopen_outputs.h"
#include "FOC_math.h"
#include "FocSlave.h"
#include "pdo.h"

static uint32_t last_time = 0;

void CANopen_Outputs_Process(void)
{
    uint32_t now_time = HAL_GetTick();

    ActualSpeed_RPM = Actual_speed;

    ActualIq_mA = foc_iq_meas * 1000.0f;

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
