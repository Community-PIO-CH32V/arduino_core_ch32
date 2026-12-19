/* CH57x/CH58x: WCH's peripheral drivers (system/<family>/SRC/StdPeriphDriver).
   The CH32 families build theirs through the ch32yyxx_*.c files; the CH5xx
   SDK has other file names. Unused functions are dropped by the linker. */
#if defined(CH58x)
#include "CH58x_adc.c"
#include "CH58x_clk.c"
#include "CH58x_flash.c"
#include "CH58x_gpio.c"
/* CH58x_i2c.c: replaced by ch5xx_i2c.c (the CH32 SPL API) */
#include "CH58x_pwm.c"
#include "CH58x_pwr.c"
#include "CH58x_spi0.c"
#include "CH58x_sys.c"
#include "CH58x_timer0.c"
#include "CH58x_timer1.c"
#include "CH58x_timer2.c"
#include "CH58x_timer3.c"
#include "CH58x_uart0.c"
#include "CH58x_uart1.c"
#include "CH58x_uart2.c"
#include "CH58x_uart3.c"
#endif
