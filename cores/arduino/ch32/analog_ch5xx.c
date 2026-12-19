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

#ifdef __cplusplus
}
#endif

#endif /* CH5XX */
