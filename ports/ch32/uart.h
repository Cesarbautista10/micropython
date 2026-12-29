/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef MICROPY_INCLUDED_CH32_UART_H
#define MICROPY_INCLUDED_CH32_UART_H

#include <stdbool.h>
#include <stddef.h>
#include "py/ringbuf.h"
#include "ch32v20x.h"

// Set in USART2's receive interrupt; buf is NULL when the UART is not in use.
extern ringbuf_t uart2_rx_ringbuf;

// USART1 on PA9 (TX) and PA10 (RX) is reserved for the REPL.
void uart_repl_init(uint32_t baudrate);
int uart_repl_read(void); // -1 if empty
bool uart_repl_any(void);
void uart_repl_write(const char *str, size_t len);

#endif
