/* GP-5 board: the volume source, a pot. #included by main.c where its data must sit (see board.c). */

/* Volume knob: a pot on A28 = SAR ADC channel 9, set up and filtered as stock does it
 * (0x5a450: clock divider 7, Vref 1, mode 0, calibration; 0x47ce8: analog enable for A28;
 * 0x47d10 every 10 ms: filt = (sample + 3 * filt) / 4, a new value is taken when it differs from the
 * last one by 64 or more at once, or by 16 or more for over 20 readings). Value = 12 bits >> 4. */
static uint32_t knob_filt, knob_last;
static uint8_t knob_cnt;

static void knob_init(void)
{
    gp5_adc_init();                              /* clock divider setting 7, reference = supply, calibrated */
    gp5_reg_bits_set(GP5_GPIO_A_ANA_EN, GP5_PIN(28));
}

static void knob_poll(void)
{
    uint32_t v = (uint16_t)gp5_adc_read(9), d;

    knob_filt = (v + 3 * knob_filt) >> 2;
    d = knob_filt > knob_last ? knob_filt - knob_last : knob_last - knob_filt;
    if (!(d >> 4)) { knob_cnt = 0; return; }
    if (knob_cnt++ < 21 && !(d >> 6)) return;
    knob_last = knob_filt;
    knob_cnt = 0;
}

static unsigned knob_value(void) { return (knob_last >> 4) & 0xFF; }
