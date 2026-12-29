/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// This file is never compiled standalone, it's included directly from
// extmod/machine_uart.c via MICROPY_PY_MACHINE_UART_INCLUDEFILE.
//
// Only UART(2) is available: TX=PA2, RX=PA3.  USART1 is the REPL.

#include "py/mperrno.h"
#include "py/mphal.h"
#include "ports/ch32/uart.h"

#define MICROPY_PY_MACHINE_UART_CLASS_CONSTANTS

struct _machine_uart_obj_t {
    mp_obj_base_t base;
    uint32_t baudrate;
    uint16_t timeout; // ms to wait for the first character
    uint16_t timeout_char; // ms to wait between characters
    uint16_t rxbuf;
    uint8_t bits;
    int8_t parity; // -1 none, 0 even, 1 odd
    uint8_t stop;
    bool active;
};

static machine_uart_obj_t machine_uart2_obj;

MP_REGISTER_ROOT_POINTER(uint8_t *machine_uart2_rx_buf);

static void mp_machine_uart_print(const mp_print_t *print, mp_obj_t self_in, mp_print_kind_t kind) {
    machine_uart_obj_t *self = MP_OBJ_TO_PTR(self_in);
    mp_printf(print, "UART(2, baudrate=%u, bits=%u, parity=", self->baudrate, self->bits);
    if (self->parity < 0) {
        mp_print_str(print, "None");
    } else {
        mp_printf(print, "%d", self->parity);
    }
    mp_printf(print, ", stop=%u, tx=PA2, rx=PA3, rxbuf=%u, timeout=%u, timeout_char=%u)",
        self->stop, self->rxbuf, self->timeout, self->timeout_char);
}

static void mp_machine_uart_deinit(machine_uart_obj_t *self) {
    if (self->active) {
        NVIC_DisableIRQ(USART2_IRQn);
        USART2->CTLR1 = 0;
        uart2_rx_ringbuf.buf = NULL;
        MP_STATE_PORT(machine_uart2_rx_buf) = NULL;
        self->active = false;
    }
}

void machine_uart_deinit_all(void) {
    mp_machine_uart_deinit(&machine_uart2_obj);
}

static void mp_machine_uart_init_helper(machine_uart_obj_t *self, size_t n_args, const mp_obj_t *pos_args, mp_map_t *kw_args) {
    enum { ARG_baudrate, ARG_bits, ARG_parity, ARG_stop, ARG_rxbuf, ARG_timeout, ARG_timeout_char };
    static const mp_arg_t allowed_args[] = {
        { MP_QSTR_baudrate, MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_bits, MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_parity, MP_ARG_OBJ, {.u_rom_obj = MP_ROM_INT(-1)} },
        { MP_QSTR_stop, MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_rxbuf, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_timeout, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = -1} },
        { MP_QSTR_timeout_char, MP_ARG_KW_ONLY | MP_ARG_INT, {.u_int = -1} },
    };
    mp_arg_val_t args[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all(n_args, pos_args, kw_args, MP_ARRAY_SIZE(allowed_args), allowed_args, args);

    // Arguments that are not given keep their value.
    machine_uart_obj_t cfg = *self;
    if (args[ARG_baudrate].u_int != -1) {
        cfg.baudrate = args[ARG_baudrate].u_int;
    }
    if (args[ARG_bits].u_int != -1) {
        cfg.bits = args[ARG_bits].u_int;
    }
    if (args[ARG_parity].u_obj == mp_const_none) {
        cfg.parity = -1;
    } else if (args[ARG_parity].u_obj != MP_OBJ_NEW_SMALL_INT(-1)) {
        cfg.parity = mp_obj_get_int(args[ARG_parity].u_obj) & 1;
    }
    if (args[ARG_stop].u_int != -1) {
        cfg.stop = args[ARG_stop].u_int;
    }
    if (args[ARG_rxbuf].u_int != -1) {
        cfg.rxbuf = MAX(16, MIN(4096, args[ARG_rxbuf].u_int));
    }
    if (args[ARG_timeout].u_int != -1) {
        cfg.timeout = args[ARG_timeout].u_int;
    }
    if (args[ARG_timeout_char].u_int != -1) {
        cfg.timeout_char = args[ARG_timeout_char].u_int;
    }

    uint32_t brr = cfg.baudrate == 0 ? 0 : (CH32_PCLK1_HZ + cfg.baudrate / 2) / cfg.baudrate;
    if (brr < 16 || brr > 0xffff) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid baudrate"));
    }
    // The hardware frame is 8 or 9 bits long, including parity.
    uint32_t frame = cfg.bits + (cfg.parity >= 0);
    if (cfg.bits > 8 || frame < 8 || cfg.stop < 1 || cfg.stop > 2) {
        mp_raise_ValueError(MP_ERROR_TEXT("unsupported bits/parity/stop"));
    }

    // Allocate before touching the hardware.
    uint8_t *buf = m_new(uint8_t, cfg.rxbuf + 1);
    mp_machine_uart_deinit(self);
    cfg.active = true;
    *self = cfg;
    MP_STATE_PORT(machine_uart2_rx_buf) = buf;
    uart2_rx_ringbuf = (ringbuf_t) { buf, cfg.rxbuf + 1, 0, 0 };

    RCC->APB1PCENR |= RCC_APB1Periph_USART2;
    USART2->CTLR2 = cfg.stop == 2 ? 2 << 12 : 0;
    USART2->CTLR3 = 0;
    USART2->BRR = brr;
    USART2->CTLR1 = USART_CTLR1_UE | USART_CTLR1_TE | USART_CTLR1_RE | USART_CTLR1_RXNEIE
        | (frame == 9 ? USART_CTLR1_M : 0)
        | (cfg.parity >= 0 ? USART_CTLR1_PCE : 0)
        | (cfg.parity == 1 ? USART_CTLR1_PS : 0);
    mp_hal_pin_obj_t tx = machine_pin_find(MP_OBJ_NEW_SMALL_INT(2));
    mp_hal_pin_obj_t rx = machine_pin_find(MP_OBJ_NEW_SMALL_INT(3));
    mp_hal_pin_config(tx, CH32_GPIO_AF);
    mp_hal_pin_high(rx); // pull-up
    mp_hal_pin_config(rx, CH32_GPIO_PULL);
    NVIC_EnableIRQ(USART2_IRQn);
}

