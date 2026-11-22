#include "bsp_key.h"

/*
 * 非阻塞按键扫描
 * 原理：每 10ms 读一次电平，连续 2 次相同才确认状态翻转（20ms 去抖），
 *       状态翻转沿产生事件放入队列；主循环随意调用，永不阻塞。
 *
 * 硬件：PC9=Key1, PC8=Key2, PC7=Key3, PC6=Key4，内部上拉，按下为低。
 */

#define KEY_NUM      4
#define KEY_DEBOUNCE 2            /* 连续确认次数，2 次 × 10ms = 20ms */

/* 引脚表：与 CubeMX 标签一一对应 */
static GPIO_TypeDef *const key_port[KEY_NUM] = {
    Key1_GPIO_Port, Key2_GPIO_Port, Key3_GPIO_Port, Key4_GPIO_Port
};
static const uint16_t key_pin[KEY_NUM] = {
    Key1_Pin, Key2_Pin, Key3_Pin, Key4_Pin
};

/* 每个键的状态机 */
typedef struct
{
    uint8_t stable;           /* 0=松开 1=按下（已确认的稳定态） */
    uint8_t last_raw;         /* 上一次扫描的原始电平 */
    uint8_t confirm_cnt;      /* 连续不同电平的计数 */
} Key_State_t;

static Key_State_t key_state[KEY_NUM];
static uint32_t    last_scan_tick = 0;

/* 事件环形队列：按键是人手操作的，4 个深度绰绰有余 */
static volatile Key_Event_t event_queue[8];
static volatile uint8_t     queue_head = 0;   /* 写位置 */
static volatile uint8_t     queue_tail = 0;   /* 读位置 */

static void key_push_event(Key_Event_t ev)
{
    uint8_t next = (uint8_t)((queue_head + 1) % 8);
    if (next != queue_tail)               /* 队列满则丢弃最旧策略：直接丢新事件 */
    {
        event_queue[queue_head] = ev;
        queue_head = next;
    }
}

void BSP_Key_Scan(void)
{
    uint32_t now = HAL_GetTick();
    if (now - last_scan_tick < 10)        /* 10ms 节流，非阻塞直接返回 */
        return;
    last_scan_tick = now;

    for (uint8_t i = 0; i < KEY_NUM; i++)
    {
        /* 按下=低电平，读出后取反成逻辑值：1=按下 */
        uint8_t raw = (HAL_GPIO_ReadPin(key_port[i], key_pin[i]) == GPIO_PIN_RESET) ? 1u : 0u;
        Key_State_t *st = &key_state[i];

        if (raw != st->last_raw)
        {
            /* 电平变化：进入去抖计数，暂不采信 */
            st->last_raw = raw;
            st->confirm_cnt = 0;
        }
        else if (raw != st->stable)
        {
            /* 电平与上次相同但与稳定态不同：累加确认 */
            st->confirm_cnt++;
            if (st->confirm_cnt >= KEY_DEBOUNCE)
            {
                st->stable = raw;
                st->confirm_cnt = 0;
                if (raw == 1u)
                    key_push_event((Key_Event_t)(KEY1_PRESS + i));      /* 按下沿 */
                else
                    key_push_event((Key_Event_t)(KEY1_RELEASE + i));    /* 松开沿 */
            }
        }
        else
        {
            st->confirm_cnt = 0;  /* 与稳定态一致，清计数 */
        }
    }
}

Key_Event_t BSP_Key_GetEvent(void)
{
    Key_Event_t ev = KEY_EVENT_NONE;
    if (queue_tail != queue_head)
    {
        ev = event_queue[queue_tail];
        queue_tail = (uint8_t)((queue_tail + 1) % 8);
    }
    return ev;
}
