/* The tuner's pitch finder on the computer (tools/test_all.sh): plucked-string notes, made at the rate the DSP sends
 * (half the sample rate), go through the same filter and pitch finder as on the pedal; each must come out as the
 * right note within 0.75 cents, from a 5-string bass's low B (31 Hz) up, and the screen must stay within 0.75 cents
 * over a whole fading note. Also: silence and a quiet note. Built at 44.1 and 48 kHz (1.2: at 48 kHz the lowest note
 * found had been 57 Hz). */
#include <stdio.h>
#include <math.h>
#ifndef M_PI                     /* glibc hides it under -std=c99 (Linux CI) */
#define M_PI 3.14159265358979323846
#endif
#include <stdlib.h>
#include "gp5_firmware.h"
#include "gp5_font.h"

/* what gp5_tuner.c uses from the rest of the platform */
volatile uint32_t gp5_link_blocks;
volatile uint8_t dsp_ctl_tuner, dsp_ctl_tuner_acked;
static uint32_t now_ms;
uint32_t gp5_ms(void) { return now_ms; }
void gp5_blit(unsigned x, unsigned y, unsigned w, unsigned h, const uint16_t *px) { (void)x; (void)y; (void)w; (void)h; (void)px; }
uint16_t gp5_color(uint32_t rgb) { return (uint16_t)rgb; }
int gp5_text_width(const gp5_font_t *f, const char *s) { (void)f; (void)s; return 0; }
int gp5_draw_text(uint16_t *b, unsigned w, unsigned h, int x, int y, const gp5_font_t *f, const char *s, uint32_t fg)
{ (void)b; (void)w; (void)h; (void)y; (void)f; (void)s; (void)fg; return x; }
#include "gp5_tuner.c"

static unsigned seed = 1;
static double noise(void) { seed = seed * 1103515245u + 12345u; return ((seed >> 8) & 0xFFFF) / 32768.0 - 1.0; }

/* a note: 6 harmonics, the higher ones weaker and dying faster, a little noise; level in dB below full scale.
 * Returns the pitch found (Hz) after `ms` of playing. */
static float play(double hz, double db, double ms)
{
    const double rate = GP5_SAMPLE_RATE / 2.0;
    int32_t words[GP5_TUNER_WORDS], out[GP5_TUNER_WORDS];
    double a = pow(10.0, db / 20.0) * 2147483647.0 * 0.4, t = 0;
    unsigned blocks = (unsigned)(ms / 1000.0 * rate / GP5_TUNER_WORDS), b, i, h;
    t_mode = 1; t_from = 0; t_wr = 0;
    for (i = 0; i < 7; i++) hist[i] = 0;
    for (b = 0; b < blocks; b++) {
        for (i = 0; i < GP5_TUNER_WORDS; i++, t += 1.0 / rate) {
            double v = 0;
            if (hz > 0)
                for (h = 1; h <= 6; h++) v += sin(2 * M_PI * hz * h * t + h) * exp(-t * (1.0 + h)) / h;
            words[i] = (int32_t)(a * v + a * 0.01 * noise());
        }
        gp5_tuner_link(words, out, GP5_TUNER_WORDS);
    }
    return reading(t_wr);
}

/* 1.2: the firmware keeps playing and hands the guitar over at its own rate (gp5_tuner_listen); 64 samples a block */
static float play_listen(double hz, double ms)
{
    const double rate = GP5_SAMPLE_RATE;
    int32_t x[64], words[GP5_TUNER_WORDS], out[GP5_TUNER_WORDS];
    double a = pow(10.0, -12.0 / 20.0) * 2147483647.0 * 0.4, t = 0;
    unsigned blocks = (unsigned)(ms / 1000.0 * rate / 64), b, i, h;
    t_wr = 0;
    for (b = 0; b < blocks; b++) {
        for (i = 0; i < 64; i++, t += 1.0 / rate) {
            double v = 0;
            for (h = 1; h <= 6; h++) v += sin(2 * M_PI * hz * h * t + h) * exp(-t * (1.0 + h)) / h;
            x[i] = (int32_t)(a * v);
        }
        for (i = 0; i < GP5_TUNER_WORDS; i++) words[i] = 0;
        if (gp5_tuner_link(words, out, GP5_TUNER_WORDS)) return -1;   /* the link must stay the firmware's */
        gp5_tuner_listen(x, 64);
    }
    return reading(t_wr);
}

