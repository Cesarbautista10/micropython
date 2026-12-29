/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "py/mphal.h"
#include "py/runtime.h"
#include "extmod/modmachine.h"
#include "extmod/virtpin.h"
#include "shared/runtime/mpirq.h"

enum { MODE_IN, MODE_OUT, MODE_OPEN_DRAIN, MODE_ANALOG };
enum { PULL_UP = 1, PULL_DOWN };
enum { IRQ_RISING = 1, IRQ_FALLING = 2 };

#define PORT_IDX_A (0)
#define PORT_IDX_B (1)
#define PIN_OBJ(p, n) { { &machine_pin_type }, GPIO##p, PORT_IDX_##p, n, 1 << n, MP_QSTR_P##p##n },
static const machine_pin_obj_t machine_pin_table[] = {
    MICROPY_HW_PINS(PIN_OBJ)
};

// Interrupt callbacks, one per EXTI line.  Lines are shared by PAn and PBn.
MP_REGISTER_ROOT_POINTER(mp_obj_t machine_pin_irq_callback[16]);
static uint16_t pin_irq_hard;

static const machine_pin_obj_t *pin_lookup(uint32_t port, uint32_t pin) {
    for (size_t i = 0; i < MP_ARRAY_SIZE(machine_pin_table); ++i) {
        if (machine_pin_table[i].port == port && machine_pin_table[i].pin == pin) {
            return &machine_pin_table[i];
        }
    }
    return NULL;
}

// Accepts a Pin, a name ("PA0" or "A0") or a number (0-15 = PA, 16-31 = PB).
const machine_pin_obj_t *machine_pin_find(mp_obj_t obj) {
    if (mp_obj_is_type(obj, &machine_pin_type)) {
        return MP_OBJ_TO_PTR(obj);
    }
    const machine_pin_obj_t *pin = NULL;
    if (mp_obj_is_str(obj)) {
        const char *s = mp_obj_str_get_str(obj);
        for (size_t i = 0; i < MP_ARRAY_SIZE(machine_pin_table); ++i) {
            const char *name = qstr_str(machine_pin_table[i].name);
            if (strcmp(s, name) == 0 || strcmp(s, name + 1) == 0) {
                pin = &machine_pin_table[i];
                break;
            }
        }
    } else {
        uint32_t n = mp_obj_get_int(obj);
        pin = pin_lookup(n >> 4, n & 15);
    }
    if (pin == NULL) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid pin"));
    }
    return pin;
}

void mp_hal_pin_config(mp_hal_pin_obj_t pin, uint32_t cfg) {
    volatile uint32_t *reg = pin->pin < 8 ? &pin->gpio->CFGLR : &pin->gpio->CFGHR;
    uint32_t shift = (pin->pin & 7) * 4;
    uint32_t state = MICROPY_BEGIN_ATOMIC_SECTION();
    *reg = (*reg & ~(0xfu << shift)) | cfg << shift;
    MICROPY_END_ATOMIC_SECTION(state);
}

uint32_t mp_hal_pin_get_config(mp_hal_pin_obj_t pin) {
    uint32_t reg = pin->pin < 8 ? pin->gpio->CFGLR : pin->gpio->CFGHR;
    return reg >> ((pin->pin & 7) * 4) & 0xf;
}

static void machine_pin_print(const mp_print_t *print, mp_obj_t self_in, mp_print_kind_t kind) {
    const machine_pin_obj_t *self = MP_OBJ_TO_PTR(self_in);
    uint32_t cfg = mp_hal_pin_get_config(self);
    qstr mode = MP_QSTR_IN;
    if (cfg == CH32_GPIO_ANALOG) {
        mode = MP_QSTR_ANALOG;
    } else if (cfg & 3) {
        mode = cfg & 8 ? MP_QSTR_ALT : cfg & 4 ? MP_QSTR_OPEN_DRAIN : MP_QSTR_OUT;
    }
    mp_printf(print, "Pin(%q, mode=%q", self->name, mode);
    if (cfg == CH32_GPIO_PULL) {
        mp_printf(print, ", pull=%q", self->gpio->OUTDR & self->mask ? MP_QSTR_PULL_UP : MP_QSTR_PULL_DOWN);
    }
    mp_print_str(print, ")");
}

