/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// This file is never compiled standalone, it's included directly from
// extmod/machine_pwm.c via MICROPY_PY_MACHINE_PWM_INCLUDEFILE.
//
// Channels of the same timer share the frequency:
//   TIM1: PA8 PB14 PB15    TIM2: PA0 PA1 PA2 PA3    TIM3: PA6 PA7 PB0 PB1

#include <string.h>

#include "py/mphal.h"

struct _machine_pwm_obj_t {
    mp_obj_base_t base;
    uint8_t port;
    uint8_t pin;
    uint8_t timer; // 0-2 for TIM1-TIM3
    uint8_t channel; // 0-3
    bool complementary; // uses the CHxN output
};

#define PWM_OBJ(port, pin, tim, ch, n) { { &machine_pwm_type }, port, pin, tim - 1, ch - 1, n }
static const machine_pwm_obj_t pwm_table[] = {
    PWM_OBJ(0, 0, 2, 1, false),
    PWM_OBJ(0, 1, 2, 2, false),
    PWM_OBJ(0, 2, 2, 3, false),
    PWM_OBJ(0, 3, 2, 4, false),
    PWM_OBJ(0, 6, 3, 1, false),
    PWM_OBJ(0, 7, 3, 2, false),
    PWM_OBJ(1, 0, 3, 3, false),
    PWM_OBJ(1, 1, 3, 4, false),
    PWM_OBJ(0, 8, 1, 1, false),
    PWM_OBJ(1, 14, 1, 2, true),
    PWM_OBJ(1, 15, 1, 3, true),
};

static TIM_TypeDef *const pwm_timer[3] = { TIM1, TIM2, TIM3 };

typedef enum { DUTY_U16, DUTY_NS } pwm_duty_type_t;
static struct {
    uint32_t value;
    uint8_t type;
} pwm_duty[3][4];
static uint32_t pwm_freq[3]; // 0 = timer not running

static uint32_t pwm_ccer_bit(const machine_pwm_obj_t *self) {
    return 1u << (self->channel * 4 + (self->complementary ? 2 : 0));
}

static volatile uint16_t *pwm_ccr(TIM_TypeDef *tim, uint32_t channel) {
    static const uint8_t offset[4] = {
        offsetof(TIM_TypeDef, CH1CVR), offsetof(TIM_TypeDef, CH2CVR),
        offsetof(TIM_TypeDef, CH3CVR), offsetof(TIM_TypeDef, CH4CVR),
    };
    return (volatile uint16_t *)((uint8_t *)tim + offset[channel]);
}

// Convert the requested duty to timer ticks, with the current frequency.
static void pwm_update_channel(uint32_t t, uint32_t ch) {
    TIM_TypeDef *tim = pwm_timer[t];
    uint32_t period = tim->ATRLR + 1;
    uint32_t value = pwm_duty[t][ch].value;
    uint64_t ticks;
    if (pwm_duty[t][ch].type == DUTY_U16) {
        ticks = ((uint64_t)value * period + 32767) / 65535;
    } else {
        ticks = (uint64_t)value * CH32_TICKS_PER_US / (1000 * (tim->PSC + 1));
    }
    *pwm_ccr(tim, ch) = MIN(ticks, period);
}

static void pwm_set_freq(uint32_t t, mp_int_t freq) {
    if (freq < 1 || freq > CH32_TIMCLK_HZ / 4) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid freq"));
    }
    TIM_TypeDef *tim = pwm_timer[t];
    // The largest period is 65535 ticks, so that 100% duty (65535) fits in 16 bits.
    uint32_t ticks = (CH32_TIMCLK_HZ + freq / 2) / freq;
    uint32_t prescaler = (ticks - 1) / 65535;
    uint32_t period = ticks / (prescaler + 1);
    tim->PSC = prescaler;
    tim->ATRLR = period - 1;
    for (uint32_t ch = 0; ch < 4; ++ch) {
        pwm_update_channel(t, ch);
    }
    if (pwm_freq[t] == 0) {
        tim->CTLR1 = TIM_ARPE;
        if (t == 0) {
            tim->BDTR = TIM_MOE;
        }
        tim->SWEVGR = TIM_UG; // load the prescaler now
        tim->CTLR1 = TIM_ARPE | TIM_CEN;
    }
    pwm_freq[t] = freq;
}

