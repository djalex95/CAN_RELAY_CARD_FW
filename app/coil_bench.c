#include "coil_bench.h"
#include "stm32c5xx_hal.h"
#include <stdio.h>

/* TIM2 runs at 144 MHz. PB12 stays a GPIO. Sample its actual input level
 * at each edge before switching, independently of the CAN command state. */
enum { PERIOD = 7200, PULL = 4000, END = 104000, K1 = 1u << 12 };
static volatile unsigned cycles, high_samples, low_samples, missed, duty;
static volatile bool active, finished;
/* Debugger trigger, RAM only. Upper bytes are the ASCII tag K1P. */
volatile uint32_t coil_bench_request;

static void stop(void)
{
    TIM2->DIER = 0;
    TIM2->CR1 = 0;
    GPIOB->BSRR = K1 << 16;
    active = false;
}

void TIM2_IRQHandler(void)
{
    unsigned flags = TIM2->SR;
    TIM2->SR = ~flags;
    if (!active) return;
    if (flags & TIM_SR_UIF) {
        if (flags & TIM_SR_CC1IF) missed++;
        if (cycles >= PULL && duty < 100 && !(GPIOB->IDR & K1)) low_samples++;
        if (++cycles >= END) {
            stop();
            finished = true;
            return;
        }
        GPIOB->BSRR = K1;
    } else if (flags & TIM_SR_CC1IF) {
        if (GPIOB->IDR & K1) high_samples++;
        if (cycles >= PULL && duty < 100) GPIOB->BSRR = K1 << 16;
    }
}

void coil_cancel(void)
{
    if (!active && !finished) return;
    NVIC_DisableIRQ(TIM2_IRQn);
    stop();
    finished = false;
    NVIC_ClearPendingIRQ(TIM2_IRQn);
}

bool coil_begin(Relay *card, unsigned percent)
{
    if (active || finished || card->restore || card->storage_error) return false;
    switch (percent) {
    case 35: case 40: case 45: case 50:
    case 55: case 60: case 65: case 70: case 75: case 80: case 90: case 100:
        break;
    default:
        return false;
    }
    for (unsigned i=0; i<4; i++) if (card->node.on[i]) return false;
    RCC->APB1LENR |= RCC_APB1LENR_TIM2EN;
    (void)RCC->APB1LENR;
    TIM2->CR1 = 0;
    TIM2->PSC = 0;
    TIM2->ARR = PERIOD - 1;
    TIM2->CCR1 = PERIOD * (percent == 100 ? 50 : percent) / 100;
    TIM2->SR = 0;
    TIM2->EGR = TIM_EGR_UG;
    /* Wait for the prescaler reload event before clearing its pending IRQ. */
    unsigned limit = 10000;
    while (!(TIM2->SR & TIM_SR_UIF)) if (!--limit) return false;
    TIM2->SR = 0;
    (void)TIM2->SR;
    if (!n2k_set_output(&card->node,0,true,100)) return false;
    cycles = high_samples = low_samples = missed = 0;
    duty = percent;
    active = true;
    NVIC_ClearPendingIRQ(TIM2_IRQn);
    NVIC_SetPriority(TIM2_IRQn, 1);
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->DIER = TIM_DIER_UIE | TIM_DIER_CC1IE;
    TIM2->CR1 = TIM_CR1_CEN;
    return true;
}

void coil_poll(Relay *card)
{
    if (finished) n2k_set_output(&card->node,0,false,100);
    /* Keep a received word stable for the programmer's readback. Latch it
     * only once, including rejected requests. Never queue another test. */
    static bool latched;
    static uint32_t received;
    uint32_t request = coil_bench_request;
    if (latched) {
        if (HAL_GetTick() - received >= 1000u) {
            coil_bench_request = 0;
            latched = false;
        }
    } else if (request) {
        latched = true;
        received = HAL_GetTick();
        if ((request >> 8) == 0x4b3150u) coil_begin(card,request & 255u);
    }
}

void coil_report(char *out, size_t size)
{
    snprintf(out,size,"K1 duty=%u active=%u cycles=%u high=%u low=%u missed=%u\r\n",
             duty,(unsigned)active,cycles,high_samples,low_samples,missed);
}
