/*
 * CH57x/CH58x: the names the core's common code expects from a CH32 SDK,
 * for the BLE chips, whose SDK is a different one (CH58x_common.h).
 *
 * Only what is the same idea on both: types the core's structures hold
 * (port, peripheral instance), interrupt numbers, bit names. Where the
 * hardware differs, the core has its own CH5xx code instead of emulating
 * the CH32 SPL here.
 */
#ifndef CH5XX_COMPAT_H
#define CH5XX_COMPAT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------- core, clocks */

/* The core's clock: set by hw_config_init() (SetSysClock), read by the
   common code and libraries as on the CH32. */
extern uint32_t SystemCoreClock;

/* Same PFIC as the CH32; WCH's CH5xx headers call it PFIC */
#define NVIC_EnableIRQ(irq)         PFIC_EnableIRQ(irq)
#define NVIC_DisableIRQ(irq)        PFIC_DisableIRQ(irq)
#define NVIC_ClearPendingIRQ(irq)   PFIC_ClearPendingIRQ(irq)
#define NVIC_SetPriority(irq, prio) PFIC_SetPriority(irq, prio)
#define SysTicK_IRQn                SysTick_IRQn  /* the CH32 headers' spelling */

/* noInterrupts()/interrupts(). WCH's startup runs main() in user mode
   (mstatus MPP = 0), where mstatus traps: switch the global interrupt
   enable in gintenr (CSR 0x800), as the CH32 SDKs' __disable_irq() do. */
static inline void __disable_irq(void)
{
  __asm volatile("csrci 0x800, 0x8" ::: "memory");
}
static inline void __enable_irq(void)
{
  __asm volatile("csrsi 0x800, 0x8" ::: "memory");
}

/* ---------------------------------------------------------------- GPIO */

/* A port: the CH5xx port registers, in their order (R32_PA_DIR at
   0x400010A0, R32_PB_DIR at 0x400010C0). The core keeps ports as
   GPIO_TypeDef pointers. There is no atomic set register: OUT is
   read-modify-write, CLR clears atomically. */
typedef struct {
  volatile uint32_t DIR;    /* 1 = output */
  volatile uint32_t PIN;    /* input level */
  volatile uint32_t OUT;    /* output level */
  volatile uint32_t CLR;    /* write 1 = clear output */
  volatile uint32_t PU;     /* input pull-up */
  volatile uint32_t PD_DRV; /* input: pull-down; output: 20 mA drive */
} GPIO_TypeDef;

#define GPIOA_BASE  0x400010A0UL
#define GPIOB_BASE  0x400010C0UL
#define GPIOA       ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB       ((GPIO_TypeDef *)GPIOB_BASE)

/* The SPL calls the common code uses that mean the same here */
static inline void GPIO_SetBits(GPIO_TypeDef *port, uint32_t pins)
{
  port->OUT |= pins;
}
static inline void GPIO_ResetBits(GPIO_TypeDef *port, uint32_t pins)
{
  port->CLR = pins;
}
static inline uint8_t GPIO_ReadInputDataBit(GPIO_TypeDef *port, uint32_t pin)
{
  return (port->PIN & pin) ? 1 : 0;
}

/* attachInterrupt()'s arguments are the CH32 SPL's types; sketches pass
   these names. */
typedef enum {
  GPIO_Mode_AIN = 0x0,
  GPIO_Mode_IN_FLOATING = 0x04,
  GPIO_Mode_IPD = 0x28,
  GPIO_Mode_IPU = 0x48,
  GPIO_Mode_Out_OD = 0x14,
  GPIO_Mode_Out_PP = 0x10,
  GPIO_Mode_AF_OD = 0x1C,
  GPIO_Mode_AF_PP = 0x18
} GPIOMode_TypeDef;

typedef enum {
  EXTI_Mode_Interrupt = 0x00,
  EXTI_Mode_Event = 0x04
} EXTIMode_TypeDef;

typedef enum {
  EXTI_Trigger_Rising = 0x08,
  EXTI_Trigger_Falling = 0x0C,
  EXTI_Trigger_Rising_Falling = 0x10
} EXTITrigger_TypeDef;

/* No peripheral clock gates for the GPIO (and most other blocks): the
   common code's clock enables do nothing. */
#define RCC_APB2PeriphClockCmd(periph, state) ((void)(periph), (void)(state))
#define RCC_APB2Periph_GPIOA  0
#define RCC_APB2Periph_GPIOB  0

#ifdef __cplusplus
}
#endif

#endif /* CH5XX_COMPAT_H */
