/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// This file is never compiled standalone, it's included directly from
// extmod/machine_wdt.c via MICROPY_PY_MACHINE_WDT_INCLUDEFILE.

#include "py/mphal.h"

// The independent watchdog runs from the LSI, nominally 40 kHz.
#define IWDG_CLOCK_HZ (40000)

struct _machine_wdt_obj_t {
    mp_obj_base_t base;
};

static const machine_wdt_obj_t machine_wdt_obj = { { &machine_wdt_type } };

static machine_wdt_obj_t *mp_machine_wdt_make_new_instance(mp_obj_t id, mp_int_t timeout_ms) {
    if (id != MP_OBJ_NEW_SMALL_INT(0)) {
        mp_raise_ValueError(MP_ERROR_TEXT("WDT doesn't exist"));
    }
    if (timeout_ms < 1 || timeout_ms > 26000) {
        mp_raise_ValueError(MP_ERROR_TEXT("timeout must be 1-26000 ms"));
    }
    // Smallest prescaler (4 << pr) for which the reload value fits in 12 bits.
    uint32_t ticks = timeout_ms * (IWDG_CLOCK_HZ / 1000) / 4;
    uint32_t pr = 0;
    while (ticks > 4096) {
        ticks = (ticks + 1) / 2;
        ++pr;
    }
    IWDG->CTLR = 0xcccc; // start (also turns the LSI on)
    IWDG->CTLR = 0x5555; // unlock
    IWDG->PSCR = pr;
    IWDG->RLDR = ticks - 1;
    while (IWDG->STATR != 0) {
    }
    IWDG->CTLR = 0xaaaa; // feed
    return (machine_wdt_obj_t *)&machine_wdt_obj;
}

static void mp_machine_wdt_feed(machine_wdt_obj_t *self) {
    IWDG->CTLR = 0xaaaa;
}
