# CH57x/CH58x in this fork: notes for the merge into the ch32-community core

This branch (`pio/deqingsun-ch57x` of Community-PIO-CH32V/arduino_core_ch32) is
Deqing Sun's fork of WCH's core, extended with the CH582/CH583 and set up for
PlatformIO. The plan is to bring the CH570/CH572/CH573/CH582/CH583 into the
ch32-community core later, with BLE through the ArduinoBLE library that the
community core has for the CH32V208. These notes collect what that merge needs.

Status 2026-12-19, all tested on hardware unless marked otherwise:

| Chip | Core (QingKe) | System folder | Variant(s) | USB serial | BLE library |
|---|---|---|---|---|---|
| CH570 | V3C | `system/CH572` | `CH572/CH572` | SimpleUsbSerial | none (no BLE) |
| CH572 | V3C | `system/CH572` | `CH572/CH572` | SimpleUsbSerial (untested on hw) | CH572BlePeripheral (raw TMOS wrapper) |
| CH573 | V3A | `system/CH573` | `CH573/CH573` | SimpleUsbSerial | CH573BlePeripheral (BLEPeripheral API) |
| CH582/CH583 | V4A | `system/CH58x` | `CH58x/CH582F`, `CH58x/CH58xM` | SimpleUsbSerial | CH58xBlePeripheral (port of the CH573 one) |

## Core side

**Approach of Deqing's port.** The CH5xx chips have none of the CH32 standard
peripheral library (no TIM/GPIO/USART/ADC structs, no RCC). Deqing adds a
compatibility layer per chip, `system/<chip>/USER/<chip>.h/.c`. It defines
the CH32-style types and functions the core uses (`GPIO_TypeDef` over the
CH5xx's DIR/PIN/OUT/CLR/PU/PD_DRV registers, `USART_*`, `TIM_*`, `ADC_*`,
`EXTI_*`, RCC stubs). The core then takes its normal paths, with
`defined(CH573)` exceptions where the hardware differs. The CH58x copies the
CH573 layer (`USER/CH58x.h/.c`): the peripherals are the CH573's, at the same
addresses.

**Where the CH5xx differ in `cores/arduino`** (search for `CH573`, `CH572`,
`CH58x`):
- `ch32/ch32_def.h`, `ch32/ch32_def_build.h`: chip header and startup file.
- `ch32/lib/*.c/.h`: wrappers that compile WCH's driver files (`CH573_*.c`, `CH58x_*.c`) and the compatibility layer.
- `ch32/clock.c`: `getCurrentMicros()` and `SysTick_Handler` per SysTick type:
  - V3A (CH573): 32-bit halves CNTL/CNTH/CMPL/CMPH, counts down.
  - V3C (CH572): CNT at +8, CMP at +0x10, counts down.
  - V4A (CH58x): 64-bit CNT/CMP, counts up (`MODE` = 0); the flag is cleared with `SR = 0`.
- `ch32/hw_config.c`: `SetSysClock(CLK_SOURCE_PLL_60MHz); SysTick_Config(60*1000);`. The core runs these chips at 60 MHz whatever the board says. The PlatformIO builder therefore sets `F_CPU` and `FREQ_SYS` to 60 MHz: WCH's `CH572_common.h` assumes 100 MHz otherwise, and `mDelayuS()` comes out wrong.
- `ch32/uart.c`, `ch32/PortNames.c`: no clock enables (no RCC).
- `ch32/pinmap.c/.h`, `ch32/PinNames.h`, `ch32/PinNamesTypes.h`, `pins_arduino.h`: ports have 24 pins (PB0–PB23), and the port registers are OUT/PIN/CLR.
- `ch32/digital_io.h`: toggle is `port->OUT ^= pin`.
- `ch32/analog.cpp`: no STATR clear; the ADC calibration is `ADC_ConvertPAGValueCH573()`, which lives in the compatibility layer.
- `variants/<chip>/PinAF_<chip>.h`: pin remaps are `GPIOPinRemap()` on R16_PIN_ALTERNATE. The CH58x adds UART2/UART3 remaps.

**Variants.** Arduino pin numbers follow the package's GPIO list. `Ax` is
ADC channel `AINx`, so `analogInputPin[]` has holes for channels the package
lacks. The CH58x variants were generated from the CH583 datasheet's pin table
(QFN28: PA4, PA5, PA8–PA15, PB4, PB7, PB10–PB15, PB22, PB23; QFN48: PA0–PA15,
PB0–PB23). None of the variants defines `LED_BUILTIN`. The WeAct CH582F
board has its LED on PA8, which is also RXD1.

