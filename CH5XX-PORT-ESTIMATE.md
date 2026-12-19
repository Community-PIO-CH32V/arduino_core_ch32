# CH57x/CH58x in this core: what it would take

Exploration on branch `explore/ch5xx`, 2026-12-19. Base: #239 (CH32V20x
SDK V2.5) + #241 (ArduinoBLE for the CH32V208) + #240 (Wire STOP fix).
Chips: CH570/CH572 (QingKe V3C), CH571/CH573 (V3A), CH582/CH583 (V4A).

## Done on this branch

WCH's SDK files for the three families, latest releases, via `wch_sdk.py`
(`check`: ok for all 11 families). No core changes, so nothing builds them yet.

| Family | `system/` | Release | Source |
|---|---|---|---|
| CH582/CH583 | `CH58x` | CH583EVT V2.4 (2025-08-14) | openwch/ch583 bd508ad |
| CH570/CH572 | `CH572` | CH572EVT V1.5 (2026-10-17) | openwch/ch570 432b527 |
| CH571/CH573 | `CH573` | CH573EVT V2.6 (2025-04-17) | WCH zip, imported in commit ff386f8 (`history` source: WCH has no GitHub repository for the CH573) |

Deqing's core has CH583EVT V2.4 too; its CH572 files are older (`CH572SFR.h`
differs from V1.5 in 40 lines), its CH573 files are renamed (`CH573_*`)
and changed. The CH573 tag is built from a commit on this branch: the branch must
be merged with a merge commit, not squashed, or the `history` source loses
its commit.

## The starting point

Deqing Sun's fork (`pio/deqingsun-ch57x` in our fork) runs the CH570/572/573
and CH582/583. Its core changes are small: 26 files, +376/−42, on top of
the openwch core of 2024-09-30. The rest is a CH32-style compatibility layer
per chip (`system/<chip>/USER/<chip>.h/.c`, ~1100 lines, CH58x = copy of
CH573): `GPIO_TypeDef`, `USART_*`, `TIM_*`, `ADC_*`, `EXTI_*` and RCC stubs
over the CH5xx registers, so the core's CH32 code paths run unchanged.

Since that base the community core has moved on by 432 commits (+3632/−1232
in `cores/`, Wire, SPI, EEPROM), so Deqing's changes have to be redone on the
current code, not merged.

What Deqing's core does **not** have (built for the CH582F here):

| | Deqing core | Why |
|---|---|---|
| digitalRead/Write, pinMode, attachInterrupt | yes | compat layer |
| Serial (UART0–3) | yes | compat layer, 16550-style UART |
| analogRead | yes | compat layer |
| millis/micros/delay | yes | per-QingKe SysTick code in `clock.c` |
| analogWrite / HardwareTimer / tone | **no** | `PinMap_TIM` commented out; analogWrite is digital |
| Wire | **no** | `unknown type name 'I2C_TypeDef'` |
| SPI | **no** | `unknown type name 'SPI_TypeDef'` |
| EEPROM | **no** | `'OB' was not declared` |
| USB | SimpleUsbSerial | own library, not TinyUSB |
| BLE | CHxxxBlePeripheral | own wrapper, `startBle()` never returns |

## Findings that make it cheaper than it looks

- **Pins.** The core already has the 5-bit pin encoding of the CH32X035
  (`PA_16`… , `CH_PIN() & 0x1F`). PB0–PB23 fit without changes to the
  pin layer.
- **I2C is the CH32's I2C.** CH58x and CH572 have the CH32 I2C block at
  0x40004800: same registers (CTRL1/2, OADDR1/2, DATAR, STAR1/2, CKCFGR,
  RTR), same bits (PE 0x0001, START 0x0100, STOP 0x0200, ACK 0x0400,
  SWRST 0x8000). WCH's `CH58x_i2c.c` has the CH32 SPL's function names
  (28 of 28), just without the `I2Cx` argument (one instance). So `twi.c`
  can stay as it is with an `I2C_TypeDef` at 0x40004800 and the CH32 SPL
  `i2c.c`. The #240 STOP fix applies there too. The CH573 has no I2C.
- **TinyUSB.** Upstream TinyUSB supports the CH582/CH583 as a device
  (`OPT_MCU_CH583`, shared `dcd_wch_usbfs.c`), and the Adafruit_TinyUSB
  commit the core pins (ef60331, 2026-11-20) already contains it. Missing:
  the Arduino glue in Adafruit's `ports/ch32` (USB IRQ handler, USB clock,
  `CFG_TUSB_MCU`), ~30 lines, upstream PR to Adafruit. The CH573/CH572 USB
  block is the same family but not listed in TinyUSB (untested).
- **BLE.** Same TI-derived host stack as the CH32V208. Of the 56 stack
  functions ArduinoBLE calls, the CH58x library (V2.1) lacks 4 and the
  CH573 library (V2.2) lacks 5 (`GAPBondMgr_LinkEst`,
  `GAPBondMgr_ResolveAddr`, `GAP_TerminateAuth`, `tmos_snv_write`; CH573
  also `GAPBondMgr_EccInit`, so no LE Secure Connections). The CH572 ships
  only a peripheral library (`libCH572BLE_PERI.a`): no central role, no
  GATT client, no ECC, 17 calls missing.

## Hardware differences that need new code

