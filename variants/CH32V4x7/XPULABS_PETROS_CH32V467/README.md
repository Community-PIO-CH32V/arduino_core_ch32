# XPU Labs Petros CH32V467

XPU Labs' Petros board (sold by AnalogLamb): a CH32V467WEU6 (QFN68) with 8 MiB
PSRAM, 25 MHz and 32.768 kHz crystals, Ethernet with the chip's built-in
10/100 PHY, two USB high-speed ports (USBHS1, USBHS2) and an on-board WCH-LinkE
for uploading, debugging and a serial port.

In the Arduino IDE, choose **Board > XPU Labs Petros CH32V467**. Uploads go
through the on-board WCH-LinkE (**Upload method > WCH-SWD**). The CPU runs at
100 MHz by default, from the 200 MHz PLL; **Clock select** also offers
200 MHz, without `Wire`.

## Pins

The board labels its pins by port name, so sketches use `PA0` .. `PE12`; the
Arduino pin numbers follow the port order (PA0 = 0 .. PE12 = 51). The QFN68
package has PA0-PA15, PB0-PB15, PC0-PC5, PC10-PC15, PD2, PE0, PE1 and PE8-PE12.

| Function | Pins |
| --- | --- |
| `Serial` (without USB) / `Serial1`: the WCH-LinkE's serial port | USART1: PA9 TX, PA10 RX |
| `Serial2` | USART2: PA2 TX, PA3 RX |
| USBHS1 (TinyUSB), USBHS2 | PA11/PA12, PB6/PB7 |
| SWD (WCH-LinkE) | PA13, PA14 |
| 32.768 kHz crystal | PC14, PC15 |
| Ethernet socket LEDs (active high) | PE8 orange (`LED_BUILTIN`, activity), PE9 green (link) |
| BOOT1, BOOT0 | PB2, PE12 |
| A0-A15 | PA0-PA7, PB0, PB1, PC0-PC5 |
| DAC (`PIN_DAC0`, `PIN_DAC1`) | PA4, PA5 |
| `SPI` (SPI1) | PA5 SCK, PA6 MISO, PA7 MOSI, PA4 SS |
| `Wire` (I3C controller in I2C mode, 100 MHz only) | PB11 SDA, PB10 SCL |
| `Wire1` (I2C1) | PB9 SDA, PB8 SCL |

The board has no user LED or button; the red LED belongs to the WCH-LinkE and
RESET is the only button. While Ethernet runs, its driver owns the socket LEDs
(`PIN_ETH_LED_ACTIVITY`, `PIN_ETH_LED_LINK`).

## USB, Ethernet and PSRAM

With **USB support > Adafruit TinyUSB on USBHS1**, `Serial` is USB CDC on the
USBHS1 port and `Serial1` stays on the WCH-LinkE. The `Network` library's
examples use the RJ45 socket. The 8 MiB PSRAM is available through
`pmalloc()`/`pcalloc()` (see the `PSRAM` library).
