/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <alloca.h>
#include "mpconfigboard.h"

#define MICROPY_CONFIG_ROM_LEVEL            (MICROPY_CONFIG_ROM_LEVEL_CORE_FEATURES)

// Memory: there are only 20K of RAM.
#define MICROPY_ENABLE_GC                   (1)
#define MICROPY_GC_STACK_ENTRY_TYPE         uint16_t
#define MICROPY_ALLOC_GC_STACK_SIZE         (32)
#define MICROPY_ALLOC_PATH_MAX              (128)
#define MICROPY_ALLOC_PARSE_CHUNK_INIT      (32)
#define MICROPY_ALLOC_VSTR_GROWTH_SHIFT     (3)
#define MICROPY_STACK_CHECK_MARGIN          (768) // room for interrupt handlers
#define MICROPY_ENABLE_EMERGENCY_EXCEPTION_BUF (1)
#define MICROPY_EMERGENCY_EXCEPTION_BUF_SIZE (0)
#define MICROPY_QSTR_BYTES_IN_HASH          (1)
#define MICROPY_REPL_STDIN_BUFFER_MAX       (128)

// Language and compiler.
#define MICROPY_PERSISTENT_CODE_LOAD        (1)
#define MICROPY_LONGINT_IMPL                (MICROPY_LONGINT_IMPL_LONGLONG) // 64-bit integers
#define MICROPY_FLOAT_IMPL                  (MICROPY_FLOAT_IMPL_FLOAT)
#define MICROPY_ERROR_REPORTING             (MICROPY_ERROR_REPORTING_NORMAL)
#define MICROPY_USE_INTERNAL_ERRNO          (1)
#define MICROPY_USE_INTERNAL_PRINTF         (1)
#define MICROPY_PY_BUILTINS_COMPLEX         (0)
#define MICROPY_PY_BUILTINS_HELP_TEXT       ch32_help_text

// Features above the "core" level that are worth their size.
#define MICROPY_KBD_EXCEPTION               (1)
#define MICROPY_HELPER_REPL                 (1)
#define MICROPY_REPL_EMACS_KEYS             (1)
#define MICROPY_REPL_AUTO_INDENT            (1)
#define MICROPY_ENABLE_SOURCE_LINE          (1)
#define MICROPY_ENABLE_FINALISER            (1)
#define MICROPY_ENABLE_SCHEDULER            (1)
#define MICROPY_SCHEDULER_DEPTH             (8)
#define MICROPY_STACK_CHECK                 (1)
#define MICROPY_COMP_MODULE_CONST           (1)
#define MICROPY_COMP_TRIPLE_TUPLE_ASSIGN    (1)
#define MICROPY_COMP_RETURN_IF_EXPR         (1)
#define MICROPY_OPT_LOAD_ATTR_FAST_PATH     (1)
#define MICROPY_OPT_MAP_LOOKUP_CACHE        (1)
#define MICROPY_OPT_MAP_LOOKUP_CACHE_SIZE   (64)
#define MICROPY_STREAMS_NON_BLOCK           (1)
#define MICROPY_CAN_OVERRIDE_BUILTINS       (1)
#define MICROPY_MODULE_BUILTIN_INIT         (0)
#define MICROPY_PY_BUILTINS_BYTES_HEX       (1)
#define MICROPY_PY_BUILTINS_HELP            (1)
#define MICROPY_PY_BUILTINS_HELP_MODULES    (1)
#define MICROPY_PY_BUILTINS_INPUT           (1)
#define MICROPY_PY_BUILTINS_MEMORYVIEW      (1)
#define MICROPY_PY_BUILTINS_ROUND_INT       (1)
#define MICROPY_PY_BUILTINS_SLICE_ATTRS     (1)
#define MICROPY_PY_BUILTINS_STR_UNICODE     (1)
#define MICROPY_PY_FSTRINGS                 (1)
#define MICROPY_PY_ARRAY_SLICE_ASSIGN       (1)
#define MICROPY_PY_COLLECTIONS_DEQUE        (1)
#define MICROPY_PY_IO_BYTESIO               (1)
#define MICROPY_PY_MATH_CONSTANTS           (1)
#define MICROPY_PY_MICROPYTHON_MEM_INFO     (1)
#define MICROPY_PY_SYS_STDFILES             (1)
#define MICROPY_PY_SYS_MAXSIZE              (1)
#define MICROPY_PY_ERRNO                    (1)
#define MICROPY_PY_BINASCII                 (1)
#define MICROPY_PY_JSON                     (1)
#define MICROPY_PY_OS                       (1)
#define MICROPY_PY_OS_UNAME                 (1)
#define MICROPY_PY_RANDOM                   (1)
#define MICROPY_PY_RANDOM_EXTRA_FUNCS       (1)
#define MICROPY_PY_SELECT                   (1)
#define MICROPY_PY_TIME                     (1)
#define MICROPY_PY_MACHINE_PIN_BASE         (1)
#define MICROPY_PY_MACHINE_SIGNAL           (1)
#define MICROPY_PY_MACHINE_MEMX             (1)

