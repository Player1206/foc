/**
 * @file canopen_app.c
 * @brief Bring up the generated FocSlave CanFestival node.
 */

#include "canopen_app.h"

#include "canfestival.h"
#include "canfestival_can.h"
#include "canfestival_timer.h"
#include "FocSlave.h"
#include "canopen_inputs.h"
#include "canopen_outputs.h"

#include "main.h"

#define CANOPEN_NODE_ID      1U
#define CANOPEN_BITRATE      500000U
#define CANOPEN_SUPPORTED_DRIVE_MODES  (1UL << 8)

void CANopen_App_Init(void)
{
    CanFestivalTimer_Init(); // 初始化定时器，定时器中断回调函数中调用 CanFestivalTimer_Tick()。

    if (canInit(&FocSlave_Data, CANOPEN_BITRATE) == 0U)   //初始化CANopen
    {
        Error_Handler();
    }

    setNodeId(&FocSlave_Data, CANOPEN_NODE_ID);
    Supported_drive_modes = CANOPEN_SUPPORTED_DRIVE_MODES;

    /*
    初始化通信状态
    清除已有通信服务 
    自动进入 Pre-operational 状态 
    发送Boot up状态机消息
    */
    (void)setState(&FocSlave_Data, Initialisation);
}

void CANopen_App_Process(void)      // 处理CANopen消息
{
    CanFestivalTimer_Process();
    CanFestival_CAN_Process();

    CANopen_Inputs_Process();
    CANopen_Outputs_Process();
}
