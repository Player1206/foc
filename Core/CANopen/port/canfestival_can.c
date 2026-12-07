#include "canfestival_can.h"
#include "canfestival/include/cm4/applicfg.h"
#include "fdcan.h"

static CO_Data *s_node;
static CAN_PORT s_can_port;

/*
 * @brief 检查节点数据和位速率 保存节点数据结构指针，初始化 CAN 硬件接口
 * @param d: CANopen 节点数据结构
 * @param bitrate: CAN 波特率，单位为 bps
 * @return: 初始化结果，1 表示成功，0 表示失败
 */
unsigned char canInit(CO_Data *d, uint32_t bitrate)
{
    if(d == NULL || bitrate != 500000U) // Only support 500kbps for now
    {
        return 0U;
    }

    s_node = d;

    BSP_CAN_Init();
    s_can_port = &hfdcan2;

    return 1U;
}

/*
 * @brief 检查CanFestival节点数据结构指针，转为抽象的CAN端口指针
 * @param node: CanFestival节点数据结构指针
 * @param message: 待发送的CAN消息
 * @return: 初始化结果，1 表示成功，0 表示失败
 */
unsigned char canSend(CAN_PORT notused, Message *message)
{
    (void)notused; // Unused parameter

    if(message == NULL || message->len > 8U)
    {
        return 0U;
    }

    if(BSP_CAN_Send(message->cob_id, message->data, message->len) != HAL_OK)
    {
        return 0U;
    }

    return 1U;
}

void canClose(void)
{
    (void)HAL_FDCAN_Stop(&hfdcan2);
    s_node = NULL;
}


void CanFestival_CAN_Process(void)
{
    BSP_CAN_FrameTypeDef frame;
    Message message;
    uint8_t processed = 0U;

    if (s_node == NULL)
    {
        return;
    }

    /*
     * 每次最多处理 16 帧，避免 CAN 流量大时, 长时间占用主循环。
     */
    while (processed < 16U && BSP_CAN_Read(&frame))
    {
        processed++;

        message.cob_id = (UNS16)frame.Id;
        message.rtr = 0U;
        message.len = frame.Length;

        memcpy(message.data, frame.Data, frame.Length);

        canDispatch(s_node, &message); //协议栈处理
    }
}
