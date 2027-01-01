/* Laeuft mit Datenbank $41, also auf der Seite des Kerns. Uebersetzt Zellen, holt Ereignisse, Aenderungen und Stuecke ab. */
#define SA1_SEITE
#include "austausch.h"
#include "bruecke.h"
extern s32 mul16(s16 a, s16 b); extern s16 div16(s16 a, u16 b);
#define B (*(Brief *)A_BRIEF)
#define BLOCK ((u16 *)A_BLOCK)
#define HAUS_RAM ((u8 *)0xE880)
static StHaus haus; static StEreignis er;
static struct { u16 steht, masse; } gemerkt;
static u16 lage, summe, seil_i, seil_w;
static u16 such_y, such_l, such_i;                                 /* laufende Nachzaehlung der Masse */
/* Schieflage des stehenden Hauses: Schwerpunkt minus Mitte der Querschnittsflaeche, in der Lage (0 bis 3), wo beides am weitesten auseinander liegt. 1/16 Block, letzter und vorletzter Durchgang.
   Der Kern bestimmt die Kipprichtung aus den Bloecken, die nach dem Bruch noch unter dem Stueck liegen. Zerbricht der Rest in wenigen Takten, ist das Zufall; das Haus neigte sich aber schon vorher. */
static u32 wx, wz; static s16 mitte_x[4], mitte_z[4], neig_x[2], neig_z[2];
static s16 bruch16(u16 a, u16 b) { s16 q = div16((s16)a, b); return (q << 4) + div16((s16)((a - (u16)mul16(q, (s16)b)) << 4), b); }
static u16 weite(s16 a) { return (u16)(a < 0 ? -a : a); }
static void neigung(void) {
  s16 x, z; u16 i, g = 5;                               /* unter 3/8 Block zaehlt es nicht */
  neig_x[1] = neig_x[0]; neig_z[1] = neig_z[0]; neig_x[0] = neig_z[0] = 0;
  if (summe < 64) return;
  x = bruch16((u16)(wx >> 3), summe >> 3); z = bruch16((u16)(wz >> 3), summe >> 3);
  for (i = 0; i < 4; i++) { s16 a, b; u16 l; if (!mitte_x[i]) continue; a = x - mitte_x[i]; b = z - mitte_z[i]; l = weite(a) > weite(b) ? weite(a) : weite(b); if (l > g) { g = l; neig_x[0] = a; neig_z[0] = b; } }
}
static void lage_messen(void) {                         /* eine Lage: Masse und Momente durch Aufaddieren von hinten, ohne Malnehmen */
  static const __far u8 gew[8] = {0, 16, 4, 20, 2, 0, 0, 0}      /* Stuetzen (5) gehoeren nicht zum Haus */; u16 d, x, i, r, m = 0, ax = 0, az = 0;
  for (d = 10; d; d--) { r = 0; for (i = ((lage + 1) << 9) + (d << 5) + 20, x = 0; x < 10; x++, i -= 2) { r += gew[st_feld_b(i) & 7]; ax += r; } m += r; az += m; }
  if (lage < 4) { mitte_x[lage] = mitte_z[lage] = 0; if (m) { mitte_x[lage] = bruch16(ax, m); mitte_z[lage] = bruch16(az, m); } }
  summe += m; wx += ax; wz += az;
}
/* Wo ist es am knappsten? Eine Lage je Takt */
static void vollste_suchen(void) {
  u16 d, x, i;
  for (d = 1; d < 11; d++) for (i = ((such_y + 1) << 9) + (d << 5) + 2, x = 0; x < 10; x++, i += 2) { u16 l = st_feld_last(i); if (l > such_l && st_feld_b(i) & 7) { such_l = l; such_i = i; } }
}
#define VOR(b) (((const __far u8 *)A_BLICK)[B.blick << 8 | (b)])             /* Blick 0 -> Bild */
#define ZUR(b) (((const __far u8 *)A_BLICK)[0x400 + (B.blick << 8) + (b)])   /* Bild -> Blick 0 */
/* Kernindex (y+1)*512 + (z+1)*32 + (x+1)*2 -> Bildgitter */
static u16 bild(u16 i) { u16 b = (11 - (i >> 5 & 15)) << 4 | (i & 31) >> 1; return ((i >> 9) - 1) << 8 | VOR(b); }
static u16 bild_c(u16 c) { u16 h = 0, d = 160; while (c >= 100) { c -= 100; h += 256; } while (c >= 10) { c -= 10; d -= 16; } d |= c + 1; return h | VOR(d); }
static u16 kern(u16 r) {
  u16 x, z, y = r >> 8, a, c; r = ZUR(r & 255); x = (r & 15) - 1; z = 10 - (r >> 4 & 15);
  if (x > 9 || z > 9 || y > 7) return ST_KEINE;
  a = y << 5; c = (a << 1) + a + (y << 2); a = z << 1; return c + (a << 2) + a + x;
}
void b_laden(void) {
  u16 i, n = 0; const __far u8 *q = (const __far u8 *)(SATZ_ADR(B.haus) + 0x1400);
  B.masse = 0; for (i = 0; i < 800; i++) { u8 v = q[i]; HAUS_RAM[i] = v; if (v) { n++; B.masse += v == ST_ZIEGEL ? 16 : v == ST_HOLZ ? 4 : v == ST_BETON ? 20 : 2; } }
  B.masse_voll = B.masse; B.fiel = 0; lage = summe = 0; wx = wz = 0; neig_x[0] = neig_x[1] = neig_z[0] = neig_z[1] = 0;
  seil_i = 0; haus.nx = 10; haus.ny = 8; haus.nz = 10; haus.ox = haus.oz = 0; haus.stoff = HAUS_RAM; st_laden(&haus);
  while (st_aenderung_i())
    ;
  B.voll_c = B.voll_l = such_y = such_l = 0;
  B.steht = n; B.er_n = B.ae_n = B.kr_n = B.bl_n = B.stand = 0;
}
void b_takt(u16 budget) {
  u16 i, menge = 45, n;
  B.er_n = B.ae_n = B.kr_n = 0;
  st_tick(budget);
  while (menge && B.stand != 3) {                       /* hoechstens so viele Bloecke suchen oder abholen; der Kern ruht dabei */
    if (B.stand < 2) {
      u8 r = st_stueck_teil(&B.kopf, menge);
      if (r == 2) { B.stand = 1; break; }
      if (!r) { B.stand = 0; break; }
      menge = menge > B.kopf.bloecke ? menge - B.kopf.bloecke : 0; B.stand = 2; B.bl_n = 0;
      B.fiel = 1; n = (u16)B.kopf.masse;
      if ((B.kopf.kx || B.kopf.kz) && n >= B.masse >> 1) {      /* der groessere Teil des Hauses geht: seine Neigung von vorher zaehlt mit */
        s16 a = B.kopf.kx + ((neig_x[0] + neig_x[1]) << 3), b = B.kopf.kz + ((neig_z[0] + neig_z[1]) << 3);
        while (weite(a) > 127 || weite(b) > 127) { a >>= 1; b >>= 1; } if (a || b) { B.kopf.kx = (s8)a; B.kopf.kz = (s8)b; }
      }
      if (seil_i && st_gehoert(seil_i)) {               /* das Stueck mit dem Haken: die Winde bestimmt, wohin es kippt */
        B.kopf.kx = seil_w == 0 ? -127 : seil_w == 1 ? 127 : 0; B.kopf.kz = seil_w == 2 ? -127 : seil_w == 3 ? 127 : 0; st_last_fest(seil_i, 0); seil_i = 0; }
      B.masse = B.masse > n ? B.masse - n : 0;
      { s8 kx = B.kopf.kx, kz = B.kopf.kz, h; for (n = B.blick; n; n--) { h = kx; kx = -kz; kz = h; } B.kopf.kx = kx; B.kopf.kz = kz; }      /* Kipprichtung mitdrehen: (x, d) -> (d, -x), d = -z */
    }
    if (B.kopf.bloecke < KLEIN) {
      if (B.kr_n + KLEIN > KR_MAX) break;
      while ((i = st_stueck_i())) { B.kr[B.kr_n] = bild(i); B.kr_n++; B.steht--; }
      B.stand = 0; menge = menge > 8 ? menge - 8 : 0;
    } else {
      n = B.bl_n;
      for (;;) { if (!menge) break; menge--; i = st_stueck_i(); if (!i) { B.stand = 3; break; } BLOCK[n] = bild(i); n++; B.steht--; }
      B.bl_n = n;
    }
  }
  n = 0;
  while (n < ER_MAX && st_ereignis(&er)) { BrEreignis *e = &B.er[n]; if (er.art == ST_E_ZERSTOERT) { u16 g = er.wert == ST_ZIEGEL ? 16 : er.wert == ST_HOLZ ? 4 : er.wert == ST_BETON ? 20 : er.wert == 5 ? 0 : 2; B.steht--; B.masse = B.masse > g ? B.masse - g : 0; } e->art = er.art; e->richtung = er.richtung; e->zelle = bild_c(er.zelle); e->wert = er.wert; n++; }
  B.er_n = n; n = 0;
  while (n < AE_MAX && (i = st_aenderung_i())) { BrAenderung *a = &B.ae[n]; u8 v = st_feld_b(i); a->zelle = bild(i); a->stoff = v & 7; a->riss = v >> 3 & 3; n++; }
  {                                                     /* Masse nachzaehlen, eine Lage je Takt: Meldungen koennen im Sturz verloren gehen */
    if (B.stand) { lage = summe = 0; wx = wz = 0; } else {
      if (budget > 400) vollste_suchen(); if (++such_y == 8) {      /* im Sturz knarrt nichts mehr, da fehlt die Zeit */
        B.voll_l = such_l; if (such_l) B.voll_c = bild(such_i); such_y = such_l = 0; }
      lage_messen(); if (++lage == 8) { B.masse = summe; neigung(); lage = summe = 0; wx = wz = 0; }
    }
  }
  B.ae_n = n; B.ruht = st_ruht(); B.boden = (u16)st_bodenlast();
}
void b_treffer(u16 c, u16 r, u16 e) { st_treffer(kern(c), (u8)r, e); }
void b_sprengung(u16 c, u16 r, u16 e) { st_sprengung(kern(c), (u8)r, e); }
void b_auflast(u16 c, u16 g, u16 d) { st_auflast(kern(c), g, (u8)d); }
#define SEILZUG 64          /* senkrechte Haelfte des Zugs: 4 Ziegel [gewaehlt] */
void b_seil(u16 c, u16 w) { if (seil_i) st_last_fest(seil_i, 0); seil_i = 0; if (c == 0xffff) return; c = kern(c); if (c == ST_KEINE) return; seil_i = st_index(c); seil_w = w; st_last_fest(seil_i, SEILZUG); }
void b_ordnen(void) { lage = summe = such_y = such_l = 0; wx = wz = 0; }
void b_setzen(u16 c, u16 s) { c = kern(c); if (c != ST_KEINE && st_setzen(st_index(c), (u8)s)) B.steht++; }
void b_entfernen(u16 c) { c = kern(c); if (c != ST_KEINE && st_zelle(c)) { st_entfernen(c); B.steht--; } }
void b_sichern(void) { gemerkt.steht = B.steht; gemerkt.masse = B.masse; st_sichern(); }
void b_zurueck(void) { st_zurueck(); B.steht = gemerkt.steht; B.masse = gemerkt.masse; lage = summe = 0; wx = wz = 0; B.er_n = B.ae_n = B.kr_n = B.bl_n = B.stand = 0; }
/* Ausnutzung 128 = Bruchgrenze: gruen bis 60 %, gelb bis 90 %, rot darueber. Paletten 5, 6, 3 */
void b_lastbild(u16 h) {
  u16 d, x, i; u8 __far *z = (u8 __far *)(0x400000UL + B_LK + (h << 8));
  if (h > 7) { for (d = 0; d < 256; d++) z[d] = 0; return; }
  for (d = 1; d < 11; d++) for (i = ((h + 1) << 9) + ((11 - d) << 5) + 2, x = 1; x < 11; x++, i += 2) {
    u8 l = st_feld_last(i), v = 0;
    if (st_feld_b(i) & 7) v = l < 77 ? 5 << 2 : l < 115 ? 6 << 2 : 3 << 2;
    { u16 b = d << 4 | x; z[VOR(b)] = v; }
  }
}
void b_lastbild_aus(u16 h) { u16 d; u8 __far *z = (u8 __far *)(0x400000UL + B_LK + (h << 8)); for (d = 0; d < 256; d++) z[d] = 0; }
