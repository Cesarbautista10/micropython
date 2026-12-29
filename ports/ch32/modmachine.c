/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// This file is never compiled standalone, it's included directly from
// extmod/modmachine.c via MICROPY_PY_MACHINE_INCLUDEFILE.

#include "py/mphal.h"

enum { RESET_PWRON = 1, RESET_HARD, RESET_WDT, RESET_SOFT, RESET_LOWPOWER };

#define MICROPY_PY_MACHINE_EXTRA_GLOBALS \
    { MP_ROM_QSTR(MP_QSTR_Pin), MP_ROM_PTR(&machine_pin_type) }, \
    { MP_ROM_QSTR(MP_QSTR_Timer), MP_ROM_PTR(&machine_timer_type) }, \
    { MP_ROM_QSTR(MP_QSTR_PWRON_RESET), MP_ROM_INT(RESET_PWRON) }, \
    { MP_ROM_QSTR(MP_QSTR_HARD_RESET), MP_ROM_INT(RESET_HARD) }, \
    { MP_ROM_QSTR(MP_QSTR_WDT_RESET), MP_ROM_INT(RESET_WDT) }, \
    { MP_ROM_QSTR(MP_QSTR_SOFT_RESET), MP_ROM_INT(RESET_SOFT) }, \

static mp_obj_t mp_machine_unique_id(void) {
    return mp_obj_new_bytes(CH32_UID, CH32_UID_LEN);
}

MP_NORETURN static void mp_machine_reset(void) {
    NVIC_SystemReset();
    for (;;) {
    }
}

static mp_int_t mp_machine_reset_cause(void) {
    // The flags accumulate until cleared, so read them once per boot.
    static uint8_t cause;
    if (cause == 0) {
        uint32_t flags = RCC->RSTSCKR;
        if (flags & RCC_PORRSTF) {
            cause = RESET_PWRON;
        } else if (flags & (RCC_IWDGRSTF | RCC_WWDGRSTF)) {
            cause = RESET_WDT;
        } else if (flags & RCC_SFTRSTF) {
            cause = RESET_SOFT;
        } else if (flags & RCC_LPWRRSTF) {
            cause = RESET_LOWPOWER;
        } else {
            cause = RESET_HARD;
        }
        RCC->RSTSCKR |= RCC_RMVF;
    }
    return cause;
}

static mp_obj_t mp_machine_get_freq(void) {
    return MP_OBJ_NEW_SMALL_INT(CH32_HCLK_HZ);
}

static void mp_machine_set_freq(size_t n_args, const mp_obj_t *args) {
    mp_raise_NotImplementedError(MP_ERROR_TEXT("machine.freq set not supported yet"));
}

// Sleep until the next interrupt, at most 1 ms away (SysTick).
static void mp_machine_idle(void) {
    __WFI();
    mp_event_handle_nowait();
}

static void mp_machine_lightsleep(size_t n_args, const mp_obj_t *args) {
    if (n_args == 0) {
        mp_raise_NotImplementedError(MP_ERROR_TEXT("lightsleep needs a time"));
    }
    mp_uint_t ms = mp_obj_get_int(args[0]);
    mp_uint_t start = mp_hal_ticks_ms();
    while (mp_hal_ticks_ms() - start < ms) {
        mp_machine_idle();
    }
}

MP_NORETURN static void mp_machine_deepsleep(size_t n_args, const mp_obj_t *args) {
    mp_raise_NotImplementedError(MP_ERROR_TEXT("deepsleep not supported yet"));
}