**System files.** `system/CH58x` is WCH's CH583 EVT V2.4 (openwch/ch583
bd508ad) as released. The startup file has one change: it calls
`__libc_init_array` (and registers `__libc_fini_array` with `atexit`) before
jumping to main, so C++ constructors run. Deqing's CH573 files carry the same
change, and also renames (`CH57x_*` → `CH573_*`), `_sbrk` in `CH573_sys.c`
and an older ADC calibration. The community core keeps WCH's SDK files
unchanged in a submodule with patches on top (see `wch_sdk.py`). The
CH57x/CH58x files can go the same way: the WCH sources are in the
Community-PIO-CH32V SDK repo (`series.ch58x` = CH583EVT V2.4; the CH573
release is no longer published by WCH, `series.ch57x`).

**Builder.** Things the PlatformIO builder does for these chips:
- `-march`/`-mabi` per chip, `-msave-restore`.
- `--param=highcode-gen-section-name=1` for the CH572 on WCH GCC ≥ 12.
- `-fpermissive` for C on GCC ≥ 14 (SimpleUsbSerial has incompatible-pointer assignments).
- Links `libISP*.a` (WCH's flash/EEPROM ROM API) by path.
- Boards carry `build.cpu` = `QingKe-V3A`/`V3C`/`V4A`, so PlatformIO finds precompiled libraries in `src/<build.cpu>`.

**Case sensitivity.** Include names had to be fixed for Linux. WCH ships
`CH58xBLE_LIB.H` and includes it as `.h`.

**Bootloader.** WCH's USB bootloader times out within seconds. Sketches with
SimpleUsbSerial jump to it when the port is opened at 1200 baud and closed:
`APPJumpBoot()` erases the first 4 KB and resets, so the bootloader sees an
empty chip. This works on the CH573 and CH582. An upload tool could use it
like the 1200-baud touch on other boards.

## BLE: from CHxxxBlePeripheral to ArduinoBLE

The CH5xx BLE stacks and the CH32V208's are the same stack: TI's BLE-Stack
host (GAPRole, GATTServApp, GAPBondMgr, TMOS = OSAL) on WCH's link layer.

| | CH32V208 | CH573 | CH582/CH583 |
|---|---|---|---|
| library | `libwchble.a` V1.4, `wchble.h` | `libLIBCH573BLE.a` V2.2, `CH573BLE_LIB.h` | `LIBCH58xBLE.a` V2.1, `CH58xBLE_LIB.h` |
| ArduinoBLE's 57 stack calls | all | (not compared) | all present |

`CH58xBLE_LIB.h` declares 141 functions; `wchble.h` has the same 141 plus 7
for PAwR and periodic sync transfer. The ArduinoBLE GATT/GAP code in the
community core should therefore build against the CH58x stack mostly
unchanged. The work is in the hardware glue in `BLELocalDevice.cpp`, which is
`#if defined(CH32V20x_D8W)` today:

**`bleConfig_t`.**
- V208 has `ClockFrequency`, `ClockAccuracy` and `idleCB`.
- CH5xx has `WakeUpTime`, `SelRTCClock` (`CLK_OSC32K`: 0 = LSE, 1 = LSI 32000 Hz, 2 = LSI 32768 Hz) and `sleepCB`.
- Common to both: `MEMAddr`/`MEMLen`, `SNVAddr`/`SNVBlock`/`SNVNum`, buffer counts, `TxPower`, `ConnectNumber`, `srandCB`, `tsCB`, `rcCB`, `readFlashCB`/`writeFlashCB`.

**Timebase.**
- V208: ArduinoBLE sets up the RTC from the LSI/LSE and passes a `bleClockConfig_t` with `getClockValue` to `TMOS_TimerInit()`.
- CH5xx: WCH's HAL calls `TMOS_TimerInit(0)`, and the library drives the chip's RTC itself. `RTC_IRQHandler` in `RTC.c` only clears the flags for the sleep code.

**Radio interrupts.**
- V208: the application provides `BB_IRQHandler` → `BB_IRQLibHandler()`. `LLE_IRQHandler` comes from `ble_task_scheduler.o` in the library and needs a strong reference.
- CH58x: the library installs its handlers in PFIC vector-table-free (VTF) slots itself. `BB_DevInit` puts `BB_IRQLibFunction` in slot 3. `BLE_IPCoreInit` puts IRQ 21 (LLE) with `LLE_IRQLibFunction` in slot 2. The `BB_IRQHandler`/`LLE_IRQHandler` vector entries stay at the startup file's weak default. The core must leave VTF slots 2 and 3 alone. Not checked on the CH573.

**Bonding storage (SNV).**
- V208: ArduinoBLE programs code-flash pages itself, from `.highcode` with interrupts off.
- CH5xx: the separate data flash through the ISP ROM library (`EEPROM_READ/ERASE/WRITE`, from `libISP*.a`). The default `BLE_SNV_ADDR` is 0x77E00 (the last 512 bytes of the CH58x's 32 KB data flash at 0x70000). WCH's `MCU.c` checks `SNV_ADDR + SNV_BLOCK * SNV_NUM <= 0x78000 - FLASH_ROM_MAX_SIZE`.

**System clock.**
- V208: the radio needs the PLL fed by the HSE. ArduinoBLE moves the PLL from the HSI to the HSE.
- CH5xx: the core's `CLK_SOURCE_PLL_60MHz` already runs from the 32 MHz crystal, which the radio needs anyway.

**SysTick.** WCH's CH5xx `BLEInit` reconfigures SysTick (maximum reload, IRQ off) for itself. Deqing's HAL sets the core's 1 ms tick again afterwards, otherwise `millis()` stops. The ArduinoBLE port must do the same.

**Temperature (`tsCB`).**
- WCH's `HAL_GetInterTempValue()` reconfigures the ADC and doesn't restore it.
- The V208 ArduinoBLE saves and restores the ADC registers around the measurement, because `analogRead()` shares the ADC. Do the same on the CH5xx.

**LSI calibration (`rcCB`).** `Calibration_LSI(Level_64)` on the CH58x; the CH573 has `Calibration_LSI_FLASH/RAM` plus `TMOS_Set32KTuneValue`.

**Random numbers (`srandCB`).**
- WCH's CH5xx HAL passes `SYS_GetSysTickCnt`. With the core's 1 ms reload, that counter has only 60000 values.
- On the V208 we found that `tmos_rand()` (an LCG) is predictable from a weak seed. The pairing nonces and the Secure Connections passkey could then be recovered. `BLERandom.cpp` (LSI-jitter entropy + ChaCha20) fixed that.
- The CH5xx has an LSI calibration counter too (`R16_OSC_CAL_CNT`). Whether it gives the same jitter is untested.

**Privilege mode.** The CH58x startup does `csrw mstatus, 0x88` before `mret`, so with MPP = 0 the sketch runs in user mode, as on the V208. Mask interrupts through `gintenr` (CSR 0x800), not `mstatus`. The CH573 startup uses `csrs`, so its mode depends on the reset value; not checked.

**Who runs the stack.**
- CHxxxBlePeripheral: `startBle()` never returns. A TMOS task calls `loop()` every 20 ms, and nothing may follow `startBle()` in `setup()`.
- ArduinoBLE (V208): `BLE.poll()` runs `TMOS_SystemProcess()`, and the core calls it after every `loop()`. Keep the ArduinoBLE way; the CH5xx core then needs the same hook after `loop()`.

**Sizes.**
- WCH's default heap is 6 KB; ArduinoBLE on the V208 uses 8 KB.
- RAM: CH573 18 KB, CH58x 32 KB, V208 64 KB.
- The CH58x example sketch uses 10 KB RAM and 150 KB flash with the BLE library.
- `BLE_BUFF_MAX_LEN` may go up to 251 on the CH573 and higher on the CH58x (WCH's comment says 516).

**Stack quirks found on the V208, likely the same here** (same host stack; unverified on the CH5xx):
- The stack answers User Description (0x2901) reads itself with `strlen()`, so descriptor values must be NUL-terminated.
- The WCH passcode callback also fires for Just Works.
- The GATT server's per-link table is sized by the peripheral count.
- `LL_Encrypt()` hangs with interrupts masked.

**Testing.**
- PC side: bleak on Windows (pass `winrt=dict(use_cached_services=False)`; unpair after runs that bond). The CH58x test is in the platform repo's `ble-peripheral-arduino-ch58x` example.
- Board: WeAct CH582F, LED on PA8, USB on PB10/PB11 (UD-/UD+).
