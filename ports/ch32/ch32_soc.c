/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// Clock tree and SysTick.

#include "py/mphal.h"
#include "ch32_soc.h"
#include "shared/runtime/softtimer.h"

uint32_t SystemCoreClock = CH32_HCLK_HZ;

volatile uint32_t systick_ms;
static uint64_t systick_next;

// HSI (8 MHz) * 12 = 96 MHz.  The QFN20 package has no crystal pins.
void ch32_clock_init(void) {
    // Back to HSI with everything else at reset values.
    RCC->CTLR |= RCC_HSION;
    while (!(RCC->CTLR & RCC_HSIRDY)) {
    }
    RCC->CFGR0 &= ~RCC_SW;
    while (RCC->CFGR0 & RCC_SWS) {
    }
    RCC->CTLR &= ~(RCC_PLLON | RCC_HSEON | RCC_CSSON);
    while (RCC->CTLR & RCC_PLLRDY) {
    }
    RCC->INTR = 0x009f0000;

    // Feed the PLL with undivided HSI.
    EXTEN->EXTEN_CTR |= EXTEN_PLL_HSI_PRE;
    // HCLK = PCLK2 = 96 MHz, PCLK1 = 48 MHz, ADCCLK = PCLK2 / 8 = 12 MHz.
    RCC->CFGR0 = RCC_HPRE_DIV1 | RCC_PPRE2_DIV1 | RCC_PPRE1_DIV2 | RCC_ADCPRE_DIV8 | RCC_PLLMULL12;
    RCC->CTLR |= RCC_PLLON;
    while (!(RCC->CTLR & RCC_PLLRDY)) {
    }
    RCC->CFGR0 |= RCC_SW_PLL;
    while ((RCC->CFGR0 & RCC_SWS) != RCC_SWS_PLL) {
    }
}

// SysTick counts HCLK cycles forever (64 bits, never reloaded) and its compare
// register is moved forward 1 ms at a time.
static void systick_set_compare(uint64_t t) {
    volatile uint32_t *cmp = (volatile uint32_t *)&SysTick->CMP;
    cmp[1] = 0xffffffff; // avoid a spurious match while the halves differ
    cmp[0] = (uint32_t)t;
    cmp[1] = (uint32_t)(t >> 32);
}

void ch32_systick_init(void) {
    SysTick->CTLR = 0;
    SysTick->SR = 0;
    SysTick->CNT = 0;
    systick_next = CH32_TICKS_PER_MS;
    systick_set_compare(systick_next);
    SysTick->CTLR = 0x7; // STE | STIE | STCLK (HCLK)
    NVIC_EnableIRQ(SysTick_IRQn);
}

uint64_t ch32_ticks64(void) {
    volatile uint32_t *cnt = (volatile uint32_t *)&SysTick->CNT;
    uint32_t hi, lo;
    do {
        hi = cnt[1];
        lo = cnt[0];
    } while (hi != cnt[1]);
    return (uint64_t)hi << 32 | lo;
}

void SysTick_Handler(void) __attribute__((interrupt));
void SysTick_Handler(void) {
    SysTick->SR = 0;
    // Catch up if interrupts were disabled for longer than 1 ms.  Checking the
    // counter again after moving the compare value ensures no match is missed.
    do {
        do {
            systick_next += CH32_TICKS_PER_MS;
            ++systick_ms;
        } while ((int64_t)(ch32_ticks64() - systick_next) >= 0);
        systick_set_compare(systick_next);
    } while ((int64_t)(ch32_ticks64() - systick_next) >= 0);

    if (soft_timer_ticks_diff(soft_timer_next, systick_ms) <= 0) {
        soft_timer_handler();
    }
}
