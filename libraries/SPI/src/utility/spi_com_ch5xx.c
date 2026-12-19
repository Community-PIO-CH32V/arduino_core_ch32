/*
 * SPI backend for the CH57x/CH58x SPI0 (master, polled).
 *
 * Differences to the CH32 SPI:
 *  - the master only has clock modes 0 and 3 (RB_SPI_MST_SCK_MOD);
 *    SPI_MODE1/SPI_MODE2 fall back to mode 0/3 with a core_debug message
 *  - SCK = Fsys / CLOCK_DIV, CLOCK_DIV 2..255
 *  - no hardware chip select in master mode (SCS is the slave input),
 *    so CS is always driven by the library or the sketch
 */
#include "ch32_def.h"

#if defined(CH5XX)
#include "wiring_time.h"
#include "core_debug.h"
#include "utility/spi_com.h"
#include "PinAF_ch32yyxx.h"
#include "pinconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

uint32_t spi_getClkFreq(spi_t *obj)
{
  (void)obj;
  return SystemCoreClock;
}

void spi_init(spi_t *obj, uint32_t speed, spi_mode_e mode, uint8_t msb)
{
  if (obj == NULL) {
    return;
  }
  SPI_HandleTypeDef *handle = &(obj->handle);

  SPI_TypeDef *spi_mosi = pinmap_peripheral(obj->pin_mosi, PinMap_SPI_MOSI);
  SPI_TypeDef *spi_miso = pinmap_peripheral(obj->pin_miso, PinMap_SPI_MISO);
  SPI_TypeDef *spi_sclk = pinmap_peripheral(obj->pin_sclk, PinMap_SPI_SCLK);
  if (spi_mosi == NP || spi_miso == NP || spi_sclk == NP) {
    core_debug("ERROR: at least one SPI pin has no peripheral\n");
    return;
  }
  obj->spi = pinmap_merge_peripheral(pinmap_merge_peripheral(spi_mosi, spi_miso), spi_sclk);
  if (obj->spi == NP) {
    core_debug("ERROR: SPI pins mismatch\n");
    return;
  }
  handle->Instance = obj->spi;

  uint32_t div = speed ? (SystemCoreClock + speed - 1) / speed : 255;
  if (div < 2) {
    div = 2;
  } else if (div > 255) {
    div = 255;
  }
  handle->Init.clock_div = (uint8_t)div;

  handle->Init.ctrl_mod = RB_SPI_MOSI_OE | RB_SPI_SCK_OE;
  if (mode == SPI_MODE_3 || mode == SPI_MODE_2) {
    handle->Init.ctrl_mod |= RB_SPI_MST_SCK_MOD;
  }
  if (mode == SPI_MODE_1 || mode == SPI_MODE_2) {
    core_debug("SPI: the CH5xx master only has mode 0 and 3\n");
  }
  handle->Init.ctrl_cfg = RB_SPI_AUTO_IF | (msb ? 0 : RB_SPI_BIT_ORDER);
  if (div <= 4) {
    handle->Init.ctrl_cfg |= RB_SPI_MST_DLY_EN;  /* MISO sample delay at >= Fsys/4 */
  }

  pinmap_pinout(obj->pin_mosi, PinMap_SPI_MOSI);
  pinmap_pinout(obj->pin_miso, PinMap_SPI_MISO);
  pinmap_pinout(obj->pin_sclk, PinMap_SPI_SCLK);

  SPI_TypeDef *spi = handle->Instance;
  spi->CTRL_MOD = RB_SPI_ALL_CLEAR;
  spi->CLOCK_DIV = handle->Init.clock_div;
  spi->CTRL_CFG = handle->Init.ctrl_cfg;
  spi->INTER_EN = 0;
  spi->CTRL_MOD = handle->Init.ctrl_mod;
}

void spi_deinit(spi_t *obj)
{
  if (obj == NULL || obj->handle.Instance == NULL) {
    return;
  }
  obj->handle.Instance->CTRL_MOD = RB_SPI_ALL_CLEAR;  /* outputs off */
}

__attribute__((section(".highcode"))) spi_status_e spi_transfer(spi_t *obj, uint8_t *tx_buffer, uint8_t *rx_buffer,
                          uint16_t len, uint32_t Timeout, bool skipReceive)
{
  if ((obj == NULL) || (len == 0) || (Timeout == 0U)) {
    return Timeout > 0U ? SPI_ERROR : SPI_TIMEOUT;
  }
  SPI_TypeDef *spi = obj->handle.Instance;
  uint32_t tickstart = GetTick();

  spi->CTRL_MOD &= ~RB_SPI_FIFO_DIR;
  if (skipReceive) {
    /* transmit only: keep the 8-byte FIFO full, TOTAL_CNT counts down */
    while (len) {
      uint16_t chunk = len > 4095 ? 4095 : len;  /* 12-bit counter */
      len -= chunk;
      spi->TOTAL_CNT = chunk;
      spi->INT_FLAG = RB_SPI_IF_CNT_END;
      while (chunk) {
        if (spi->FIFO_COUNT < 8) {
          spi->FIFO = *tx_buffer++;
          chunk--;
        } else if (GetTick() - tickstart >= Timeout) {
          return SPI_TIMEOUT;
        }
      }
      while (spi->FIFO_COUNT != 0 || !(spi->INT_FLAG & RB_SPI_FREE)) {
        if (GetTick() - tickstart >= Timeout) {
          return SPI_TIMEOUT;
        }
      }
    }
    return SPI_OK;
  }
  while (len--) {
    spi->BUFFER = *tx_buffer++;
    while (!(spi->INT_FLAG & RB_SPI_FREE)) {
      if (GetTick() - tickstart >= Timeout) {
        return SPI_TIMEOUT;
      }
    }
    *rx_buffer++ = spi->BUFFER;
  }
  return SPI_OK;
}

spi_status_e spi_send(spi_t *obj, uint8_t *Data, uint16_t len, uint32_t Timeout)
{
  return spi_transfer(obj, Data, Data, len, Timeout, true);
}

#ifdef __cplusplus
}
#endif

#endif /* CH5XX */
