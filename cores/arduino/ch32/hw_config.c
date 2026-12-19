
#include "hw_config.h"
#include "clock.h"
#include "core_riscv_ch32yyxx.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CH32V10x
void systick_init(void)
{
    SysTick->SR  = 0;
    SysTick->CTLR= 0;
    SysTick->CNT = 0;
    SysTick->CMP = SystemCoreClock / 1000 - 1;
    systick_us_k = 1048576000u / (SystemCoreClock / 1000);  /* see getCurrentMicros() */
    SysTick->CTLR= 0xF;
    NVIC_SetPriority(SysTicK_IRQn,0xFF);
    NVIC_EnableIRQ(SysTicK_IRQn);
}
#else  //QingKe_V3A registers are different from others 
void systick_init(void)
{
    uint32_t tmp = 
    SystemCoreClock / 1000 / 8 - 1;
    SysTick->CTLR= 0;
    SysTick->CNTL0 = 0;SysTick->CNTL1 = 0;SysTick->CNTL2 = 0;SysTick->CNTL3 = 0;
    SysTick->CNTH0 = 0;SysTick->CNTH1 = 0;SysTick->CNTH2 = 0;SysTick->CNTH3 = 0;
    SysTick->CMPLR0=(uint8_t)(tmp);
    SysTick->CMPLR1=(uint8_t)((tmp)>>8);
    SysTick->CMPLR2=(uint8_t)((tmp)>>16);
    SysTick->CMPLR3=(uint8_t)((tmp)>>24);
    SysTick->CMPHR0=0;SysTick->CMPHR1=0;SysTick->CMPHR2=0;SysTick->CMPHR3=0;
    NVIC_SetPriority(SysTicK_IRQn,0xFF);
    NVIC_EnableIRQ(SysTicK_IRQn);
    SysTick->CTLR=0x1;
}
#endif

/**
  * @brief  This function performs the global init of the system (HAL, IOs...)
  * @param  None
  * @retval None
  */

#if defined(CH5XX)
/* No SystemInit() in WCH's CH5xx startup: the core sets the clock here,
   from the PLL on the 32 MHz crystal (the BLE radio needs the crystal, USB
   the PLL). FREQ_SYS (= F_CPU) selects it, 60 MHz as in WCH's EVT. */
#if FREQ_SYS == 80000000 && defined(CH58x)
  #define CH5XX_CLK_SOURCE CLK_SOURCE_PLL_80MHz
#elif FREQ_SYS == 60000000
  #define CH5XX_CLK_SOURCE CLK_SOURCE_PLL_60MHz
#elif FREQ_SYS == 48000000
  #define CH5XX_CLK_SOURCE CLK_SOURCE_PLL_48MHz
#elif FREQ_SYS == 40000000
  #define CH5XX_CLK_SOURCE CLK_SOURCE_PLL_40MHz
#elif FREQ_SYS == 32000000
  #define CH5XX_CLK_SOURCE CLK_SOURCE_PLL_32MHz
#elif FREQ_SYS == 24000000
  #define CH5XX_CLK_SOURCE CLK_SOURCE_PLL_24MHz
#else
  #error "CH5xx: FREQ_SYS/F_CPU must be 80 (CH58x only), 60, 48, 40, 32 or 24 MHz"
#endif
uint32_t SystemCoreClock = FREQ_SYS;
#endif

void hw_config_init(void)
{
#if defined(CH5XX)
  SetSysClock(CH5XX_CLK_SOURCE);
  SystemCoreClock = GetSysClock();
#endif
  systick_init();
}
#ifdef __cplusplus
}
#endif


