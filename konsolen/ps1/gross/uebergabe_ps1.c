/* Uebergabe Statik -> Starrkoerper: die Regeln stehen unveraendert in fremd/uebergabe.c.
   Dort holt lv_uebergabe alles in einem Takt; hier reicht bruecke.c die Bloecke in Portionen herein und holt sie in Portionen wieder ab. */
#include "statik.h"
void ue_entfernen(u16 c);                    /* bruecke.c: st_entfernen mit Protokoll */
#define st_entfernen ue_entfernen
#include "fremd/uebergabe.c"
static const LvLevel HIER;                   /* Kernraster = Szene: kern_x = kern_z = 0 */
static u8 kx0, kx1, ky0, ky1, kz0, kz1;      /* Kasten des Stuecks, fuer schlank() */
void ue_anfang(void) { u32 *p = (u32 *)teil; for (u32 i = 0; i < ST_ZELLEN / 4; i++) *p++ = 0; st_n = 0; quetsch_n = 0; kx0 = ky0 = kz0 = 255; kx1 = ky1 = kz1 = 0; }
void ue_block(const StBlock *b) {
    u32 c = b->zelle, y = c / ST_LAGE, r = c - y * ST_LAGE, z = r / ST_NX, x = r - z * ST_NX; st[st_n++] = *b; teil[c] = b->stoff;
    if (x < kx0) kx0 = (u8)x; if (x > kx1) kx1 = (u8)x; if (y < ky0) ky0 = (u8)y; if (y > ky1) ky1 = (u8)y; if (z < kz0) kz0 = (u8)z; if (z > kz1) kz1 = (u8)z;
}
int ue_n(void) { return st_n; }
int ue_zerdrueckt(int i) { return i < quetsch_n ? quetsch[i] : -1; }
int ue_hole(int i, u16 *c) { *c = st[i].zelle; return teil[*c] != 0; }     /* 0 = dieser Fuss wird zerdrueckt */
static int lang(const StStueck *s, int zehntel) { int b = kx1 - kx0 < kz1 - kz0 ? kx1 - kx0 : kz1 - kz0; return s->kippt && (ky1 - ky0 + 1) * 10 > zehntel * (b + 1); }

/* fuesse() in Portionen: nur belegte Saeulen, Halt und Energie je Saeule gemerkt, Pause zwischen zwei Runden. Sonst dieselbe Rechnung in derselben
   Reihenfolge; test/ue_probe.c vergleicht mit dem Original. Zwischen den Portionen steht der Statikkern still (bruecke_statik) */
