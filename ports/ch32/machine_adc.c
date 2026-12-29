/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// This file is never compiled standalone, it's included directly from
// extmod/machine_adc.c via MICROPY_PY_MACHINE_ADC_INCLUDEFILE.

#include "py/mphal.h"

#define ADC_VREF_UV      (3300000) // VDDA is tied to the 3.3 V supply
#define ADC_CHANNEL_TEMP (16)
#define ADC_CHANNEL_VREF (17)

#define MICROPY_PY_MACHINE_ADC_CLASS_CONSTANTS \
    { MP_ROM_QSTR(MP_QSTR_CORE_TEMP), MP_ROM_INT(ADC_CHANNEL_TEMP) }, \
    { MP_ROM_QSTR(MP_QSTR_CORE_VREF), MP_ROM_INT(ADC_CHANNEL_VREF) }, \

struct _machine_adc_obj_t {
    mp_obj_base_t base;
    uint8_t channel;
};

static bool adc_ready;

static void adc_init(void) {
    if (adc_ready) {
        return;
    }
    RCC->APB2PCENR |= RCC_APB2Periph_ADC1;
    ADC1->CTLR1 = 0;
    ADC1->CTLR2 = ADC_ExternalTrigConv_None | ADC_TSVREFE; // software trigger
    ADC1->RSQR1 = 0; // one conversion
    // Longest sampling time (239.5 cycles, 20 us) for every channel.
    ADC1->SAMPTR1 = 0x00ffffff;
    ADC1->SAMPTR2 = 0x3fffffff;
    ADC1->CTLR2 |= ADC_ADON;
    mp_hal_delay_us(10);
    // Calibrate with the input buffer off.  The offset that the WCH library adds
    // to each reading is not used: on the CH32V203F8 the uncorrected readings
    // are right at GND, VDD and the internal reference, and the offset is not
    // even stable from one calibration to the next.
    ADC1->CTLR2 |= ADC_RSTCAL;
    while (ADC1->CTLR2 & ADC_RSTCAL) {
    }
    ADC1->CTLR2 |= ADC_CAL;
    while (ADC1->CTLR2 & ADC_CAL) {
    }
    ADC1->CTLR1 |= ADC_OutputBuffer_Enable;
    adc_ready = true;
}

static mp_int_t adc_read_raw(uint32_t channel) {
    ADC1->RSQR3 = channel;
    ADC1->CTLR2 |= ADC_EXTTRIG | ADC_SWSTART;
    while (!(ADC1->STATR & ADC_EOC)) {
    }
    return ADC1->RDATAR & 0xfff;
}

static void mp_machine_adc_print(const mp_print_t *print, mp_obj_t self_in, mp_print_kind_t kind) {
    machine_adc_obj_t *self = MP_OBJ_TO_PTR(self_in);
    mp_printf(print, "ADC(channel=%u)", self->channel);
}

// ADC(pin) or ADC(ADC.CORE_TEMP) or ADC(ADC.CORE_VREF)
static mp_obj_t mp_machine_adc_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 1, 1, false);
    mp_int_t channel = -1;
    if (mp_obj_is_int(args[0]) && mp_obj_get_int(args[0]) >= ADC_CHANNEL_TEMP) {
        channel = mp_obj_get_int(args[0]);
        if (channel > ADC_CHANNEL_VREF) {
            channel = -1;
        }
    } else {
        // PA0-PA7 are channels 0-7, PB0-PB1 are channels 8-9.
        mp_hal_pin_obj_t pin = mp_hal_get_pin_obj(args[0]);
        if (pin->port == 0 && pin->pin < 8) {
            channel = pin->pin;
        } else if (pin->port == 1 && pin->pin < 2) {
            channel = 8 + pin->pin;
        }
        if (channel >= 0) {
            mp_hal_pin_config(pin, CH32_GPIO_ANALOG);
        }
    }
    if (channel < 0) {
        mp_raise_ValueError(MP_ERROR_TEXT("pin has no ADC"));
    }
    adc_init();
    machine_adc_obj_t *self = mp_obj_malloc(machine_adc_obj_t, type);
    self->channel = channel;
    return MP_OBJ_FROM_PTR(self);
}

static mp_int_t mp_machine_adc_read_u16(machine_adc_obj_t *self) {
    mp_int_t raw = adc_read_raw(self->channel);
    return raw << 4 | raw >> 8;
}

static mp_int_t mp_machine_adc_read_uv(machine_adc_obj_t *self) {
    return (uint64_t)adc_read_raw(self->channel) * ADC_VREF_UV / 4095;
}