// Modules that do not fit well in this chip.
#define MICROPY_PY_ASYNCIO                  (0)
#define MICROPY_PY_ASYNC_AWAIT              (0)
#ifndef MICROPY_PY_RE
#define MICROPY_PY_RE                       (0)
#endif
#define MICROPY_PY_CMATH                    (0)
#define MICROPY_PY_CRYPTOLIB                (0)
#define MICROPY_PY_DEFLATE                  (0)
#define MICROPY_PY_HASHLIB                  (0)
#define MICROPY_PY_TIME_GMTIME_LOCALTIME_MKTIME (0)
#define MICROPY_PY_TIME_TIME_TIME_NS        (0)
#define MICROPY_PY_UCTYPES                  (0)
#ifndef MICROPY_PY_FRAMEBUF
#define MICROPY_PY_FRAMEBUF                 (1)
#endif

#define MICROPY_PY_SYS_PLATFORM             "ch32"
#define MICROPY_PLATFORM_VERSION            "CH32V20x-EVT"
#define MICROPY_PY_OS_URANDOM               (0)
uint32_t mp_hal_get_random_seed(void);
#define MICROPY_PY_RANDOM_SEED_INIT_FUNC    (mp_hal_get_random_seed())
#define MICROPY_PY_ONEWIRE                  (1)

// Filesystem.
#define MICROPY_VFS                         (1)
#define MICROPY_READER_VFS                  (1)

// machine module.
#define MICROPY_PY_MACHINE                  (1)
#define MICROPY_PY_MACHINE_INCLUDEFILE      "ports/ch32/modmachine.c"
#define MICROPY_PY_MACHINE_RESET            (1)
#define MICROPY_PY_MACHINE_BARE_METAL_FUNCS (1)
#define MICROPY_PY_MACHINE_DISABLE_IRQ_ENABLE_IRQ (1)
#define MICROPY_PY_MACHINE_PIN_MAKE_NEW     mp_pin_make_new
#define MICROPY_PY_MACHINE_BITSTREAM        (1)
#define MICROPY_PY_MACHINE_PULSE            (1)
#define MICROPY_PY_MACHINE_DHT_READINTO     (1)
#define MICROPY_PY_MACHINE_SOFTI2C          (1)
#define MICROPY_PY_MACHINE_SOFTSPI          (1)
#define MICROPY_PY_MACHINE_SPI              (1)
#define MICROPY_PY_MACHINE_SPI_MSB          (0)
#define MICROPY_PY_MACHINE_SPI_LSB          (1)
#define MICROPY_PY_MACHINE_TIMER            (1)
#define MICROPY_SOFT_TIMER_TICKS_MS         systick_ms
#define MICROPY_PY_MACHINE_ADC              (1)
#define MICROPY_PY_MACHINE_ADC_INCLUDEFILE  "ports/ch32/machine_adc.c"
#define MICROPY_PY_MACHINE_ADC_READ_UV      (1)
#define MICROPY_PY_MACHINE_PWM              (1)
#define MICROPY_PY_MACHINE_PWM_INCLUDEFILE  "ports/ch32/machine_pwm.c"
#define MICROPY_PY_MACHINE_UART             (1)
#define MICROPY_PY_MACHINE_UART_INCLUDEFILE "ports/ch32/machine_uart.c"
#define MICROPY_PY_MACHINE_WDT              (1)
#define MICROPY_PY_MACHINE_WDT_INCLUDEFILE  "ports/ch32/machine_wdt.c"

#define MP_STATE_PORT                       MP_STATE_VM
#define MP_SSIZE_MAX                        (0x7fffffff)
#define MP_NEED_LOG2                        (1)
typedef long mp_off_t;
