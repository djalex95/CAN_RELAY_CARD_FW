#include "console.h"
#include "stm32c5xx_hal.h"
#include <string.h>

static Console console;
static volatile uint8_t rx[256], head, tail;
static volatile bool lost;
static char tx[2048];
static unsigned sent, queued;

void USART2_IRQHandler(void)
{
    uint32_t flags = USART2->ISR;
    if (flags & (USART_ISR_ORE|USART_ISR_NE|USART_ISR_FE|USART_ISR_PE)) {
        USART2->ICR = USART_ICR_ORECF|USART_ICR_NECF|USART_ICR_FECF|USART_ICR_PECF;
        lost = true;
    }
    if (flags & USART_ISR_RXNE) {
        uint8_t byte = USART2->RDR;
        uint8_t next = (uint8_t)(head+1);
        if (next == tail) lost = true;
        else {
            rx[head] = byte;
            head = next;
        }
    }
}

static void enqueue(const char *text)
{
    while (*text) {
        tx[(sent+queued)%sizeof tx] = *text++;
        queued++;
    }
}

void uart_start(void)
{
    /* CubeMX2 provides PA2/PA3, 115200 8N1. Bias disconnected RX idle high. */
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(3u<<6)) | (1u<<6);
    USART2->CR1 |= USART_CR1_UE|USART_CR1_RE|USART_CR1_TE|USART_CR1_RXNEIE;
    NVIC_EnableIRQ(USART2_IRQn);
#ifdef RELAY_COIL_BENCH
    enqueue("CAN Relay 0.1.3-bench UART ready | K1 unloaded only\r\n" PROMPT);
#else
    enqueue("CAN Relay 0.1.5-dev UART ready | help\r\n" PROMPT);
#endif
}

void uart_poll(Relay *r)
{
#ifndef RELAY_COIL_BENCH
    if (!NVIC_GetEnableIRQ(USART2_IRQn)) NVIC_EnableIRQ(USART2_IRQn);
#endif
    if (queued && (USART2->ISR & USART_ISR_TXE)) {
        USART2->TDR = tx[sent];
        sent = (sent+1)%sizeof tx;
        queued--;
    }
    if (lost) {
        NVIC_DisableIRQ(USART2_IRQn);
        tail = head;
        lost = false;
        NVIC_EnableIRQ(USART2_IRQn);
        console_feed(&console,r,-1);
    }
    /* Reserve room for one full response before accepting another command. */
    if (head != tail && sizeof tx-queued >= sizeof console.reply) {
        int byte = rx[tail++];
        const char *reply = console_feed(&console,r,byte);
        if (reply) enqueue(reply);
    }
}
