/* GP-5 open platform (1.1): the tuner. A firmware shows it (gp5_tuner_show, from a control of its choosing); the
 * platform then mutes the sound, finds the pitch and draws it, until a press of the foot switch or PARA closes it.
 *
 * The hand-over: the DSP is told (link command 0x7F07, dsp_ctl.c) and fades the firmware's sound out over 16 blocks;
 * then it stops calling fw_process() and sends the guitar instead, at half the sample rate, in the first 32 words of
 * the audio link (platform/dsp/audio.h). Here the firmware's on_block() stops being called 30 ms after the DSP said
 * yes, and the first words that arrive after that are skipped (still the firmware's, on their way). Closing goes the
 * other way: the DSP runs the firmware again at once with its sound still muted, on_block() comes back a few blocks
 * later, and the sound fades in. The firmware's words to the DSP are zeros meanwhile.
 *
 * With the firmware's own sound asked for (gp5_tuner_sound(GP5_TUNER_FIRMWARE), 1.2) none of that happens: the DSP isn't
 * told, the firmware keeps playing, and it hands the guitar over itself, from its on_block() (gp5_tuner_listen). The
 * same with GP5_TUNER_FIRMWARE_MUTED, where the firmware has faded its own sound out: the tuner only shows MUTE.
 *
 * The pitch: the guitar filtered and halved again here (11,025 or 12,000 samples a second) into a ring of 1,024; every
 * 30 ms YIN (de Cheveigne and Kawahara, 2002) finds the period, 27 Hz (below a 5-string bass's low B, 31 Hz) to about
 * 1,400 Hz, and a closer look makes it precise (see "the pitch" below). 1.2; 1.1 kept 512 samples and found 52 Hz up,
 * 57 Hz up at 48 kHz: no bass, not even a low A there (found by matthiasb85), and a fading note read flat. */
#include <stdint.h>
#include "gp5_firmware.h"
#include "gp5_font.h"
#include "gp5_tuner.h"
#include "fonts/tuner_40.h"
#include "fonts/tuner_16.h"

#define FS ((float)GP5_SAMPLE_RATE / 8.0f)  /* the rate the pitch is found at */
#define RING 1024u                        /* at twice FS (a power of 2, at least TAKE, and room to write while we copy) */
#define SPAN 480u                         /* samples at FS one reading looks at: 80 ms at 6,000 */
#define WIN 100u                          /* samples compared while looking for the period */
#define TMAX 220u                         /* longest period looked for: 27 Hz at 6,000, 25 Hz at 5,512 (low B 31) */
#define SLIDE 8u                          /* how far the fine search may move from the first guess */
#define EVERY_MS 30u
#define HOLD_MS 500u                      /* a note stays on the screen this long after the pitch is lost */

static volatile uint8_t t_shown;          /* the screen is the tuner's */
static volatile uint8_t t_mode;           /* the link: 0 the firmware's, 1 the tuner's, 2 going back, 3 the firmware's
                                             while it hands the guitar over (gp5_tuner_listen, 1.2) */
static volatile uint32_t t_from;          /* gp5_link_blocks from which mode 1 feeds / mode 2 gives the link back */
static volatile uint32_t t_wr;            /* samples written to ring[] */
static int16_t ring[RING];
static int16_t span[SPAN];               /* the samples one reading looks at, copied out of ring[] first (1.2): a
                                             firmware that keeps playing leaves the search little time, and the
                                             interrupt would write over them meanwhile */
static int32_t hist[7];                   /* the half-band filter's last inputs */
static uint8_t own[2];                    /* the tuner took this switch's press: its release is the tuner's too */
static uint32_t t_ack, t_next, t_seen, t_rd;
static float t_hz, t_pend;                /* the pitch shown (0: none), one waiting to be confirmed */

#ifdef GP5_TUNER
int gp5_tuner_show(void)
{
    if (!t_shown) { t_shown = 1; t_hz = 0; t_pend = 0; own[0] = own[1] = 0; }
    return 1;
}
#else
int gp5_tuner_show(void) { return 0; }    /* no audio link of 32 words or more (firmware.json): no tuner */
#endif
static uint8_t t_sound;                   /* gp5_tuner_sound(): 0 nothing, 1 the dry guitar, 2 the firmware's, 3 the
                                             firmware's, muted by it (1.2) */
