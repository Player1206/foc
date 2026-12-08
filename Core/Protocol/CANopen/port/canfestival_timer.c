#include "canfestival_timer.h"

#include "main.h"
#include "timer.h"

#include <stdbool.h>
#include <stdint.h>

static uint32_t s_timer_origin_ms;
static uint32_t s_timer_deadline_ms;
static bool s_timer_active;

/*
 * CanFestival expects getElapsedTime() to measure from the latest virtual
 * timer event, not from the latest call to getElapsedTime().
 */
void initTimer(void)
{
    s_timer_origin_ms = HAL_GetTick();
    s_timer_deadline_ms = s_timer_origin_ms;
    s_timer_active = false;
}

void clearTimer(void)
{
    s_timer_active = false;
}

void setTimer(TIMEVAL value)
{
    uint32_t now = HAL_GetTick();

    if (value == TIMEVAL_MAX)
    {
        s_timer_active = false;
        return;
    }

    s_timer_deadline_ms = now + (uint32_t)value;
    s_timer_active = true;
}

TIMEVAL getElapsedTime(void)
{
    uint32_t now = HAL_GetTick();

    return (TIMEVAL)(now - s_timer_origin_ms);
}

void CanFestivalTimer_Init(void)
{
    initTimer();
}

bool CanFestivalTimer_IsDue(void)
{
    uint32_t now;

    if (!s_timer_active)
    {
        return false;
    }

    now = HAL_GetTick();
    return (int32_t)(now - s_timer_deadline_ms) >= 0;
}

void CanFestivalTimer_Process(void)
{
    if (!CanFestivalTimer_IsDue())
    {
        return;
    }

    /*
     * The hardware timer ports reset their elapsed-time origin in the timer
     * interrupt before calling TimeDispatch(). Reproduce that behaviour here.
     */
    s_timer_origin_ms = s_timer_deadline_ms;
    s_timer_active = false;

    TimeDispatch();
}
