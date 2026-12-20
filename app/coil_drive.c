#include "coil_drive.h"
#include "relay_config.h"
#include "stm32c5xx_hal.h"

#define OUTPUTS (0xFu << 12)

/* PB12..15 share one PWM phase. Only the timer ISR and the short critical
 * sections below touch the masks. No EEPROM or CAN calls from the ISR. */
static volatile uint32_t enabled, holding, remaining[4];

/* Readable via SWD. Count actual update interrupts and NVIC repairs. */
static volatile uint32_t coil_irq_updates, coil_irq_repairs, coil_irq_stalls;
static uint32_t last_updates, last_progress;
static bool watching, stalled;

static void arm_irq(void)
{
    NVIC_SetPriority(TIM2_IRQn, 1);
    NVIC_EnableIRQ(TIM2_IRQn);
}

/* Main context only. A debugger can clear the NVIC while TIM2 keeps
 * counting. Preserve pending edges, pull-in counters and the PWM phase. */
bool coil_drive_service(uint32_t now)
{
    if (!enabled || RELAY_HOLD_PERCENT == 100u) return true;
    if (!NVIC_GetEnableIRQ(TIM2_IRQn) || NVIC_GetPriority(TIM2_IRQn) != 1u) {
        ++coil_irq_repairs;
        arm_irq();
    }
    uint32_t updates = coil_irq_updates;
    if (!watching || updates != last_updates) {
        watching = true;
        last_updates = updates;
        last_progress = now;
        stalled = false;
    } else if (now - last_progress >= 3u + 2000u / RELAY_PWM_HZ) {
        /* No progress for at least two periods plus tick margin. Keep
         * commanded coils energized at nominal drive until IRQ recovery. */
        if (!stalled) ++coil_irq_stalls;
        stalled = true;
        GPIOB->BSRR = enabled;
        TIM2->DIER = TIM_DIER_UIE | TIM_DIER_CC1IE;
        TIM2->CR1 = TIM_CR1_CEN;
        arm_irq();
        last_progress = now;
    }
    return !stalled;
}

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
    arm_irq();
    return true;
}

static void idle(void)
{
    watching = false;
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
            NVIC_ClearPendingIRQ(TIM2_IRQn);
            arm_irq();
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
        ++coil_irq_updates;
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