void gp5_tuner_sound(int sound)
{
    t_sound = (uint8_t)(sound == GP5_TUNER_FIRMWARE ? 2 : sound == GP5_TUNER_FIRMWARE_MUTED ? 3 : sound != 0);
}
void gp5_tuner_hide(void) { t_shown = 0; }
int gp5_tuner_shown(void) { return t_shown; }

/* ---- the link's interrupt ---- */
static void feed(const int32_t *in, unsigned n)
{
    unsigned i, k;
    uint32_t w = t_wr;
    for (i = 0; i < n; i++) {
        for (k = 0; k < 6u; k++) hist[k] = hist[k + 1];
        hist[6] = in[i] >> 6;
        if (i & 1u) {                     /* half-band low-pass (-1 0 9 16 9 0 -1) / 32, every second sample */
            int32_t y = (16 * hist[3] + 9 * (hist[2] + hist[4]) - hist[0] - hist[6]) >> 14;
            ring[w++ & (RING - 1u)] = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
        }
    }
    t_wr = w;
}

int gp5_tuner_link(const int32_t *in, int32_t *out, unsigned n)
{
    unsigned m = t_mode, i;
    if (!m || m == 3u) return 0;
    if ((int32_t)(gp5_link_blocks - t_from) >= 0) {
        if (m == 2u) { t_mode = 0; return 0; }
        feed(in, GP5_TUNER_WORDS);
    }
    for (i = 0; i < n; i++) out[i] = 0;
    return 1;
}

/* 1.2: the guitar from the firmware's on_block(), n samples at the firmware's rate (full scale +-2^31); halved here
 * to the rate the DSP would send */
void gp5_tuner_listen(const int32_t *guitar, unsigned n)
{
    int32_t half[GP5_TUNER_WORDS];
    unsigned i, k;
    if (t_mode != 3u) return;
    while (n >= 2u) {
        k = n / 2u < GP5_TUNER_WORDS ? n / 2u : GP5_TUNER_WORDS;
        for (i = 0; i < k; i++) half[i] = (guitar[2u * i] >> 1) + (guitar[2u * i + 1u] >> 1);
        feed(half, k);
        guitar += 2u * k; n -= 2u * k;
    }
}

/* ---- the pitch ----
 * Two looks at the guitar (1.2). The last 80 ms, halved again (span[], 6,000 a second), find the period of any note:
 * a bass's low B needs that long. Above about 375 Hz a period is too few of those samples to be precise (a high E's
 * is 4.5), so the last 50 ms of the ring (12,000 a second) are looked at again for it, quickly enough that the
 * interrupt doesn't reach them first. */
#define TAKE (2u * SPAN + 22u)            /* ring samples one span[] is made from (the low-pass needs 22 more) */
#define HI_LEN 600u                       /* ring samples for a high note */
#define HI_WIN 200u
#define HI_TMAX 40u                       /* (in ring samples: 300 Hz at 12,000) */
#define HI_BELOW 16.0f                    /* span[] periods shorter than this (375 Hz at 6,000) are looked at again */

/* YIN: the first period (in samples, roughly) whose difference function dips below 0.15 of its running mean, from
 * fs / 1400 to tmax, comparing win samples; 0 if none, or if the len samples from x[from] are too quiet */
static float yin(const int16_t *x, unsigned mask, uint32_t from, unsigned len, unsigned win, unsigned tmax, float fs)
{
    unsigned tau, j, tmin = (unsigned)(fs / 1400.0f);
    float sum = 0, p1 = 1, d1 = 0, d2 = 0, e = 0;
    int found = 0;
    for (j = 0; j < len; j++) { float v = x[(from + j) & mask]; e += v * v; }
    if (e < (float)len * 60.0f * 60.0f) return 0;                  /* below about -55 dBFS: nothing played */
    for (tau = 1; tau <= tmax; tau++) {
        float d = 0, cm;
        for (j = 0; j < win; j++) {
            float v = (float)(x[(from + j) & mask] - x[(from + j + tau) & mask]);
            d += v * v;
        }
        sum += d;
        cm = sum > 0 ? d * (float)tau / sum : 1.0f;
        if (!found) found = tau >= tmin && cm < 0.15f;
        else if (cm >= p1) {              /* the dip was at tau - 1: between the samples, on a parabola */
            float den = d2 - 2.0f * d1 + d;
            return (float)(tau - 1u) + (den > 0 ? 0.5f * (d2 - d) / den : 0);
        }
        p1 = cm; d2 = d1; d1 = d;
    }
    return 0;
}

