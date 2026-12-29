/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 *
 * Reset code and interrupt vector table for CH32V20x_D6 (QingKe V4B).
 */

    .section .init, "ax", @progbits
    .global _start
    /* The chip boots from the alias at address 0.  Jump to the real address. */
_start:
    .option push
    .option norelax
    lui   t0, %hi(reset_handler)
    addi  t0, t0, %lo(reset_handler)
    jr    t0
    .option pop

    .section .text.reset_handler, "ax", @progbits
    .align 2
reset_handler:
    .option push
    .option norelax
    la    gp, __global_pointer$
    .option pop
    la    sp, _estack

    /* Copy .data */
    la    a0, _sidata
    la    a1, _sdata
    la    a2, _edata
    bgeu  a1, a2, 2f
1:  lw    t0, 0(a0)
    sw    t0, 0(a1)
    addi  a0, a0, 4
    addi  a1, a1, 4
    bltu  a1, a2, 1b
2:
    /* Clear .bss */
    la    a0, _sbss
    la    a1, _ebss
    bgeu  a0, a1, 2f
1:  sw    zero, 0(a0)
    addi  a0, a0, 4
    bltu  a0, a1, 1b
2:
    /* corecfgr: pipelining and branch prediction (value used by WCH) */
    li    t0, 0x1f
    csrw  0xbc0, t0
    /* intsyscr: no hardware stacking and no nesting, so that handlers can use
       the standard "interrupt" attribute, which any RISC-V GCC understands */
    csrw  0x804, zero
    /* Vectored interrupts; table entries are absolute addresses */
    la    t0, vector_table
    ori   t0, t0, 3
    csrw  mtvec, t0

    /* Stay in machine mode; main() enables interrupts */
    jal   main
1:  j     1b

    .section .text.default_handler, "ax", @progbits
    .align 2
default_handler:
    j     fault_handler

    .macro irq name
    .weak  \name
    .set   \name, default_handler
    .word  \name
    .endm

    .section .vector, "a", @progbits
    .align 2
    .global vector_table
vector_table:
    .word 0                         /* 0 */
    .word 0
    irq NMI_Handler                 /* 2 */
    irq HardFault_Handler           /* 3 */
    .word 0
    irq Ecall_M_Mode_Handler        /* 5 */
    .word 0
    .word 0
    irq Ecall_U_Mode_Handler        /* 8 */
    irq Break_Point_Handler         /* 9 */
    .word 0
    .word 0
    irq SysTick_Handler             /* 12 */
    .word 0
    irq SW_Handler                  /* 14 */
    .word 0
    irq WWDG_IRQHandler             /* 16 */
    irq PVD_IRQHandler
    irq TAMPER_IRQHandler
    irq RTC_IRQHandler
    irq FLASH_IRQHandler
    irq RCC_IRQHandler
    irq EXTI0_IRQHandler            /* 22 */
    irq EXTI1_IRQHandler
    irq EXTI2_IRQHandler
    irq EXTI3_IRQHandler
    irq EXTI4_IRQHandler
    irq DMA1_Channel1_IRQHandler    /* 27 */
    irq DMA1_Channel2_IRQHandler
    irq DMA1_Channel3_IRQHandler
    irq DMA1_Channel4_IRQHandler
    irq DMA1_Channel5_IRQHandler
    irq DMA1_Channel6_IRQHandler
    irq DMA1_Channel7_IRQHandler
    irq ADC1_2_IRQHandler           /* 34 */
    irq USB_HP_CAN1_TX_IRQHandler
    irq USB_LP_CAN1_RX0_IRQHandler
    irq CAN1_RX1_IRQHandler
    irq CAN1_SCE_IRQHandler
    irq EXTI9_5_IRQHandler          /* 39 */
    irq TIM1_BRK_IRQHandler
    irq TIM1_UP_IRQHandler
    irq TIM1_TRG_COM_IRQHandler
    irq TIM1_CC_IRQHandler
    irq TIM2_IRQHandler
    irq TIM3_IRQHandler
    irq TIM4_IRQHandler
    irq I2C1_EV_IRQHandler
    irq I2C1_ER_IRQHandler
    irq I2C2_EV_IRQHandler
    irq I2C2_ER_IRQHandler
    irq SPI1_IRQHandler
    irq SPI2_IRQHandler
    irq USART1_IRQHandler           /* 53 */
    irq USART2_IRQHandler
    irq USART3_IRQHandler
    irq EXTI15_10_IRQHandler        /* 56 */
    irq RTCAlarm_IRQHandler
    irq USBWakeUp_IRQHandler
    irq USBFS_IRQHandler
    irq USBFSWakeUp_IRQHandler
    irq UART4_IRQHandler
    irq DMA1_Channel8_IRQHandler    /* 62 */
