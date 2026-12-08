#include "Cia402.h"

static Cia402State cia402_state;
static int8_t cia402_mode_display;
static bool cia402_warning;
static bool fault_reset_last;
static bool fault_requested;

//初始化将状态置于未就绪
void Cia402_Init(void)
{
    cia402_state = CIA402_STATE_SWITCH_ON_DISABLED;
    cia402_mode_display = 0;
    cia402_warning = false;
    fault_reset_last = false;
    fault_requested = false;
}

void Cia402_ForceDisabled(void)
{
    /*
     * NMT 离开 Operational 或编码器标定时调用。
     * 真正 Fault 状态不能因为通信状态变化而被清除。
     */
    if ((cia402_state != CIA402_STATE_FAULT) && (cia402_state != CIA402_STATE_FAULT_REACTION_ACTIVE))
    {
        cia402_state = CIA402_STATE_SWITCH_ON_DISABLED;
    }
}

void Cia402_RequestFault(void)
{
    fault_requested = true;
}

void Cia402_Update(uint16_t controlword, int8_t requested_mode)
{
    const bool fault_reset = (controlword & CIA402_CW_FAULT_RESET_MASK) != 0U;

    const bool mode_supported = requested_mode == CIA402_MODE_CSV;

    /*
     * 当前只接受 CSV 模式。
     * 不支持的模式不报 Fault，而是停止使能并设置 Warning。
     */
    if (mode_supported)
    {
        cia402_mode_display = CIA402_MODE_CSV;
        cia402_warning = false;
    }
    else
    {
        cia402_mode_display = 0;
        cia402_warning = true;

        if (cia402_state == CIA402_STATE_OPERATION_ENABLED)
        {
            cia402_state = CIA402_STATE_SWITCHED_ON;
        }
    }

    /* 故障请求先进入 Fault Reaction Active，下一拍进入 Fault。 */
    if (fault_requested && (cia402_state != CIA402_STATE_FAULT) && (cia402_state != CIA402_STATE_FAULT_REACTION_ACTIVE))
    {
        cia402_state = CIA402_STATE_FAULT_REACTION_ACTIVE;
    }

    if (cia402_state == CIA402_STATE_FAULT_REACTION_ACTIVE)
    {
        cia402_state = CIA402_STATE_FAULT;
        fault_requested = false;
        fault_reset_last = fault_reset;
        return;
    }

    if (cia402_state == CIA402_STATE_FAULT)
    {
        /* Fault Reset 必须是 0 -> 1 的上升沿。 */
        if (fault_reset && !fault_reset_last)
        {
            cia402_state = CIA402_STATE_SWITCH_ON_DISABLED;
            cia402_warning = false;
        }

        fault_reset_last = fault_reset;
        return;
    }

    switch (cia402_state)
    {
        case CIA402_STATE_SWITCH_ON_DISABLED:
            if ((controlword & CIA402_CW_SHUTDOWN_MASK) ==
                CIA402_CW_SHUTDOWN)
            {
                cia402_state = CIA402_STATE_READY_TO_SWITCH_ON;
            }
            break;

        case CIA402_STATE_READY_TO_SWITCH_ON:
            if (((controlword & CIA402_CW_QUICK_STOP_MASK) ==
                 CIA402_CW_QUICK_STOP) ||
                ((controlword & CIA402_CW_DISABLE_VOLTAGE_MASK) ==
                 CIA402_CW_DISABLE_VOLTAGE))
            {
                cia402_state = CIA402_STATE_SWITCH_ON_DISABLED;
            }
            else if (((controlword & CIA402_CW_SWITCH_ON_MASK) ==
                      CIA402_CW_SWITCH_ON) ||
                     ((controlword & CIA402_CW_ENABLE_OPERATION_MASK) ==
                      CIA402_CW_ENABLE_OPERATION))
            {
                cia402_state = CIA402_STATE_SWITCHED_ON;
            }
            break;

        case CIA402_STATE_SWITCHED_ON:
            if ((controlword & CIA402_CW_SHUTDOWN_MASK) ==
                CIA402_CW_SHUTDOWN)
            {
                cia402_state = CIA402_STATE_READY_TO_SWITCH_ON;
            }
            else if (((controlword & CIA402_CW_QUICK_STOP_MASK) ==
                      CIA402_CW_QUICK_STOP) ||
                     ((controlword & CIA402_CW_DISABLE_VOLTAGE_MASK) ==
                      CIA402_CW_DISABLE_VOLTAGE))
            {
                cia402_state = CIA402_STATE_SWITCH_ON_DISABLED;
            }
            else if (((controlword & CIA402_CW_ENABLE_OPERATION_MASK) ==
                      CIA402_CW_ENABLE_OPERATION) &&
                     mode_supported)
            {
                cia402_state = CIA402_STATE_OPERATION_ENABLED;
            }
            break;

        case CIA402_STATE_OPERATION_ENABLED:
            if ((controlword & CIA402_CW_QUICK_STOP_MASK) ==
                CIA402_CW_QUICK_STOP)
            {
                cia402_state = CIA402_STATE_QUICK_STOP_ACTIVE;
            }
            else if ((controlword & CIA402_CW_SHUTDOWN_MASK) ==
                     CIA402_CW_SHUTDOWN)
            {
                cia402_state = CIA402_STATE_READY_TO_SWITCH_ON;
            }
            else if ((controlword & CIA402_CW_DISABLE_VOLTAGE_MASK) ==
                     CIA402_CW_DISABLE_VOLTAGE)
            {
                cia402_state = CIA402_STATE_SWITCH_ON_DISABLED;
            }
            else if ((controlword & CIA402_CW_DISABLE_OPERATION_MASK) ==
                     CIA402_CW_DISABLE_OPERATION)
            {
                cia402_state = CIA402_STATE_SWITCHED_ON;
            }
            break;

        case CIA402_STATE_QUICK_STOP_ACTIVE:
            /* 第一阶段快速停机立即把目标速度设为零。 */
            if ((controlword & CIA402_CW_DISABLE_VOLTAGE_MASK) ==
                CIA402_CW_DISABLE_VOLTAGE)
            {
                cia402_state = CIA402_STATE_SWITCH_ON_DISABLED;
            }
            break;

        default:
            cia402_state = CIA402_STATE_SWITCH_ON_DISABLED;
            break;
    }

    fault_reset_last = fault_reset;
}

