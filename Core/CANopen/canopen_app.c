/**
 * @file canopen_app.c
 * @brief Bring up the generated FocSlave CanFestival node.
 */

#include "canopen_app.h"

#include "canfestival.h"
#include "canfestival_can.h"
#include "canfestival_timer.h"
#include "FocSlave.h"

#include "main.h"

#define CANOPEN_NODE_ID      1U
#define CANOPEN_BITRATE      500000U

void CANopen_App_Init(void)
{
    CanFestivalTimer_Init();

    if (canInit(&FocSlave_Data, CANOPEN_BITRATE) == 0U)
    {
        Error_Handler();
    }

    setNodeId(&FocSlave_Data, CANOPEN_NODE_ID);
    (void)setState(&FocSlave_Data, Initialisation);
}

void CANopen_App_Process(void)
{
    CanFestivalTimer_Process();
    CanFestival_CAN_Process();
}
