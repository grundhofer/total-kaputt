/* Nur PS1: Beruehrungspunkte mit der GTE drehen, bitgleich mit punkt_drehen() in koerper.c.
   Anschluss: koerper.c mit -DKOE_GTE uebersetzen. Ueberschreibt die Drehmatrix der GTE (Register 0 bis 4);
   die Anzeige laedt ihre Matrix ohnehin je Koerper neu. Nicht aus einer Unterbrechung aufrufen. */
#ifndef KOE_GTE_H
#define KOE_GTE_H
#include "koerper.h"
static inline void koe_gte_drehen(const KoeKoerper *k, s16 (*r)[3]) {
  const s16 *m = k->R[0]; int i;
#define KG_PAAR(a, b) ((u32)(u16)(a) | (u32)(u16)(b) << 16)
#define KG_CTC(nr, w) __asm__ volatile("ctc2 %0, $" #nr : : "r"(w))
#define KG_MTC(nr, w) __asm__ volatile("mtc2 %0, $" #nr : : "r"(w))
#define KG_MFC(nr, z) __asm__ volatile("mfc2 %0, $" #nr "\n\tnop" : "=r"(z))
  KG_CTC(0, KG_PAAR(m[0], m[1])); KG_CTC(1, KG_PAAR(m[2], m[3])); KG_CTC(2, KG_PAAR(m[4], m[5])); KG_CTC(3, KG_PAAR(m[6], m[7])); KG_CTC(4, (s32)m[8]);
  for (i = 0; i < k->np; i++) { const KoePunkt *p = &k->p[i]; s32 x, y, z; if (p->art == 255) continue;
    KG_MTC(0, KG_PAAR(p->l[0], p->l[1])); KG_MTC(1, (s32)p->l[2]);
    __asm__ volatile("nop\n\tnop\n\tcop2 0x0486012");      /* MVMVA: Drehung * V0, ohne Versatz, Summe >> 12 nach MAC1..3 */
    KG_MFC(25, x); KG_MFC(26, y); KG_MFC(27, z);
    r[i][0] = (s16)((x + 2) >> 2); r[i][1] = (s16)((y + 2) >> 2); r[i][2] = (s16)((z + 2) >> 2); }
}
#define KOE_PUNKTE_DREHEN koe_gte_drehen
#endif
