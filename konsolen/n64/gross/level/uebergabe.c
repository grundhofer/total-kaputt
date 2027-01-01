/* N64-Fassung von kern2/level/uebergabe.c. Rechnet dasselbe, aber nur ueber
   die besetzten Saeulen statt ueber alle 576, meldet jedes Stueck an die Anzeige und kann nach lv_ue_grenze Bloecken fuer diesen Tick aufhoeren. */
/* Bruchlast: Uebergabe Statikkern -> Starrkoerper. Der Kern gibt ein Haus als ein Stueck ab, sobald es keinen Halt mehr hat.
   Ein Starrkoerper setzt sich aber auf jeden stehen gebliebenen Stumpf und jede Glasscheibe und bleibt dort stehen.
   Darum wird hier vor der Uebergabe gerechnet, ob die Fuesse des Stuecks es tragen. Zu schwache werden Schutt. */
#include "uebergabe.h"
#ifndef UE_STUECK                                    /* k: Koerper, z: Kernzellen, n: Zahl; UE_KRUEMEL: zerfaellt gleich */
#define UE_STUECK(k, z, n) ((void)0)
#define UE_KRUEMEL(z, n) ((void)0)
#endif
u16 lv_ue_grenze = 65535;

/* Druckfestigkeit durch 32 und Bruchenergie je Stoff, aus stoffe.h (Fuge gegen Boden oder Mauerwerk) */
static u8 HALT[ST_STOFFE] = {0, 20, 20, 20, 1, 60}; static const u8 ENERGIE[ST_STOFFE] = {0, 60, 40, 240, 4, 255};
static StBlock st[ST_ZELLEN]; static u16 st_n;
static u16 sp[ST_LAGE], sp_n; static s16 haltk[ST_LAGE];      /* besetzte Saeulen, Halt der schwaecheren Seite je Saeule */
static u8 tief[ST_LAGE], luft[ST_LAGE];              /* je Saeule: tiefster Block + 1 (0 = keiner), freie Zellen darunter */
static u8 teil[ST_ZELLEN];                           /* Stoff des Stuecks */
static u8 broesel[KOE_KOERPER];
static u16 quetsch[96]; static u8 quetsch_n;         /* Kernzellen, die Schutt werden */
u16 lv_zerdrueckt;
u8 lv_haerte = 1, lv_stoss_ab = 1; static u8 hart;
#ifndef LV_BRAND
#define LV_BRAND  5                      /* Halt von Holz statt 20, wenn das Stueck brennt: das Feuer frisst nach der Uebergabe nicht mehr weiter [A] */
#endif
#define LV_HART   60                     /* Ticks nach der Uebergabe, so lange dauert das Kippen hoechstens [A] */
#define LV_HART_H 5                      /* die Vorgaben aus koerper.c */
#define LV_HART_S 4

void lv_ue_start(void) { u8 i; for (i = 0; i < KOE_KOERPER; i++) broesel[i] = 0; lv_zerdrueckt = 0; hart = 0; lv_haerte = lv_stoss_ab = 1; }

static u8 schwaecher(u16 k);
static void messen(u16 k) {                          /* Saeule k: wo ist der Fuss, wie weit ist es bis zum naechsten Halt? */
  s16 y, u; tief[k] = 0;
  for (y = 0; y < ST_NY; y++) if (teil[k + ST_LAGE * y]) break;
  if (y == ST_NY) return;
  for (u = (s16)(y - 1); u >= 0 && !st_zelle((u16)(k + ST_LAGE * u)); u--) { }
  tief[k] = (u8)(y + 1); luft[k] = (u8)(y - 1 - u); haltk[k] = HALT[schwaecher(k)];
}
static void saeulen_suchen(void) {                   /* wie messen fuer alle Saeulen, aber aus der Blockliste */
  static u8 da[ST_LAGE]; u16 i; sp_n = 0; for (i = 0; i < ST_LAGE; i++) tief[i] = da[i] = 0;
  for (i = 0; i < st_n; i++) da[st[i].zelle % ST_LAGE] = 1;
  for (i = 0; i < ST_LAGE; i++) if (da[i]) { messen(i); sp[sp_n++] = i; }
}
#define JEDE for (j = 0; j < sp_n; j++) if (k = sp[j], 1)
/* Schwaecheren Block am Halt von Saeule k zerdruecken: den Fuss oder den Block, auf dem er steht. Rueckgabe: Energie */
static u8 zerdruecken(u16 k) {
  u16 fuss = (u16)(k + ST_LAGE * (tief[k] - 1)), halt; u8 a = ENERGIE[teil[fuss]], b = 255; s16 y = (s16)(tief[k] - 2 - luft[k]);
  if (quetsch_n == 96) return 255;
  if (y >= 0) { halt = (u16)(k + ST_LAGE * y); b = ENERGIE[st_zelle(halt)]; if (b < a) { quetsch[quetsch_n++] = halt; st_entfernen(halt); messen(k); lv_zerdrueckt++; return b; } }
  quetsch[quetsch_n++] = fuss; teil[fuss] = ST_LEER; messen(k); lv_zerdrueckt++; return a;
}
static u8 schwaecher(u16 k) { u8 a = teil[k + ST_LAGE * (tief[k] - 1)]; s16 y = (s16)(tief[k] - 2 - luft[k]); if (y >= 0) { u8 b = st_zelle((u16)(k + ST_LAGE * y)); if (ENERGIE[b] < ENERGIE[a]) a = b; } return a; }

