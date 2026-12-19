/*
 * CH57x/CH58x: analogRead() and analogWrite() on the CH5xx peripherals.
 * The CH32 code (analog.cpp) is for the CH32 ADC and timers.
 */
#include "ch32_def.h"

#if defined(CH5XX)
#include "analog.h"
#include "pinmap.h"
#include "PeripheralPins.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(ADC_MODULE_ENABLED) && !defined(ADC_MODULE_ONLY)
/* ADC: 12 bits against the internal 1.05 V reference. PGA -12 dB gives
   Vin = (ADC / 512 - 3) * 1.05 V, so 0 V..VDD fits (0 V = 1536). The
   result is scaled to 0..4095 for 0..3.3 V (the CH5xx have no VDD
   reference: a supply other than 3.3 V doesn't scale the reading). */
#define CH5XX_ADC_VREF_MV 1050
#define CH5XX_ADC_VDD_MV  3300

static signed short adc_offset;
static bool adc_ready;

uint32_t get_adc_channel(PinName pin)
{
  uint32_t function = pinmap_function(pin, PinMap_ADC);
  return ((uint32_t)NC == function) ? 0xFF : CH_PIN_CHANNEL(function);
}

uint32_t get_adc_internal_channel(PinName pin)
{
  (void)pin;
  return 0xFF;
}

static uint16_t analog_ie_bit(uint32_t channel)
{
  switch (channel) {
    case 0: return RB_PIN_ADC0_IE;
    case 1: return RB_PIN_ADC1_IE;
    case 6: case 7: return RB_PIN_ADC6_7_IE;
    case 8: case 9: return RB_PIN_ADC8_9_IE;
    case 10: return RB_PIN_ADC10_IE;
    case 11: return RB_PIN_ADC11_IE;
    case 12: return RB_PIN_ADC12_IE;
    case 13: return RB_PIN_ADC13_IE;
    default: return 0;  /* 2-5: no digital input switch */
  }
}

uint16_t adc_read_value(PinName pin, uint32_t resolution)
{
  uint32_t channel = get_adc_channel(pin);
  if (channel == 0xFF) {
    return 0;
  }
  pinmap_pinout(pin, PinMap_ADC);
  R16_PIN_ANALOG_IE |= analog_ie_bit(channel);

  ADC_ExtSingleChSampInit(SampleFreq_3_2, ADC_PGA_1_4);
  if (!adc_ready) {
    adc_offset = ADC_DataCalib_Rough();
    adc_ready = true;
  }
  ADC_ChannelCfg(channel);
  (void)ADC_ExcutSingleConver();  /* the first after a channel change settles */
  int32_t raw = (int32_t)ADC_ExcutSingleConver() + adc_offset;

  /* (raw / 512 - 3) * VREF in mV, then to 0..4095 for 0..VDD */
  int32_t mv = (raw - 1536) * CH5XX_ADC_VREF_MV / 512;
  if (mv < 0) {
    mv = 0;
  } else if (mv > CH5XX_ADC_VDD_MV) {
    mv = CH5XX_ADC_VDD_MV;
  }
  uint32_t value = (uint32_t)mv * 4095 / CH5XX_ADC_VDD_MV;
  if (resolution < 12) {
    value >>= (12 - resolution);
  } else if (resolution > 12) {
    value <<= (resolution - 12);
  }
  return (uint16_t)value;
}
#endif /* ADC_MODULE_ENABLED */

#if defined(PWM_MODULE_ENABLED)
/* analogWrite on the CH5xx (the CH32 path needs HardwareTimer):
   - PWM4..PWM11: 8-bit PWM unit, one clock divider for all channels,
     255 clocks per cycle so that 255 is fully on: Fsys / div / 255
     (div 1..256: 60 MHz: 920 Hz .. 235 kHz; at 80 MHz the lowest is
     1.23 kHz, so the default 1 kHz gives 1.23 kHz there)
   - TMR0..TMR3: 26-bit PWM, own frequency and full resolution */
typedef struct {
  PinName pin;
  uint8_t unit;     /* 0..3 = TMR0..3, 4..11 = PWM4..11 */
} ch5xx_pwm_pin_t;