uint16_t Cia402_GetStatusword(void)
{
    uint16_t statusword = CIA402_SW_REMOTE;

    if (cia402_warning)
    {
        statusword |= CIA402_SW_WARNING;
    }

    switch (cia402_state)
    {
        case CIA402_STATE_NOT_READY_TO_SWITCH_ON:
            /* State bits: xxxx xxxx x0xx 0000 */
            break;

        case CIA402_STATE_SWITCH_ON_DISABLED:
            /* State bits: xxxx xxxx x1xx 0000 */
            statusword |= 0x0040U;
            break;

        case CIA402_STATE_READY_TO_SWITCH_ON:
            /* State bits: xxxx xxxx x01x 0001 */
            statusword |= 0x0021U;
            break;

        case CIA402_STATE_SWITCHED_ON:
            /* State bits: xxxx xxxx x01x 0011 */
            statusword |= CIA402_SW_VOLTAGE_ENABLED;
            statusword |= 0x0023U;
            break;

        case CIA402_STATE_OPERATION_ENABLED:
            /* State bits: xxxx xxxx x01x 0111 */
            statusword |= CIA402_SW_VOLTAGE_ENABLED;
            statusword |= 0x0027U;
            break;

        case CIA402_STATE_QUICK_STOP_ACTIVE:
            statusword |= CIA402_SW_VOLTAGE_ENABLED;
            statusword |= 0x0007U;
            break;

        case CIA402_STATE_FAULT_REACTION_ACTIVE:
            statusword |= 0x000FU;
            break;

        case CIA402_STATE_FAULT:
            statusword |= 0x0008U;
            break;

        default:
            break;
    }

    return statusword;
}

Cia402State Cia402_GetState(void)
{
    return cia402_state;
}

int8_t Cia402_GetModeDisplay(void)
{
    return cia402_mode_display;
}

bool Cia402_IsOperationEnabled(void)
{
    return cia402_state == CIA402_STATE_OPERATION_ENABLED;
}