/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// REPL on USART1, and receive interrupts for both UARTs.

#include "py/mphal.h"
#include "py/runtime.h"
#include "uart.h"

// Larger than the window that the raw-paste REPL grants to the host.
static uint8_t repl_rx_buf[MICROPY_REPL_STDIN_BUFFER_MAX * 2 + 1];
static ringbuf_t repl_rx = { repl_rx_buf, sizeof(repl_rx_buf), 0, 0 };

ringbuf_t uart2_rx_ringbuf;

void uart_repl_init(uint32_t baudrate) {
    RCC->APB2PCENR |= RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1;
    // PA9: alternate push-pull; PA10: input with pull-up.
    GPIOA->BSHR = GPIO_BSHR_BS9 | GPIO_BSHR_BS10;
    GPIOA->CFGHR = (GPIOA->CFGHR & ~0x00000ff0) | CH32_GPIO_AF << 4 | CH32_GPIO_PULL << 8;
    USART1->BRR = (CH32_PCLK2_HZ + baudrate / 2) / baudrate;
    USART1->CTLR1 = USART_CTLR1_UE | USART_CTLR1_TE | USART_CTLR1_RE | USART_CTLR1_RXNEIE;
    NVIC_EnableIRQ(USART1_IRQn);
}

int uart_repl_read(void) {
    return ringbuf_get(&repl_rx);
}

bool uart_repl_any(void) {
    return ringbuf_avail(&repl_rx) != 0;
}

void uart_repl_write(const char *str, size_t len) {
    while (len--) {
        while (!(USART1->STATR & USART_STATR_TXE)) {
        }
        USART1->DATAR = (uint8_t)*str++;
    }
}

void USART1_IRQHandler(void) __attribute__((interrupt));
void USART1_IRQHandler(void) {
    // Reading STATR then DATAR also clears the overrun flag.
    while (USART1->STATR & (USART_STATR_RXNE | USART_STATR_ORE)) {
        int c = USART1->DATAR & 0xff;
        if (c == mp_interrupt_char) {
            mp_sched_keyboard_interrupt();
        } else {
            ringbuf_put(&repl_rx, c);
        }
    }
}

void USART2_IRQHandler(void) __attribute__((interrupt));
void USART2_IRQHandler(void) {
    while (USART2->STATR & (USART_STATR_RXNE | USART_STATR_ORE)) {
        // The parity bit, if any, is received as the most significant bit.
        uint8_t mask = (USART2->CTLR1 & (USART_CTLR1_PCE | USART_CTLR1_M)) == USART_CTLR1_PCE ? 0x7f : 0xff;
        uint8_t c = USART2->DATAR & mask;
        if (uart2_rx_ringbuf.buf != NULL) {
            ringbuf_put(&uart2_rx_ringbuf, c);
        }
    }
}
