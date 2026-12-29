// CH32V203F8U6: QFN20, 224K flash (64K zero-wait), 20K RAM, no crystal pins.
#define MICROPY_HW_BOARD_NAME "CH32V203F8"
#define MICROPY_HW_MCU_NAME   "CH32V203F8U6"

// GPIOs available on the package.  PA11..PA14 are left out: they share their
// pads with SWDIO/SWCLK, and driving them would lock out the debug probe.
#define MICROPY_HW_PINS(X) \
    X(A, 0) X(A, 1) X(A, 2) X(A, 3) X(A, 4) X(A, 5) X(A, 6) X(A, 7) \
    X(A, 8) X(A, 9) X(A, 10) \
    X(B, 0) X(B, 1) X(B, 10) X(B, 11) X(B, 14) X(B, 15)

#define MICROPY_HW_UART_REPL_BAUD (115200)
