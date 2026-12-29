/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "py/mphal.h"
#include "py/runtime.h"
#include "py/stream.h"
#include "uart.h"

uintptr_t mp_hal_stdio_poll(uintptr_t poll_flags) {
    uintptr_t ret = 0;
    if ((poll_flags & MP_STREAM_POLL_RD) && uart_repl_any()) {
        ret |= MP_STREAM_POLL_RD;
    }
    if (poll_flags & MP_STREAM_POLL_WR) {
        ret |= MP_STREAM_POLL_WR;
    }
    return ret;
}

int mp_hal_stdin_rx_chr(void) {
    for (;;) {
        int c = uart_repl_read();
        if (c >= 0) {
            return c;
        }
        mp_event_wait_indefinite();
    }
}

mp_uint_t mp_hal_stdout_tx_strn(const char *str, size_t len) {
    uart_repl_write(str, len);
    return len;
}

mp_uint_t mp_hal_ticks_us(void) {
    return ch32_ticks64() / CH32_TICKS_PER_US;
}

// Time since boot: there is no calendar clock.
uint64_t mp_hal_time_ns(void) {
    return ch32_ticks64() / CH32_TICKS_PER_US * 1000;
}

void mp_hal_delay_ms(mp_uint_t ms) {
    uint64_t end = ch32_ticks64() + (uint64_t)ms * CH32_TICKS_PER_MS;
    do {
        mp_event_handle_nowait();
    } while (ch32_ticks64() < end);
}

void mp_hal_delay_us(mp_uint_t us) {
    if (us < 1000000) {
        uint32_t start = mp_hal_ticks_cpu();
        uint32_t ticks = us * CH32_TICKS_PER_US;
        while (mp_hal_ticks_cpu() - start < ticks) {
        }
    } else {
        uint64_t end = ch32_ticks64() + (uint64_t)us * CH32_TICKS_PER_US;
        while (ch32_ticks64() < end) {
        }
    }
}

// Not cryptographically secure: chip ID mixed with the cycle counter.
uint32_t mp_hal_get_random_seed(void) {
    uint32_t seed = mp_hal_ticks_cpu();
    for (size_t i = 0; i < CH32_UID_LEN; ++i) {
        seed = seed * 33 ^ CH32_UID[i];
    }
    return seed;
}