static mp_obj_t machine_pin_init_helper(const machine_pin_obj_t *self, size_t n_args, const mp_obj_t *pos_args, mp_map_t *kw_args) {
    enum { ARG_mode, ARG_pull, ARG_value };
    static const mp_arg_t allowed_args[] = {
        { MP_QSTR_mode, MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_pull, MP_ARG_OBJ, {.u_rom_obj = MP_ROM_NONE} },
        { MP_QSTR_value, MP_ARG_KW_ONLY | MP_ARG_OBJ, {.u_rom_obj = MP_ROM_NONE} },
    };
    mp_arg_val_t args[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all(n_args, pos_args, kw_args, MP_ARRAY_SIZE(allowed_args), allowed_args, args);

    mp_int_t mode = args[ARG_mode].u_int;
    mp_int_t pull = args[ARG_pull].u_obj == mp_const_none ? 0 : mp_obj_get_int(args[ARG_pull].u_obj);
    if (mode == -1) {
        if (pull == 0) {
            // Only a new output value, if anything.
            if (args[ARG_value].u_obj != mp_const_none) {
                mp_hal_pin_write(self, mp_obj_is_true(args[ARG_value].u_obj));
            }
            return mp_const_none;
        }
        mode = MODE_IN;
    }
    if (pull < 0 || pull > PULL_DOWN) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid pull"));
    }
    if (mode == MODE_IN && pull != 0) {
        mp_hal_pin_write(self, pull == PULL_UP);
        mp_hal_pin_config(self, CH32_GPIO_PULL);
        return mp_const_none;
    }
    if (pull != 0) {
        mp_raise_ValueError(MP_ERROR_TEXT("pull only available on inputs"));
    }
    switch (mode) {
        case MODE_IN:
            mp_hal_pin_input(self);
            break;
        case MODE_OUT:
        case MODE_OPEN_DRAIN:
            // Set the level first to avoid a glitch.
            if (args[ARG_value].u_obj != mp_const_none) {
                mp_hal_pin_write(self, mp_obj_is_true(args[ARG_value].u_obj));
            }
            mp_hal_pin_config(self, mode == MODE_OUT ? CH32_GPIO_OUT : CH32_GPIO_OUT_OD);
            break;
        case MODE_ANALOG:
            mp_hal_pin_config(self, CH32_GPIO_ANALOG);
            break;
        default:
            mp_raise_ValueError(MP_ERROR_TEXT("invalid mode"));
    }
    return mp_const_none;
}

// Pin(id, mode=None, pull=None, *, value=None)
mp_obj_t mp_pin_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, MP_OBJ_FUN_ARGS_MAX, true);
    const machine_pin_obj_t *self = machine_pin_find(args[0]);
    if (n_args > 1 || n_kw > 0) {
        mp_map_t kw_args;
        mp_map_init_fixed_table(&kw_args, n_kw, args + n_args);
        machine_pin_init_helper(self, n_args - 1, args + 1, &kw_args);
    }
    return MP_OBJ_FROM_PTR(self);
}

// pin([value])
static mp_obj_t machine_pin_call(mp_obj_t self_in, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 0, 1, false);
    const machine_pin_obj_t *self = MP_OBJ_TO_PTR(self_in);
    if (n_args == 0) {
        return MP_OBJ_NEW_SMALL_INT(mp_hal_pin_read(self));
    }
    mp_hal_pin_write(self, mp_obj_is_true(args[0]));
    return mp_const_none;
}