static const ch5xx_pwm_pin_t ch5xx_pwm_pins[] = {
  {PA_9, 0}, {PA_10, 1}, {PA_11, 2}, {PB_22, 3},
  {PA_12, 4}, {PA_13, 5}, {PB_0, 6}, {PB_4, 7},
  {PB_6, 8}, {PB_7, 9}, {PB_14, 10}, {PB_23, 11},
};

static int ch5xx_pwm_unit(PinName pin)
{
  for (unsigned i = 0; i < sizeof(ch5xx_pwm_pins) / sizeof(ch5xx_pwm_pins[0]); i++) {
    if (ch5xx_pwm_pins[i].pin == pin) {
      return ch5xx_pwm_pins[i].unit;
    }
  }
  return -1;
}

typedef struct {
  volatile uint8_t CTRL_MOD;
  volatile uint8_t RESERVED0;
  volatile uint8_t INTER_EN;
  volatile uint8_t RESERVED1;
  volatile uint8_t RESERVED2[2];
  volatile uint8_t INT_FLAG;
  volatile uint8_t FIFO_COUNT;
  volatile uint32_t COUNT;
  volatile uint32_t CNT_END;
  volatile uint32_t FIFO;
} ch5xx_tmr_t;

static ch5xx_tmr_t *const ch5xx_tmr[4] = {
  (ch5xx_tmr_t *)0x40002000, (ch5xx_tmr_t *)0x40002400,
  (ch5xx_tmr_t *)0x40002800, (ch5xx_tmr_t *)0x40002C00,
};

bool ch5xx_pwm_pin(PinName pin)
{
  return ch5xx_pwm_unit(pin) >= 0;
}

void ch5xx_pwm_write(PinName pin, uint32_t value, uint32_t resolution, uint32_t freq)
{
  int unit = ch5xx_pwm_unit(pin);
  if (unit < 0 || freq == 0) {
    return;
  }
  uint32_t max = (resolution >= 32) ? 0xFFFFFFFFUL : ((1UL << resolution) - 1);
  if (value > max) {
    value = max;
  }
  pin_function(pin, CH_PIN_DATA(CH_MODE_OUTPUT_50MHz, CH_CNF_OUTPUT_PP, 0, 0));

  if (unit < 4) {
    ch5xx_tmr_t *tmr = ch5xx_tmr[unit];
    uint32_t cycle = SystemCoreClock / freq;
    if (cycle > 0x3FFFFFF) {
      cycle = 0x3FFFFFF;
    } else if (cycle < 2) {
      cycle = 2;
    }
    uint32_t width = (uint32_t)(((uint64_t)value * cycle + max / 2) / max);
    if (tmr->CNT_END != cycle || !(tmr->CTRL_MOD & RB_TMR_OUT_EN)) {
      tmr->CTRL_MOD = RB_TMR_ALL_CLEAR;
      tmr->CTRL_MOD = 0;  /* release the clear: it also discards FIFO writes */
      tmr->CNT_END = cycle;
      tmr->FIFO = width;
      /* PWM mode, active high, each value once (the last one is kept) */
      tmr->CTRL_MOD = RB_TMR_COUNT_EN | RB_TMR_OUT_EN;
    } else {
      tmr->FIFO = width;
    }
    return;
  }

  uint32_t div = (SystemCoreClock / 255 + freq / 2) / freq;
  if (div < 1) {
    div = 1;
  } else if (div > 256) {
    div = 256;
  }
  R8_PWM_CLOCK_DIV = (uint8_t)div;     /* 0 = 256 */
  R8_PWM_CONFIG = (R8_PWM_CONFIG & ~RB_PWM_CYC_MOD) | RB_PWM_CYCLE_SEL;  /* 8 bits, 255 clocks */
  uint8_t ch = (uint8_t)(1U << (unit - 4));
  ((volatile uint8_t *)&R8_PWM4_DATA)[unit - 4] = (uint8_t)((value * 255 + max / 2) / max);
  R8_PWM_POLAR &= ~ch;
  R8_PWM_OUT_EN |= ch;
}

void ch5xx_pwm_stop(PinName pin)
{
  int unit = ch5xx_pwm_unit(pin);
  if (unit < 0) {
    return;
  } else if (unit < 4) {
    ch5xx_tmr[unit]->CTRL_MOD = RB_TMR_ALL_CLEAR;
  } else {
    R8_PWM_OUT_EN &= ~(1U << (unit - 4));
  }
}
#endif /* PWM_MODULE_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* CH5XX */