static void pwm_enable(const machine_pwm_obj_t *self) {
    TIM_TypeDef *tim = pwm_timer[self->timer];
    // PWM mode 1 with preload.
    volatile uint16_t *chctlr = self->channel < 2 ? &tim->CHCTLR1 : &tim->CHCTLR2;
    uint32_t shift = (self->channel & 1) * 8;
    *chctlr = (*chctlr & ~(0xff << shift)) | 0x68 << shift;
    tim->CCER |= pwm_ccer_bit(self);
}

static const machine_pin_obj_t *pwm_pin(const machine_pwm_obj_t *self) {
    return machine_pin_find(MP_OBJ_NEW_SMALL_INT(self->port << 4 | self->pin));
}

static bool pwm_active(const machine_pwm_obj_t *self) {
    return pwm_freq[self->timer] != 0 && (pwm_timer[self->timer]->CCER & pwm_ccer_bit(self));
}

static void check_active(const machine_pwm_obj_t *self) {
    if (!pwm_active(self)) {
        mp_raise_ValueError(MP_ERROR_TEXT("PWM inactive"));
    }
}

static mp_int_t pwm_get_u16(const machine_pwm_obj_t *self) {
    uint32_t t = self->timer;
    if (pwm_duty[t][self->channel].type == DUTY_U16) {
        return pwm_duty[t][self->channel].value;
    }
    return *pwm_ccr(pwm_timer[t], self->channel) * 65535 / (pwm_timer[t]->ATRLR + 1);
}

static void mp_machine_pwm_print(const mp_print_t *print, mp_obj_t self_in, mp_print_kind_t kind) {
    const machine_pwm_obj_t *self = MP_OBJ_TO_PTR(self_in);
    mp_printf(print, "PWM(%q", pwm_pin(self)->name);
    if (pwm_active(self)) {
        mp_printf(print, ", freq=%u, duty_u16=%d", pwm_freq[self->timer], pwm_get_u16(self));
    }
    mp_print_str(print, ")");
}

static void pwm_set_duty(uint32_t t, uint32_t ch, pwm_duty_type_t type, mp_int_t value) {
    if (value < 0 || (type == DUTY_U16 && value > 65535)) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid duty"));
    }
    pwm_duty[t][ch].type = type;
    pwm_duty[t][ch].value = value;
}

static void mp_machine_pwm_init_helper(machine_pwm_obj_t *self, size_t n_args, const mp_obj_t *pos_args, mp_map_t *kw_args) {
    enum { ARG_freq, ARG_duty_u16, ARG_duty_ns };
    static const mp_arg_t allowed_args[] = {
        { MP_QSTR_freq, MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_duty_u16, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_duty_ns, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = -1} },
    };
    mp_arg_val_t args[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all(n_args, pos_args, kw_args, MP_ARRAY_SIZE(allowed_args), allowed_args, args);

    uint32_t t = self->timer;
    if (t == 0) {
        RCC->APB2PCENR |= RCC_APB2Periph_TIM1;
    } else {
        RCC->APB1PCENR |= t == 1 ? RCC_APB1Periph_TIM2 : RCC_APB1Periph_TIM3;
    }

    if (args[ARG_duty_u16].u_int != -1) {
        pwm_set_duty(t, self->channel, DUTY_U16, args[ARG_duty_u16].u_int);
    } else if (args[ARG_duty_ns].u_int != -1) {
        pwm_set_duty(t, self->channel, DUTY_NS, args[ARG_duty_ns].u_int);
    } else if (!pwm_active(self)) {
        pwm_set_duty(t, self->channel, DUTY_U16, 0);
    }

    if (args[ARG_freq].u_int != -1) {
        pwm_set_freq(t, args[ARG_freq].u_int);
    } else if (pwm_freq[t] == 0) {
        pwm_set_freq(t, 1000);
    } else {
        pwm_update_channel(t, self->channel);
    }
    pwm_enable(self);
    mp_hal_pin_config(pwm_pin(self), CH32_GPIO_AF);
}

