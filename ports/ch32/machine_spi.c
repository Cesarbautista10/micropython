/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// SPI(1) in master mode: SCK=PA5, MISO=PA6, MOSI=PA7.  Chip select is any Pin.

#include "py/mphal.h"
#include "py/runtime.h"
#include "extmod/modmachine.h"

typedef struct _machine_spi_obj_t {
    mp_obj_base_t base;
    uint32_t baudrate; // actual
    uint8_t polarity;
    uint8_t phase;
    uint8_t firstbit;
} machine_spi_obj_t;

static machine_spi_obj_t machine_spi1_obj = { { &machine_spi_type }, 0, 0, 0, 0 };

static void machine_spi_print(const mp_print_t *print, mp_obj_t self_in, mp_print_kind_t kind) {
    machine_spi_obj_t *self = MP_OBJ_TO_PTR(self_in);
    mp_printf(print, "SPI(1, baudrate=%u, polarity=%u, phase=%u, bits=8, firstbit=%u, sck=PA5, mosi=PA7, miso=PA6)",
        self->baudrate, self->polarity, self->phase, self->firstbit);
}

static void machine_spi_init(mp_obj_base_t *self_in, size_t n_args, const mp_obj_t *pos_args, mp_map_t *kw_args) {
    enum { ARG_baudrate, ARG_polarity, ARG_phase, ARG_bits, ARG_firstbit };
    static const mp_arg_t allowed_args[] = {
        { MP_QSTR_baudrate, MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_polarity, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_phase, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_bits, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = 8} },
        { MP_QSTR_firstbit, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = -1} },
    };
    machine_spi_obj_t *self = (machine_spi_obj_t *)self_in;
    mp_arg_val_t args[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all(n_args, pos_args, kw_args, MP_ARRAY_SIZE(allowed_args), allowed_args, args);

    if (args[ARG_bits].u_int != 8) {
        mp_raise_ValueError(MP_ERROR_TEXT("bits must be 8"));
    }
    uint32_t baudrate = self->baudrate;
    if (args[ARG_baudrate].u_int != -1) {
        if (args[ARG_baudrate].u_int < 1) {
            mp_raise_ValueError(MP_ERROR_TEXT("invalid baudrate"));
        }
        baudrate = args[ARG_baudrate].u_int;
    }
    if (args[ARG_polarity].u_int != -1) {
        self->polarity = args[ARG_polarity].u_int & 1;
    }
    if (args[ARG_phase].u_int != -1) {
        self->phase = args[ARG_phase].u_int & 1;
    }
    if (args[ARG_firstbit].u_int != -1) {
        self->firstbit = args[ARG_firstbit].u_int & 1;
    }

    // Fastest clock that does not exceed the requested one: PCLK2 / (2 << br).
    uint32_t br = 0;
    while (br < 7 && (CH32_PCLK2_HZ >> (br + 1)) > baudrate) {
        ++br;
    }
    self->baudrate = CH32_PCLK2_HZ >> (br + 1);

    RCC->APB2PCENR |= RCC_APB2Periph_SPI1;
    SPI1->CTLR1 = 0;
    SPI1->CTLR2 = 0;
    uint32_t ctlr1 = SPI_CTLR1_MSTR | SPI_CTLR1_SSM | SPI_CTLR1_SSI | br << 3
        | (self->polarity ? SPI_CTLR1_CPOL : 0)
        | (self->phase ? SPI_CTLR1_CPHA : 0)
        | (self->firstbit == MICROPY_PY_MACHINE_SPI_LSB ? SPI_CTLR1_LSBFIRST : 0);
    SPI1->CTLR1 = ctlr1;
    SPI1->CTLR1 = ctlr1 | SPI_CTLR1_SPE;

    mp_hal_pin_config(machine_pin_find(MP_OBJ_NEW_SMALL_INT(5)), CH32_GPIO_AF);
    mp_hal_pin_config(machine_pin_find(MP_OBJ_NEW_SMALL_INT(6)), CH32_GPIO_FLOAT);
    mp_hal_pin_config(machine_pin_find(MP_OBJ_NEW_SMALL_INT(7)), CH32_GPIO_AF);
}

// SPI(1, baudrate=1000000, *, polarity=0, phase=0, bits=8, firstbit=SPI.MSB)
static mp_obj_t machine_spi_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, MP_OBJ_FUN_ARGS_MAX, true);
    if (mp_obj_get_int(args[0]) != 1) {
        mp_raise_ValueError(MP_ERROR_TEXT("only SPI(1) exists"));
    }
    machine_spi_obj_t *self = &machine_spi1_obj;
    self->baudrate = 1000000;
    self->polarity = 0;
    self->phase = 0;
    self->firstbit = MICROPY_PY_MACHINE_SPI_MSB;
    mp_map_t kw_args;
    mp_map_init_fixed_table(&kw_args, n_kw, args + n_args);
    machine_spi_init(&self->base, n_args - 1, args + 1, &kw_args);
    return MP_OBJ_FROM_PTR(self);
}

static void machine_spi_deinit(mp_obj_base_t *self_in) {
    SPI1->CTLR1 = 0;
    RCC->APB2PCENR &= ~RCC_APB2Periph_SPI1;
}

static void machine_spi_transfer(mp_obj_base_t *self_in, size_t len, const uint8_t *src, uint8_t *dest) {
    if (!(RCC->APB2PCENR & RCC_APB2Periph_SPI1)) {
        mp_raise_ValueError(MP_ERROR_TEXT("SPI not initialised"));
    }
    if (dest == NULL) {
        // Write only: keep the transmit buffer full and ignore what is received.
        while (len--) {
            while (!(SPI1->STATR & SPI_STATR_TXE)) {
            }
            SPI1->DATAR = *src++;
        }
        while (!(SPI1->STATR & SPI_STATR_TXE)) {
        }
        while (SPI1->STATR & SPI_STATR_BSY) {
        }
        // Clear RXNE and the overrun flag.
        (void)SPI1->DATAR;
        (void)SPI1->STATR;
    } else {
        while (len--) {
            SPI1->DATAR = *src++;
            while (!(SPI1->STATR & SPI_STATR_RXNE)) {
            }
            *dest++ = SPI1->DATAR;
        }
    }
}

static const mp_machine_spi_p_t machine_spi_p = {
    .init = machine_spi_init,
    .deinit = machine_spi_deinit,
    .transfer = machine_spi_transfer,
};

MP_DEFINE_CONST_OBJ_TYPE(
    machine_spi_type,
    MP_QSTR_SPI,
    MP_TYPE_FLAG_NONE,
    make_new, machine_spi_make_new,
    print, machine_spi_print,
    protocol, &machine_spi_p,
    locals_dict, &mp_machine_spi_locals_dict
    );