// UART(2, baudrate=9600, bits=8, parity=None, stop=1, *, rxbuf=128, timeout=0, timeout_char=2)
static mp_obj_t mp_machine_uart_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, MP_OBJ_FUN_ARGS_MAX, true);
    mp_int_t id = mp_obj_get_int(args[0]);
    if (id == 1) {
        mp_raise_ValueError(MP_ERROR_TEXT("UART(1) is used by the REPL"));
    } else if (id != 2) {
        mp_raise_msg_varg(&mp_type_ValueError, MP_ERROR_TEXT("UART(%d) doesn't exist"), id);
    }
    machine_uart_obj_t *self = &machine_uart2_obj;
    mp_machine_uart_deinit(self);
    *self = (machine_uart_obj_t) {
        .base = { &machine_uart_type },
        .baudrate = 9600, .bits = 8, .parity = -1, .stop = 1,
        .rxbuf = 128, .timeout = 0, .timeout_char = 2,
    };
    mp_map_t kw_args;
    mp_map_init_fixed_table(&kw_args, n_kw, args + n_args);
    mp_machine_uart_init_helper(self, n_args - 1, args + 1, &kw_args);
    return MP_OBJ_FROM_PTR(self);
}

static mp_int_t mp_machine_uart_any(machine_uart_obj_t *self) {
    return self->active ? ringbuf_avail(&uart2_rx_ringbuf) : 0;
}

static bool mp_machine_uart_txdone(machine_uart_obj_t *self) {
    return !self->active || (USART2->STATR & USART_STATR_TC);
}

static mp_uint_t mp_machine_uart_read(mp_obj_t self_in, void *buf_in, mp_uint_t size, int *errcode) {
    machine_uart_obj_t *self = MP_OBJ_TO_PTR(self_in);
    uint8_t *dest = buf_in;
    if (!self->active) {
        *errcode = MP_EIO;
        return MP_STREAM_ERROR;
    }
    mp_uint_t start = mp_hal_ticks_ms();
    mp_uint_t timeout = self->timeout;
    mp_uint_t n = 0;
    while (n < size) {
        int c = ringbuf_get(&uart2_rx_ringbuf);
        if (c >= 0) {
            dest[n++] = c;
            start = mp_hal_ticks_ms();
            timeout = self->timeout_char;
        } else if (timeout == 0 || mp_hal_ticks_ms() - start > timeout) {
            break;
        } else {
            mp_event_handle_nowait();
            if (!self->active) {
                break; // deinitialised by a callback
            }
        }
    }
    if (n == 0 && size != 0) {
        *errcode = MP_EAGAIN;
        return MP_STREAM_ERROR;
    }
    return n;
}

static mp_uint_t mp_machine_uart_write(mp_obj_t self_in, const void *buf_in, mp_uint_t size, int *errcode) {
    machine_uart_obj_t *self = MP_OBJ_TO_PTR(self_in);
    const uint8_t *src = buf_in;
    for (mp_uint_t i = 0; i < size; ++i) {
        while (self->active && !(USART2->STATR & USART_STATR_TXE)) {
            mp_event_handle_nowait();
        }
        if (!self->active) {
            *errcode = MP_EIO;
            return MP_STREAM_ERROR;
        }
        USART2->DATAR = src[i];
    }
    return size;
}

static mp_uint_t mp_machine_uart_ioctl(mp_obj_t self_in, mp_uint_t request, uintptr_t arg, int *errcode) {
    machine_uart_obj_t *self = MP_OBJ_TO_PTR(self_in);
    if (request == MP_STREAM_POLL) {
        mp_uint_t ret = 0;
        if ((arg & MP_STREAM_POLL_RD) && mp_machine_uart_any(self)) {
            ret |= MP_STREAM_POLL_RD;
        }
        if ((arg & MP_STREAM_POLL_WR) && self->active && (USART2->STATR & USART_STATR_TXE)) {
            ret |= MP_STREAM_POLL_WR;
        }
        return ret;
    } else if (request == MP_STREAM_FLUSH) {
        while (!mp_machine_uart_txdone(self)) {
            mp_event_handle_nowait();
        }
        return 0;
    }
    *errcode = MP_EINVAL;
    return MP_STREAM_ERROR;
}
