#include "bsp_can.h"
#include "fdcan.h"
#include "stm32g4xx_hal_def.h"
#include "stm32g4xx_hal_fdcan.h"

void BSP_CAN_Init(void)
{
    FDCAN_FilterTypeDef can_filter = {0};

    can_filter.IdType       = FDCAN_STANDARD_ID; /* 标准帧 */
    can_filter.FilterIndex  = 0;
    can_filter.FilterType   = FDCAN_FILTER_MASK;
    can_filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    can_filter.FilterID1    = 0x000;
    can_filter.FilterID2    = 0x000;  /* Mask=0：接收所有标准帧 */

    if (HAL_FDCAN_ConfigGlobalFilter(
            &hfdcan2,
            FDCAN_ACCEPT_IN_RX_FIFO0,
            FDCAN_ACCEPT_IN_RX_FIFO0,
            FDCAN_REJECT_REMOTE,
            FDCAN_REJECT_REMOTE) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_FDCAN_ConfigFilter(&hfdcan2, &can_filter) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_FDCAN_Start(&hfdcan2) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_FDCAN_ActivateNotification(
            &hfdcan2,
            FDCAN_IT_RX_FIFO0_NEW_MESSAGE,
            0) != HAL_OK)
    {
        Error_Handler();
    }
}

HAL_StatusTypeDef BSP_CAN_Send(uint32_t id, uint8_t *data, uint8_t len)
{
    FDCAN_TxHeaderTypeDef tx_header;

	if(id > 0x7FFU || len > 8U || (len > 8U && data == NULL))
	{
		return HAL_ERROR;
	}

    tx_header.Identifier = id;
    tx_header.IdType = FDCAN_STANDARD_ID; // 标准帧
    tx_header.TxFrameType = FDCAN_DATA_FRAME; // 数据帧
    tx_header.DataLength = len; // 数据长度 经典CAN帧最大为8字节
    tx_header.ErrorStateIndicator = FDCAN_ESI_ACTIVE; 
    tx_header.BitRateSwitch = FDCAN_BRS_OFF; // 关闭位速率切换
    tx_header.FDFormat = FDCAN_CLASSIC_CAN; // 经典CAN帧
    tx_header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;  // 不使用TX事件FIFO 
    tx_header.MessageMarker = 0; // 消息标记

    return HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan2, &tx_header, data);
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    FDCAN_RxHeaderTypeDef rx_header;
    uint8_t rx_data[8];
    uint8_t rx_length;

    if (hfdcan != &hfdcan2)
    {
        return;
    }

    if ((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0U)
    {
        return;
    }

    /* 一次可能收到多帧，读到 FIFO 为空 */
    while (HAL_FDCAN_GetRxFifoFillLevel(
               hfdcan, FDCAN_RX_FIFO0) > 0U)
    {
        if (HAL_FDCAN_GetRxMessage(
                hfdcan,
                FDCAN_RX_FIFO0,
                &rx_header,
                rx_data) != HAL_OK)
        {
            break;
        }

        /* 经典 CAN，DataLength 最大为 8 */
        //rx_length = (uint8_t)(rx_header.DataLength >> 16); //0x00080000 -> 0x00000008
        rx_length = (uint8_t)rx_header.DataLength;
        if (rx_length > 8U)
        {
            rx_length = 8U;
        }

        CAN_Application_OnReceive(rx_header.Identifier, rx_data, rx_length);
    }
}

void CAN_Application_OnReceive(uint32_t id, uint8_t *data, uint8_t len)
{
    /* 用户应用层处理接收到的 CAN 数据 */
    printf("Received CAN message: ID=0x%03lX, Length=%u, Data=", (unsigned long)id, (unsigned int)len);
    for (uint8_t i = 0; i < len; i++)
    {
    printf("%02X ", (unsigned int)data[i]);
    }

    printf("\r\n");

    uint8_t Reply_data[8] = {
        0x11, 0x33, 0x22, 0x55, 0x44, 0x66, 0x77, 0x88
    };

    if (BSP_CAN_Send(0x213, Reply_data, 8) != HAL_OK)
    {
        Error_Handler();
    }
    printf("\r\n");
}