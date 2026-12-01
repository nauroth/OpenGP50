/* GP-5 board: pin set-up, backlight, screen panel, switch and LED pins. #included by main.c, so a
 * build stays one translation unit (tools/test_board_bytes.sh compares the GP-5 image with upstream's). */

static void board_init(void)
{
    /* 0x47d90: A24 then A22 as outputs; A22 high, A24 low */
    out_pin(GP5_PIN(24));
    out_pin(GP5_PIN(22));
    gp5_reg_bits_set(GP5_GPIO_A_PU, GP5_PIN(22) | GP5_PIN(24));
    gp5_reg_bits_set(GP5_GPIO_A_PD, GP5_PIN(22) | GP5_PIN(24));
    gp5_reg_bits_clear(GP5_GPIO_A_IE, GP5_PIN(22) | GP5_PIN(24));
    gp5_reg_bits_set(GP5_GPIO_A_OE, GP5_PIN(22) | GP5_PIN(24));
    gp5_reg_bits_set(GP5_GPIO_A_OUT, GP5_PIN(22));
    gp5_reg_bits_clear(GP5_GPIO_A_OUT, GP5_PIN(24));
    delay_ms(50);

    /* 0x47f44: A15 output, low (stock raises it after the first frame, see main) */
    out_pin(GP5_PIN(15));
    gp5_reg_bits_set(GP5_GPIO_A_PU, GP5_PIN(15));
    gp5_reg_bits_set(GP5_GPIO_A_PD, GP5_PIN(15));
    gp5_reg_bits_clear(GP5_GPIO_A_IE, GP5_PIN(15));
    gp5_reg_bits_set(GP5_GPIO_A_OE, GP5_PIN(15));
    gp5_reg_bits_clear(GP5_GPIO_A_OUT, GP5_PIN(15));

    /* 0x47fbc: B5 output, low */
    gp5_gpio_b_digital(5);
    gp5_reg_bits_set(GP5_GPIO_B_PU, GP5_PIN(5));
    gp5_reg_bits_set(GP5_GPIO_B_PD, GP5_PIN(5));
    gp5_reg_bits_clear(GP5_GPIO_B_IE, GP5_PIN(5));
    gp5_reg_bits_set(GP5_GPIO_B_OE, GP5_PIN(5));
    gp5_reg_bits_clear(GP5_GPIO_B_OUT, GP5_PIN(5));

    /* 0x47e20: SPIM on port 0 (A5/A6/A7), THEN A7 (the port's MISO) back to GPIO for DC */
    gp5_spim_pins_port0();
    out_pin(DC_PIN);
    out_pin(CS_PIN);
    out_pin(RST_PIN);
    gp5_reg_bits_set(GP5_GPIO_A_PU, LCD_PINS);
    gp5_reg_bits_clear(GP5_GPIO_A_PD, LCD_PINS);
    gp5_reg_bits_clear(GP5_GPIO_A_IE, LCD_PINS);
    gp5_reg_bits_set(GP5_GPIO_A_OE, LCD_PINS);
    gp5_reg_bits_set(GP5_GPIO_A_OUT, DC_PIN);
    gp5_reg_bits_set(GP5_GPIO_A_OUT, CS_PIN);
    gp5_reg_bits_set(GP5_GPIO_A_OUT, RST_PIN);
}

/* 0x48590 + 0x485ec: backlight = TIMER5 PWM on A10, duty in percent */
static void backlight(unsigned percent)
{
    gp5_backlight_on(percent);                   /* timer 5 pulse-width output on A10 (hal/backlight.c) */
}

/* Keep FW12's proven display writes while LEDs are stopped. Once the LED IRQ is
 * active, hardware SET/CLR aliases prevent either writer restoring stale bits.
 * Only the main loop starts the IRQ; a faulted LED driver never re-enables it. */
static void lcd_pin(uint32_t pins, int high)
{
    if (gp5_led_status == 1) gp5_reg_set(high ? GP5_GPIO_A_SET : GP5_GPIO_A_CLR, pins);
    else if (high) gp5_reg_bits_set(GP5_GPIO_A_OUT, pins);
    else gp5_reg_bits_clear(GP5_GPIO_A_OUT, pins);
}

static void lcd_cmd(uint8_t b)
{
    lcd_pin(DC_PIN, 0);
    lcd_pin(CS_PIN, 0);
    gp5_spim_send(&b, 1);
    lcd_pin(CS_PIN, 1);
    lcd_pin(DC_PIN, 1);
}