| Area | CH32 (today) | CH5xx |
|---|---|---|
| Clock | RCC, HSI/HSE/PLL | `SetSysClock()`, 32 MHz crystal + PLL; no peripheral clock gates for most blocks |
| SysTick | one layout per family, counts up | V3A: 32-bit halves, down; V3C: CNT +8, down; V4A: 64-bit, up |
| GPIO | CFGLR/CFGHR mode nibbles | DIR, PU, PD_DRV bit registers, 24 pins/port, `R16_PIN_ALTERNATE` remaps |
| Pin interrupts | EXTI + AFIO EXTICR | per-port INT_EN/INT_MODE/INT_IF, one IRQ per port |
| UART | USART SPL | 16550-style, 4 UARTs (CH572: 1) |
| Timers/PWM | TIMx with 4 channels | TMR0–3: one PWM/capture output each; PWM4–11: separate 8/16-bit PWM block with shared period |
| ADC | ADC1 SPL | own ADC, differential, PGA, calibration; CH572 has none (comparator only) |
| SPI | SPI SPL | own SPI0 (CH58x also SPI1 master), FIFO, simple divider |
| Flash/EEPROM | FLASH regs + OB | 32 KB data flash through the ISP ROM lib (`libISP5xx.a`, `EEPROM_*`) |

## Effort per area

Rough sizes for a first version, in working days for one developer who knows
the core, plus hardware tests on CH582F, CH573 and CH570/572 boards.

| Area | Approach | Size | Days |
|---|---|---|---|
| SDK files | done here | — | 0 |
| Builder / boards (platform + `boards.txt`, `makeboards`) | port what the PlatformIO builder does for the Deqing core: `-march` per QingKe, `-msave-restore`, `libISP*.a`, `F_CPU`/`FREQ_SYS` = 60 MHz, highcode section on CH572 | small | 1–2 |
| Startup, clock, SysTick, `hw_config` | Deqing's per-QingKe code onto current `clock.c`; C++ constructors via patch to WCH's startup | small | 1–2 |
| Compat layer (GPIO, EXTI, USART, ADC types) | take Deqing's `USER/*.h/.c` as `cores/arduino/ch32/ch5xx/`, one copy for CH573+CH58x, a slimmer one for CH572 | ~1100 lines, mostly existing | 2–3 |
| pinmap, digital, interrupts, Serial, analogRead | redo Deqing's ~56 `#if` on current code | ~400 lines | 2–3 |
| Variants (CH570/572, CH573, CH582F, CH58xM) | Deqing's, plus `PinMap_I2C`/`PinMap_SPI`/`PinMap_PWM` | | 1–2 |
| **Wire** | `I2C_TypeDef` + CH32 SPL `i2c.c` for CH58x/CH572; IRQ names (`I2C_IRQHandler` instead of EV/ER pair) | small | 1–2 |
| **SPI** | new `spi_com.c` backend for the CH5xx SPI0; `SPI.h` maps `SPISettings` to SPL constants, needs a CH5xx branch | ~250 lines | 2–3 |
| **EEPROM** | new backend over `EEPROM_READ/ERASE/WRITE` (data flash), page buffer stays | ~120 lines | 1 |
| **analogWrite / tone** | analogWrite on the PWM4–11 block (+ TMR0–3 PWM), tone on one TMR | ~300 lines | 2–3 |
| **HardwareTimer** | the 4-channel TIM model doesn't fit; offer update/compare callbacks on TMR0–3 only, or leave it out | ~400 lines or skip | 0–4 |
| USB (TinyUSB, CH582/583) | Adafruit `ports/ch32` glue + PR upstream; 1200-baud touch for the bootloader | small | 1–2 |
| ArduinoBLE, CH58x + CH573 | per notes in `PIO-CH5XX-NOTES.md` of the Deqing fork: `bleConfig_t`, timebase, VTF slots, SNV in data flash, SysTick restore, RNG | `BLELocalDevice.cpp` hardware part, ~400 lines | 4–6 |
| ArduinoBLE, CH572 | peripheral-only subset with `#error`s for central/client | | 2–3 |
| CI | jobs per family, `.test.only` markers, BLE examples | small | 1 |

Total: about **4–6 weeks** for CH582/CH583 + CH573 with Wire, SPI, EEPROM,
PWM, TinyUSB and ArduinoBLE; CH570/CH572 about one more week. A useful first
step without BLE and HardwareTimer (pins, Serial, analogRead, Wire, SPI,
EEPROM, analogWrite, TinyUSB on CH58x) is about 2–3 weeks.

## Order I'd suggest

1. CH58x only: builder, compat layer, clock, pins, Serial, analogRead. Test
   on the WeAct CH582F. Its own PR, after #239.
2. Wire (cheap, same IP), EEPROM, SPI, analogWrite.
3. TinyUSB glue (Adafruit PR) and the 1200-baud bootloader touch.
4. CH573 (same peripherals as the CH58x minus I2C/SPI1/USB2).
5. ArduinoBLE on CH58x, then CH573.
6. CH570/CH572 (fewer peripherals, peripheral-only BLE).

## Open questions

- Compat layer (Deqing's way: CH32 types over CH5xx registers) or a thin HAL
  per family? The compat layer keeps the CH32 code paths untouched and is
  what exists; it hides differences that matter (timers, interrupts). I'd
  take it for GPIO/UART/ADC/EXTI and write native backends for SPI, EEPROM,
  PWM.
- Keep WCH's CH5xx startup unchanged and run constructors from `main()`, or
  patch the startup (as Deqing does)? A patch in `patches/CH58x/` fits the
  `wch_sdk.py` workflow either way.
- `F_CPU`: the CH5xx run at 60 MHz in Deqing's core regardless of the board;
  the CH58x can do 80 MHz, the CH572 100 MHz.