/* The period t made precise: the dip k periods along is as deep and k times as precise. Look around it over all len
 * samples, not just a window (a bass's period is longer than WIN), comparing x(t + lag) with g x(t) at its best g: a
 * fading note still has the same period, where a plain difference puts the dip early (several cents on a bass). If
 * the deepest is at an edge, move that way, while it can't be the next period's dip. The period, or 0 if no dip. */
static float closer(const int16_t *x, unsigned mask, uint32_t from, unsigned len, float t, unsigned k)
{
    unsigned c = (unsigned)((float)k * t + 0.5f), slide = (unsigned)(t * 0.5f), i, j, n, lo, best;
    float dd[5], den, off;
    slide = slide > SLIDE + 2u ? SLIDE : slide > 2u ? (slide - 2u) & ~1u : 0u;
    if (c < 3u + slide || c + 2u + slide >= len) return 0;
    n = len - 2u - slide - c;
    lo = c - 2u;
    for (;;) {
        best = 0;
        for (i = 0; i < 5u; i++) {
            float xx = 0, xy = 0, yy = 0;
            for (j = 0; j < n; j++) {
                float a = (float)x[(from + j) & mask], b = (float)x[(from + j + lo + i) & mask];
                xx += a * a; xy += a * b; yy += b * b;
            }
            dd[i] = xx > 0 ? yy - xy * xy / xx : 0;
            if (dd[i] < dd[best]) best = i;
        }
        if (best == 0 && lo + slide > c - 2u) lo -= 2u;
        else if (best == 4u && lo < c - 2u + slide) lo += 2u;
        else break;
    }
    if (best == 0 || best == 4u) return 0;
    den = dd[best - 1] - 2.0f * dd[best] + dd[best + 1];
    off = den > 0 ? 0.5f * (dd[best - 1] - dd[best + 1]) / den : 0;
    return ((float)(lo + best) + off) / (float)k;
}

/* t made precise in steps, 1, 3, 9 ... periods along, up to as many as leave two periods (or win) to compare */
static float precise(const int16_t *x, unsigned mask, uint32_t from, unsigned len, unsigned win, float t)
{
    float room = (float)(len - 2u - SLIDE) - (2.0f * t > (float)win ? 2.0f * t : (float)win), t1;
    unsigned kmax = room > t ? (unsigned)(room / (t + 0.5f)) : 1u, k = 1u;
    for (;;) {
        t1 = closer(x, mask, from, len, t, k);
        if (t1 <= 0) return t;
        t = t1;
        if (k >= kmax) return t;
        k = 3u * k < kmax ? 3u * k : kmax;
    }
}

float gp5_tuner_pitch(const int16_t *x, unsigned mask, uint32_t from, float fs)
{
    float t = yin(x, mask, from, SPAN, WIN, TMAX, fs);
    return t > 0 ? fs / precise(x, mask, from, SPAN, WIN, t) : 0;
}

/* The pitch in the samples written before w (see above); -1 if the interrupt wrote over them while they were read */
static float reading(uint32_t w)
{
    static const int16_t hb[6] = { 10195, -2826, 1151, -434, 122, -14 };   /* Q15, the centre tap 16380 */
    unsigned m, k;
    uint32_t a = w - TAKE + 11u;
    float t, th;
    /* span[]: halved through a 23-tap half-band low-pass (flat to 2.2 kHz within 0.2 dB, -33 dB from 3.8 kHz) */
    for (m = 0; m < SPAN; m++, a += 2u) {
        int32_t y = 16380 * (int32_t)ring[a & (RING - 1u)];
        for (k = 0; k < 6u; k++)
            y += hb[k] * ((int32_t)ring[(a - 2u * k - 1u) & (RING - 1u)] + ring[(a + 2u * k + 1u) & (RING - 1u)]);
        y = (y + 16384) >> 15;
        span[m] = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
    }
    if (t_wr - w > RING - TAKE) return -1.0f;
    t = yin(span, 0xFFFFFFFFu, 0, SPAN, WIN, TMAX, FS);
    if (t >= HI_BELOW) return FS / precise(span, 0xFFFFFFFFu, 0, SPAN, WIN, t);
    /* a high note (or none found): the ring itself, at twice FS */
    th = yin(ring, RING - 1u, w - HI_LEN, HI_LEN, HI_WIN, HI_TMAX, 2.0f * FS);
    if (th > 0) th = precise(ring, RING - 1u, w - HI_LEN, HI_LEN, HI_WIN, th);
    if (t_wr - w > RING - HI_LEN) return -1.0f;
    return th > 0 ? 2.0f * FS / th : t > 0 ? FS / t : 0;
}

