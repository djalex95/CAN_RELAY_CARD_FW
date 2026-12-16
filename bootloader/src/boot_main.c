/* CAN Relay 0.21, CAN update schema 2. BTN4 held at reset selects recovery. */
#include "boot_flash.h"
#include "boot_proto.h"
#include "mx_fdcan1.h"
#include "mx_rcc.h"
#include "n2k.h"
#include "n2k_stm32_hal2.h"
#include "stm32_hal.h"

#include <string.h>

/** @brief Bootloader version (0x00MMmmpp), kept in the ELF for tools and the debugger. */
__attribute__((used)) const uint32_t relay_bootloader_version = BOOT_VERSION;
/**
 * @brief Fixed identification block at 0x0800FFE0 (section .boot_info), read by the
 *        application (INFO) and the updater: magic "LDBT", version, ~version, reserved.
 */
__attribute__((used, section(".boot_info"))) const uint32_t relay_boot_info[8] = {
    BOOT_INFO_MAGIC, BOOT_VERSION, ~BOOT_VERSION, BOOT_PRODUCT,
    0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu};

/** @brief Debugger: 1 validating, 2 update mode, 3 jumping, 4 CPU fault, 5 init failure, 6 ECC reset */
volatile uint32_t relay_boot_state;
/** @brief Number of CAN bus-off recoveries in update mode (debugger). */
volatile uint32_t relay_boot_bus_offs;

/** @brief Drives @p pin of port @p p as push-pull output with level @p high (register access, no HAL). */
static void output(GPIO_TypeDef *p, unsigned pin, bool high)
{
    p->BSRR = 1u << (pin + (high ? 0 : 16));
    p->MODER = (p->MODER & ~(3u << (pin * 2))) | (1u << (pin * 2));
}


static void safe_outputs(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_GPIOCEN;
    (void)RCC->AHB2ENR;
    __DSB();

    for (unsigned pin=12; pin<=15; pin++) output(GPIOB, pin, false);
    output(GPIOA, 10, true); /* standby */
}

/** @brief Enables access to the TAMP backup registers (handover from the application, ECC marker). */
static void backup_access(void)
{
    RCC->APB3ENR |= RCC_APB3ENR_RTCAPBEN;
    (void)RCC->APB3ENR;
    PWR->RTCCR |= PWR_RTCCR_DRTCP;
    __DSB();
}

/**
 * @brief Reads and clears the handover request in TAMP BKP0R/BKP1R.
 * @return The request magic, or 0 if none (BKP1R must be the complement of BKP0R).
 */
static uint32_t take_request(void)
{
    backup_access();
    uint32_t magic = TAMP->BKP0R, check = TAMP->BKP1R;
    TAMP->BKP0R = 0;
    TAMP->BKP1R = 0;
    return check == ~magic ? magic : 0;
}

/** @brief Stores request @p magic in TAMP BKP0R/BKP1R and resets the MCU. */
static __attribute__((noreturn)) void reset_with(uint32_t magic)
{
    backup_access();
    TAMP->BKP0R = magic;
    TAMP->BKP1R = ~magic;
    __DSB();
    NVIC_SystemReset();
}

/**
 * @brief Starts the application: clears CONTROL/BASEPRI/FAULTMASK and stack limits,
 *        loads MSP/PSP with @p sp (r0) and branches to @p pc (r1).
 */
__attribute__((naked, noreturn)) static void jump_to_app(uint32_t sp __attribute__((unused)),
                                                         uint32_t pc __attribute__((unused)))
{
    __asm volatile("movs r2, #0\nmsr control, r2\nmsr basepri, r2\nmsr faultmask, r2\n"
                   "msr msplim, r2\nmsr psplim, r2\nmsr psp, r0\nmsr msp, r0\n"
                   "dsb\nisb\ncpsie i\nbx r1\n");
}

/** @brief NMI: a double ECC error resets into update mode (BOOT_REQUEST_ECC), any other NMI halts safely. */
void NMI_Handler(void)
{
    safe_outputs();
    if (FLASH->ECCDETR & FLASH_ECCDETR_ECCD) {
        /* Uncorrectable flash read (e.g. interrupted programming): never trust the
         * image again before it is erased. Reset into update mode with a marker. */
        FLASH->ECCDETR = FLASH_ECCDETR_ECCD;
        relay_boot_state = 6;
        reset_with(BOOT_REQUEST_ECC);
    }
    relay_boot_state = 4;
    for (;;) __WFI();
}

/** @brief CPU fault: safe outputs, then halt (state 4 for the debugger). */
void HardFault_Handler(void)
{
    safe_outputs();
    relay_boot_state = 4;
    for (;;) __WFI();
}

