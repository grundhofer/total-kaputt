/* Ersatz fuer kette/platte/ps1.h auf dem Mac: gleiche Namen, keine Hardware. Nur fuer mac/mac.c. Zeichnen geht damit nicht, nur Rechnen */
#ifndef PS1_H
#define PS1_H
#include <stdint.h>
typedef uint8_t u8; typedef int8_t s8; typedef uint16_t u16; typedef int16_t s16; typedef uint32_t u32; typedef int32_t s32;
#define __asm__
#define volatile(...) ((void)0)
extern u32 reg_[16];
#define R32(a) reg_[(a) >> 2 & 15]
#define GP0 reg_[1]
#define GP1 reg_[2]
#define GPUSTAT 0xffffffffu
#define D2_MADR reg_[3]
#define D2_BCR reg_[4]
#define D2_CHCR reg_[5]
#define SCRATCH ((u32 *)0)
enum { P_SELECT = 1, P_START = 8, P_HOCH = 0x10, P_RECHTS = 0x20, P_RUNTER = 0x40, P_LINKS = 0x80, P_L2 = 0x100, P_R2 = 0x200, P_L1 = 0x400, P_R1 = 0x800, P_DREIECK = 0x1000, P_KREIS = 0x2000, P_KREUZ = 0x4000, P_QUADRAT = 0x8000 };
extern volatile u32 vblank_zahl;
void ps1_start(void); u16 pad_lesen(void); void vram_laden(int x, int y, int w, int h, const void *daten); void ot_leeren(u32 *ot, int n); void ot_zeichnen(const u32 *kopf); void gpu_warten(void); void bild_zeigen(int puffer); void vblank_warten(void); void spu_laden(u32 adresse, const void *daten, int bytes);
typedef struct { u16 fein, zeilen; } Zeit;
static inline Zeit zeit(void) { Zeit z = {0, 0}; return z; }
u32 takte(Zeit a, Zeit b);
#define mtc2(r, v) ((void)(v))
#define ctc2(r, v) ((void)(v))
#define mfc2(r) 0u
#define lwc2(r, p) ((void)(p))
#define swc2(r, p) ((void)(p))
#define GTE(b) ((void)0)
#define gte_rtps() ((void)0)
#define gte_rtpt() ((void)0)
#define gte_nclip() ((void)0)
#define gte_avsz3() ((void)0)
#define gte_avsz4() ((void)0)
typedef struct { s16 x, y, z, frei; } SVek;
typedef struct { s16 m[3][3]; } Mat;
void gte_matrix(const Mat *m); void gte_versatz(s32 x, s32 y, s32 z); s32 sinus(s32 w); static inline s32 kosinus(s32 w) { return sinus(w + 1024); }
#define OT_ENDE 0x00ffffffu
#define XY(x, y) (((u32)(u16)(y) << 16) | (u16)(x))
#define UV(u, v, oben) (((u32)(oben) << 16) | ((u32)(v) << 8) | (u32)(u))
#define SEITE(x, y, bit, misch) (((x) / 64) | (((y) / 256) << 4) | ((misch) << 5) | ((bit) << 7))
#define PALETTE(x, y) (((y) << 6) | ((x) / 16))
#endif