#ifndef UE_ARBEIT
#define UE_ARBEIT 1500                       /* Saeulenbesuche je Bild */
#endif
static u8 fusslast[ST_LAGE];                 /* fuer die Lastansicht: Druck auf den Fuss je Saeule aus der letzten Runde, 128 = er bricht */
int ue_fusslast(int saeule) { return fusslast[saeule]; }
static u16 sl[ST_LAGE], tl[ST_LAGE]; static int sn; static s16 sX[ST_LAGE], sZ[ST_LAGE]; static u8 sh[ST_LAGE], se[ST_LAGE];
static struct { int an; u8 stufe, runde; s32 wucht; u16 grenze, saeulen; } F;
#ifdef KOE_GTE                               /* angeschlagene Fuesse tragen weniger; am frischen Stueck ist ueberall 0, dann gilt die alte Rechnung */
int koe_wunde(u16 c);
static u8 rest(u16 k, u8 h) { h = (u8)(h * (256 - koe_wunde((u16)(k + ST_LAGE * (tief[k] - 1)))) >> 8); return h ? h : 1; }
#else
#define rest(k, h) (h)
#endif
static void merke(u16 k) { if (!tief[k]) return; u8 s = schwaecher(k); sh[k] = rest(k, HALT[s]); se[k] = ENERGIE[s]; }
static void druecke(u16 k) { zerdruecken(k); merke(k); }
static void fuesse_an(void) {
    F.an = 1; F.stufe = F.runde = 0; F.wucht = 0; F.grenze = (u16)(st_n / 5 + 1); sn = 0;
    for (u16 z = kz0; z <= kz1; z++) for (u16 x = kx0; x <= kx1; x++) { u16 k = (u16)(x + ST_NX * z); messen(k); if (!tief[k]) continue; sX[k] = (s16)(4 * x + 2); sZ[k] = (s16)(4 * z + 2); merke(k); sl[sn++] = k; } F.saeulen = (u16)sn;
}
static int __attribute__((noinline)) fuesse_weiter(s32 masse, s16 mx, s16 mz) {       /* 1 = fertig */
    int arbeit = 0; u32 h, i, j; if (!F.an) fuesse_an();
    for (; F.runde < 40 && quetsch_n < 96 && quetsch_n < F.grenze; F.runde++) {
        if (arbeit > UE_ARBEIT) return 0;
        s32 K = 0, sx = 0, sz = 0, ix, iz, bx = 0, bz = 0; int n = 0, tn = 0, beine = 0, bruch = 0, frei; const u8 stufe = F.stufe;
        for (i = 0; i < (u32)sn; i++) { u16 k = sl[i]; if (tief[k] && luft[k] <= stufe) { tl[tn++] = k; beine += luft[k] == stufe; } } n = tn; arbeit += sn;
        if (stufe && beine * 3 > F.saeulen) break;
        for (i = 0; i < 8 && n; i++) {
            K = sx = sz = 0; for (j = 0; j < (u32)tn; j++) { u16 k = tl[j]; h = sh[k]; K += h; sx += h * sX[k]; sz += h * sZ[k]; } arbeit += tn;
            if (!K) break; sx /= K; sz /= K; ix = iz = K * 2; arbeit += tn;
            for (j = 0; j < (u32)tn; j++) { u16 k = tl[j]; s32 x = sX[k] - sx, z = sZ[k] - sz; h = sh[k]; ix += (s32)h * (x * x); iz += (s32)h * (z * z); }
            ix = ix / K + 1; iz = iz / K + 1; bx = (mx - sx) * 256 / ix; bz = (mz - sz) * 256 / iz; int m = 0; arbeit += tn;
            for (j = 0; j < (u32)tn; j++) { u16 k = tl[j]; if (256 + bx * (sX[k] - sx) + bz * (sZ[k] - sz) >= 0) tl[m++] = k; }
            if (m == tn) break; tn = m;
        }
        if (n && K) {
            s32 x0 = 999, x1 = -999, z0 = 999, z1 = -999; arbeit += 2 * tn;
            for (j = 0; j < (u32)tn; j++) { u16 k = tl[j]; s32 x = sX[k] - 2, z = sZ[k] - 2; if (x < x0) x0 = x; if (x + 4 > x1) x1 = x + 4; if (z < z0) z0 = z; if (z + 4 > z1) z1 = z + 4; }
            frei = mx < x0 || mx > x1 || mz < z0 || mz > z1;
            if (F.wucht > 0) { s32 e = 0; if (stufe) for (j = 0; j < (u32)tn; j++) if (luft[tl[j]] == stufe) e += se[tl[j]];
                if (e && e < F.wucht) { for (j = 0; j < (u32)tn; j++) if (luft[tl[j]] == stufe) druecke(tl[j]); F.wucht -= e; bruch = 1; } }
            if (!bruch) for (j = 0; j < (u32)tn; j++) { u16 k = tl[j]; if (masse * (256 + bx * (sX[k] - sx) + bz * (sZ[k] - sz)) / 256 > 32 * K) { druecke(k); bruch = 1; } }
            if (bruch) continue;
            for (i = 0; i < (u32)sn; i++) fusslast[sl[i]] = 0;
            for (j = 0; j < (u32)tn; j++) { u16 k = tl[j]; s32 l = masse * (256 + bx * (sX[k] - sx) + bz * (sZ[k] - sz)) / (64 * K); fusslast[k] = (u8)(l > 127 ? 127 : l < 0 ? 0 : l); }
            if (!frei) break;
        }
        { u8 naechste = 255; for (i = 0; i < (u32)sn; i++) { u16 k = sl[i]; if (tief[k] && luft[k] > stufe && luft[k] < naechste) naechste = luft[k]; } if (naechste == 255) break;
          F.wucht += (masse >> (n ? 1 : 0)) * (naechste - stufe); F.stufe = naechste; }
    }
    F.an = 0; return 1;
}
/* EINZIGE ABWEICHUNG vom Original: Meldet der Kern Kippen und liegt der Schwerpunkt wirklich neben allem, worauf das Stueck noch steht (in Kipprichtung),
   dann bleiben seine Fuesse ganz: Sie sind der Drehpunkt. Das Original zerdrueckt auch sie, und das Haus sackt senkrecht ab, statt umzufallen
   (Level 1, Falle X: ENTWURF sagt "kippt auf den Nachbarn"). Steht der Schwerpunkt ueber dem Halt, gilt das Original. -DUE_WIE_ORIGINAL schaltet ab. */
