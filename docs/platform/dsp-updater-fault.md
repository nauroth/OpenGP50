# DSP updater fault

Some GP-5s cannot update their DSP: every flash stops at the start of a DSP section, with every tool, Valeton Suite
included. The cause is known and a four-byte fix exists, but on a pedal that stalls, installing that fix needs the
pedal opened and a debug adapter wired to J7 ([J7 recovery](j7-recovery.md)).

No USB-only way to apply the fix exists. Every software route was checked to the instruction level, and each is
blocked by the fault (see the leads below and "No USB-only nudge"). J7 is the fix: opening the pedal and wiring a
debug adapter. A clip-on flash programmer (lead 4) was the only other idea and is not worth it — it also means
opening the case, for no gain over J7.

Status, 2026-12-10: about seven GP-5s have reported in; four have the fault. The fix is tested on one of them.

## What goes wrong

The DSP's flash starts with Valeton's resident updater (DSP flash `0x0`–`0x3FFF`). The pedal's loader resets the DSP
into it at the start of every update. Its flash set-up resets the flash chip and then waits 12 SysTick ticks.

On affected pedals, memory-mapped flash reads in that window come back with **bit 7 of byte 0 of each 32-bit word
cleared**. The SysTick handler runs from flash and loads the tick counter's address from a literal at DSP flash
`0xB60`: `0x20000DC0` reads as `0x20000D40`. The handler counts in the wrong word; the wait, which runs from a RAM
copy (its literal is at flash `0x16DC`), reads the right one. The wait never ends, and the update stalls before the
first erase. (The wrong word happens to be the command word of the flash-reset descriptor, so a stalled updater also
slowly corrupts that.)

What clears the fault, and why only some pedals have it, is not known.

**The resident updater is not in Valeton's update file.** The file's DSP sections start at DSP flash `0x4000`. The
resident can only be read from a pedal over J7. Nothing from it is published here.

## The fix

Both literals are changed from `0x20000DC0` to `0x20000000`, whose byte 0 has no bit 7, so a faulty read gives the
same value as a good one. `0x20000000` holds dead code in the resident's RAM image, and the wait compares an unsigned
difference, so the counter's starting value doesn't matter. The change only clears bits: two 2-byte page programs,
no erase, safe to repeat after an interruption. SysTick runs only in the update path, so normal start-up never uses
these words.

- [`platform/dsp/tickpatch.h`](../../platform/dsp/tickpatch.h) applies it from OpenGP5's DSP firmware. Its header
  explains how: it copies the resident's RAM image where the resident puts it, then calls the resident's own
  page-program routine from a small RAM stub, with interrupts off. It refuses any resident whose hash isn't the
  known one.
- `gp5tool.py tickfix` reports the state; `--apply` applies it.
- [`tools/dsp_tickfix_emu.py`](../../tools/dsp_tickfix_emu.py) checks the patcher and the stall in an emulator
  (Unicorn), without a pedal. It needs a resident read from a pedal.

The catch: the patcher runs inside OpenGP5's DSP firmware, and getting that firmware onto the DSP is the flash that
stalls. Today, J7 breaks that loop by moving the counter by hand once ([j7_nudge.py](../../tools/j7_nudge.py)).

## What is known not to work

- **A fix inside the `dsp` section.** The loader resets the DSP into the resident for every update session, so
  nothing in the `dsp` section runs at that point.
- **The resident fixing itself.** Its updater accepts a write to its own area, but it stalls before it takes any
  command.
- **Valeton Suite.** It uses the same updater and stalls the same way.
- **The control processor writing DSP flash.** It flashes its own app without the stall, but no path from it to the
  DSP's flash is known, and the continuity check under lead 3 found none (J7's SWD lines do not reach the BP1048).
- **A nudge over the link while the pedal is hung.** The resident's receive interrupt only fills a bounded buffer;
  the code that would act on a received command is the main thread, which is frozen in the wait. See the code-level
  section below.

## The open problem

Find a way to clear those four bytes on a pedal that stalls, using only USB. As of 2026-12-10 this looks closed:
every software route was read through to the instruction level and none works (see the leads below and
"No USB-only nudge"). The remaining fix routes all mean opening the case. What still works on such a pedal:

