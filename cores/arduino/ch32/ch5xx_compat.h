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

/* ---------------------------------------------------------------- UART */

/* The CH5xx UARTs are 16550-style. HardwareSerial and uart.c use the
   CH32 USART calls below; they map 1:1 (RX data ready interrupt, receive,
   transmit, TX empty). USARTn is UART(n-1), as in the variants. */
typedef struct {
  volatile uint8_t MCR;
  volatile uint8_t IER;
  volatile uint8_t FCR;
  volatile uint8_t LCR;
  volatile uint8_t IIR;
  volatile uint8_t LSR;
  volatile uint8_t MSR;
  uint8_t RESERVED0;
  volatile uint8_t RBR; /* THR on write */
  uint8_t RESERVED1;
  volatile uint8_t RFC;
  volatile uint8_t TFC;
  volatile uint16_t DL;
  volatile uint8_t DIV;
  volatile uint8_t ADR;
} USART_TypeDef;

typedef struct {
  uint32_t USART_BaudRate;
  uint16_t USART_WordLength;  /* data bits, including the parity bit as on the CH32 */
  uint16_t USART_StopBits;
  uint16_t USART_Parity;
  uint16_t USART_Mode;
  uint16_t USART_HardwareFlowControl;
} USART_InitTypeDef;

#define USART1_BASE 0x40003000UL  /* UART0 */
#define USART2_BASE 0x40003400UL  /* UART1 */
#define USART3_BASE 0x40003800UL  /* UART2 */
#define USART4_BASE 0x40003C00UL  /* UART3 */
#define USART1      ((USART_TypeDef *)USART1_BASE)
#define USART2      ((USART_TypeDef *)USART2_BASE)
#define USART3      ((USART_TypeDef *)USART3_BASE)
#define USART4      ((USART_TypeDef *)USART4_BASE)
#define USART1_IRQn UART0_IRQn
#define USART2_IRQn UART1_IRQn
#define USART3_IRQn UART2_IRQn
#define USART4_IRQn UART3_IRQn
#define USART1_IRQHandler UART0_IRQHandler
#define USART2_IRQHandler UART1_IRQHandler
#define USART3_IRQHandler UART2_IRQHandler
#define USART4_IRQHandler UART3_IRQHandler

#define USART_WordLength_6b 6
#define USART_WordLength_7b 7
#define USART_WordLength_8b 8
#define USART_WordLength_9b 9
#define USART_StopBits_1    0
#define USART_StopBits_0_5  0  /* not on the CH5xx: 1 */
#define USART_StopBits_2    1
#define USART_StopBits_1_5  1  /* not on the CH5xx: 2 */
#define USART_Parity_No     0
#define USART_Parity_Odd    1
#define USART_Parity_Even   2
#define USART_Mode_Rx       1
#define USART_Mode_Tx       2
#define USART_HardwareFlowControl_None 0
#define USART_HardwareFlowControl_RTS  1
#define USART_HardwareFlowControl_CTS  2
#define USART_IT_RXNE   1
#define USART_FLAG_RXNE 0x01  /* LSR data ready */
#define USART_FLAG_TXE  0x20  /* LSR TX FIFO empty */
#define USART_FLAG_TC   0x40  /* LSR transmitter empty */