/* what the screen shows over a whole plucked note (2.5 s, readings every 30 ms as on the pedal): the worst distance
 * from the true pitch in cents after the first 300 ms, -1 if no note was shown */
static float screen_worst(double hz)
{
    const double rate = GP5_SAMPLE_RATE / 2.0;
    int32_t words[GP5_TUNER_WORDS], out[GP5_TUNER_WORDS];
    double a = pow(10.0, -12.0 / 20.0) * 2147483647.0 * 0.4, t = 0;
    float worst = -1;
    unsigned i, h;
    t_shown = 1; t_sound = 0; dsp_ctl_tuner_acked = 1; t_mode = 1; t_from = 0; t_wr = t_rd = 0;
    t_hz = t_pend = 0; t_next = 0; now_ms = 0;
    for (i = 0; i < 7; i++) hist[i] = 0;
    while (t < 2.5) {
        for (i = 0; i < GP5_TUNER_WORDS; i++, t += 1.0 / rate) {
            double v = 0;
            for (h = 1; h <= 6; h++) v += sin(2 * M_PI * hz * h * t + h) * exp(-t * (1.0 + h)) / h;
            words[i] = (int32_t)(a * v);
        }
        gp5_tuner_link(words, out, GP5_TUNER_WORDS);
        if ((uint32_t)(t * 1000) > now_ms) {
            now_ms = (uint32_t)(t * 1000);
            gp5_tuner_poll();
            if (t > 0.3 && t_hz > 0) { float e = fabsf(1200.0f * log2f(t_hz / (float)hz)); if (e > worst) worst = e; }
        }
    }
    t_shown = 0; dsp_ctl_tuner_acked = 0; t_mode = 0;
    return worst;
}

