/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// Interrupt handlers other than SysTick (ch32_soc.c) and UART (uart.c).

#include "py/mphal.h"
#include "ch32_soc.h"
#include "uart.h"

#define IRQ_HANDLER(name) \
    void name(void) __attribute__((interrupt)); \
    void name(void)

// Entered from startup.S on any exception or unexpected interrupt.
void fault_handler(void) {
    uint32_t cause, epc, tval;
    __asm volatile ("csrr %0, mcause" : "=r" (cause));
    __asm volatile ("csrr %0, mepc" : "=r" (epc));
    __asm volatile ("csrr %0, mtval" : "=r" (tval));
    uint32_t regs[3] = { cause, epc, tval };
    uart_repl_write("\r\nFATAL: mcause/mepc/mtval", 26);
    for (int i = 0; i < 3; ++i) {
        uart_repl_write(" ", 1);
        for (int shift = 28; shift >= 0; shift -= 4) {
            uart_repl_write(&"0123456789abcdef"[(regs[i] >> shift) & 0xf], 1);
        }
    }
    uart_repl_write("\r\n", 2);
    while (!(USART1->STATR & USART_STATR_TC)) {
    }
    NVIC_SystemReset();
    for (;;) {
    }
}

IRQ_HANDLER(EXTI0_IRQHandler) {
    machine_pin_irq_handler(1 << 0);
}

IRQ_HANDLER(EXTI1_IRQHandler) {
    machine_pin_irq_handler(1 << 1);
}

IRQ_HANDLER(EXTI2_IRQHandler) {
    machine_pin_irq_handler(1 << 2);
}

IRQ_HANDLER(EXTI3_IRQHandler) {
    machine_pin_irq_handler(1 << 3);
}

IRQ_HANDLER(EXTI4_IRQHandler) {
    machine_pin_irq_handler(1 << 4);
}

IRQ_HANDLER(EXTI9_5_IRQHandler) {
    machine_pin_irq_handler(0x03e0);
}

IRQ_HANDLER(EXTI15_10_IRQHandler) {
    machine_pin_irq_handler(0xfc00);
}