static float log2_(float x)               /* (no C library here) */
{
    union { float f; uint32_t u; } v = { x };
    int e = (int)((v.u >> 23) & 255u) - 127;
    float m, s, s2;
    v.u = (v.u & 0x007FFFFFu) | 0x3F800000u;          /* 1 <= m < 2 */
    m = v.f;
    if (m > 1.41421356f) { m *= 0.5f; e++; }
    s = (m - 1.0f) / (m + 1.0f); s2 = s * s;        /* ln m = 2 atanh s */
    return (float)e + 2.0f * s * (1.0f + s2 * (1.0f / 3 + s2 * (1.0f / 5 + s2 * (1.0f / 7 + s2 / 9)))) * 1.44269504f;
}

void gp5_tuner_note(float hz, int *note, float *cents)
{
    float m = 69.0f + 12.0f * log2_(hz / 440.0f);
    int n = (int)(m + 0.5f);
    *cents = (m - (float)n) * 100.0f;
    *note = ((n % 12) + 12) % 12;
}

static float cents_apart(float a, float b) { float c = 1200.0f * log2_(a / b); return c < 0 ? -c : c; }

void gp5_tuner_poll(void)
{
    uint32_t now = gp5_ms(), w;
    float hz;
    int dsp = t_shown && t_sound < 2u;                 /* the DSP has the guitar (1.1); else the firmware hands it over */
    dsp_ctl_tuner = (uint8_t)(dsp ? 1u + t_sound : 0u); /* 0x7F07: 1 silence, 2 the dry guitar */
    if (dsp) {
        if (dsp_ctl_tuner_acked && t_mode != 1u) {
            if (!t_ack) t_ack = now | 1u;
            else if (now - t_ack >= 30u) { t_from = gp5_link_blocks + 4u; t_rd = t_wr; t_mode = 1; }
        }
    } else {
        t_ack = 0;
        if (t_mode == 1u && !dsp_ctl_tuner_acked) { t_from = gp5_link_blocks + 3u; t_mode = 2; }
        if (t_mode == 3u && !t_shown) t_mode = 0;
        if (t_mode == 0u && t_shown) {                 /* (after the DSP gave the link back, if it had it) */
            unsigned k;
            for (k = 0; k < 7u; k++) hist[k] = 0;
            t_rd = t_wr; t_mode = 3;
        }
    }
    if ((t_mode != 1u && t_mode != 3u) || (int32_t)(now - t_next) < 0) return;
    t_next = now + EVERY_MS;
    w = t_wr;
    if (w - t_rd < TAKE) return;                       /* not enough since the tuner opened */
    hz = reading(w);
    if (hz < 0) return;                                /* written over while we copied (a long pause): drop it */
    if (hz <= 0) { if (t_hz > 0 && now - t_seen > HOLD_MS) t_hz = 0; return; }
    t_seen = now;
    if (t_hz > 0 && cents_apart(hz, t_hz) < 40.0f) t_hz += 0.4f * (hz - t_hz);   /* steady: smooth it */
    else if (t_pend > 0 && cents_apart(hz, t_pend) < 40.0f) t_hz = hz;            /* a new note, seen twice */
    t_pend = hz;
}

/* ---- the screen and the LEDs ---- */
#define BLACK 0x000000u
#define GREY  0x707070u
#define GREEN 0x40E070u
#define AMBER 0xFFB030u
#define IN_TUNE 3                         /* cents either way */
#define BAND_H 4u                         /* text is drawn in bands of 4 rows, at most 56 pixels wide (on the stack) */
#define BAND_W 56u
#define NOTE_X 52u                        /* the note: 56 pixels, centred */
#define NOTE_Y 8u
#define CENTS_X 116u                      /* the cents: 40 pixels, right-aligned */
#define METER_Y 64u
#define METER_H 12u

