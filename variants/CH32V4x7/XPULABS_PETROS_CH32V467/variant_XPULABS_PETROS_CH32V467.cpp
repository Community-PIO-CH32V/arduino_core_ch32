// SPDX-License-Identifier: BSD-3-Clause
#include "ch32_def.h"
#include "pins_arduino.h"

const PinName digitalPin[] = {
    PA_0, PA_1, PA_2, PA_3, PA_4, PA_5, PA_6, PA_7,
    PA_8, PA_9, PA_10, PA_11, PA_12, PA_13, PA_14, PA_15,
    PB_0, PB_1, PB_2, PB_3, PB_4, PB_5, PB_6, PB_7,
    PB_8, PB_9, PB_10, PB_11, PB_12, PB_13, PB_14, PB_15,
    PC_0, PC_1, PC_2, PC_3, PC_4, PC_5, PC_10, PC_11,
    PC_12, PC_13, PC_14, PC_15, PD_2, PE_0, PE_1, PE_8,
    PE_9, PE_10, PE_11, PE_12,
};
const uint32_t analogInputPin[] = {0, 1, 2, 3, 4, 5, 6, 7, 16, 17, 32, 33, 34, 35, 36, 37};
static_assert(sizeof(digitalPin) / sizeof(digitalPin[0]) == NUM_DIGITAL_PINS,
              "pin count must match NUM_DIGITAL_PINS");
static_assert(sizeof(analogInputPin) / sizeof(analogInputPin[0]) == NUM_ANALOG_INPUTS,
              "analog pin count must match NUM_ANALOG_INPUTS");
