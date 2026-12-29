/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// machine.bitstream(), used by the neopixel module.

#include "py/mphal.h"
#include "extmod/modmachine.h"

// Approximate cost of a pin write plus one polling iteration.
#define OVERHEAD_TICKS (8)

void machine_bitstream_high_low(mp_hal_pin_obj_t pin, uint32_t *timing_ns, const uint8_t *buf, size_t len) {
    // [high_time_0, low_time_0, high_time_1, low_time_1] -> [high_0, period_0, high_1, period_1]
    uint32_t t[4];
    for (size_t i = 0; i < 4; ++i) {
        t[i] = timing_ns[i] * CH32_TICKS_PER_US / 1000;
        if (i & 1) {
            t[i] += timing_ns[i - 1] * CH32_TICKS_PER_US / 1000;
        }
        t[i] -= MIN(t[i], OVERHEAD_TICKS);
    }

    mp_hal_pin_low(pin);
    mp_hal_pin_output(pin);

    volatile uint32_t *cnt = (volatile uint32_t *)&SysTick->CNT;
    volatile uint32_t *set = &pin->gpio->BSHR;
    volatile uint32_t *clear = &pin->gpio->BCR;
    uint32_t mask = pin->mask;

    uint32_t state = MICROPY_BEGIN_ATOMIC_SECTION();
    for (const uint8_t *end = buf + len; buf < end; ++buf) {
        for (uint32_t b = 0x80; b; b >>= 1) {
            const uint32_t *times = *buf & b ? &t[2] : &t[0];
            uint32_t start = *cnt;
            *set = mask;
            while (*cnt - start < times[0]) {
            }
            *clear = mask;
            while (*cnt - start < times[1]) {
            }
        }
    }
    MICROPY_END_ATOMIC_SECTION(state);
}
