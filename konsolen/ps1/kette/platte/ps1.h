/* Duenne Hardwareschicht fuer die PS1. C99, ohne fremde Bibliothek.
   Registerangaben nach psx-spx (https://psx-spx.consoledev.net). */
#ifndef PS1_H
#define PS1_H
#include <stdint.h>
typedef uint8_t u8; typedef int8_t s8; typedef uint16_t u16; typedef int16_t s16; typedef uint32_t u32; typedef int32_t s32;

#define R32(a) (*(volatile u32 *)(a))
#define R16(a) (*(volatile u16 *)(a))
#define R8(a)  (*(volatile u8 *)(a))
#define SCRATCH ((u32 *)0x1f800000)          /* 1 KB ohne Wartezeit */

#define I_STAT   R32(0x1f801070)
#define I_MASK   R32(0x1f801074)
#define DPCR     R32(0x1f8010f0)
#define D2_MADR  R32(0x1f8010a0)
#define D2_BCR   R32(0x1f8010a4)
#define D2_CHCR  R32(0x1f8010a8)
#define D6_MADR  R32(0x1f8010e0)
#define D6_BCR   R32(0x1f8010e4)
#define D6_CHCR  R32(0x1f8010e8)
#define GP0      R32(0x1f801810)
#define GP1      R32(0x1f801814)
#define GPUSTAT  R32(0x1f801814)
#define T1_WERT  R16(0x1f801110)             /* Zeilen */
#define T1_MODUS R16(0x1f801114)
#define T2_WERT  R16(0x1f801120)             /* CPU-Takte */
#define T2_MODUS R16(0x1f801124)

/* Pad: Bit gesetzt = gedrueckt */
enum { P_SELECT = 1, P_START = 8, P_HOCH = 0x10, P_RECHTS = 0x20, P_RUNTER = 0x40, P_LINKS = 0x80,
       P_L2 = 0x100, P_R2 = 0x200, P_L1 = 0x400, P_R1 = 0x800,
       P_DREIECK = 0x1000, P_KREIS = 0x2000, P_KREUZ = 0x4000, P_QUADRAT = 0x8000 };

extern volatile u32 vblank_zahl;             /* zaehlt in der Unterbrechung */

void ps1_start(void);                        /* Unterbrechungen, GPU 320x240 NTSC, GTE, Zaehler, SPU */
u16  pad_lesen(void);                        /* 0 = nichts gedrueckt oder kein Pad */
void vram_laden(int x, int y, int w, int h, const void *daten);
void ot_leeren(u32 *ot, int n);              /* per DMA; Zeichnen beginnt bei ot[n-1] */
void ot_zeichnen(const u32 *kopf);           /* startet DMA und kehrt sofort zurueck */
void gpu_warten(void);                       /* bis DMA und GPU fertig sind */
void bild_zeigen(int puffer);                /* 0: oben, 1: unten; nach dem VBlank aufrufen */
void vblank_warten(void);
void spu_laden(u32 adresse, const void *daten, int bytes);

/* Zeitmessung in CPU-Takten (33,8688 MHz), eindeutig bis rund 4 Sekunden. */
typedef struct { u16 fein, zeilen; } Zeit;
static inline Zeit zeit(void) { Zeit z; z.fein = T2_WERT; z.zeilen = T1_WERT; return z; }
u32 takte(Zeit a, Zeit b);

/* --- GTE --- */
#define mtc2(r, v)  __asm__ volatile("mtc2 %0, $" #r : : "r"(v))
#define ctc2(r, v)  __asm__ volatile("ctc2 %0, $" #r : : "r"(v))
#define mfc2(r)     ({ u32 v_; __asm__ volatile("mfc2 %0, $" #r "\n\tnop" : "=r"(v_)); v_; })
#define lwc2(r, p)  __asm__ volatile("lwc2 $" #r ", %0" : : "m"(*(const u32 *)(p)))
#define swc2(r, p)  __asm__ volatile("swc2 $" #r ", %0" : "=m"(*(u32 *)(p)))
/* Zwei Leerbefehle, damit vorher geladene Werte sicher angekommen sind. */
#define GTE(b)      __asm__ volatile("nop\n\tnop\n\tcop2 " #b)
#define gte_rtps()  GTE(0x0180001)
#define gte_rtpt()  GTE(0x0280030)
#define gte_nclip() GTE(0x1400006)
#define gte_avsz3() GTE(0x158002d)
#define gte_avsz4() GTE(0x168002e)

typedef struct { s16 x, y, z, frei; } SVek;
typedef struct { s16 m[3][3]; } Mat;         /* 4096 = 1,0 */
void gte_matrix(const Mat *m);
void gte_versatz(s32 x, s32 y, s32 z);
s32 sinus(s32 w);                            /* 4096 je Umdrehung, Ergebnis -4096..4096 */
static inline s32 kosinus(s32 w) { return sinus(w + 1024); }

/* --- Pakete --- */
#define OT_ENDE 0x00ffffffu
static inline void ot_haengen(u32 *fach, u32 *paket, u32 worte) {
    paket[0] = (worte << 24) | (*fach & 0xffffff);
    *fach = (u32)paket & 0xffffff;
}
#define XY(x, y)       (((u32)(u16)(y) << 16) | (u16)(x))
#define UV(u, v, oben) (((u32)(oben) << 16) | ((u32)(v) << 8) | (u32)(u))
#define SEITE(x, y, bit, misch) (((x) / 64) | (((y) / 256) << 4) | ((misch) << 5) | ((bit) << 7))
#define PALETTE(x, y)  (((y) << 6) | ((x) / 16))
#endif
