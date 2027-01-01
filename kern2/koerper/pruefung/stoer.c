/* Nur Mac: zufaellige Aufrufe der ganzen Schnittstelle, auch mit unsinnigen Werten.
   stoer <Laeufe> [ab] : zaehlt nach jedem Tick alle Bloecke nach und prueft den Zustand */
#include <stdio.h>
#include <stdlib.h>
#include "szenen.h"
#include "stoffe.h"
void pr_last(const KoeLast *l) { (void)l; }
void pr_ereignis(const KoeEreignis *e) { (void)e; }
static u32 z; static u32 zuf(u32 n) { z = z * 1664525u + 1013904223u; return (z >> 12) % n; }
static s32 weit(void) { return zuf(20) ? (s32)zuf(60000) - 30000 : zuf(2) ? 0x7fffffff : (s32)0x80000000; }
static int gesamt(void) { const KoeZaehler *q = koe_zaehler(); int n = (int)(q->brocken + q->schutt + q->draussen + q->staub); for (int i = 0; i < KOE_ZELLEN; i++) n += koe_wem((u16)i) != 0; return n; }
int main(int c, char **v) {
  int N = atoi(v[1]), ab = c > 2 ? atoi(v[2]) : 0, ticks = 0, spaet = 0; u32 aufrufe = 0;
  for (int l = ab; l < ab + N; l++) {
    z = (u32)l * 77773u + 5; pr_start(zuf(3) ? 1000 + (u32)l : zuf(PR_ANZAHL)); int soll = gesamt(), offen = 0;
    for (int t = 0; t < 260; t++) {
      for (int a = (int)zuf(4); a > 0; a--, aufrufe++) switch (zuf(9)) {
        case 0: { u16 q = (u16)(zuf(8) ? zuf(KOE_ZELLEN) : zuf(65536)); if (q < KOE_ZELLEN && koe_wem(q) == 1) soll--; koe_weg(q); } break;
        case 1: { s32 a3[3] = {weit(), weit(), weit()}, b3[3] = {weit(), weit(), weit()}; koe_anstoss((u8)zuf(zuf(9) ? KOE_KOERPER : 256), a3, b3); } break;
        case 2: { s32 o[3] = {(s32)zuf(40 << 16) - (8 << 16), (s32)zuf(14 << 16), (s32)zuf(30 << 16) - (8 << 16)}; koe_druck(o, (u8)(1 + zuf(12)), (s32)zuf(60000)); } break;
        case 3: if (!zuf(12)) koe_zerbroeseln((u8)zuf(256)); break;
        case 4: { u8 k = (u8)zuf(256); if (k < KOE_KOERPER && koe_koerper(k)->zustand == KOE_WACHT && zuf(2)) koe_halten(k, 1); else koe_halten(k, 0); } break;
        case 5: if (!offen) offen = koe_neu() != 255; break;
        case 6: if (offen) { int q0 = (int)zuf(KOE_ZELLEN); for (int i = 0; i < 40; i++) koe_neu_block((u16)(q0 + (int)zuf(4) + KOE_NX * (int)zuf(4))); koe_neu_block((u16)zuf(65536)); } break;
        case 7: if (offen) { koe_neu_fertig((s8)zuf(256), (s8)zuf(256), (u8)zuf(2)); offen = 0; } break;
        case 8: { KoeEreignis e; KoeLast q; koe_ereignis(&e); koe_last(&q); koe_schutt((s16)zuf(65536), (s16)zuf(65536)); } break; }
      
      koe_tick((u8)(zuf(4) == 0)); ticks++; int ist = gesamt(); if (ist != soll) { printf("Lauf %d Tick %d: %d Bloecke statt %d\n", l, t, ist, soll); return 1; }
      for (int k = 0; k < KOE_KOERPER; k++) { const KoeKoerper *q = koe_koerper((u8)k); if (q->zustand != KOE_WACHT && q->zustand != KOE_RUHT) continue; int n = 0; for (int i = 0; i < KOE_ZELLEN; i++) n += koe_wem((u16)i) == k + 2; if (n != q->n || q->masse <= 0) { printf("Lauf %d Tick %d: Koerper %d hat %d Bloecke, sagt %d\n", l, t, k, n, q->n); return 1; } } }
    if (offen) koe_neu_fertig(0, 0, 0); for (int k = 0; k < KOE_KOERPER; k++) koe_halten((u8)k, 0);
    for (int t = 0; t < 1300; t++) { koe_tick(0); int w = 0; for (int k = 0; k < KOE_KOERPER; k++) { int q = koe_koerper((u8)k)->zustand; w += q == KOE_WACHT || q == KOE_BAUT || q == KOE_ZERFAELLT; } if (!w) { if (t > spaet) spaet = t; break; } if (t == 1299) { printf("Lauf %d kommt nicht zur Ruhe\n", l); return 1; } } if (gesamt() != soll) { printf("Lauf %d: am Ende fehlen Bloecke\n", l); return 1; } }
  printf("%d Laeufe, %d Ticks, %u Aufrufe: kein Block verloren, Zustand stimmt, Ruhe spaetestens %d Ticks nach dem letzten Aufruf\n", N, ticks, aufrufe, spaet); return 0;
}