int main(void)
{
    static const double notes[] = { 30.87, 41.2, 55.0, 61.74, 82.41, 110.0, 146.83, 196.0, 246.94, 329.63, 440.0, 659.26, 1046.5 };
    static const double off[] = { 0, -20, +7, -3, +45 };
    static const char *const nm[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    unsigned i, k, bad = 0;
    float worst = 0;
    for (i = 0; i < sizeof notes / sizeof notes[0]; i++)
        for (k = 0; k < sizeof off / sizeof off[0]; k++) {
            double hz = notes[i] * pow(2.0, off[k] / 1200.0);
            int want_note, got_note;
            float want_c, got_c, f = play(hz, -12.0, 300.0), err;
            gp5_tuner_note((float)hz, &want_note, &want_c);
            if (f <= 0) { printf("FAIL %.2f Hz: no pitch\n", hz); bad++; continue; }
            gp5_tuner_note(f, &got_note, &got_c);
            err = fabsf(got_c - want_c);
            if (err > 50) err = 100 - err;
            if (err > worst) worst = err;
            if (got_note != want_note || err > 0.75f) {
                printf("FAIL %.2f Hz (%s %+.1f): found %.2f Hz (%s %+.1f)\n", hz, nm[want_note], want_c, f, nm[got_note], got_c);
                bad++;
            }
        }
    printf("tuner: %u notes, worst %.2f cents off\n", (unsigned)(sizeof notes / sizeof notes[0] * sizeof off / sizeof off[0]), worst);
    {   /* the screen over whole notes, from a 5-string bass's low B to a high E */
        static const double sn[] = { 30.87, 41.2, 55.0, 82.41, 329.63, 659.26, 1046.5, 1318.5 };
        float sw = 0;
        for (i = 0; i < sizeof sn / sizeof sn[0]; i++) {
            float e = screen_worst(sn[i]);
            if (e < 0 || e > 0.75f) { printf("FAIL the screen over a %.2f Hz note: %.2f cents off at worst\n", sn[i], e); bad++; }
            if (e > sw) sw = e;
        }
        printf("tuner: the screen over %u whole notes, worst %.2f cents off\n", (unsigned)(sizeof sn / sizeof sn[0]), sw);
    }
    if (play(0, -12.0, 300.0) != 0) { printf("FAIL silence gave a pitch\n"); bad++; }
    {
        float f = play(110.0, -40.0, 300.0);
        if (f < 109.9f || f > 110.1f) { printf("FAIL a quiet A (-40 dB): %.2f Hz\n", f); bad++; }
    }
    {   /* log2_ against the C library's */
        float x;
        for (x = 0.01f; x < 1000.0f; x *= 1.37f)
            if (fabsf(log2_(x) - log2f(x)) > 2e-6f * (fabsf(log2f(x)) + 1.0f)) { printf("FAIL log2_(%g)\n", x); bad++; break; }
    }
    {   /* 1.2: shown with the firmware's sound: the DSP isn't told, the link stays the firmware's, the pitch is found */
        float f;
        t_mode = 0; dsp_ctl_tuner = dsp_ctl_tuner_acked = 0;
        gp5_tuner_sound(GP5_TUNER_FIRMWARE); gp5_tuner_show(); gp5_tuner_poll();
        if (dsp_ctl_tuner != 0 || t_mode != 3u) { printf("FAIL firmware sound: DSP told %u, mode %u\n", dsp_ctl_tuner, t_mode); bad++; }
        f = play_listen(146.83, 300.0);
        if (f < 146.7f || f > 146.95f) { printf("FAIL firmware sound: a D found as %.2f Hz\n", f); bad++; }
        {   /* and through gp5_tuner_poll (the copy out of the ring, two readings to show a note): a bass's low E */
            unsigned r;
            f = play_listen(41.2, 300.0);
            t_hz = t_pend = 0; t_rd = 0;
            for (r = 0; r < 2u; r++) { now_ms += EVERY_MS; gp5_tuner_poll(); }
            if (t_hz < 41.15f || t_hz > 41.25f) { printf("FAIL firmware sound: a low E (41.2 Hz) shown as %.2f Hz\n", t_hz); bad++; }
        }
        gp5_tuner_sound(GP5_TUNER_FIRMWARE_MUTED); gp5_tuner_poll();   /* muted by the firmware: still its link */
        if (dsp_ctl_tuner != 0 || t_mode != 3u) { printf("FAIL firmware muted: DSP told %u, mode %u\n", dsp_ctl_tuner, t_mode); bad++; }
        f = play_listen(110.0, 300.0);
        if (f < 109.9f || f > 110.1f) { printf("FAIL firmware muted: an A found as %.2f Hz\n", f); bad++; }
        gp5_tuner_sound(GP5_TUNER_FIRMWARE); gp5_tuner_poll();
        if (dsp_ctl_tuner != 0 || t_mode != 3u) { printf("FAIL firmware muted -> sound: DSP told %u, mode %u\n", dsp_ctl_tuner, t_mode); bad++; }
        gp5_tuner_sound(0); gp5_tuner_poll();        /* muted from here: the DSP is asked for the link */
        if (dsp_ctl_tuner != 1) { printf("FAIL firmware sound -> muted: DSP told %u\n", dsp_ctl_tuner); bad++; }
        gp5_tuner_sound(GP5_TUNER_FIRMWARE); gp5_tuner_hide(); gp5_tuner_poll();
        if (dsp_ctl_tuner != 0 || t_mode != 0u) { printf("FAIL closed: DSP told %u, mode %u\n", dsp_ctl_tuner, t_mode); bad++; }
        {   int32_t x[64] = { 0 }; uint32_t w = t_wr; gp5_tuner_listen(x, 64);
            if (t_wr != w) { printf("FAIL listened while closed\n"); bad++; } }
    }
    if (bad) { printf("%u failed\n", bad); return 1; }
    printf("ok\n");
    return 0;
}
