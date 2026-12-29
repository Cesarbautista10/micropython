/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef MICROPY_INCLUDED_CH32_SOC_H
#define MICROPY_INCLUDED_CH32_SOC_H

#include <stdint.h>
#include "ch32v20x.h"

#define CH32_HCLK_HZ    (96000000)
#define CH32_PCLK1_HZ   (CH32_HCLK_HZ / 2)
#define CH32_PCLK2_HZ   (CH32_HCLK_HZ)
#define CH32_TIMCLK_HZ  (CH32_HCLK_HZ) // both timer buses
#define CH32_TICKS_PER_US (CH32_HCLK_HZ / 1000000)
#define CH32_TICKS_PER_MS (CH32_HCLK_HZ / 1000)

#define CH32_UID        ((const uint8_t *)0x1ffff7e8)
#define CH32_UID_LEN    (12)

extern volatile uint32_t systick_ms;

void ch32_clock_init(void);
void ch32_systick_init(void);
uint64_t ch32_ticks64(void); // free-running HCLK counter
void fault_handler(void) __attribute__((noreturn));

// Internal flash.
#define CH32_FLASH_PAGE_SIZE (256)
int ch32_flash_erase(uint32_t addr, uint32_t len);
int ch32_flash_write(uint32_t addr, const uint8_t *src, uint32_t len);

// Soft-reset helpers.
void machine_pin_irq_deinit_all(void);
void machine_pwm_deinit_all(void);
void machine_uart_deinit_all(void);

// Called from ch32_it.c.
void machine_pin_irq_handler(uint32_t lines);

#endif
