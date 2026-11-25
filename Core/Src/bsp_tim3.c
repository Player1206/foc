#include "bsp_tim3.h"

static tim3_tick_cb_t s_tick_cb = NULL;   /* 当前注册的回调 */

void BSP_TIM3_RegisterCallback(tim3_tick_cb_t cb)
{
    s_tick_cb = cb;
}

void BSP_TIM3_InvokeTick(void)
{
    if (s_tick_cb != NULL)
    {
        s_tick_cb();
    }
}