static mp_obj_t machine_pin_init(size_t n_args, const mp_obj_t *args, mp_map_t *kw_args) {
    return machine_pin_init_helper(MP_OBJ_TO_PTR(args[0]), n_args - 1, args + 1, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(machine_pin_init_obj, 1, machine_pin_init);

static mp_obj_t machine_pin_value(size_t n_args, const mp_obj_t *args) {
    return machine_pin_call(args[0], n_args - 1, 0, args + 1);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(machine_pin_value_obj, 1, 2, machine_pin_value);

static mp_obj_t machine_pin_on(mp_obj_t self_in) {
    mp_hal_pin_high((const machine_pin_obj_t *)MP_OBJ_TO_PTR(self_in));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(machine_pin_on_obj, machine_pin_on);

static mp_obj_t machine_pin_off(mp_obj_t self_in) {
    mp_hal_pin_low((const machine_pin_obj_t *)MP_OBJ_TO_PTR(self_in));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(machine_pin_off_obj, machine_pin_off);

static mp_obj_t machine_pin_toggle(mp_obj_t self_in) {
    const machine_pin_obj_t *self = MP_OBJ_TO_PTR(self_in);
    mp_hal_pin_write(self, !(self->gpio->OUTDR & self->mask));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(machine_pin_toggle_obj, machine_pin_toggle);

static IRQn_Type pin_irqn(uint32_t line) {
    return line < 5 ? EXTI0_IRQn + line : line < 10 ? EXTI9_5_IRQn : EXTI15_10_IRQn;
}

// Pin.irq(handler=None, trigger=IRQ_RISING|IRQ_FALLING, *, hard=False)
static mp_obj_t machine_pin_irq(size_t n_args, const mp_obj_t *pos_args, mp_map_t *kw_args) {
    enum { ARG_handler, ARG_trigger, ARG_hard };
    static const mp_arg_t allowed_args[] = {
        { MP_QSTR_handler, MP_ARG_OBJ, {.u_rom_obj = MP_ROM_NONE} },
        { MP_QSTR_trigger, MP_ARG_INT, {.u_int = IRQ_RISING | IRQ_FALLING} },
        { MP_QSTR_hard, MP_ARG_KW_ONLY | MP_ARG_BOOL, {.u_bool = false} },
    };
    const machine_pin_obj_t *self = MP_OBJ_TO_PTR(pos_args[0]);
    mp_arg_val_t args[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all(n_args - 1, pos_args + 1, kw_args, MP_ARRAY_SIZE(allowed_args), allowed_args, args);

    mp_int_t trigger = args[ARG_trigger].u_int;
    if (trigger < 1 || trigger > (IRQ_RISING | IRQ_FALLING)) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid trigger"));
    }
    mp_obj_t handler = args[ARG_handler].u_obj;
    uint32_t mask = self->mask;

    uint32_t state = MICROPY_BEGIN_ATOMIC_SECTION();
    EXTI->INTENR &= ~mask;
    MP_STATE_PORT(machine_pin_irq_callback)[self->pin] = handler;
    if (handler != mp_const_none) {
        uint32_t shift = (self->pin & 3) * 4;
        volatile uint32_t *cr = &AFIO->EXTICR[self->pin >> 2];
        *cr = (*cr & ~(0xfu << shift)) | self->port << shift;
        EXTI->RTENR = (EXTI->RTENR & ~mask) | (trigger & IRQ_RISING ? mask : 0);
        EXTI->FTENR = (EXTI->FTENR & ~mask) | (trigger & IRQ_FALLING ? mask : 0);
        pin_irq_hard = (pin_irq_hard & ~mask) | (args[ARG_hard].u_bool ? mask : 0);
        EXTI->INTFR = mask; // clear stale events
        EXTI->INTENR |= mask;
        NVIC_EnableIRQ(pin_irqn(self->pin));
    }
    MICROPY_END_ATOMIC_SECTION(state);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_KW(machine_pin_irq_obj, 1, machine_pin_irq);

// Called from the EXTI interrupt handlers.
void machine_pin_irq_handler(uint32_t lines) {
    uint32_t pending = EXTI->INTFR & EXTI->INTENR & lines;
    EXTI->INTFR = pending;
    for (uint32_t line = 0; pending; ++line, pending >>= 1) {
        if (!(pending & 1)) {
            continue;
        }
        mp_obj_t handler = MP_STATE_PORT(machine_pin_irq_callback)[line];
        uint32_t port = AFIO->EXTICR[line >> 2] >> ((line & 3) * 4) & 0xf;
        const machine_pin_obj_t *pin = pin_lookup(port, line);
        if (handler == MP_OBJ_NULL || pin == NULL) {
            continue;
        }
        if (mp_irq_dispatch(handler, MP_OBJ_FROM_PTR(pin), pin_irq_hard >> line & 1) < 0) {
            // The handler raised an exception: do not call it again.
            EXTI->INTENR &= ~(1u << line);
        }
    }
}

void machine_pin_irq_deinit_all(void) {
    EXTI->INTENR &= ~0xffffu;
    memset(MP_STATE_PORT(machine_pin_irq_callback), 0, sizeof(MP_STATE_PORT(machine_pin_irq_callback)));
}

static mp_uint_t machine_pin_ioctl(mp_obj_t self_in, mp_uint_t request, uintptr_t arg, int *errcode) {
    const machine_pin_obj_t *self = MP_OBJ_TO_PTR(self_in);
    switch (request) {
        case MP_PIN_READ:
            return mp_hal_pin_read(self);
        case MP_PIN_WRITE:
            mp_hal_pin_write(self, arg);
            return 0;
    }
    return -1;
}

static const mp_pin_p_t machine_pin_pin_p = {
    .ioctl = machine_pin_ioctl,
};

// Pin.board: one attribute per available pin.
#define PIN_COUNT_ONE(p, n) PIN_IDX_P##p##n,
enum { MICROPY_HW_PINS(PIN_COUNT_ONE) };
#define PIN_BOARD_ENTRY(p, n) { MP_ROM_QSTR(MP_QSTR_P##p##n), MP_ROM_PTR(&machine_pin_table[PIN_IDX_P##p##n]) },
static const mp_rom_map_elem_t machine_pin_board_locals_dict_table[] = {
    MICROPY_HW_PINS(PIN_BOARD_ENTRY)
};
static MP_DEFINE_CONST_DICT(machine_pin_board_locals_dict, machine_pin_board_locals_dict_table);
static MP_DEFINE_CONST_OBJ_TYPE(
    machine_pin_board_type,
    MP_QSTR_board,
    MP_TYPE_FLAG_NONE,
    locals_dict, &machine_pin_board_locals_dict
    );

static const mp_rom_map_elem_t machine_pin_locals_dict_table[] = {
    { MP_ROM_QSTR(MP_QSTR_init), MP_ROM_PTR(&machine_pin_init_obj) },
    { MP_ROM_QSTR(MP_QSTR_value), MP_ROM_PTR(&machine_pin_value_obj) },
    { MP_ROM_QSTR(MP_QSTR_on), MP_ROM_PTR(&machine_pin_on_obj) },
    { MP_ROM_QSTR(MP_QSTR_off), MP_ROM_PTR(&machine_pin_off_obj) },
    { MP_ROM_QSTR(MP_QSTR_high), MP_ROM_PTR(&machine_pin_on_obj) },
    { MP_ROM_QSTR(MP_QSTR_low), MP_ROM_PTR(&machine_pin_off_obj) },
    { MP_ROM_QSTR(MP_QSTR_toggle), MP_ROM_PTR(&machine_pin_toggle_obj) },
    { MP_ROM_QSTR(MP_QSTR_irq), MP_ROM_PTR(&machine_pin_irq_obj) },
    { MP_ROM_QSTR(MP_QSTR_board), MP_ROM_PTR(&machine_pin_board_type) },

    { MP_ROM_QSTR(MP_QSTR_IN), MP_ROM_INT(MODE_IN) },
    { MP_ROM_QSTR(MP_QSTR_OUT), MP_ROM_INT(MODE_OUT) },
    { MP_ROM_QSTR(MP_QSTR_OPEN_DRAIN), MP_ROM_INT(MODE_OPEN_DRAIN) },
    { MP_ROM_QSTR(MP_QSTR_ANALOG), MP_ROM_INT(MODE_ANALOG) },
    { MP_ROM_QSTR(MP_QSTR_PULL_UP), MP_ROM_INT(PULL_UP) },
    { MP_ROM_QSTR(MP_QSTR_PULL_DOWN), MP_ROM_INT(PULL_DOWN) },
    { MP_ROM_QSTR(MP_QSTR_IRQ_RISING), MP_ROM_INT(IRQ_RISING) },
    { MP_ROM_QSTR(MP_QSTR_IRQ_FALLING), MP_ROM_INT(IRQ_FALLING) },
};
static MP_DEFINE_CONST_DICT(machine_pin_locals_dict, machine_pin_locals_dict_table);

MP_DEFINE_CONST_OBJ_TYPE(
    machine_pin_type,
    MP_QSTR_Pin,
    MP_TYPE_FLAG_NONE,
    make_new, mp_pin_make_new,
    print, machine_pin_print,
    call, machine_pin_call,
    protocol, &machine_pin_pin_p,
    locals_dict, &machine_pin_locals_dict
    );
