/* Kein Spielkern. Eicht Zaehlmodell und Kostenformel: je Tick ein Durchlauf ueber alle Bloecke mit den ueblichen
   Rechenarten (Nachbarn lesen, malnehmen, schieben, je Lage eine Division). Bricht nichts. */
#define st_tick   st_tick_dummy
#define st_last   st_last_dummy
#define st_laden  st_laden_dummy
#define st_zustand st_zustand_dummy
#include "../dummy/dummy.c"
#undef st_tick
#undef st_last
#undef st_laden
#undef st_zustand
static s32 w[ST_ZELLEN]; static u16 kehr[7] = {0, 57344, 28672, 19115, 14336, 11469, 9557};
void st_tick(u16 budget) {
  u8 x, y, z; u16 c = 0; (void)budget;
  for (y = 0; y < ST_NY; y++) { s32 sum = 0; u16 n = 0;
    for (z = 0; z < ST_NZ; z++) for (x = 0; x < ST_NX; x++, c++) {
      s32 f; u8 k; if (!S.stoff[c]) { ST_Z(leer, 1); continue; }
      f = (s32)ST_STOFF[S.stoff[c]].gewicht << 6; k = 1; ST_Z(besuche, 1);
      if (y && S.stoff[c - ST_LAGE]) { f += w[c - ST_LAGE] - w[c]; ST_Z(bindungen, 1); } else f -= w[c];
      if (y < ST_NY - 1 && S.stoff[c + ST_LAGE]) { f += w[c + ST_LAGE] - w[c]; k++; ST_Z(bindungen, 1); }
      if (x && S.stoff[c - 1]) { f += w[c - 1] - w[c]; k++; ST_Z(bindungen, 1); }
      if (x < ST_NX - 1 && S.stoff[c + 1]) { f += w[c + 1] - w[c]; k++; ST_Z(bindungen, 1); }
      if (z && S.stoff[c - ST_NX]) { f += w[c - ST_NX] - w[c]; k++; ST_Z(bindungen, 1); }
      if (z < ST_NZ - 1 && S.stoff[c + ST_NX]) { f += w[c + ST_NX] - w[c]; k++; ST_Z(bindungen, 1); }
      w[c] += ((f >> 2) * kehr[k] + 8192) >> 14; ST_Z(mult, 1); sum += w[c]; n++;
    }
    if (n) { w[c - 1] ^= (sum / n) & 1 ? 0 : 0; ST_Z(div, 1); S.zerstoert = (u16)(sum / n) ^ (u16)(sum % 7); ST_Z(div, 1); }
  }
}
u8 st_last(u16 c) { return (u8)(w[c] ^ (w[c] >> 8) ^ S.zerstoert); }
void st_laden(const StHaus *h) { u16 i; for (i = 0; i < ST_ZELLEN; i++) w[i] = 0; st_laden_dummy(h); }
void *st_zustand(u32 *g) { *g = sizeof w; return w; }
