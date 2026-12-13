#ifndef GP5_BOOT_GUARD_H
#define GP5_BOOT_GUARD_H
#include <stdint.h>

/* OpenGP50: the boot guard. A firmware that fails to start (a hang, a crash, a dark screen) sends the pedal back to
 * update mode by itself, so the owner can flash again without the key combination or a debug probe.
 *
 * One 4 KB flash sector (BOOT_GUARD_SECTOR, from the board) holds a header (magic, the image's stamp) and a log of
 * words: a START for each start, an OK when the firmware confirms it runs. boot_guard_start() counts the STARTs since
 * the last OK. Below BOOT_GUARD_LIMIT it logs one more START and returns 1: carry on. At the limit it logs an OK (so
 * the next start counts from zero again: the pedal is never held in update mode) and returns 0: the caller hands over
 * to the factory loader. A new image (another stamp) starts a fresh log. boot_guard_confirm() logs the OK; the board
 * calls it once the firmware runs (main loop up, the DSP link answering). The sector is erased only when the log is
 * full or the stamp changes. A power cut leaves at worst one word half written, which counts as a START. */

#ifndef BOOT_GUARD_LIMIT
#define BOOT_GUARD_LIMIT 3u
#endif

int boot_guard_start(uint32_t stamp);   /* 1 = carry on, 0 = hand over to the loader now */
void boot_guard_confirm(void);
unsigned boot_guard_count(void);        /* STARTs since the last OK (for the log and tests) */
#endif
