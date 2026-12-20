#include "coil_drive.h"
#include "relay_config.h"
#include "stm32c5xx_hal.h"

#define OUTPUTS (0xFu << 12)

/* PB12..15 share one PWM phase. Only the timer ISR and the short critical
 * sections below touch the masks. No EEPROM or CAN calls from the ISR. */
static volatile uint32_t enabled, holding, remaining[4];

bool coil_drive_init(void)
{
    GPIOB->BSRR = OUTPUTS << 16;
    RCC->APB1LENR |= RCC_APB1LENR_TIM2EN;
    (void)RCC->APB1LENR;
    TIM2->CR1 = 0;
    TIM2->DIER = 0;
    TIM2->PSC = 0;
    TIM2->ARR = RELAY_PERIOD_TICKS - 1u;
    TIM2->CCR1 = RELAY_HIGH_TICKS;
    TIM2->SR = 0;
    TIM2->EGR = TIM_EGR_UG;
    unsigned limit = 10000;
    while (!(TIM2->SR & TIM_SR_UIF)) if (!--limit) return false;
    TIM2->SR = 0;
    (void)TIM2->SR;
    NVIC_ClearPendingIRQ(TIM2_IRQn);
    NVIC_SetPriority(TIM2_IRQn, 1);
    NVIC_EnableIRQ(TIM2_IRQn);
    return true;
}

static void idle(void)
{
    TIM2->CR1 = 0;
    TIM2->DIER = 0;
    TIM2->SR = 0;
    NVIC_ClearPendingIRQ(TIM2_IRQn);
}

void coil_drive_stop(void)
{
    uint32_t saved = __get_PRIMASK();
    __disable_irq();
    idle();
    enabled = holding = 0;
    GPIOB->BSRR = OUTPUTS << 16;
    __set_PRIMASK(saved);
}

bool coil_drive_set(unsigned channel, bool on)
{
    if (channel >= 4) return false;
    uint32_t bit = 1u << (12u + channel);
    uint32_t saved = __get_PRIMASK();
    __disable_irq();
    if (!on) {
        enabled &= ~bit;
        holding &= ~bit;
        GPIOB->BSRR = bit << 16;
        if (!enabled) idle();
    } else if (!(enabled & bit)) {
        GPIOB->BSRR = bit;
        /* An already running period may be almost over. Count only full
         * periods toward the minimum pull-in time for a new channel. */
        remaining[channel] = RELAY_PULL_CYCLES + (enabled != 0u);
        if (!enabled && RELAY_HOLD_PERCENT < 100u) {
            TIM2->CNT = 0;
            TIM2->SR = 0;
            TIM2->DIER = TIM_DIER_UIE | TIM_DIER_CC1IE;
            TIM2->CR1 = TIM_CR1_CEN;
        }
        enabled |= bit;
    }
    __set_PRIMASK(saved);
    return true;
}

void TIM2_IRQHandler(void)
{
    uint32_t flags = TIM2->SR & (TIM_SR_UIF | TIM_SR_CC1IF);
    TIM2->SR = ~flags;
    if (!flags || !enabled) return;
    if (flags & TIM_SR_UIF) {
        uint32_t pulling = enabled & ~holding;
        if (pulling) {
            for (unsigned i=0; i<4; ++i) {
                uint32_t bit = 1u << (12u + i);
                if ((pulling & bit) && --remaining[i] == 0) holding |= bit;
            }
        }
    }
    /* Use the actual phase if a delayed IRQ has both flags pending. */
    GPIOB->BSRR = TIM2->CNT < RELAY_HIGH_TICKS ? holding : holding << 16;
}
