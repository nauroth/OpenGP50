/* GP-5 board: the pins and screen size the platform uses. One board per build: build.sh puts
 * board/<board>/ on the include path (platform/build_firmware.sh --board). */

#define DC_PIN   GP5_PIN(7)    /* A7  low = command (the SPIM port-0 MISO pin, taken back as GPIO) */
#define CS_PIN   GP5_PIN(9)    /* A9  low = selected */
#define RST_PIN  GP5_PIN(16)   /* A16 low = reset */
#define LCD_PINS (DC_PIN | CS_PIN | RST_PIN)

#define W 160
#define H 80

#define FOOT_PIN  GP5_PIN(17)    /* port A: foot switch, active low */
#define PARA_PIN  GP5_PIN(6)     /* port B: PARA knob push button, active low */
#define ENC_PINS  (GP5_PIN(2) | GP5_PIN(3))   /* port B: PARA knob quadrature (both high at a detent) */
