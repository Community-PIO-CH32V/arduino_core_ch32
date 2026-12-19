
#include "interrupt.h"
#include "ch32yyxx_exti.h"

#if !defined(EXTI_MODULE_DISABLED) && defined(CH5XX)
/* CH5xx: an interrupt per pin in the port (PA0-15, PB0-15, PB22/PB23 as
   bits 8/9 with RB_PIN_INTX), one IRQ per port. Edge or level; the
   direction/level is the pin's OUT bit (0 = falling/low, 1 = rising/high).
   No both-edges mode: for CHANGE the handler flips the direction after
   each edge. */
#define CH5XX_INT_PINS 16

typedef struct {
  void (*callback)(void);
  bool change;
} ch5xx_pin_irq_t;

static ch5xx_pin_irq_t ch5xx_irq[2][CH5XX_INT_PINS];

static inline volatile uint16_t *int_en(int p)   { return p ? &R16_PB_INT_EN : &R16_PA_INT_EN; }
static inline volatile uint16_t *int_mode(int p) { return p ? &R16_PB_INT_MODE : &R16_PA_INT_MODE; }
static inline volatile uint16_t *int_if(int p)   { return p ? &R16_PB_INT_IF : &R16_PA_INT_IF; }

/* port pin mask -> interrupt bit (PB22/PB23 -> bits 8/9), 0 if none */
static uint16_t int_bit(int p, uint32_t pin)
{
  if (pin & 0xFFFF) {
    return (uint16_t)pin;
  }
  if (p == 1 && (pin & (GPIO_Pin_22 | GPIO_Pin_23))) {
    return (uint16_t)(pin >> 14);
  }
  return 0;
}

void ch32_interrupt_enable(GPIO_TypeDef *port, GPIOMode_TypeDef io_mode, uint32_t pin, void (*callback)(void),
                           EXTIMode_TypeDef it_mode, EXTITrigger_TypeDef trigger_mode)
{
  (void)it_mode;
  int p = (port == GPIOB);
  uint16_t bit = int_bit(p, pin);
  if (!bit) {
    return;  /* PB16-PB21: no interrupt */
  }
  int id = __builtin_ctz(bit);
  if (p == 1 && (pin & (GPIO_Pin_22 | GPIO_Pin_23))) {
    R16_PIN_ALTERNATE |= RB_PIN_INTX;
  }

  *int_en(p) &= ~bit;
  port->DIR &= ~pin;
  port->PU = (io_mode == GPIO_Mode_IPU) ? (port->PU | pin) : (port->PU & ~pin);
  port->PD_DRV = (io_mode == GPIO_Mode_IPD) ? (port->PD_DRV | pin) : (port->PD_DRV & ~pin);

  ch5xx_irq[p][id].callback = callback;
  ch5xx_irq[p][id].change = (trigger_mode == EXTI_Trigger_Rising_Falling);
  bool rising = (trigger_mode == EXTI_Trigger_Rising) ||
                (trigger_mode == EXTI_Trigger_Rising_Falling && !(port->PIN & pin));
  if (rising) {
    port->OUT |= pin;
  } else {
    port->CLR = pin;
  }
  *int_mode(p) |= bit;  /* edge */
  *int_if(p) = bit;
  *int_en(p) |= bit;
  NVIC_SetPriority(p ? GPIO_B_IRQn : GPIO_A_IRQn, EXTI_IRQ_PRIO);
  NVIC_EnableIRQ(p ? GPIO_B_IRQn : GPIO_A_IRQn);
}

void ch32_interrupt_disable(GPIO_TypeDef *port, uint32_t pin)
{
  int p = (port == GPIOB);
  uint16_t bit = int_bit(p, pin);
  if (!bit) {
    return;
  }
  *int_en(p) &= ~bit;
  *int_if(p) = bit;
  ch5xx_irq[p][__builtin_ctz(bit)].callback = NULL;
}

