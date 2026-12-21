// XPU Labs Petros CH32V467 (sold by AnalogLamb): CH32V467WEU6 (QFN68, 8 MB PSRAM),
// 25 MHz and 32.768 kHz crystals, Ethernet (built-in PHY), USBHS1 and USBHS2, and an
// on-board WCH-LinkE whose serial port is USART1 on PA9/PA10.
// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#define ADC_MODULE_ENABLED
#define DAC_MODULE_ENABLED
#define UART_MODULE_ENABLED
#define SPI_MODULE_ENABLED
#define I2C_MODULE_ENABLED
#define TIM_MODULE_ENABLED

// Every GPIO of the QFN68 package; digitalPin[] lists them in port order. The
// board labels its pins by port name, so sketches use PA0..PE12. The 16 analog
// pins are numbered A0..A15 (as in the other variants): analogRead() takes a
// number below NUM_ANALOG_INPUTS as A0..A15, not as a pin, and analogRead(PB0)
// needs PB0 == A8. digitalRead()/digitalWrite() take both kinds. Taken by the board: PA9/PA10 (USART1 to
// the WCH-LinkE), PA11/PA12 (USBHS1), PA13/PA14 (SWD), PB6/PB7 (USBHS2), PC14/PC15
// (32.768 kHz crystal), PE8/PE9 (Ethernet socket LEDs), PB2 (BOOT1), PE12 (BOOT0).
#define NUM_DIGITAL_PINS 52
#define NUM_ANALOG_INPUTS 16
#define ADC_RESOLUTION 12
#define PA0 PIN_A0
#define PA1 PIN_A1
#define PA2 PIN_A2
#define PA3 PIN_A3
#define PA4 PIN_A4
#define PA5 PIN_A5
#define PA6 PIN_A6
#define PA7 PIN_A7
#define PA8 8
#define PA9 9
#define PA10 10
#define PA11 11
#define PA12 12
#define PA13 13
#define PA14 14
#define PA15 15
#define PB0 PIN_A8
#define PB1 PIN_A9
#define PB2 18
#define PB3 19
#define PB4 20
#define PB5 21
#define PB6 22
#define PB7 23
#define PB8 24
#define PB9 25
#define PB10 26
#define PB11 27
#define PB12 28
#define PB13 29
#define PB14 30
#define PB15 31
#define PC0 PIN_A10
#define PC1 PIN_A11
#define PC2 PIN_A12
#define PC3 PIN_A13
#define PC4 PIN_A14
#define PC5 PIN_A15
#define PC10 38
#define PC11 39
#define PC12 40
#define PC13 41
#define PC14 42
#define PC15 43
#define PD2 44
#define PE0 45
#define PE1 46
#define PE8 47
#define PE9 48
#define PE10 49
#define PE11 50
#define PE12 51

// A0-A15 = ADC channels 0-15 (through analogInputPin[]):
// PA0, PA1, PA2, PA3, PA4, PA5, PA6, PA7, PB0, PB1, PC0, PC1, PC2, PC3, PC4, PC5

// No user LED or button on the board (the red LED belongs to the WCH-LinkE).
// The Ethernet socket's LEDs are active high: orange on PE8, green on PE9.
// LED_BUILTIN is the orange one. While Ethernet runs, its driver owns both.
#define LED_BUILTIN PE8
#define LED_ORANGE PE8
#define LED_GREEN PE9
#define PIN_ETH_LED_ACTIVITY PE_8
#define PIN_ETH_LED_LINK PE_9

// USART1 goes to the WCH-LinkE's serial port. Serial is USART1, or USB CDC with
// TinyUSB (then Serial1 is USART1).
#define BOARD_DEFAULT_SERIAL 1
#define PIN_SERIAL1_RX PA10
#define PIN_SERIAL1_TX PA9
#define PIN_SERIAL2_RX PA3
#define PIN_SERIAL2_TX PA2

#define PIN_DAC0 PA4
#define PIN_DAC1 PA5

#define PIN_SPI_SS PA4
#define PIN_SPI_MOSI PA7
#define PIN_SPI_MISO PA6
#define PIN_SPI_SCK PA5

// Wire: the I3C controller in I2C mode (needs HCLK 100 MHz); Wire1: I2C1.
#define PIN_WIRE_SDA PB11
#define PIN_WIRE_SCL PB10
#define PIN_WIRE1_SDA PB9
#define PIN_WIRE1_SCL PB8

#define TIMER_TONE TIM6
#define TIMER_SERVO TIM7

#ifndef USB_PRODUCT
#define USB_PRODUCT "XPU Labs Petros CH32V467"
#endif
#define SerialUSB SerialTinyUSB
