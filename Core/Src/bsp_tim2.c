#include "bsp_tim2.h"

static tim2_tick_cb_t s_tick_cb = NULL;   /* 当前注册的回调 */

void BSP_TIM2_RegisterCallback(tim2_tick_cb_t cb)
{
    s_tick_cb = cb;
}

void BSP_TIM2_InvokeTick(void)
{
    if (s_tick_cb != NULL)
    {
        s_tick_cb();
    }
}