static inline void USART_Init(USART_TypeDef *u, USART_InitTypeDef *init)
{
  uint32_t bits = init->USART_WordLength - (init->USART_Parity ? 1 : 0);
  if (bits < 5) {
    bits = 5;
  } else if (bits > 8) {
    bits = 8;
  }
  uint32_t dl = (10 * SystemCoreClock / 8 / init->USART_BaudRate + 5) / 10;
  u->DIV = 1;
  u->DL = (uint16_t)dl;
  u->FCR = 0x01 | 0x02 | 0x04;  /* FIFO on and cleared, RX trigger 1 byte */
  u->LCR = (uint8_t)((bits - 5) | (init->USART_StopBits ? 0x04 : 0) |
                     (init->USART_Parity ? (0x08 | ((init->USART_Parity - 1) << 4)) : 0));
  u->IER = 0x40;   /* TXD pin enable */
  u->MCR = 0x08;   /* interrupt output enable */
}
static inline void USART_Cmd(USART_TypeDef *u, int state)
{
  (void)u;
  (void)state;
}
static inline void USART_HalfDuplexCmd(USART_TypeDef *u, int state)
{
  (void)u;  /* not on the CH5xx */
  (void)state;
}
static inline void USART_ITConfig(USART_TypeDef *u, uint16_t it, int state)
{
  (void)it;  /* only RXNE is used */
  if (state) {
    u->IER |= 0x01;
  } else {
    u->IER &= ~0x01;
  }
}
static inline int USART_GetITStatus(USART_TypeDef *u, uint16_t it)
{
  (void)it;
  return (u->LSR & 0x01) ? 1 : 0;
}
static inline void USART_ClearITPendingBit(USART_TypeDef *u, uint16_t it)
{
  (void)u;  /* reading RBR clears it */
  (void)it;
}
static inline int USART_GetFlagStatus(USART_TypeDef *u, uint16_t flag)
{
  return (u->LSR & flag) ? 1 : 0;
}
static inline uint16_t USART_ReceiveData(USART_TypeDef *u)
{
  return u->RBR;
}
static inline void USART_SendData(USART_TypeDef *u, uint16_t data)
{
  u->RBR = (uint8_t)data;
}

/* ----------------------------------------------------------------- SPI */

/* SPI0, named SPI1 in the PinMaps like the CH32's first SPI. The SPI
   library has its own CH5xx backend (utility/spi_com_ch5xx.c). */
typedef struct {
  volatile uint8_t CTRL_MOD;
  volatile uint8_t CTRL_CFG;
  volatile uint8_t INTER_EN;
  volatile uint8_t CLOCK_DIV;
  volatile uint8_t BUFFER;
  volatile uint8_t RUN_FLAG;
  volatile uint8_t INT_FLAG;
  volatile uint8_t FIFO_COUNT;
  uint8_t RESERVED0[4];
  volatile uint16_t TOTAL_CNT;
  uint8_t RESERVED1[2];
  volatile uint8_t FIFO;
} SPI_TypeDef;

typedef struct {
  uint8_t clock_div;
  uint8_t ctrl_mod;
  uint8_t ctrl_cfg;
} SPI_InitTypeDef;

#define SPI1_BASE 0x40004000UL
#define SPI1      ((SPI_TypeDef *)SPI1_BASE)

/* ----------------------------------------------------------------- ADC */

/* The ADC instance the variants' PinMap_ADC names; only its address is
   used (one ADC, R8_ADC_CHANNEL). */
#define ADC1 ((void *)0x40001058UL)

/* No peripheral clock gates for the GPIO (and most other blocks): the
   common code's clock enables do nothing. */
#define RCC_APB2PeriphClockCmd(periph, state) ((void)(periph), (void)(state))
#define RCC_APB1PeriphClockCmd(periph, state) ((void)(periph), (void)(state))
#define RCC_APB2PeriphResetCmd(periph, state) ((void)(periph), (void)(state))
#define RCC_APB1PeriphResetCmd(periph, state) ((void)(periph), (void)(state))
#define RCC_APB2Periph_USART1 0
#define RCC_APB1Periph_USART2 0
#define RCC_APB1Periph_USART3 0
#define RCC_APB1Periph_USART4 0
#define RCC_APB2Periph_GPIOA  0
#define RCC_APB2Periph_GPIOB  0

#ifdef __cplusplus
}
#endif

/* the CH32 SPL I2C API (on the CH32 the SPL headers come in through the
   device header's _conf.h) */
#include "lib/ch5xx_i2c.h"

#endif /* CH5XX_COMPAT_H */