static void ch5xx_port_irq(int p)
{
  GPIO_TypeDef *port = p ? GPIOB : GPIOA;
  uint16_t flags = *int_if(p) & *int_en(p);
  *int_if(p) = flags;
  while (flags) {
    int id = __builtin_ctz(flags);
    flags &= flags - 1;
    if (ch5xx_irq[p][id].change) {
      /* the pin of this bit: PB8/PB9 or PB22/PB23 */
      uint32_t pin = (p == 1 && (id == 8 || id == 9) && (R16_PIN_ALTERNATE & RB_PIN_INTX)) ? (1UL << (id + 14))
                                                                                             : (1UL << id);
      if (port->OUT & pin) {
        port->CLR = pin;
      } else {
        port->OUT |= pin;
      }
    }
    if (ch5xx_irq[p][id].callback) {
      ch5xx_irq[p][id].callback();
    }
  }
}

extern "C" {
void GPIOA_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void GPIOA_IRQHandler(void)
{
  ch5xx_port_irq(0);
}
void GPIOB_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void GPIOB_IRQHandler(void)
{
  ch5xx_port_irq(1);
}
}

#elif !defined(EXTI_MODULE_DISABLED)

/*As we can have only one interrupt/pin id, don't need to get the port info*/
typedef struct {
  IRQn_Type irqnb;
  void (*callback)(void);
} gpio_irq_conf_str;

/* Private_Defines */
#if defined(CH32V00x) || defined(CH32VM00X)
#define NB_EXTI   (8) 

#elif defined(CH32X035)
#define NB_EXTI   (26)

#else
#define NB_EXTI   (16)
#endif


/* Private Variables */
static gpio_irq_conf_str gpio_irq_conf[NB_EXTI] = {
#if defined(CH32V00x) || defined(CH32VM00X)
  {.irqnb = EXTI7_0_IRQn,   .callback = NULL}, //GPIO_PIN_0
  {.irqnb = EXTI7_0_IRQn,   .callback = NULL}, //GPIO_PIN_1
  {.irqnb = EXTI7_0_IRQn,   .callback = NULL}, //GPIO_PIN_2
  {.irqnb = EXTI7_0_IRQn,   .callback = NULL}, //GPIO_PIN_3
  {.irqnb = EXTI7_0_IRQn,   .callback = NULL}, //GPIO_PIN_4
  {.irqnb = EXTI7_0_IRQn,   .callback = NULL}, //GPIO_PIN_5
  {.irqnb = EXTI7_0_IRQn,   .callback = NULL}, //GPIO_PIN_6
  {.irqnb = EXTI7_0_IRQn,   .callback = NULL}  //GPIO_PIN_7

#elif defined(CH32X035)
  
  {.irqnb = EXTI7_0_IRQn,    .callback = NULL}, //GPIO_PIN_0
  {.irqnb = EXTI7_0_IRQn,    .callback = NULL}, //GPIO_PIN_1
  {.irqnb = EXTI7_0_IRQn,    .callback = NULL}, //GPIO_PIN_2
  {.irqnb = EXTI7_0_IRQn,    .callback = NULL}, //GPIO_PIN_3
  {.irqnb = EXTI7_0_IRQn,    .callback = NULL}, //GPIO_PIN_4
  {.irqnb = EXTI7_0_IRQn,    .callback = NULL}, //GPIO_PIN_5
  {.irqnb = EXTI7_0_IRQn,    .callback = NULL}, //GPIO_PIN_6
  {.irqnb = EXTI7_0_IRQn,    .callback = NULL},  //GPIO_PIN_7
  {.irqnb = EXTI15_8_IRQn,   .callback = NULL}, //GPIO_PIN_8
  {.irqnb = EXTI15_8_IRQn,   .callback = NULL}, //GPIO_PIN_9
  {.irqnb = EXTI15_8_IRQn,   .callback = NULL}, //GPIO_PIN_10
  {.irqnb = EXTI15_8_IRQn,   .callback = NULL}, //GPIO_PIN_11
  {.irqnb = EXTI15_8_IRQn,   .callback = NULL}, //GPIO_PIN_12
  {.irqnb = EXTI15_8_IRQn,   .callback = NULL}, //GPIO_PIN_13
  {.irqnb = EXTI15_8_IRQn,   .callback = NULL}, //GPIO_PIN_14
  {.irqnb = EXTI15_8_IRQn,   .callback = NULL}, //GPIO_PIN_15
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_16
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_17
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_18
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_19
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_20
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_21
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_22
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_23
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}, //GPIO_PIN_24
  {.irqnb = EXTI25_16_IRQn,  .callback = NULL}  //GPIO_PIN_25

