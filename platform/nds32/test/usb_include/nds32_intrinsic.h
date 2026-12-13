/* usb_audio_test.c: the control processor's intrinsics, as no-ops on the computer */
#ifndef GP5_TEST_USB_INTRINSIC_H
#define GP5_TEST_USB_INTRINSIC_H
#include <stdint.h>
#define NDS32_SR_PFMC0 0
#define NDS32_SR_PSW 0
extern uint32_t gp5_test_cycles;                 /* the test's clock, as the cycle counter */
static inline uint32_t __nds32__mfsr(int r) { (void)r; return gp5_test_cycles; }
static inline void __nds32__mtsr(uint32_t v, int r) { (void)v; (void)r; }
static inline void __nds32__setgie_dis(void) {}
static inline void __nds32__setgie_en(void) {}
static inline void __nds32__gie_dis(void) {}
static inline void __nds32__dsb(void) {}
static inline void __nds32__isb(void) {}
/* the DSP extension's kmada: r + a.lo * b.lo + a.hi * b.hi (16-bit halves, saturated to 32 bits) */
static inline int32_t __nds32__kmada(int32_t r, uint32_t a, uint32_t b)
{ int64_t v = (int64_t)r + (int16_t)a * (int16_t)b + (int16_t)(a >> 16) * (int16_t)(b >> 16);
  return v > 0x7FFFFFFF ? 0x7FFFFFFF : v < -0x7FFFFFFF - 1 ? -0x7FFFFFFF - 1 : (int32_t)v; }
/* more of the DSP extension, as the resampler uses them (Andes DSP ISA): 16-bit lanes, low lane first */
static inline uint32_t __nds32__pkbb16(uint32_t a, uint32_t b) { return (a << 16) | (b & 0xFFFFu); }
static inline uint32_t __nds32__sub16(uint32_t a, uint32_t b) { return ((a - b) & 0xFFFFu) | (((a >> 16) - (b >> 16)) << 16); }
static inline uint32_t __nds32__add16(uint32_t a, uint32_t b) { return ((a + b) & 0xFFFFu) | (((a >> 16) + (b >> 16)) << 16); }
static inline int32_t __nds32__smmwb(int32_t a, uint32_t b) { return (int32_t)(((int64_t)a * (int16_t)b) >> 16); }
static inline int32_t __nds32__smmwt(int32_t a, uint32_t b) { return (int32_t)(((int64_t)a * (int16_t)(b >> 16)) >> 16); }
#define __nds32__sclip32(a, imm) ((int32_t)(a) > (1 << (imm)) - 1 ? (1 << (imm)) - 1 : (int32_t)(a) < -(1 << (imm)) ? -(1 << (imm)) : (int32_t)(a))
#endif