/* masse in 1/16 Blockgewicht; mx, mz: Schwerpunkt in 1/4 Block */
static void fuesse(s32 masse, s16 mx, s16 mz) {
  static u8 traegt[ST_LAGE]; u16 k, j; u8 stufe = 0, runde; s32 wucht = 0; u16 grenze = (u16)(st_n / 5 + 1), saeulen = 0, beine;
  saeulen_suchen(); saeulen = sp_n;
  for (runde = 0; runde < 40 && quetsch_n < 96 && quetsch_n < grenze; runde++) {
    s32 K = 0, sx, sz, ix, iz, bx = 0, bz = 0; u8 noch, i, n = 0, bruch = 0, frei; 
    /* 1. Wer traegt? Alle Saeulen, deren Luft schon ueberwunden ist. Wer ziehen muesste, faellt heraus. */
    beine = 0; JEDE { traegt[k] = tief[k] && luft[k] <= stufe; n |= traegt[k]; beine += traegt[k] && luft[k] == stufe; }
    if (stufe && beine * 3 > saeulen) return;                           /* eine ganze Platte schlaegt auf: das rechnen die Starrkoerper */
    for (i = 0; i < 8 && n; i++) {
      K = sx = sz = 0; JEDE if (traegt[k]) { s32 h = (s32)haltk[k]; K += h; sx += h * (4 * (k % ST_NX) + 2); sz += h * (4 * (k / ST_NX) + 2); }
      if (!K) break; sx /= K; sz /= K; ix = iz = K * 2;
      JEDE if (traegt[k]) { s32 h = (s32)haltk[k], x = 4 * (k % ST_NX) + 2 - sx, z = 4 * (k / ST_NX) + 2 - sz; ix += h * x * x; iz += h * z * z; }
      ix = ix / K + 1; iz = iz / K + 1; bx = (mx - sx) * 256 / ix; bz = (mz - sz) * 256 / iz; noch = 0;
      JEDE if (traegt[k] && 256 + bx * (4 * (k % ST_NX) + 2 - sx) + bz * (4 * (k / ST_NX) + 2 - sz) < 0) { traegt[k] = 0; noch = 1; }
      if (!noch) break;
    }
    if (n && K) {
      s32 x0 = 999, x1 = -999, z0 = 999, z1 = -999;
      JEDE if (traegt[k]) { s32 x = 4 * (k % ST_NX), z = 4 * (k / ST_NX); if (x < x0) x0 = x; if (x + 4 > x1) x1 = x + 4; if (z < z0) z0 = z; if (z + 4 > z1) z1 = z + 4; }
      frei = mx < x0 || mx > x1 || mz < z0 || mz > z1;                   /* Schwerpunkt neben dem Halt: es kippt */
      if (wucht > 0) {                                                  /* faellt schon: reicht die Wucht, um alle frisch getroffenen Fuesse zu brechen? */
        s32 e = 0; JEDE if (traegt[k] && luft[k] == stufe && stufe) e += ENERGIE[schwaecher(k)];
        if (e && e < wucht) { JEDE if (traegt[k] && luft[k] == stufe) zerdruecken(k); wucht -= e; bruch = 1; }
      }
      if (!bruch) JEDE if (traegt[k] && masse * (256 + bx * (4 * (k % ST_NX) + 2 - sx) + bz * (4 * (k / ST_NX) + 2 - sz)) / 256 > 32 * K) { zerdruecken(k); bruch = 1; }
      if (bruch) continue;                                              /* neu verteilen */
      if (!frei) return;                                                /* steht sicher */
    } else frei = 0;
    /* 2. Kein Halt oder es kippt: weiter bis zu den naechsten Fuessen */
    { u8 naechste = 255; JEDE if (tief[k] && luft[k] > stufe && luft[k] < naechste) naechste = luft[k]; if (naechste == 255) return;
      wucht += (masse >> (n ? 1 : 0)) * (naechste - stufe); stufe = naechste; }
  }
}