#else
  {.irqnb = EXTI0_IRQn,     .callback = NULL}, //GPIO_PIN_0
  {.irqnb = EXTI1_IRQn,     .callback = NULL}, //GPIO_PIN_1
  {.irqnb = EXTI2_IRQn,     .callback = NULL}, //GPIO_PIN_2
  {.irqnb = EXTI3_IRQn,     .callback = NULL}, //GPIO_PIN_3
  {.irqnb = EXTI4_IRQn,     .callback = NULL}, //GPIO_PIN_4
  {.irqnb = EXTI9_5_IRQn,   .callback = NULL}, //GPIO_PIN_5
  {.irqnb = EXTI9_5_IRQn,   .callback = NULL}, //GPIO_PIN_6
  {.irqnb = EXTI9_5_IRQn,   .callback = NULL}, //GPIO_PIN_7
  {.irqnb = EXTI9_5_IRQn,   .callback = NULL}, //GPIO_PIN_8
  {.irqnb = EXTI9_5_IRQn,   .callback = NULL}

  #ifndef CH32V10x  
  , //GPIO_PIN_9
  {.irqnb = EXTI15_10_IRQn, .callback = NULL}, //GPIO_PIN_10
  {.irqnb = EXTI15_10_IRQn, .callback = NULL}, //GPIO_PIN_11
  {.irqnb = EXTI15_10_IRQn, .callback = NULL}, //GPIO_PIN_12
  {.irqnb = EXTI15_10_IRQn, .callback = NULL}, //GPIO_PIN_13
  {.irqnb = EXTI15_10_IRQn, .callback = NULL}, //GPIO_PIN_14
  {.irqnb = EXTI15_10_IRQn, .callback = NULL}  //GPIO_PIN_15
  #endif
#endif
};

#if defined(CH32X035)
static const uint32_t exti_lines[NB_EXTI] = {
  EXTI_Line0,  EXTI_Line1,  EXTI_Line2,  EXTI_Line3,
  EXTI_Line4,  EXTI_Line5,  EXTI_Line6,  EXTI_Line7, 
  EXTI_Line8,  EXTI_Line9,  EXTI_Line10, EXTI_Line11,
  EXTI_Line12, EXTI_Line13, EXTI_Line14, EXTI_Line15,
  EXTI_Line16, EXTI_Line17, EXTI_Line18, EXTI_Line19,
  EXTI_Line20, EXTI_Line21, EXTI_Line22, EXTI_Line23,
  EXTI_Line24, EXTI_Line25  
};
// TODO: fix support for >16 pins.
// See https://github.com/openwch/arduino_core_ch32/issues/257

#else

static const uint32_t exti_lines[NB_EXTI] = {
  EXTI_Line0,  EXTI_Line1,  EXTI_Line2,  EXTI_Line3,
  EXTI_Line4,  EXTI_Line5,  EXTI_Line6,  EXTI_Line7, 
  #if !defined(CH32V00x) && !defined(CH32VM00X)
  EXTI_Line8,  EXTI_Line9,  EXTI_Line10, EXTI_Line11,
  EXTI_Line12, EXTI_Line13, EXTI_Line14, EXTI_Line15
  #endif
};
#endif


/* Private Functions */
/**
  * @brief  This function returns the pin ID function of the HAL PIN definition
  * @param  pin : one of the gpio pin
  * @retval None
  */
static uint8_t get_pin_id(uint32_t pin)
{
  uint8_t id = 0;

  while (pin != 0x0001) {
    pin = pin >> 1;
    id++;
  }

  return id;
}

/**
  * @brief  Configure a GPIO pin and enable its external interrupt or event line.
  * @param  port : GPIO port whose required clocks are already enabled.
  * @param  io_mode : GPIO mode to apply to the pin.
  * @param  pin : nonzero GPIO_Pin_* mask selecting one supported pin.
  * @param  callback : function called in interrupt context, or NULL to skip
  *         callback dispatch; replaces the callback for this pin number.
  * @param  it_mode : EXTI interrupt or event mode.
  * @param  trigger_mode : rising, falling, or both edges.
  * @note   Ports share the EXTI line for a given pin number. Clear any pending
  *         edge on that line before installing the callback and enabling its IRQ.
  * @retval None
  */
