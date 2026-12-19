/**
 *******************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * This software component is licensed by WCH under BSD 3-Clause license,
 * the "License"; You may not use this file except in compliance with the
 * License. You may obtain a copy of the License at:
 *                        opensource.org/licenses/BSD-3-Clause
 *
 *******************************************************************************
 */

#include "pins_arduino.h"




// Digital PinName array
const PinName digitalPin[] = {
  PA_4,   //D0/A0     RXD3/AIN0
  PA_5,   //D1/A1     TXD3/AIN1
  PA_8,   //D2/A12    RXD1/AIN12
  PA_9,   //D3/A13    TMR0/TXD1/AIN13
  PA_10,  //D4        X32KI/TMR1
  PA_11,  //D5        X32KO/TMR2
  PA_12,  //D6/A2     SCS/PWM4/AIN2
  PA_13,  //D7/A3     SCK0/PWM5/AIN3
  PA_14,  //D8/A4     MOSI/TXD0_/AIN4
  PA_15,  //D9/A5     MISO/RXD0_/AIN5
  PB_4,   //D10       RXD0/PWM7
  PB_7,   //D11       TXD0/PWM9
  PB_10,  //D12       UD-/TMR1_
  PB_11,  //D13       UD+/TMR2_
  PB_12,  //D14       U2D-/SCS_/SDA/RXD1_ (5VT)
  PB_13,  //D15       U2D+/SCK0_/SCL/TXD1_ (5VT)
  PB_14,  //D16       TIO/MOSI_/PWM10 (5VT)
  PB_15,  //D17       TCK/MISO_ (5VT)
  PB_22,  //D18       TMR3/RXD2_
  PB_23   //D19       RST#/TMR0_/TXD2_/PWM11
};

// Analog (Ax) pin number array: Ax is ADC channel AINx
const uint32_t analogInputPin[] = {
  0, // A0, PA4
  1, // A1, PA5
  6, // A2, PA12
  7, // A3, PA13
  8, // A4, PA14
  9, // A5, PA15
  0xFFFFFFFF, // A6 (PA3) not on this package
  0xFFFFFFFF, // A7 (PA2) not on this package
  0xFFFFFFFF, // A8 (PA1) not on this package
  0xFFFFFFFF, // A9 (PA0) not on this package
  0xFFFFFFFF, // A10 (PA6) not on this package
  0xFFFFFFFF, // A11 (PA7) not on this package
  2, // A12, PA8
  3 // A13, PA9
};

