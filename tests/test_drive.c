#include "stm32c5xx_hal.h"
#include "coil_drive.h"
#include "relay_config.h"
#include "heartbeat.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { puts(#x); return 1; } } while (0)
Timer timer;
Pins pins;
Clock clocks;
unsigned masked, priority, irq_enabled;
void TIM2_IRQHandler(void);

static unsigned edge(unsigned flag)
{
    pins.BSRR = 0;
    timer.CNT = flag==TIM_SR_UIF ? 0 : timer.CCR1;
    timer.SR = flag;
    TIM2_IRQHandler();
    return pins.BSRR;
}

int main(void)
{
    Heartbeat hb = {0};
    CHECK(heartbeat_on(&hb,99,true) && !heartbeat_on(&hb,100,true));
    CHECK(!heartbeat_on(&hb,1999,true) && heartbeat_on(&hb,2000,true));
    heartbeat_update(&hb,0,true,true);
    CHECK(heartbeat_on(&hb,799,true) && !heartbeat_on(&hb,800,true));
    CHECK(!heartbeat_on(&hb,750,false));
    heartbeat_update(&hb,2999,true,false);
    CHECK(hb.confirmed);
    heartbeat_update(&hb,3000,true,false);
    CHECK(!hb.confirmed);
    heartbeat_update(&hb,UINT32_MAX-10,true,true);
    heartbeat_update(&hb,200,true,false);
    CHECK(hb.confirmed);
    heartbeat_update(&hb,201,false,true);
    CHECK(!hb.confirmed);
    CHECK(coil_drive_init() && !timer.CR1);
    CHECK(!coil_drive_set(4,true));
    CHECK(timer.ARR+1==RELAY_PERIOD_TICKS && timer.CCR1==RELAY_HIGH_TICKS);
    irq_enabled = priority = 0;
    CHECK(coil_drive_set(0,true) && pins.BSRR==0x1000 && !masked);
    if (RELAY_HOLD_PERCENT==100) {
        CHECK(!timer.CR1 && !timer.DIER);
        CHECK(coil_drive_set(0,false) && pins.BSRR==0x10000000u);
        return 0;
    }
    CHECK(timer.CR1==1 && timer.DIER==3 && irq_enabled && priority==1);
    CHECK(coil_drive_service(UINT32_MAX-1));
    irq_enabled = priority = 0;
    timer.SR = 3;
    CHECK(coil_drive_service(0) && irq_enabled && priority==1 && timer.SR==3);
    timer.CR1 = timer.DIER = 0;
    pins.BSRR = 0;
    CHECK(!coil_drive_service(1) && pins.BSRR==0x1000 && timer.CR1 && timer.DIER==3);
    for (unsigned i=0; i<RELAY_PULL_CYCLES; i++) {
        CHECK(edge(TIM_SR_CC1IF)==0);
        if (i==10) CHECK(coil_drive_set(0,true));
        edge(TIM_SR_UIF);
    }
    CHECK(edge(TIM_SR_CC1IF)==0x10000000u);
    irq_enabled = 0;
    CHECK(coil_drive_service(2) && irq_enabled && edge(TIM_SR_UIF)==0x1000);
    CHECK(edge(TIM_SR_CC1IF)==0x10000000u);
    for (unsigned ch=1; ch<4; ch++) CHECK(coil_drive_set(ch,true));
    for (unsigned i=0; i<RELAY_PULL_CYCLES; i++) {
        CHECK(edge(TIM_SR_UIF)==0x1000);
        CHECK(edge(TIM_SR_CC1IF)==0x10000000u);
    }
    CHECK(edge(TIM_SR_UIF)==0xf000);
    CHECK(edge(TIM_SR_CC1IF)==0xf0000000u);
    CHECK(coil_drive_set(2,false) && pins.BSRR==0x40000000u);
    CHECK(edge(TIM_SR_UIF)==0xb000);
    CHECK(coil_drive_set(2,true) && pins.BSRR==0x4000);
    CHECK(edge(TIM_SR_CC1IF)==0xb0000000u);
    masked=1;
    coil_drive_stop();
    CHECK(masked && !timer.CR1 && !timer.DIER && pins.BSRR==0xf0000000u);
    CHECK(coil_drive_service(100) && !timer.CR1 && !timer.DIER);
    CHECK(!edge(TIM_SR_UIF));
    return 0;
}