static void lcd_dat(uint8_t *b, unsigned n)
{
    lcd_pin(CS_PIN, 0);
    gp5_spim_send(b, n);
    lcd_pin(CS_PIN, 1);
}

/* stock init sequence (@0x48330) as {cmd, n_args, args...}; n_args 0xFF ends */
static const uint8_t initseq[] = {
    0x11, 0,  0x21, 0,
    0xB1, 3, 0x05,0x3A,0x3A,  0xB2, 3, 0x05,0x3A,0x3A,
    0xB3, 6, 0x05,0x3A,0x3A,0x05,0x3A,0x3A,  0xB4, 1, 0x03,
    0xC0, 3, 0x62,0x02,0x04,  0xC1, 1, 0xC0,  0xC2, 2, 0x0D,0x00,
    0xC3, 2, 0x8D,0x6A,  0xC4, 2, 0x8D,0xEE,  0xC5, 1, 0x0E,
    0xE0, 16, 0x10,0x0E,0x02,0x03,0x0E,0x07,0x02,0x07,0x0A,0x12,0x27,0x37,0x00,0x0D,0x0E,0x10,
    0xE1, 16, 0x10,0x0E,0x03,0x03,0x0F,0x06,0x02,0x08,0x0A,0x13,0x26,0x36,0x00,0x0D,0x0E,0x10,
    0x3A, 1, 0x05,  0x36, 1, 0xA0,  0x28, 0,  0x29, 0,     /* 0x36 = 0xA0: rotation; colour order bit clear (0xA8 swapped red and blue) */
    0x00, 0xFF
};

static void panel_init(void)
{
    uint8_t args[16];
    const uint8_t *p = initseq;
    gp5_reg_bits_set(GP5_GPIO_A_OUT, RST_PIN);   delay_ms(1);
    gp5_reg_bits_clear(GP5_GPIO_A_OUT, RST_PIN); delay_ms(1);
    gp5_reg_bits_set(GP5_GPIO_A_OUT, RST_PIN);   delay_ms(120);
    for (;;) {
        uint8_t cmd = p[0], n = p[1], i;
        if (n == 0xFF) break;
        lcd_cmd(cmd);
        for (i = 0; i < n; i++) args[i] = p[2 + i];   /* SPIM_Send takes a non-const buffer */
        if (n) lcd_dat(args, n);
        p += 2 + n;
    }
}

static void set_window(unsigned x0, unsigned x1, unsigned y0, unsigned y1)
{
    uint8_t a[4];
    x0 += 1; x1 += 1; y0 += 26; y1 += 26;             /* panel offsets (stock fill_rect @0x48268) */
    lcd_cmd(0x2A); a[0] = x0 >> 8; a[1] = x0; a[2] = x1 >> 8; a[3] = x1; lcd_dat(a, 4);
    lcd_cmd(0x2B); a[0] = y0 >> 8; a[1] = y0; a[2] = y1 >> 8; a[3] = y1; lcd_dat(a, 4);
    lcd_cmd(0x2C);
}

static void io_init(void)
{
    /* inputs with pull-up: IE set, OE clear, PU set, PD clear (stock @0x47ee4 for B6 and A17) */
    gp5_reg_bits_set(GP5_GPIO_B_IE, PARA_PIN | ENC_PINS);
    gp5_reg_bits_clear(GP5_GPIO_B_OE, PARA_PIN | ENC_PINS);
    gp5_reg_bits_set(GP5_GPIO_B_PU, PARA_PIN | ENC_PINS);
    gp5_reg_bits_clear(GP5_GPIO_B_PD, PARA_PIN | ENC_PINS);
    gp5_reg_bits_set(GP5_GPIO_A_IE, FOOT_PIN);
    gp5_reg_bits_clear(GP5_GPIO_A_OE, FOOT_PIN);
    gp5_reg_bits_set(GP5_GPIO_A_PU, FOOT_PIN);
    gp5_reg_bits_clear(GP5_GPIO_A_PD, FOOT_PIN);

    /* LEDs: outputs, low (stock @0x4800c) */
    out_pin(GP5_PIN(31));
    out_pin(GP5_PIN(30));
    out_pin(GP5_PIN(29));
    gp5_reg_bits_set(GP5_GPIO_A_PU, LED_PINS);
    gp5_reg_bits_set(GP5_GPIO_A_PD, LED_PINS);
    gp5_reg_bits_clear(GP5_GPIO_A_IE, LED_PINS);
    gp5_reg_bits_set(GP5_GPIO_A_OE, LED_PINS);
    gp5_reg_bits_clear(GP5_GPIO_A_OUT, LED_PINS);
}