/** @brief 1 ms HAL time base (update mode only). */
void SysTick_Handler(void)
{
    HAL_IncTick();
}


static bool recovery_button(void)
{
    GPIOB->PUPDR = (GPIOB->PUPDR & ~(3u << 20)) | (1u << 20);
    GPIOB->MODER &= ~(3u << 20);
    for (volatile uint32_t i=0; i<100000u; i++) {}
    for (unsigned i=0; i<8; i++) {
        if (GPIOB->IDR & (1u<<10)) return false;
        for (volatile uint32_t gap=0; gap<3000u; gap++) {}
    }
    return true;
}

static bool hardware_supported(void)
{
    /* SWD station writes the board binding into the final flash quadword.
       Read from flash, never from the link-time placeholder. */
    const volatile uint32_t *flash = (const volatile uint32_t *)BOOT_INFO_ADDR;
    const volatile uint32_t *uid = (const volatile uint32_t *)UID_BASE;
    uint32_t info[8];
    for (unsigned i=0;i<8;i++) info[i]=flash[i];
    uint32_t chip[3]={uid[0],uid[1],uid[2]};
    if (!boot_identity_valid(info,chip)) return false;
    return *(volatile uint16_t *)FLASHSIZE_BASE == 512u && !(FLASH->OPTSR_CUR & FLASH_OPTSR_CUR_SWAP_BANK);
}

/** @brief Initialisation failed: ERR LED (PA6) on, halt (state 5). */
static __attribute__((noreturn)) void halt_error(void)
{
    relay_boot_state = 5;
    output(GPIOA, 6, true);
    for (;;) __WFI();
}

/* CAN update mode */
static n2k_node node;
/** @brief Update protocol state. */
static boot_proto proto;

static hal_fdcan_handle_t *can;

/** @brief n2k callback: sends one CAN frame. */
static bool send_frame(void *ctx, const n2k_frame *f)
{
    (void)ctx;
    return n2k_hal2_send(can, f);
}

/** @brief n2k callback: cancels pending transmissions (address change). */
static bool cancel_tx(void *ctx)
{
    (void)ctx;
    return n2k_hal2_cancel(can);
}

/** @brief n2k callback: passes addressed messages to the update protocol and sends the reply. */
static void on_message(void *ctx, const n2k_message *m)
{
    (void)ctx;
    n2k_message reply;
    if (m->dst != node.address) return; /* addressed protocol only, never broadcast */
    if (boot_proto_handle(&proto, m, &reply, HAL_GetTick())) (void)n2k_send(&node, &reply);
}

/** @brief True when no frame is queued in the node or pending in the CAN controller. */
static bool tx_idle(void)
{
    /* Not HAL_FDCAN_TX_BUFFER_ALL: HAL2 reports that as pending only if all buffers are,
     * so the BOOT reply was cut off by the reset (seen 14.12.2026). */
    return node.tx_count == 0 && !n2k_hal2_tx_pending(can);
}

/** @brief Initialises and starts FDCAN1 and enables the transceiver. */
static bool start_can(void)
{
    can = mx_fdcan1_init();
    if (!can || HAL_FDCAN_Start(can) != HAL_OK) return false;
    GPIOA->BSRR = 1u << (10 + 16); /* CAN_STBY low: normal operation */
    return true;
}

/**
 * @brief Fills the NMEA 2000 identity of the bootloader.
 *
 * Uses the same NAME (manufacturer, unique number from the UID hash) as the
 * application, so the updater finds the device again after ENTER.
 */
static void identity(n2k_identity *i)
{
    memset(i, 0, sizeof *i);
    /* Same NAME as the application (same UID hash), so the updater finds the device again. */
    i->manufacturer = 2042;
    uint32_t uid[3] = {*(volatile uint32_t *)UID_BASE, *(volatile uint32_t *)(UID_BASE+4u),
                       *(volatile uint32_t *)(UID_BASE+8u)};
    uint32_t serial = boot_crc32(uid, sizeof uid);
    i->unique_number = serial & 0x1fffffu;
    for (unsigned d=0; d<8; d++) i->serial[d]="0123456789ABCDEF"[(serial>>(28-4*d))&15u];
    i->product_code = 2002;
    i->load_equivalency = 1;
    i->device_class = 30;
    i->device_function = 140;
    i->industry = 4;
    i->channels = 0;
    i->heartbeat_ms = 60000;
    i->proprietary = true;
    strcpy(i->model, "CAN Relay Bootloader");
    strcpy(i->software, "boot 0.1.0");
    strcpy(i->model_version, "STM32C552CET6");
}