/* Ein schlankes Stueck, das um seine Kante kippt, faellt der Laenge nach. Seine Fuesse werden nicht zerquetscht, und es bricht
   erst beim Aufprall, nicht schon in der Drehung. Schlank: mehr als 1,7-mal so hoch wie breit [A] */
static u8 schlank(const StStueck *s, u8 zehntel) {
  u8 y0 = 255, y1 = 0, x0 = 255, x1 = 0, z0 = 255, z1 = 0; u16 i; if (!s->kippt) return 0;
  for (i = 0; i < st_n; i++) { u16 c = st[i].zelle; u8 x = (u8)(c % ST_NX), y = (u8)(c / ST_LAGE), z = (u8)(c / ST_NX % ST_NZ);
    if (y < y0) y0 = y; if (y > y1) y1 = y; if (x < x0) x0 = x; if (x > x1) x1 = x; if (z < z0) z0 = z; if (z > z1) z1 = z; }
  x1 = (u8)(x1 - x0); z1 = (u8)(z1 - z0); return (y1 - y0 + 1) * 10 > zehntel * ((x1 < z1 ? x1 : z1) + 1);
}
/* Steht der Schwerpunkt genau ueber der Kippkante, traegt sie alles allein und wird zerdrueckt. Sonst bliebe das Stueck darauf stehen */
static void kante(s8 kx, s8 kz) {
  u16 k; s16 weit = -32767, d, n = 0;
  saeulen_suchen(); for (k = 0; k < ST_LAGE; k++) { if (tief[k] && !luft[k]) { n++; d = (s16)((k % ST_NX) * kx + (k / ST_NX) * kz); if (d > weit) weit = d; } }
  for (k = 0; k < ST_LAGE; k++) if (tief[k] && !luft[k]) { d = (s16)((k % ST_NX) * kx + (k / ST_NX) * kz); if (d > weit - 64 && n > 1) { zerdruecken(k); n--; } }
}
/* Kleine Koerper unter dem Stueck, etwa der abgebrochene Rest eines Pfeilers, wuerden es sonst wie ein Klotz halten */
static void begraben(const LvLevel *l, s32 masse) {
  u8 i; for (i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper(i); s16 x, z; u16 k;
    if (q->zustand < KOE_WACHT || q->masse * 8 > masse) continue;
    x = (s16)((q->pos[0] >> 16) - l->kern_x); z = (s16)((q->pos[2] >> 16) - l->kern_z); if (x < 0 || z < 0 || x >= ST_NX || z >= ST_NZ) continue;
    k = (u16)(x + ST_NX * z); if (tief[k] && (q->pos[1] >> 16) < tief[k]) koe_zerbroeseln(i); }
}

/* Der Kern meldet: das Stueck kippt nach (kx, kz). Dann sind die Fuesse vor dem Schwerpunkt gebrochen, sonst staende es noch. Sie werden
   zerdrueckt. Um die Fuesse dahinter dreht sich das Stueck; koerper.c laesst sie dabei nach und nach nachgeben.
   Rueckgabe 0: hinten ist zu wenig Halt fuer eine Drehung, das Haus faellt senkrecht und fuesse() rechnet weiter. */
