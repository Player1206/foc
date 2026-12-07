#include "can_test.h"

void CAN_Test_Init(void)
{
    uint8_t data[8] = {
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88
    };

    if (BSP_CAN_Send(0x123, data, 8) != HAL_OK)
    {
        Error_Handler();
    }
}

void CAN_Test_Process(void)
{
    static uint16_t count = 0;
    count++;
    if (count >= 10000)
    {
        count = 0;
        CAN_Test_Init();
    }
}