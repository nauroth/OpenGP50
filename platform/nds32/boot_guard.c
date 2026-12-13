/* OpenGP50: the boot guard (boot_guard.h). Compiled only for a board that defines BOOT_GUARD_SECTOR. */
#include <stdint.h>
#include "boot_guard.h"
#include "hal/flash.h"

#define MAGIC 0x42355047u                           /* "GP5B" */
#define START 0x54525453u                           /* "STRT" */
#define OK    0x4B4B4F4Fu                           /* "OOKK" */
#define EMPTY 0xFFFFFFFFu
#define FIRST 2u                                    /* words 0, 1: magic, stamp; the log follows */
#define WORDS (GP5_FLASH_SECTOR / 4u)
#ifndef GUARD_WORD                                  /* how the sector is read: memory-mapped (a host test maps it elsewhere) */
#define GUARD_WORD(i) (((const volatile uint32_t *)BOOT_GUARD_SECTOR)[i])
#endif

static int put(unsigned i, uint32_t w)
{
    static uint32_t one;                            /* programming reads RAM words */
    one = w;
    return gp5_flash_program(BOOT_GUARD_SECTOR + 4u * i, &one, 4);
}

static unsigned next_free(void)                     /* the first empty log word, or WORDS when the log is full */
{
    unsigned i = FIRST;
    while (i < WORDS && GUARD_WORD(i) != EMPTY) i++;
    return i;
}

unsigned boot_guard_count(void)
{
    unsigned n = 0, i, end = next_free();
    if (GUARD_WORD(0) != MAGIC) return 0;
    for (i = FIRST; i < end; i++) n = GUARD_WORD(i) == OK ? 0 : n + 1;   /* anything but OK (a half-written word too) */
    return n;
}

static int fresh(uint32_t stamp)
{
    if (gp5_flash_erase(BOOT_GUARD_SECTOR)) return -1;
    if (put(0, MAGIC) || put(1, stamp)) return -1;
    return 0;
}

int boot_guard_start(uint32_t stamp)
{
    unsigned n, at;
    if (GUARD_WORD(0) != MAGIC || GUARD_WORD(1) != stamp) {
        if (fresh(stamp)) return 1;                 /* flash refused: never block a start over the guard itself */
    }
    n = boot_guard_count();
    at = next_free();
    if (at >= WORDS) {                              /* log full: start again, keeping the count */
        unsigned k;
        if (fresh(stamp)) return 1;
        for (k = 0; k < n; k++) put(FIRST + k, START);
        at = FIRST + n;
    }
    if (n >= BOOT_GUARD_LIMIT) {
        put(at, OK);                                /* once: the next start counts from zero */
        return 0;
    }
    put(at, START);
    return 1;
}

void boot_guard_confirm(void)
{
    unsigned at;
    if (GUARD_WORD(0) != MAGIC || boot_guard_count() == 0) return;   /* nothing to confirm: no write */
    at = next_free();
    if (at >= WORDS) { uint32_t stamp = GUARD_WORD(1); fresh(stamp); return; }
    put(at, OK);
}