#ifndef LV_DREHT
#define LV_DREHT 6                       /* so viel vom Gewicht muessen die hinteren Fuesse tragen koennen, in 1/16 [A] */
#endif
static u8 kippen(const StStueck *s, u8 nr, const LvLevel *l) {
  u16 k; s32 sp, R = 0, m = s->kx < 0 ? -s->kx : s->kx, n = s->kz < 0 ? -s->kz : s->kz; u8 hinten = 0; if (!s->kippt) return 0; if (n > m) m = n;
  sp = (s32)s->sx * s->kx + (s32)s->sz * s->kz - 48L * 127;            /* Schwerpunkt entlang der Kipprichtung, etwas zurueck */
#define VORN(k) ((s32)((k) % ST_NX * 256 + 128) * s->kx + (s32)((k) / ST_NX * 256 + 128) * s->kz + 128 * m > sp)      /* Vorderkante des Fusses */
  saeulen_suchen(); for (k = 0; k < ST_LAGE; k++) { if (tief[k] && !luft[k] && !VORN(k)) R += 32 * HALT[schwaecher(k)]; }
  if (R * 16 < (s32)s->masse * LV_DREHT) return 0;
  for (k = 0; k < ST_LAGE; k++) if (tief[k] && !luft[k]) { if (VORN(k)) zerdruecken(k); else hinten++; }
  if (!hinten) return 0;
  for (k = 0; k < ST_LAGE; k++) if (tief[k] && !luft[k] && !VORN(k)) koe_fuss(nr, LV_IDX(k % ST_NX + l->kern_x, tief[k] - 1, k / ST_NX + l->kern_z));
  return 1;
}
u16 lv_uebergabe(const LvLevel *l, void (*melden)(const StStueck *s)) {
  StStueck s; u16 i, summe = 0; u8 k, q; static u16 lz[ST_ZELLEN];
  while (summe < lv_ue_grenze) {
    if ((k = koe_neu()) == 255) return summe;              /* kein Platz: das Stueck wartet im Kern */
    if (!st_stueck(&s)) { koe_neu_fertig(0, 0, 0); return summe; }
    st_n = 0; while (st_stueck_block(&st[st_n])) st_n++; summe = (u16)(summe + st_n);
    if (melden) melden(&s);
    quetsch_n = 0;
    if (st_n > LV_BROESEL) {
      for (i = 0; i < ST_ZELLEN; i++) teil[i] = 0;
      for (i = 0; i < st_n; i++) teil[st[i].zelle] = st[i].stoff;
      { u8 brennt = 0; for (i = 0; i < lv_feuer.n; i++) brennt |= teil[lv_feuer.b[i].zelle] != 0; HALT[ST_HOLZ] = brennt ? LV_BRAND : 20; }
      if (st_n > 24 && kippen(&s, k, l)) begraben(l, (s32)s.masse);
      else if (st_n > 24 && schlank(&s, 17)) { hart = LV_HART; lv_haerte = LV_HART_H; lv_stoss_ab = LV_HART_S; kante(s.kx, s.kz); begraben(l, (s32)s.masse); }
      else if (st_n > 24) { fuesse((s32)s.masse, (s16)(s.sx >> 6), (s16)(s.sz >> 6)); if (!quetsch_n && schlank(&s, 14) && (s32)(s.sx - s.dx) * s.kx + (s32)(s.sz - s.dz) * s.kz < 64L * 127) kante(s.kx, s.kz); begraben(l, (s32)s.masse); }
    }
#define SZENE(c) LV_IDX((c) % ST_NX + l->kern_x, (c) / ST_LAGE, (c) / ST_NX % ST_NZ + l->kern_z)
    { u16 q16 = 0; for (i = 0; i < st_n; i++) { u16 c = st[i].zelle; if (st_n <= LV_BROESEL || teil[c]) { koe_neu_block(SZENE(c)); lz[q16++] = c; } }
    if (st_n <= LV_BROESEL) UE_KRUEMEL(lz, q16); else UE_STUECK(k, lz, q16);
    koe_neu_fertig(s.kx, s.kz, s.kippt); broesel[k] = st_n <= LV_BROESEL; }
    if (quetsch_n) { UE_KRUEMEL(quetsch, quetsch_n); k = koe_neu(); for (q = 0; q < quetsch_n; q++) if (k == 255) koe_weg(SZENE(quetsch[q])); else koe_neu_block(SZENE(quetsch[q])); if (k != 255) { koe_neu_fertig(0, 0, 0); broesel[k] = 1; } }
  }
  return summe;
}
void lv_ue_danach(void) { u8 i; if (hart && !--hart) lv_haerte = lv_stoss_ab = 1; for (i = 0; i < KOE_KOERPER; i++) if (broesel[i] && koe_koerper(i)->zustand >= KOE_WACHT) { koe_zerbroeseln(i); broesel[i] = 0; } }

/* Gefallen heisst: zertruemmert, mindestens 1 Block tiefer oder 2 Bloecke seitlich.
   Ein Koerper in Ruhe liegt bis zu 1/8 Block hoeher als das Raster, darum 7/8 statt 1. Erst fragen, wenn alles ruht. */
u8 lv_liegt(const LvLevel *l, const u8 *haus) {
  static const u8 GEW[ST_STOFFE] = {0, 16, 4, 20, 2, 6}; u32 m = 0; u16 c; u8 i, j;
  for (c = 0; c < LV_NX * LV_NZ * LV_NY; c++) if (haus[c]) {
    u8 w = koe_wem(c); s32 a[3], d[3]; const KoeKoerper *q; if (w == 1) continue; if (!w) { m += GEW[haus[c]]; continue; }
    q = koe_koerper((u8)(w - 2)); a[0] = c % LV_NX; a[1] = c / (LV_NX * LV_NZ); a[2] = c / LV_NX % LV_NZ;
    for (i = 0; i < 3; i++) { s32 v = (q->pos[i] >> 8) - (a[i] * 256 + 128); for (j = 0; j < 3; j++) v += ((s32)q->R[i][j] * ((a[j] * 1024 + 512 - q->cm[j]) >> 2)) >> 14; if (v > 20000) v = 20000; if (v < -20000) v = -20000; d[i] = v; }
    if (d[1] <= -224 || d[0] * d[0] + d[2] * d[2] >= 512L * 512) m += GEW[haus[c]];
  }
  return (u8)(m * 100 / l->masse);
}