static const char *const NAMES[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

/* s in w x f->h pixels at sx, sy on the screen: black behind it, x = where the text starts in that box */
static void text(unsigned sx, unsigned sy, unsigned w, int x, const gp5_font_t *f, const char *s, uint32_t fg)
{
    uint16_t band[BAND_W * BAND_H], bg = gp5_color(BLACK);
    unsigned y0, i;
    for (y0 = 0; y0 < f->h; y0 += BAND_H) {
        unsigned h = f->h - y0 < BAND_H ? f->h - y0 : BAND_H;
        for (i = 0; i < w * h; i++) band[i] = bg;
        if (*s) gp5_draw_text(band, w, h, x, -(int)y0, f, s, fg);
        gp5_blit(sx, sy + y0, w, h, band);
    }
}

static int shown_note = -2, shown_cents = 999, shown_sound = -1;

int gp5_tuner_draw(int force)
{
    int note = -1, c = 0;
    char s[5];
    uint32_t colour;
    if (t_hz > 0) { float fc; gp5_tuner_note(t_hz, &note, &fc); c = (int)(fc < 0 ? fc - 0.5f : fc + 0.5f); }
    if (force) {
        uint16_t row[GP5_SCREEN_W], bg = gp5_color(BLACK);
        unsigned i;
        for (i = 0; i < GP5_SCREEN_W; i++) row[i] = bg;
        for (i = 0; i < GP5_SCREEN_H; i++) gp5_blit(0, i, GP5_SCREEN_W, 1, row);
        text(2, 2, 50, 0, &gp5_font_tuner_16, "TUNER", GREY);   /* (50 pixels: it was cut at 48 before 1.2) */
        shown_note = -2; shown_cents = 999; shown_sound = -1;
    }
    {   /* (1.2) what is heard, under TUNER, left of the note: MUTE, or THRU (the guitar or the firmware's sound) */
        int thru = t_sound == 1u || t_sound == 2u;
        if (thru != shown_sound) {
            shown_sound = thru;
            text(2, 30, 50, 0, &gp5_font_tuner_16, thru ? "THRU" : "MUTE", thru ? 0xC0C0C0u : AMBER);
        }
    }
    if (note == shown_note && (note < 0 || c == shown_cents)) return 0;
    colour = c >= -IN_TUNE && c <= IN_TUNE ? GREEN : AMBER;
    if (note != shown_note) {
        const char *n = note < 0 ? "-" : NAMES[note];
        text(NOTE_X, NOTE_Y, BAND_W, ((int)BAND_W - gp5_text_width(&gp5_font_tuner_40, n)) / 2, &gp5_font_tuner_40, n,
             note < 0 ? GREY : 0xFFFFFFu);
    }
    {   /* the cents: +12, -3, 0 */
        int a = c < 0 ? -c : c, k = 0;
        if (note >= 0) {
            if (c) s[k++] = c > 0 ? '+' : '-';
            if (a >= 10) s[k++] = (char)('0' + a / 10);
            s[k++] = (char)('0' + a % 10);
        }
        s[k] = 0;
        text(CENTS_X, 2, 40, 40 - gp5_text_width(&gp5_font_tuner_16, s), &gp5_font_tuner_16, s, colour);
    }
    {   /* the meter: -50 .. +50 cents across 141 pixels, a mark every 10, the needle where the pitch is */
        uint16_t row[GP5_SCREEN_W], bg = gp5_color(BLACK), mk = gp5_color(0x404040u), ctr = gp5_color(0xC0C0C0u),
                 nd = gp5_color(colour);
        unsigned y, x;
        int at = note < 0 ? -100 : 80 + c * 7 / 5;
        for (y = 0; y < METER_H; y++) {
            for (x = 0; x < GP5_SCREEN_W; x++) {
                int d = (int)x - 80;
                uint16_t p = bg;
                if (d >= -70 && d <= 70 && d % 14 == 0 && y >= 3u && y < METER_H - 3u) p = mk;
                if (d == 0) p = ctr;
                if ((int)x >= at - 2 && (int)x <= at + 2) p = nd;
                row[x] = p;
            }
            gp5_blit(0, METER_Y + y, GP5_SCREEN_W, 1, row);
        }
    }
    shown_note = note; shown_cents = c;
    return 0;
}

uint32_t gp5_tuner_led(void)
{
    int note, c;
    float fc;
    if (t_hz <= 0) return GP5_LED(0, 6, 10);                   /* listening */
    gp5_tuner_note(t_hz, &note, &fc);
    c = (int)(fc < 0 ? -fc : fc);
    return c <= IN_TUNE ? GP5_LED(0, 32, 0) : GP5_LED(32, 6, 0);
}

int gp5_tuner_input(unsigned which, int down)
{
    if (which > 1u) return 0;
    if (down) {
        if (!t_shown) { own[which] = 0; return 0; }
        own[which] = 1;
        t_shown = 0;
        return 1;
    }
    if (own[which]) { own[which] = 0; return 1; }
    return 0;
}
