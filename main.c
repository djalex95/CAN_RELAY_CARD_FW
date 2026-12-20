#include "main.h"
#include "relay.h"
#ifdef RELAY_COIL_BENCH
#include "coil_bench.h"
#else
#include "coil_drive.h"
#endif
#ifdef RELAY_UART
#include "console.h"
#endif
#include "heartbeat.h"
#include "boot_shared.h"
#include "mx_fdcan1.h"
#include "mx_i2c1.h"
#include "n2k_stm32_hal2.h"

static Relay card;
static Heartbeat heartbeat;
static hal_fdcan_handle_t *can;
volatile uint32_t relay_alive;

static uint32_t serial_number(void)
{
    const volatile uint32_t *uid = (const volatile uint32_t *)UID_BASE;
    uint32_t crc = ~0u;
    for (unsigned w=0; w<3; w++) {
        crc ^= uid[w];
        for (unsigned i=0; i<32; i++)
            crc = (crc >> 1) ^ ((0u - (crc & 1u)) & 0xedb88320u);
    }
    return ~crc;
}

static bool output(void *ctx, uint8_t ch, bool on, uint8_t duty)
{
    (void)ctx;
    if (ch >= 4 || duty != 100) return false;
#ifdef RELAY_COIL_BENCH
    if (ch == 0) coil_cancel();
    GPIOB->BSRR = 1u << ((on ? 12u : 28u) + ch);
    return true;
#else
    return coil_drive_set(ch,on);
#endif
}

static unsigned keys(void)
{
    unsigned a = ~GPIOA->IDR, b = ~GPIOB->IDR;
    return ((a >> 8) & 3u) | (b & 4u) | ((b >> 7) & 8u);
}

static bool bus(uint32_t now)
{
    static bool online;
    static uint32_t retry;
    if (!online) {
        if ((int32_t)(now - retry) < 0) return false;
        retry = now + 1000;
        if (!can) can = mx_fdcan1_init();
        if (!can || HAL_FDCAN_Start(can) != HAL_OK) return false;
        /* Poll the transmission-complete flag. No FDCAN NVIC IRQ. */
        FDCAN1->IR = FDCAN_IR_TC;
        FDCAN1->TXBTIE = FDCAN_TXBTIE_TIE;
        card.node.callbacks.context = can;
        GPIOA->BSRR = 1u << 26; /* PA10 low */
        online = true;
    }
    hal_fdcan_protocol_status_t status;
    if (HAL_FDCAN_GetProtocolStatus(can, &status) != HAL_OK ||
        status.bus_off == HAL_FDCAN_BUS_OFF_FLAG_SET) {
        GPIOA->BSRR = 1u << 10;
        HAL_FDCAN_Stop(can);
        mx_fdcan1_deinit();
        can = NULL;
        online = false;
        retry = now + 1000;
        heartbeat_update(&heartbeat,now,false,false);
        n2k_restart_claim(&card.node);
        return false;
    }
    bool sent = (FDCAN1->IR & FDCAN_IR_TC) != 0;
    if (sent) FDCAN1->IR = FDCAN_IR_TC;
    heartbeat_update(&heartbeat,now,status.error_status != HAL_FDCAN_ERROR_PASSIVE,sent);
    n2k_frame frame;
    for (unsigned i=0; i<16 && n2k_hal2_receive(can, &frame); i++)
    {
        n2k_receive(&card.node, &frame, now);
        if (card.enter) break;
    }
    n2k_poll(&card.node, now);
    return card.node.state == N2K_READY;
}

/* At 100 kHz a full 256-byte read exceeds the HAL adapter's 20 ms limit.
 * The M24C04 adapter already splits reads at bank boundaries. */
static bool read_bank(void *ctx, uint8_t device, uint8_t offset, uint8_t *out, size_t count)
{
    while (count) {
        size_t n = count > 128 ? 128 : count;
        if (!n2k_hal2_eeprom_read(ctx, device, offset, out, n)) return false;
        offset += n;
        out += n;
        count -= n;
    }
    return true;
}

static void message(void *ctx, const n2k_message *m)
{
    (void)ctx;
    relay_message(&card, m);
}

static void enter_bootloader(void)
{
#ifdef RELAY_COIL_BENCH
    coil_cancel();
    GPIOB->BSRR = 0xf0000000u;
#else
    coil_drive_stop();
#endif
    uint32_t start = HAL_GetTick();
    while ((card.node.tx_count || n2k_hal2_tx_pending(can)) && HAL_GetTick()-start < 300u)
        n2k_poll(&card.node, HAL_GetTick());
    RCC->APB3ENR |= RCC_APB3ENR_RTCAPBEN;
    (void)RCC->APB3ENR;
    PWR->RTCCR |= PWR_RTCCR_DRTCP;
    __DSB();
    TAMP->BKP0R = BOOT_REQUEST_UPDATE;
    TAMP->BKP1R = ~BOOT_REQUEST_UPDATE;
    __DSB();
    NVIC_SystemReset();
}

int main(void)
{
    uint32_t serial = serial_number();
    if (mx_system_init() != SYSTEM_OK) for (;;) {}
#ifndef RELAY_COIL_BENCH
    /* relay_init can restore outputs immediately from EEPROM. */
    if (!coil_drive_init()) {
        GPIOA->BSRR = 1u << 6;
        for (;;) {}
    }
#endif
    can = mx_fdcan1_gethandle();
    n2k_m24c04 ee = {mx_i2c1_i2c_gethandle(), 0x50, read_bank,
                     n2k_hal2_eeprom_write, n2k_hal2_eeprom_ready};
    settings_io io = {&ee, n2k_m24c04_read, n2k_m24c04_write};
    n2k_callbacks cb = {can, n2k_hal2_send, output, message, n2k_hal2_cancel};
    if (!relay_init(&card, serial, io, cb, HAL_GetTick())) for (;;) {}
    /* Boot has already validated this identification record against the UID.
     * Report the installed version, independent of the manifest minimum. */
    card.boot_version = *(const volatile uint32_t *)(BOOT_INFO_ADDR + 4u);
    card.image_length = *(volatile uint32_t *)0x08010018u;
#ifdef RELAY_UART
    uart_start();
#endif
    uint32_t previous = HAL_GetTick();
    for (;;) {
        uint32_t now = HAL_GetTick();
#ifdef RELAY_COIL_BENCH
        coil_poll(&card);
        bool drive_ok = true;
#else
        bool drive_ok = coil_drive_service(now);
#endif
        bool ready = bus(now);
        if (card.enter) enter_bootloader();
#ifdef RELAY_UART
        uart_poll(&card);
#endif
        if (previous != now) {
            previous = now;
            relay_keys(&card, keys(), now);
            relay_save(&card, now);
            GPIOA->BSRR = 1u << (heartbeat_on(&heartbeat,now,ready) ? 7 : 23);
            GPIOA->BSRR = 1u << ((!ready || card.storage_error || !drive_ok) ? 6 : 22);
            relay_alive = now;
        }
    }
}
