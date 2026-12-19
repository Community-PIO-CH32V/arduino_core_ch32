/*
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
#pragma once

/* ENABLE Peripherals */
#define                         ADC_MODULE_ENABLED
#define                         UART_MODULE_ENABLED
#define                         SPI_MODULE_ENABLED
#define                         I2C_MODULE_ENABLED
// #define                         TIM_MODULE_ENABLED
#define                         PWM_MODULE_ENABLED   // analogWrite: PWM4-11, TMR0-3 (CH5xx)


/* CH582F Pins (CH583 datasheet) */
#define PA4                     PIN_A0
#define PA5                     PIN_A1
#define PA8                     PIN_A12
#define PA9                     PIN_A13
#define PA10                    4
#define PA11                    5
#define PA12                    PIN_A2
#define PA13                    PIN_A3
#define PA14                    PIN_A4
#define PA15                    PIN_A5
#define PB4                     10
#define PB7                     11
#define PB10                    12
#define PB11                    13
#define PB12                    14
#define PB13                    15
#define PB14                    16
#define PB15                    17
#define PB22                    18
#define PB23                    19

// Alternate pins number
// (none)

#define NUM_DIGITAL_PINS        20
#define NUM_ANALOG_INPUTS       14
// #define ADC_CTLR_ADCAL          
#define ADC_RESOLUTION          12


// On-board LED pin number
#ifndef LED_BUILTIN
  #define LED_BUILTIN           PNUM_NOT_DEFINED
#endif



// On-board user button
#ifndef USER_BTN
  #define USER_BTN              PNUM_NOT_DEFINED
#endif

// SPI definitions
#ifndef PIN_SPI_SS
  #define PIN_SPI_SS            PA12
#endif
#ifndef PIN_SPI_SS1
  #define PIN_SPI_SS1           PNUM_NOT_DEFINED
#endif
#ifndef PIN_SPI_SS2
  #define PIN_SPI_SS2           PNUM_NOT_DEFINED
#endif
#ifndef PIN_SPI_SS3
  #define PIN_SPI_SS3           PNUM_NOT_DEFINED
#endif

#ifndef PIN_SPI_MOSI
  #define PIN_SPI_MOSI          PA14
#endif
#ifndef PIN_SPI_MISO
  #define PIN_SPI_MISO          PA15
#endif
#ifndef PIN_SPI_SCK
  #define PIN_SPI_SCK           PA13
#endif

// I2C definitions
#ifndef PIN_WIRE_SDA
  #define PIN_WIRE_SDA          PB12
#endif
#ifndef PIN_WIRE_SCL
  #define PIN_WIRE_SCL          PB13
#endif

// Timer Definitions
// Use TIM6/TIM7 when possible as servo and tone don't need GPIO output pin
#ifndef TIMER_TONE
  #define TIMER_TONE            TIM3
#endif
#ifndef TIMER_SERVO
  #define TIMER_SERVO           TIM2
#endif


// UART Definitions
// Serial1..4 = the chip's UART0..3 (the PinMaps name them USART1..4)
//    RX: PB4=RX0, PA8=RX1, PB22=RX2 (remap), PA4=RX3
//    TX: PB7=TX0, PA9=TX1, PB23=TX2 (remap), PA5=TX3
// PB23 is also RST#: TX2 works only with the reset pin disabled in the
// option bytes (RB_CFG_RESET_EN).
// Default: UART1 on PA9/PA8, WCH's debug UART on the EVT boards.
#ifndef BOARD_DEFAULT_SERIAL
  #define BOARD_DEFAULT_SERIAL 2
#endif

// Default pins for each hardware serial port.
#ifndef PIN_SERIAL1_RX
  #define PIN_SERIAL1_RX     PB4
#endif
#ifndef PIN_SERIAL1_TX
  #define PIN_SERIAL1_TX     PB7
#endif
// remapped: Serial1_2 = UART0 on PA14/PA15, Serial2_2 = UART1 on PB13/PB12
// (IDE menu, or -DSERIAL_UART_PINMAP=2)
#ifndef PIN_SERIAL1_2_RX
  #define PIN_SERIAL1_2_RX   PA15
#endif
#ifndef PIN_SERIAL1_2_TX
  #define PIN_SERIAL1_2_TX   PA14
#endif
#ifndef PIN_SERIAL2_RX
  #define PIN_SERIAL2_RX     PA8
#endif
#ifndef PIN_SERIAL2_TX
  #define PIN_SERIAL2_TX     PA9
#endif
#ifndef PIN_SERIAL2_2_RX
  #define PIN_SERIAL2_2_RX   PB12
#endif
#ifndef PIN_SERIAL2_2_TX
  #define PIN_SERIAL2_2_TX   PB13
#endif
#ifndef PIN_SERIAL3_RX
  #define PIN_SERIAL3_RX     PB22
#endif
#ifndef PIN_SERIAL3_TX
  #define PIN_SERIAL3_TX     PB23
#endif
#ifndef PIN_SERIAL4_RX
  #define PIN_SERIAL4_RX     PA4
#endif
#ifndef PIN_SERIAL4_TX
  #define PIN_SERIAL4_TX     PA5
#endif

/*----------------------------------------------------------------------------
 *        Arduino objects - C++ only
 *----------------------------------------------------------------------------*/

#ifdef __cplusplus
  // These serial port names are intended to allow libraries and architecture-neutral
  // sketches to automatically default to the correct port name for a particular type
  // of use.  For example, a GPS module would normally connect to SERIAL_PORT_HARDWARE_OPEN,
  // the first hardware serial port whose RX/TX pins are not dedicated to another use.
  //
  // SERIAL_PORT_MONITOR        Port which normally prints to the Arduino Serial Monitor
  //
  // SERIAL_PORT_USBVIRTUAL     Port which is USB virtual serial
  //
  // SERIAL_PORT_LINUXBRIDGE    Port which connects to a Linux system via Bridge library
  //
  // SERIAL_PORT_HARDWARE       Hardware serial port, physical RX & TX pins.
  //
  // SERIAL_PORT_HARDWARE_OPEN  Hardware serial ports which are open for use.  Their RX & TX
  //                            pins are NOT connected to anything by default.
  #ifndef SERIAL_PORT_MONITOR
    #define SERIAL_PORT_MONITOR   Serial
  #endif
  #ifndef SERIAL_PORT_HARDWARE
    #define SERIAL_PORT_HARDWARE  Serial
  #endif
#endif