void ch32_interrupt_enable(GPIO_TypeDef *port, GPIOMode_TypeDef io_mode,uint32_t pin, void (*callback)(void), EXTIMode_TypeDef it_mode, EXTITrigger_TypeDef trigger_mode)
{
    GPIO_InitTypeDef GPIO_InitStruct={};
    EXTI_InitTypeDef EXTI_InitStruct={};
    // EXTI routing is in AFIO; do not rely on a previous peripheral to clock it.
#if defined(RCC_APB2Periph_AFIO)
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
#elif defined(RCC_PB2Periph_AFIO)
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO, ENABLE);
#endif
    uint8_t id = get_pin_id(pin);
    uint8_t gpio_port_souce=0;
    GPIO_InitStruct.GPIO_Pin  = pin;
    GPIO_InitStruct.GPIO_Mode = io_mode;
    #if defined (CH32VM00X)
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_30MHz;      
    #else
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;  
    #endif
    GPIO_Init(port, &GPIO_InitStruct);

    #if defined(GPIOA_BASE)
    if(port == GPIOA)  gpio_port_souce = GPIO_PortSourceGPIOA;
    #endif
    #if defined(GPIOB_BASE) 
    if(port == GPIOB)  gpio_port_souce = GPIO_PortSourceGPIOB;
    #endif
    #if defined(GPIOC_BASE)
    if(port == GPIOC)  gpio_port_souce = GPIO_PortSourceGPIOC;
    #endif
    #if defined(GPIOD_BASE)
    if(port == GPIOD)  gpio_port_souce = GPIO_PortSourceGPIOD;
    #endif
    #if defined(GPIOE_BASE)
    if(port == GPIOE)  gpio_port_souce = GPIO_PortSourceGPIOE;
    #endif
    #if defined(GPIOF_BASE)
    if(port == GPIOF)  gpio_port_souce = GPIO_PortSourceGPIOF;
    #endif
    #if defined(GPIOG_BASE)
    if(port == GPIOG)  gpio_port_souce = GPIO_PortSourceGPIOG;
    #endif
    #if defined(GPIOH_BASE)
    if(port == GPIOH)  gpio_port_souce = GPIO_PortSourceGPIOH;
    #endif

    GPIO_EXTILineConfig(gpio_port_souce, id);
    EXTI_InitStruct.EXTI_Line = exti_lines[id];
    EXTI_InitStruct.EXTI_LineCmd = ENABLE;
    EXTI_InitStruct.EXTI_Mode = it_mode;
    EXTI_InitStruct.EXTI_Trigger = trigger_mode;
    EXTI_Init(&EXTI_InitStruct);
    /* Drop edges latched before this attach (e.g. while detached), so the
      callback only runs for edges that come after it */
    EXTI_ClearITPendingBit(exti_lines[id]);

    gpio_irq_conf[id].callback = callback;

    NVIC_SetPriority(gpio_irq_conf[id].irqnb, EXTI_IRQ_PRIO);
    NVIC_EnableIRQ(gpio_irq_conf[id].irqnb);
}


/**
  * @brief  This function disable the interruption on the selected port/pin
  * @param  port : one of the gpio port
  * @param  pin : one of the gpio pin
  * @retval None
  */
void ch32_interrupt_disable(GPIO_TypeDef *port, uint32_t pin)
{
  (void)port; // TODO: See if port can be omitted from the function arguments (Port is not needed as the Interrupts are related to the pin number after initiliaztion)
  uint8_t id = get_pin_id(pin);
  gpio_irq_conf[id].callback = NULL;

  for (int i = 0; i < NB_EXTI; i++) {
    if (gpio_irq_conf[id].irqnb == gpio_irq_conf[i].irqnb
        && gpio_irq_conf[i].callback != NULL) {
      return;
    }
  }
  NVIC_DisableIRQ(gpio_irq_conf[id].irqnb);  
}

/**
  * @brief This function his called by the HAL if the IRQ is valid
  * @param  GPIO_Pin : one of the gpio pin
  * @retval None
  */
void _gpio_exti_callback(uint32_t GPIO_Pin)
{
  uint8_t irq_id = get_pin_id(GPIO_Pin);
  if (gpio_irq_conf[irq_id].callback != NULL) {
    gpio_irq_conf[irq_id].callback();
  }
}



