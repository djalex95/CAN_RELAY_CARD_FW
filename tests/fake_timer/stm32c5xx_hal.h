#pragma once
#include <stdint.h>
typedef struct { uint32_t CR1, DIER, PSC, ARR, CCR1, SR, EGR, CNT; } Timer;
typedef struct { uint32_t BSRR; } Pins;
typedef struct { uint32_t APB1LENR; } Clock;
extern Timer timer;
extern Pins pins;
extern Clock clocks;
extern unsigned masked;
static inline Timer *tim2(void)
{
    if (timer.EGR) { timer.SR |= 1; timer.EGR = 0; }
    return &timer;
}
#define TIM2 tim2()
#define GPIOB (&pins)
#define RCC (&clocks)
#define TIM_SR_UIF 1u
#define TIM_SR_CC1IF 2u
#define TIM_DIER_UIE 1u
#define TIM_DIER_CC1IE 2u
#define TIM_CR1_CEN 1u
#define TIM_EGR_UG 1u
#define RCC_APB1LENR_TIM2EN 1u
#define NVIC_ClearPendingIRQ(x) ((void)0)
extern unsigned priority, irq_enabled;
#define NVIC_SetPriority(x,y) (priority=(y))
#define NVIC_EnableIRQ(x) (irq_enabled=1)
#define NVIC_GetPriority(x) priority
#define NVIC_GetEnableIRQ(x) irq_enabled
#define __get_PRIMASK() masked
#define __disable_irq() (masked=1)
#define __set_PRIMASK(x) (masked=(x))
