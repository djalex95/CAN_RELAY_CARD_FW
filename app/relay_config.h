#pragma once
#include <stdint.h>

/* Normal four-channel operation. Bench sweep uses its own fixed timing. */
#ifndef RELAY_PWM_HZ
#define RELAY_PWM_HZ       20000u
#endif
#ifndef RELAY_PULL_IN_MS
#define RELAY_PULL_IN_MS     200u
#endif
#ifndef RELAY_HOLD_PERCENT
#define RELAY_HOLD_PERCENT    50u
#endif

/* TIM2 on APB1 with the 144 MHz clock from the CubeMX2 configuration. */
#define RELAY_TIMER_HZ 144000000u
#define RELAY_PERIOD_TICKS ((RELAY_TIMER_HZ + RELAY_PWM_HZ / 2u) / RELAY_PWM_HZ)
#define RELAY_HIGH_TICKS ((1ull * RELAY_PERIOD_TICKS * RELAY_HOLD_PERCENT + 50u) / 100u)
#define RELAY_PULL_CYCLES ((uint32_t)((RELAY_TIMER_HZ / 1000ull * RELAY_PULL_IN_MS + \
                                     RELAY_PERIOD_TICKS - 1u) / RELAY_PERIOD_TICKS))

#if RELAY_PWM_HZ < 1 || RELAY_PWM_HZ > 40000
#error "Unsupported TIM2 frequency"
#elif RELAY_PULL_IN_MS < 1 || RELAY_PULL_IN_MS > 60000
#error "Pull-in must be between 1 and 60000 ms"
#elif RELAY_HOLD_PERCENT < 1 || RELAY_HOLD_PERCENT > 100
#error "Hold duty must be between 1 and 100 percent"
#elif RELAY_HOLD_PERCENT != 100 && (RELAY_HIGH_TICKS < 720 || RELAY_PERIOD_TICKS - RELAY_HIGH_TICKS < 720)
#error "Allow at least 5 us per PWM phase for the GPIO interrupt driver"
#endif