#if defined(CH32V00x) || defined(CH32VM00X)

#ifdef __cplusplus
extern "C" {
#endif

void EXTI7_0_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI7_0_IRQHandler(void)
{
   uint32_t pin;
   for (pin = GPIO_Pin_0; pin <= GPIO_Pin_7; pin = pin << 1) 
   {
      if(EXTI_GetITStatus(pin))        
      {
        EXTI_ClearITPendingBit(pin);   //0x1 2 4 8 10 20 40 80
        _gpio_exti_callback(pin);
      }
   }
}
#ifdef __cplusplus
}
#endif


#elif defined(CH32X035)


#ifdef __cplusplus
extern "C" {
#endif

void EXTI7_0_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI15_8_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI25_16_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void EXTI7_0_IRQHandler(void)
{
   uint32_t pin;
   for (pin = GPIO_Pin_0; pin <= GPIO_Pin_7; pin = pin << 1) 
   {
      if(EXTI_GetITStatus(pin))
      {
        EXTI_ClearITPendingBit(pin);   //0x1 2 4 8 10 20 40 80
        _gpio_exti_callback(pin);
      }
   }
}

void EXTI15_8_IRQHandler(void)
{
   uint32_t pin;
   for (pin = GPIO_Pin_8; pin <= GPIO_Pin_15; pin = pin << 1) 
   {
      if(EXTI_GetITStatus(pin))
      {
        EXTI_ClearITPendingBit(pin);   //0x1 2 4 8 10 20 40 80
        _gpio_exti_callback(pin);
      }
   }
}

void EXTI25_16_IRQHandler(void)
{
   uint32_t pin;
   for (pin = GPIO_Pin_16; pin <= GPIO_Pin_23; pin = pin << 1) 
   {
      if(EXTI_GetITStatus(pin))
      {
        EXTI_ClearITPendingBit(pin);   //0x1 2 4 8 10 20 40 80
        _gpio_exti_callback(pin);
      }
   }
}


#ifdef __cplusplus
}
#endif


#else

#ifdef __cplusplus
extern "C" {
#endif

void EXTI0_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI1_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI2_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI3_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI4_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI9_5_IRQHandler(void)   __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI15_10_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
/**
  * @brief This function handles external line 0 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI0_IRQHandler(void)
{
  EXTI_ClearITPendingBit(EXTI_Line0); 
  _gpio_exti_callback(EXTI_Line0);
}

/**
  * @brief This function handles external line 1 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI1_IRQHandler(void)
{
   EXTI_ClearITPendingBit(EXTI_Line1); 
  _gpio_exti_callback(EXTI_Line1);
}

/**
  * @brief This function handles external line 2 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI2_IRQHandler(void)
{
  EXTI_ClearITPendingBit(EXTI_Line2); 
  _gpio_exti_callback(EXTI_Line2);
}

/**
  * @brief This function handles external line 3 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI3_IRQHandler(void)
{
  EXTI_ClearITPendingBit(EXTI_Line3); 
  _gpio_exti_callback(EXTI_Line3);
}

/**
  * @brief This function handles external line 4 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI4_IRQHandler(void)
{
   EXTI_ClearITPendingBit(EXTI_Line4); 
   _gpio_exti_callback(EXTI_Line4);
}


/**
  * @brief This function handles external line 5 to 9 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI9_5_IRQHandler(void)
{
  uint32_t pin;
  for (pin = GPIO_Pin_5; pin <= GPIO_Pin_9; pin = pin << 1) {
    if(EXTI_GetITStatus(pin))
    {
      EXTI_ClearITPendingBit(pin); 
      _gpio_exti_callback(pin);
    }
  }
}

/**
  * @brief This function handles external line 10 to 15 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI15_10_IRQHandler(void)
{
  uint32_t pin;
  for (pin = GPIO_Pin_10; pin <= GPIO_Pin_15; pin = pin << 1) {
      if(EXTI_GetITStatus(pin))
      {
        EXTI_ClearITPendingBit(pin); 
        _gpio_exti_callback(pin);
      }
  }
}

#ifdef __cplusplus
}
#endif

#endif  /* CH32V00x */

#endif /* EXTI_MODULE_ENABLED */



