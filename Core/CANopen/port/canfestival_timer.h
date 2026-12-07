/**
 * @file canfestival_timer.h
 * @brief Polled 1 ms timer adapter for CanFestival.
 */

#ifndef CANFESTIVAL_TIMER_H
#define CANFESTIVAL_TIMER_H

#include <stdbool.h>
#include "timer.h"

#ifdef __cplusplus
extern "C" {
#endif

void CanFestivalTimer_Init(void);
bool CanFestivalTimer_IsDue(void);
void CanFestivalTimer_Process(void);

#ifdef __cplusplus
}
#endif

#endif
