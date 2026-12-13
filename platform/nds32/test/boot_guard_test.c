/* Host test of boot_guard.c (OpenGP50) with a simulated NOR sector: programming only clears bits, erase sets FF, and
 * the power can be cut in the middle of a program or an erase.
 *   cc -std=c99 -Wall -I platform/nds32 platform/nds32/test/boot_guard_test.c -o /tmp/bg && /tmp/bg */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define BOOT_GUARD_SECTOR 0x12A000u
static uint32_t sector[0x1000 / 4];
#define GUARD_WORD(i) (sector[(i)])
static int erases, programs, refuse, cut;          /* cut: the next operation stops half-way, then the power is gone */

int gp5_flash_erase(uint32_t addr)
{
    assert(addr == BOOT_GUARD_SECTOR);
    if (refuse) return -1;
    erases++;
    memset(sector, 0xFF, cut ? sizeof sector / 2 : sizeof sector);
    cut = 0;
    return 0;
}
int gp5_flash_program(uint32_t addr, const uint32_t *src, unsigned len)
{
    unsigned i = (addr - BOOT_GUARD_SECTOR) / 4;
    assert(len == 4 && addr % 4 == 0 && i < sizeof sector / 4);
    if (refuse) return -1;
    programs++;
    sector[i] &= cut ? (src[0] | 0xFFFF0000u) : src[0];   /* a cut leaves half the bits */
    cut = 0;
    return 0;
}
#include "../boot_guard.c"

static void wipe(void) { memset(sector, 0, sizeof sector); erases = programs = refuse = cut = 0; }   /* old app bytes */

int main(void)
{
    /* three failed starts, then update mode once, then three more tries */
    wipe();
    assert(boot_guard_start(7) == 1 && boot_guard_start(7) == 1 && boot_guard_start(7) == 1);
    assert(boot_guard_count() == 3);
    assert(boot_guard_start(7) == 0);
    assert(boot_guard_count() == 0);
    assert(boot_guard_start(7) == 1 && boot_guard_count() == 1);

    /* a confirmed start resets the count */
    wipe();
    for (int k = 0; k < 10; k++) { assert(boot_guard_start(7) == 1); boot_guard_confirm(); assert(boot_guard_count() == 0); }
    assert(boot_guard_start(7) == 1 && boot_guard_start(7) == 1 && boot_guard_start(7) == 1 && boot_guard_start(7) == 0);

    /* confirm with nothing to confirm writes nothing */
    wipe(); boot_guard_start(7); boot_guard_confirm();
    int p = programs; boot_guard_confirm(); assert(programs == p);

    /* a new image starts a fresh log */
    wipe(); boot_guard_start(7); boot_guard_start(7); boot_guard_start(7);
    assert(boot_guard_start(8) == 1 && boot_guard_count() == 1);

    /* wear: a thousand good starts erase the sector only when the log fills (1022 words: two per start) */
    wipe(); boot_guard_start(7); erases = 0;
    for (int k = 0; k < 1000; k++) { boot_guard_confirm(); assert(boot_guard_start(7) == 1); }
    assert(erases <= 2);
    /* and a full log keeps the count of failed starts */
    wipe(); boot_guard_start(7); boot_guard_confirm();
    for (unsigned i = next_free(); i < WORDS - 1; i++) sector[i] = OK;    /* one word left */
    assert(boot_guard_start(7) == 1);                                      /* fills the log */
    assert(boot_guard_start(7) == 1 && boot_guard_count() == 2);           /* log restarted with the count */
    assert(boot_guard_start(7) == 1 && boot_guard_start(7) == 0);

    /* power cuts: a half-written START counts as a start; a cut erase leaves no magic, so the log starts again */
    wipe(); boot_guard_start(7); cut = 1; boot_guard_start(7);
    assert(boot_guard_count() == 2);
    wipe(); cut = 1; boot_guard_start(7);                                  /* cut during the first erase */
    assert(boot_guard_start(7) == 1 && boot_guard_count() >= 1);
    /* a half-written OK isn't an OK: the start still counts (the safe side) */
    wipe(); boot_guard_start(7); cut = 1; boot_guard_confirm(); assert(boot_guard_count() >= 1);

    /* a flash that refuses never blocks a start */
    wipe(); refuse = 1;
    for (int k = 0; k < 10; k++) assert(boot_guard_start(7) == 1);

    printf("boot guard: ok\n");
    return 0;
}
