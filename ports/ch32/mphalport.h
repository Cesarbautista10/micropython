/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef MICROPY_INCLUDED_CH32_MPHALPORT_H
#define MICROPY_INCLUDED_CH32_MPHALPORT_H

#include "py/obj.h"
#include "ch32_soc.h"
#include "shared/runtime/interrupt_char.h"

// Interrupts are masked with mstatus.MIE.
static inline uint32_t mp_hal_irq_disable(void) {
    uint32_t state;
    __asm volatile ("csrrci %0, mstatus, 8" : "=r" (state) :: "memory");
    return state & 8;
}

static inline void mp_hal_irq_restore(uint32_t state) {
    __asm volatile ("csrs mstatus, %0" :: "r" (state & 8) : "memory");
}

#define MICROPY_BEGIN_ATOMIC_SECTION()     mp_hal_irq_disable()
#define MICROPY_END_ATOMIC_SECTION(state)  mp_hal_irq_restore(state)

// Soft timers run directly in the SysTick interrupt.
#define MICROPY_PY_PENDSV_ENTER   uint32_t atomic_state = mp_hal_irq_disable()
#define MICROPY_PY_PENDSV_REENTER atomic_state = mp_hal_irq_disable()
#define MICROPY_PY_PENDSV_EXIT    mp_hal_irq_restore(atomic_state)

#define mp_hal_quiet_timing_enter()        MICROPY_BEGIN_ATOMIC_SECTION()
#define mp_hal_quiet_timing_exit(state)    MICROPY_END_ATOMIC_SECTION(state)

#define mp_hal_delay_us_fast mp_hal_delay_us


static inline mp_uint_t mp_hal_ticks_ms(void) {
    return systick_ms;
}

static inline mp_uint_t mp_hal_ticks_cpu(void) {
    return *(volatile uint32_t *)&SysTick->CNT;
}

// Pins.

typedef struct _machine_pin_obj_t {
    mp_obj_base_t base;
    GPIO_TypeDef *gpio;
    uint8_t port; // 0 = A, 1 = B
    uint8_t pin;
    uint16_t mask;
    qstr_short_t name;
} machine_pin_obj_t;

extern const mp_obj_type_t machine_pin_type;

#define MP_HAL_PIN_FMT "%q"
#define mp_hal_pin_obj_t const machine_pin_obj_t *
#define mp_hal_pin_name(p) ((p)->name)
#define mp_hal_get_pin_obj(o) machine_pin_find(o)

const machine_pin_obj_t *machine_pin_find(mp_obj_t obj);

// Values for the 4-bit MODE/CNF fields of GPIOx_CFGLR/CFGHR.
#define CH32_GPIO_ANALOG  (0x0)
#define CH32_GPIO_FLOAT   (0x4)
#define CH32_GPIO_PULL    (0x8) // direction given by OUTDR
#define CH32_GPIO_OUT     (0x3) // 50 MHz
#define CH32_GPIO_OUT_OD  (0x7)
#define CH32_GPIO_AF      (0xb)
#define CH32_GPIO_AF_OD   (0xf)

void mp_hal_pin_config(mp_hal_pin_obj_t pin, uint32_t cfg);
uint32_t mp_hal_pin_get_config(mp_hal_pin_obj_t pin);

static inline int mp_hal_pin_read(mp_hal_pin_obj_t pin) {
    return (pin->gpio->INDR & pin->mask) != 0;
}

static inline void mp_hal_pin_high(mp_hal_pin_obj_t pin) {
    pin->gpio->BSHR = pin->mask;
}

static inline void mp_hal_pin_low(mp_hal_pin_obj_t pin) {
    pin->gpio->BCR = pin->mask;
}

static inline void mp_hal_pin_write(mp_hal_pin_obj_t pin, int v) {
    pin->gpio->BSHR = v ? pin->mask : (uint32_t)pin->mask << 16;
}

#define mp_hal_pin_od_low(p)  mp_hal_pin_low(p)
#define mp_hal_pin_od_high(p) mp_hal_pin_high(p)

static inline void mp_hal_pin_input(mp_hal_pin_obj_t pin) {
    mp_hal_pin_config(pin, CH32_GPIO_FLOAT);
}

static inline void mp_hal_pin_output(mp_hal_pin_obj_t pin) {
    mp_hal_pin_config(pin, CH32_GPIO_OUT);
}

// The chip has no pull-ups in output mode: open-drain needs external ones.
static inline void mp_hal_pin_open_drain(mp_hal_pin_obj_t pin) {
    mp_hal_pin_high(pin);
    mp_hal_pin_config(pin, CH32_GPIO_OUT_OD);
}

#endif