- The control processor's app (`app`) and the presets flash normally, so an OpenGP5 app can be installed.
- Valeton's DSP firmware keeps running, and the app can pass commands to it:
  [Valeton's DSP firmware: link commands](valeton-dsp-link.md) lists what is known.
- If an update left the pedal starting in update mode, `gp5tool.py unstick` gets it running again
  ([Pedal stuck in update mode](j7-recovery.md#pedal-stuck-in-update-mode)).

## Leads 1 and 2 (2026-12-10): not viable over USB

The SnapTone / user-IR upload path and the other `dsp`-section link commands were read through from Valeton's
V1.0.6 `dsp` section (the running DSP firmware, loaded at DSP flash `0x4000`). The question was whether any of them
could clear the two bytes at `0xB60` and `0x16DC` in the resident (`0x0`–`0x3FFF`) with no erase. They cannot.
Verdict: **there is no known USB-only fix through Valeton's DSP firmware.** J7 (or the flash chip itself) is still
needed. Why, in the firmware's own terms:

- **Every flash write goes through two routines**: a 4 KB sector erase and a page program. Both take a raw chip
  offset. Neither bounds-checks the offset, so the hardware could in principle address the resident below `0x4000` —
  but nothing reachable over the link ever hands them such an offset.
- **The SnapTone upload** (`0x7000`, handler `0x5404`) and **user-IR upload** (`0x2000`, handler `0x50F4`)
  reassemble their payload, part by part, into one fixed DSP-RAM buffer (`0x200030d8`), then pass the finished block
  to a common store writer. The slot number is bounded first (SnapTone slot `< 0x50`, IR slot in `[20, 40)`, part
  index `< 6` / `< 5`). The writer computes its target as **store base `+ 0x3000 + sector_size × slot**, with the
  slot capped again by a per-store count. The three store bases (A `0x114000`, B `0x121000`, C `0x157000`) live in a
  RAM descriptor at `0x20003b60`. So an upload can only ever land in its store's data region, far above the resident,
  and it **erases the 4 KB target sector before programming** — the opposite of the needed bit-only clear.
- **The index-entry writer** (`0x6528`) programs a fixed 76-byte record into an already-erased index sector at
  `store base + 0x10 + 0x4c × slot` with no erase of its own — but the address is still store-bounded and the 76
  bytes are a fixed record, not free bytes. The two literals are `0xB7C` apart (not inside one 76-byte record), and
  the values the fix needs (`0x20000DC0` → `0x20000000`) are not what the record would carry.
- **Slot management** (`0x7001`/`0x7003`, `0x2001`/`0x2003`; e.g. handler `0x55A8`) only marks or rewrites index
  entries at the same store-bounded addresses. No command takes a flash offset, or a memory address, from the
  payload.

One real defect turned up that is **not** a fix and must not be used as one: the upload reassembly has no per-part
length check. Read instruction by instruction, the SnapTone handler at `0x5404` does only two bounds checks before
it copies — slot `< 0x50` and part index `< 6` — and then, in this order: (1) memcpy's the part's payload into the
reassembly buffer at `base + running_offset`, with the length taken verbatim from the part header (an **unsigned**
16-bit field, so 0–0xFFFF, with no cap of its own); (2) adds that length to the running offset; (3) only now
compares the offset against the `0xA88` block size, finalizing on `==` and resetting on `>`. The copy in step 1
therefore happens **before** the offset is updated and **before** the size is ever compared, so the `> 0xA88`
guard is purely retrospective: it runs after the out-of-bounds write has already landed and merely resets the
counter. The buffer base is `0x200030d8`, the running offset is a 16-bit counter reached through a pointer at
`0x20001bfc`, and the buffer is immediately followed by the store descriptor at `0x20003b60` (buffer `+ 0xA88`).
A single malformed part can thus copy up to ~64 KB into the ~2.7 KB buffer, straight through the descriptor's base
and count in RAM, which would steer a later store write to an arbitrary flash offset. But that later write still
erases its 4 KB sector first, so aimed at the resident it would **erase** (destroy) it, not bit-clear it — a brick,
and squarely against the ground rules below (nothing writes the resident but the four-byte bit-clear; a write needs
a tested way back). It is noted here so it is not mistaken for an opening, and as a reminder that OpenGP5 firmware
should bound the part count and the per-part length before the copy if it ever proxies these uploads. The user-IR
handler reassembles into the same buffer through the same copy routine and wants the same guard.

Nothing new is needed on a pedal to confirm this: the path is settled from the firmware alone, and OpenGP5's existing
store-C reader (`0x7F08`/`0x7F09`, and the snaptone-read mod) already shows uploads landing only in store C. The
only route that applies the fix means opening the pedal: J7.

## Leads (original)

**1. SnapTone uploads.** Valeton Suite uploads SnapTones and user IRs to a running pedal, with no update session.
Both land in the DSP's flash, in Valeton's store at `0x157000` (see [Valeton's DSP link](valeton-dsp-link.md)).
Looked at in full on 2026-12-10, above: the target is bounded to the store's data region and every data write erases
first, so a crafted upload cannot clear the two resident bytes.

- The slot-management commands (`0x7001`, `0x7003`, and `0x2001`, `0x2003` for cabinets) were read through: they
  mark or rewrite index entries at store-bounded addresses, nothing more.

**2. The other DSP commands.** No command in the `dsp` section takes a flash offset or a memory address from the
payload. The only memory-write primitive reachable is the upload buffer overrun above, which erases and so cannot
serve as the bit-clear.

**3. A wiring check.** J7 carries the DSP's SWD lines. If SWDIO and SWCLK also reach pins of the control processor
(BP1048), OpenGP5 could do the J7 step itself from the app. Needed: a continuity check between each J7 pin and the
BP1048's pins on an opened pedal, with the pedal unplugged. The pinout is in [J7 recovery](j7-recovery.md).
**Closed (2026-12-10):** the continuity check was done on an opened pedal — there is no continuity from J7's SWCLK
or SWDIO to any BP1048 leg. The control processor cannot drive the DSP's SWD, so it cannot do the J7 nudge itself.

**4. The flash chip itself.** The DSP's flash is a separate SPI NOR chip. A clip-on programmer could clear the four
bytes with the DSP held in reset. This still means opening the pedal, but no debug wiring.
**Not worth pursuing (2026-12-10):** it needs opening the case, same as J7, so its only edge over J7 is "no debug
wiring" — and a SOIC clip onto a chip whose type and position aren't documented is fiddlier and riskier than J7's
three wires to a labelled header, which is already tested and cheap. Anyone equipped to clip onto the flash is
equipped for J7. So J7 is the fix; a clip-on programmer adds cost and risk for no gain and is not pursued.

## No USB-only nudge: the resident's interrupt path (2026-12-10)

The J7 fix is really just "write one RAM word (`0x20000dc0`) so the stalled wait finishes, then the resident
flashes the fix with its own page-program routine." So the question that keeps the USB door ajar is narrower than
"write flash from outside": can anything nudge that one RAM word during the stall, with no J7? The resident's own
vector table and handlers were decoded (Cortex-M Thumb; the resident's RAM-resident code was read from its
scatter-load source, flash `0xe50` → RAM `0x20000000`, per `platform/dsp/tickpatch.h`). The answer is no, for two
independent reasons:

- **Retrying cannot help — the fault is deterministic in the window.** The SysTick handler (`0xb54`) re-reads its
  counter-address literal from flash `0xB60` **on every tick** and only has to move the counter by 12 for the wait
  to end. So a single correct read in that window would self-heal the stall. It never does, which means the bad
  read is effectively total within the window, not a marginal glitch. Cold/warm boots and different USB supplies
  can't change that.
- **The link can't nudge the counter while the pedal is hung.** The wait (`0x20000872`, called from the flash init
  `0x200002f0`) spins reading `0x20000dc0` in the **main thread**. During that spin, interrupts are live (SysTick
  fires — that's what bumps the wrong counter), but the only other active vectors are the two UART interrupts:
  a receive ISR (RAM `0x200006dc`) and a transmit ISR (RAM `0x20000784`). The receive ISR copies each incoming byte
  into a **bounded** buffer (`ctx[1] + index`, with `index` saturated at `capacity − 1`) — it writes nowhere else,
  and it can't be overrun into the counter. It does **not** process commands. The code that acts on a received
  command (and could write memory) runs in the main thread — which is exactly what the wait has frozen. So bytes the
  control processor sends during the stall just pile up unread; nothing that could touch `0x20000dc0` ever runs.

Verdict: **there is no USB-only software route to clear the stall** — not through uploads (erase-first, above), not
through retries (deterministic fault), not through the link during the stall (receive is interrupt-buffered, the
command processor is frozen). The parts of the resident a software fix would use are the parts the stall holds up.
Clearing it needs an agent that doesn't depend on the DSP's stalled code: SWD on J7 (nudge the RAM word), or an
external programmer on the flash — both meaning the pedal is opened. Leads 1–3 and the retry idea are closed, and
lead 4 (a clip-on programmer) is not worth pursuing over J7 (see lead 4). J7 is the fix.

## Boot ROM ahead of the resident (checked over J7, 2026-12-10)

The question: does the DSP chip run anything of its own before the resident at `0x0`, such as a factory boot ROM or
a UART programming mode, that could take an update without going through the resident's flash set-up? On one pedal,
read-only over J7, there is no sign of one. Scripts: `tools/jtag/dsp-rom-sweep.cfg`, `dsp-reset-catch.cfg`,
`dsp-por-catch.cfg` and `analyze_rom_sweep.py`.

- **Where the core starts.** A reset with the debugger's reset vector catch stops at `0xdb8`, the resident's own
  reset handler, with the stack pointer from the resident's vector table. The core starts straight in flash.
- **What answers in the memory map** (16 bytes read at each step, DSP running normally):
  - `0x00000000`–`0x0FFFFFFF`: the DSP's flash, repeated every 2 MB.
  - `0x10000000`–`0x1001FFFF`: code RAM, as known.
  - `0x10020000`–`0x21FFFFFF`: nothing answers. This includes the addresses where Cortex-M vendors usually put a
    boot ROM (`0x1FF00000`, `0x1FFF0000`, `0x1FFF8000`, `0x1FFFC000`, `0x1FFFF000`).
  - `0x20000000`–`0x20007FFF`: SRAM; `0x22000000`: its standard bit-band alias.
  - `0x28000000`–`0x28FFFFFF`: the coprocessor, repeated.
  - `0x29000000`–`0x2AFFFFFF` read all ones, `0x2B000000`–`0x2FFFFFFF` all zeros: they answer, but hold no code.
  - `0x60000000`–`0xDFFFFFFF`: nothing answers.
  - The CoreSight ROM table lists only ARM's standard Cortex-M4 debug parts.

  Steps were 64 KB through the flash range and just past the ends of code RAM and SRAM, 1 MB elsewhere below
  `0x30000000` and 16 MB above `0x60000000`. A ROM smaller than 1 MB away from the usual addresses could be missed.
- **Not checked: `0x30000000`–`0x3FFFFFFF`.** A read at `0x30000000` gets no answer and holds the debug bus: later
  reads, even of the flash, fail for minutes. The scripts skip that range.
- **A power-on catch isn't possible over J7.** With J7 pin 2 (reset) held low, the DSP's debug port doesn't answer
  at all. That reset also resets the debug logic, which clears a vector catch armed before it, so the first
  instruction after power-on can't be caught this way.
- **After a reset behind the control processor's back, the DSP seems to take over the J7 pins.** Each time the DSP
  was reset while the control processor kept running (gp5tool's hand-over to update mode, or J7's reset pin), the
  debug link afterwards was unreliable or dead, and SWCLK stayed driven high by the DSP. After a clean power-up the
  link was normal every time. A likely reading: the resident's update path sets up its UART before the flash set-up
  that stalls, and that UART uses the J7 pins. Not confirmed from the code. If it holds, it explains why J7 only
  works with the pedal in normal mode, and the resident's UART sits on J7, which matters for lead 3.

Two bench notes for anyone repeating this. If OpenOCD is stopped in the middle of a transfer, the FT232H can stay
stuck ("Haven't made progress in mpsse_flush()"); a USB reset of the adapter (`usbreset 0403:6014`) or a replug
clears it. A dead link after resetting the DSP isn't necessarily the wiring: unplug the pedal, plug it back in and
try again first.

## What else would help

- **Reports from more pedals**, with or without the fault, so we learn how common it is.
- **The resident's fingerprint from affected pedals.** The fix refuses any resident but the known one. If the four
  affected pedals have different residents, each needs checking. `j7_nudge.py check` compares the resident's vector
  table with the known one over J7, read-only.

## Caveats

- The read-fault model comes from one pedal. If other pedals lose other bits, the patch may not be enough. A second
  pedal (garyservin, OpenGP5 #6) shows the same bit: there, during the stall, even the debugger's reads of the
  resident's flash come back with bit 7 of byte 0 cleared. `j7_nudge.py save` reads the vector table while the pedal
  runs normally, and `check` and `nudge` accept the stalled read only if it differs from that copy in this bit alone.
- Two UART interrupt vectors and one more literal in the resident also have bit 7 set in byte 0; the patch can't fix
  them by clearing bits. They matter only if the control processor sends data during the ~12-tick window after the
  flash reset. It doesn't seem to, but that isn't measured.
- After the fix, a J7 nudge must target `0x20000000`; `j7_nudge.py` refuses a patched resident.

## Ground rules

- **No Valeton code or data in the repository**: no disassembly listings, dumps or copied bytes. Work from your
  own copy of Valeton's firmware file (V1.0.6 from Valeton's site) and describe findings in your own words, with
  addresses.
- **Nothing that writes the resident** (`0x0`–`0x3FFF`) goes on a pedal except the four-byte bit-clear above.
  A broken resident takes away the DSP's update path.
- Read-only experiments first. Anything that writes needs a tested way back.
- Share findings in an issue or pull request. Contributors are credited by their GitHub handle.