/**
 * @brief Update mode main loop: HAL, clock and CAN init, then serve the update protocol
 *        until a valid image should be started (via reset).
 *
 * Handles CAN bus-off (restart after 1 s), drives the status LEDs and leaves
 * by reset once boot_proto_should_boot() is true.
 * @param ecc_fault Entered after a flash ECC error: the stored image is not trusted.
 */
static __attribute__((noreturn)) void update_mode(bool ecc_fault)
{
    relay_boot_state = 2;
    output(GPIOA, 7, false);
    output(GPIOA, 6, false);
    if (HAL_Init() != HAL_OK || mx_rcc_init() != SYSTEM_OK) halt_error();
    boot_io io;
    if (!boot_flash_init(&io) || !start_can()) halt_error();

    n2k_identity id;
    identity(&id);
    n2k_settings settings = {0};
    settings.address = 41;
    strcpy(settings.description1, "CAN Relay");
    strcpy(settings.description2, "bootloader");
    n2k_callbacks cb = {NULL, send_frame, NULL, on_message, cancel_tx};
    uint16_t vendor = (uint16_t)(id.manufacturer | 0x1800u | ((uint16_t)id.industry << 13));
    boot_proto_init(&proto, &io, vendor, ecc_fault, HAL_GetTick());
    if (!n2k_init(&node, &id, &settings, &cb, HAL_GetTick())) halt_error();
    uint32_t leaving = 0;
    bool leave = false;
    for (;;) {
        uint32_t now = HAL_GetTick();
        hal_fdcan_protocol_status_t status;
        if (HAL_FDCAN_GetProtocolStatus(can, &status) == HAL_OK && status.bus_off == HAL_FDCAN_BUS_OFF_FLAG_SET) {
            relay_boot_bus_offs++;
            GPIOA->BSRR = 1u << 10;
            (void)HAL_FDCAN_Stop(can);
            mx_fdcan1_deinit();
            HAL_Delay(1000);
            if (!start_can()) halt_error();
            n2k_restart_claim(&node);
            continue;
        }
        n2k_frame f;
        for (unsigned i = 0; i < 32 && n2k_hal2_receive(can, &f); i++) n2k_receive(&node, &f, HAL_GetTick());
        now = HAL_GetTick(); /* requests above may carry a newer tick (flash writes take ms) */
        boot_proto_poll(&proto, now);
        n2k_poll(&node, now);

        /* LEDs: ERR on while no valid image exists; heartbeat LED double blink = bootloader,
         * fast blink = transfer running. */
        boot_mode mode = boot_proto_mode(&proto);
        GPIOA->BSRR = proto.image_valid ? 1u << 22 : 1u << 6;
        uint32_t phase = now % 1000u;
        bool on = mode == BOOT_MODE_UPDATE ? (now % 100u) < 50u : (phase < 80u || (phase >= 200u && phase < 280u));
        GPIOA->BSRR = on ? 1u << 7 : 1u << 23;

        if (!leave && boot_proto_should_boot(&proto, now)) {
            leave = true;
            leaving = now;
        }

        if (leave && ((tx_idle()) || (uint32_t)(now - leaving) >= 1500u)) {
            GPIOA->BSRR = 1u << 10;
            NVIC_SystemReset();
        }
    }
}


int main(void)
{
    safe_outputs();
    relay_boot_state = 1;
    /* Boot only directly after hardware reset, before HAL/RTOS/peripheral setup.
       BTN4 held LOW forces update mode; the application can ask for it once via TAMP. */
    uint32_t request = take_request();
    bool recovery = recovery_button();
    boot_io io;
    boot_flash_read_only(&io);
    if (!hardware_supported()) {
        halt_error();
    }
    boot_manifest manifest;
    bool valid = !recovery && request == 0 && boot_image_valid(&io, &manifest);
    if (valid) {
        __disable_irq();
        SysTick->CTRL = 0; SysTick->LOAD = 0; SysTick->VAL = 0;
        for (unsigned i = 0; i < sizeof NVIC->ICER / sizeof NVIC->ICER[0]; i++) {
            NVIC->ICER[i] = 0xffffffffu;
            NVIC->ICPR[i] = 0xffffffffu;
        }
        SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;
        SCB->VTOR = BOOT_APP_BASE;
        __DSB(); __ISB();
        relay_boot_state = 3;
        jump_to_app(*(volatile uint32_t *)BOOT_APP_BASE, *(volatile uint32_t *)(BOOT_APP_BASE + 4));
    }
    update_mode(request == BOOT_REQUEST_ECC);
}

/* CMSIS __cmsis_start already copied .data and cleared .bss. No constructors,
   heap, stdio or operating-system calls are used by this boot-stage binary. */
/** @brief Reset entry called by the CMSIS startup code; replaces the C library start-up. */
__attribute__((noreturn)) void _start(void) { (void)main(); for (;;) __WFI(); }