// PWM(pin, freq=1000, *, duty_u16=0, duty_ns=0)
static mp_obj_t mp_machine_pwm_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, MP_OBJ_FUN_ARGS_MAX, true);
    mp_hal_pin_obj_t pin = mp_hal_get_pin_obj(args[0]);
    for (size_t i = 0; i < MP_ARRAY_SIZE(pwm_table); ++i) {
        if (pwm_table[i].port == pin->port && pwm_table[i].pin == pin->pin) {
            machine_pwm_obj_t *self = (machine_pwm_obj_t *)&pwm_table[i];
            mp_map_t kw_args;
            mp_map_init_fixed_table(&kw_args, n_kw, args + n_args);
            mp_machine_pwm_init_helper(self, n_args - 1, args + 1, &kw_args);
            return MP_OBJ_FROM_PTR(self);
        }
    }
    mp_raise_ValueError(MP_ERROR_TEXT("pin has no PWM"));
}

static void mp_machine_pwm_deinit(machine_pwm_obj_t *self) {
    if (pwm_active(self)) {
        mp_hal_pin_input(pwm_pin(self));
        pwm_timer[self->timer]->CCER &= ~pwm_ccer_bit(self);
    }
}

void machine_pwm_deinit_all(void) {
    for (size_t i = 0; i < MP_ARRAY_SIZE(pwm_table); ++i) {
        mp_machine_pwm_deinit((machine_pwm_obj_t *)&pwm_table[i]);
    }
    for (uint32_t t = 0; t < 3; ++t) {
        if (pwm_freq[t] != 0) {
            pwm_timer[t]->CTLR1 = 0;
            pwm_freq[t] = 0;
        }
    }
    memset(pwm_duty, 0, sizeof(pwm_duty));
}

static mp_obj_t mp_machine_pwm_freq_get(machine_pwm_obj_t *self) {
    return MP_OBJ_NEW_SMALL_INT(pwm_active(self) ? pwm_freq[self->timer] : 0);
}

static void mp_machine_pwm_freq_set(machine_pwm_obj_t *self, mp_int_t freq) {
    check_active(self);
    pwm_set_freq(self->timer, freq);
}

static mp_obj_t mp_machine_pwm_duty_get_u16(machine_pwm_obj_t *self) {
    return MP_OBJ_NEW_SMALL_INT(pwm_active(self) ? pwm_get_u16(self) : 0);
}

static void mp_machine_pwm_duty_set_u16(machine_pwm_obj_t *self, mp_int_t duty_u16) {
    check_active(self);
    pwm_set_duty(self->timer, self->channel, DUTY_U16, duty_u16);
    pwm_update_channel(self->timer, self->channel);
}

static mp_obj_t mp_machine_pwm_duty_get_ns(machine_pwm_obj_t *self) {
    if (!pwm_active(self)) {
        return MP_OBJ_NEW_SMALL_INT(0);
    }
    TIM_TypeDef *tim = pwm_timer[self->timer];
    uint64_t ticks = (uint64_t)*pwm_ccr(tim, self->channel) * (tim->PSC + 1);
    return mp_obj_new_int_from_ull(ticks * 1000 / CH32_TICKS_PER_US);
}

static void mp_machine_pwm_duty_set_ns(machine_pwm_obj_t *self, mp_int_t duty_ns) {
    check_active(self);
    pwm_set_duty(self->timer, self->channel, DUTY_NS, duty_ns);
    pwm_update_channel(self->timer, self->channel);
}
