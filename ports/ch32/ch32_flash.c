/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// Internal flash programming.
//
// Erasing and writing work on 256-byte pages.  The standard 16-bit write mode
// takes as long for 2 bytes as the fast mode for a page (2.6 ms), so smaller
// writes, which let LittleFS use small caches in RAM, are done by programming
// the page again with the new data added.
//
// Code in the slow part of the flash cannot be fetched while an operation is in
// progress (the CPU does not stall, it reads garbage), so everything that runs
// between starting an operation and its end is in RAM, with interrupts off.
// At 96 MHz the flash access clock is
// HCLK/2 = 48 MHz, below the 60 MHz limit.

#include <string.h>

#include "py/mperrno.h"
#include "py/mphal.h"
#include "ch32_soc.h"

#define KEY1 (0x45670123)
#define KEY2 (0xcdef89ab)

#define CTLR_STRT    (1 << 6)
#define CTLR_LOCK    (1 << 7)
#define CTLR_FLOCK   (1 << 15)
#define CTLR_PAGE_PG (1 << 16)
#define CTLR_PAGE_ER (1 << 17)
#define CTLR_PG_STRT (1 << 21)

#define STATR_BSY     (1 << 0)
#define STATR_WR_BSY  (1 << 1)
#define STATR_WRPRTERR (1 << 4)
#define STATR_EOP     (1 << 5)

// Placed in .data by the linker script.  This file is built without
// -msave-restore, whose helper functions are in flash.
#define RAM_FUNC __attribute__((section(".ramfunc"), noinline))

static inline __attribute__((always_inline)) uint32_t flash_begin(void) {
    uint32_t state = MICROPY_BEGIN_ATOMIC_SECTION();
    FLASH->KEYR = KEY1;
    FLASH->KEYR = KEY2;
    FLASH->MODEKEYR = KEY1;
    FLASH->MODEKEYR = KEY2;
    FLASH->STATR = STATR_WRPRTERR | STATR_EOP;
    return state;
}

static inline __attribute__((always_inline)) int flash_end(uint32_t state) {
    int ret = FLASH->STATR & STATR_WRPRTERR ? -MP_EROFS : 0;
    FLASH->CTLR |= CTLR_FLOCK;
    FLASH->CTLR |= CTLR_LOCK;
    MICROPY_END_ATOMIC_SECTION(state);
    return ret;
}

static inline __attribute__((always_inline)) void flash_wait(void) {
    while (FLASH->STATR & STATR_BSY) {
    }
}

static RAM_FUNC int flash_erase_page(uint32_t addr) {
    uint32_t state = flash_begin();
    FLASH->CTLR |= CTLR_PAGE_ER;
    FLASH->ADDR = addr;
    FLASH->CTLR |= CTLR_STRT;
    flash_wait();
    FLASH->CTLR &= ~CTLR_PAGE_ER;
    return flash_end(state);
}

// Program one whole page.  Bits that keep their value are not affected, so a
// page can be completed in several steps without erasing it.
static RAM_FUNC int flash_program_page(uint32_t addr, const uint32_t *src) {
    volatile uint32_t *dest = (volatile uint32_t *)addr;
    uint32_t state = flash_begin();
    FLASH->CTLR |= CTLR_PAGE_PG;
    flash_wait();
    for (uint32_t i = 0; i < CH32_FLASH_PAGE_SIZE / 4; ++i) {
        dest[i] = src[i];
        while (FLASH->STATR & STATR_WR_BSY) {
        }
    }
    FLASH->CTLR |= CTLR_PG_STRT;
    flash_wait();
    FLASH->CTLR &= ~CTLR_PAGE_PG;
    return flash_end(state);
}

int ch32_flash_erase(uint32_t addr, uint32_t len) {
    // Interrupts are re-enabled between pages (16 ms each).
    for (; len; addr += CH32_FLASH_PAGE_SIZE, len -= CH32_FLASH_PAGE_SIZE) {
        int ret = flash_erase_page(addr);
        if (ret != 0) {
            return ret;
        }
    }
    return 0;
}

// The destination must be erased, but it can be any part of a page.
int ch32_flash_write(uint32_t addr, const uint8_t *src, uint32_t len) {
    uint32_t page[CH32_FLASH_PAGE_SIZE / 4];
    while (len) {
        uint32_t offset = addr % CH32_FLASH_PAGE_SIZE;
        uint32_t n = MIN(len, CH32_FLASH_PAGE_SIZE - offset);
        const void *dest = (const void *)(addr - offset);
        memcpy(page, dest, sizeof(page));
        memcpy((uint8_t *)page + offset, src, n);
        int ret = flash_program_page(addr - offset, page);
        if (ret != 0) {
            return ret;
        }
        if (memcmp(dest, page, sizeof(page)) != 0) {
            return -MP_EIO;
        }
        addr += n;
        src += n;
        len -= n;
    }
    return 0;
}