#ifndef UE_KIPP_MAX
#define UE_KIPP_MAX 450                      /* groessere Stuecke zerdruecken ihren Drehpunkt immer: Die Masse waechst schneller als die Flaeche [A] */
#endif
static int kippt_frei(const StStueck *s, s16 mx, s16 mz) {
#ifdef UE_WIE_ORIGINAL
    return 0;
#endif
    s32 x0 = 999, x1 = -999, z0 = 999, z1 = -999; if (!s->kippt || s->bloecke > UE_KIPP_MAX) return 0; fuesse_an(); F.an = 0;
    for (int i = 0; i < sn; i++) { u16 k = sl[i]; if (luft[k]) continue; s32 x = sX[k] - 2, z = sZ[k] - 2; if (x < x0) x0 = x; if (x + 4 > x1) x1 = x + 4; if (z < z0) z0 = z; if (z + 4 > z1) z1 = z + 4; }
    if (x1 < 0) return 0; return (mx > x1 && s->kx > 0) || (mx < x0 && s->kx < 0) || (mz > z1 && s->kz > 0) || (mz < z0 && s->kz < 0);
}
volatile u32 n_kippt_frei;
int __attribute__((noinline)) ue_rechnen(const StStueck *s, u8 nr) {             /* der Mittelteil von lv_uebergabe. 1 = fertig, 0 = naechstes Bild weiter */
    if (st_n <= 24) return 1;
    if (!F.an) { u8 brennt = 0; u16 i; for (i = 0; i < lv_feuer.n; i++) brennt |= teil[lv_feuer.b[i].zelle] != 0; HALT[ST_HOLZ] = brennt ? LV_BRAND : 20; }
    if (!F.an && nr < KOE_KOERPER && kippen(s, nr, &HIER)) { begraben(&HIER, (s32)s->masse); return 1; }      /* dreht sich um die hinteren Fuesse. nr 255: Nachrechnen eines Stuecks, das schon steht, dort geht koe_fuss nicht */
    if (lang(s, 17)) { hart = LV_HART; lv_haerte = LV_HART_H; lv_stoss_ab = LV_HART_S; kante(s->kx, s->kz); }
    else if (!F.an && kippt_frei(s, (s16)(s->sx >> 6), (s16)(s->sz >> 6))) { n_kippt_frei++; hart = LV_HART; lv_haerte = LV_HART_H; lv_stoss_ab = LV_HART_S; }     /* bricht erst beim Aufprall, wie die schlanken */
    else { if (!fuesse_weiter((s32)s->masse, (s16)(s->sx >> 6), (s16)(s->sz >> 6))) return 0; if (!quetsch_n && lang(s, 14) && (s32)(s->sx - s->dx) * s->kx + (s32)(s->sz - s->dz) * s->kz < 64L * 127) kante(s->kx, s->kz); }
    begraben(&HIER, (s32)s->masse); return 1;
}
void ue_neu(void) { F.an = 0; lv_ue_start(); }
