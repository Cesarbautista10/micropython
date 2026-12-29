/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

#include "py/builtin.h"

const char ch32_help_text[] =
    "MicroPython for CH32V203\n"
    "\n"
    "from machine import Pin, PWM, ADC, UART, SPI, SoftI2C, Timer, WDT\n"
    "Pin('PA0', Pin.OUT)      GPIO; see Pin.board\n"
    "PWM('PA0', freq=1000)    PA0-3, PA6-8, PB0, PB1, PB14, PB15\n"
    "ADC('PA1').read_u16()    PA0-7, PB0, PB1\n"
    "UART(2, 9600)            tx=PA2 rx=PA3\n"
    "SPI(1, 1000000)          sck=PA5 miso=PA6 mosi=PA7\n"
    "SoftI2C(scl, sda)        any pins, external pull-ups needed\n"
    "\n"
    "Files: boot.py and main.py run at boot.\n"
    "Ctrl-C interrupts, Ctrl-D soft resets, Ctrl-E is paste mode.\n"
    "help('modules') lists the modules.\n"
;
