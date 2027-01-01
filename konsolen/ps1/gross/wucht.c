/* Was dem Einsturz Gewicht gibt: Lichtscheine, Funken, Bewehrung, Lichtbahnen durch Loecher, Dunst, Flammen an gefallenen Stuecken, Nachrieseln.
   Alles hier ist nur Bild und Klang. Nichts davon wirkt auf Kern oder Koerper, deshalb darf die gemessene Bildzeit hier mitentscheiden. */
#include "welt.h"
#include "kleid.h"
#include "level.h"
#include "klang.h"
#include "ablauf.h"
extern volatile u32 mess_cpu, mess_gpu; extern u8 innen[PN];
volatile u32 n_eisen, n_strahl, dunst; int ausklang;     /* ausklang: Bilder seit dem letzten grossen Aufprall, laeuft rueckwaerts */

/* Ort einer Zelle auf dem Schirm der Welt, auch wenn sie in einem Bruchstueck steckt */
static void zelle_welt(int c, const s32 *neben, s32 *w) { s32 p[3]; mitte(c, p); for (int i = 0; i < 3; i++) p[i] += neben[i]; if (bes[c]) welt_ort(&koerper[bes[c]], p, w); else for (int i = 0; i < 3; i++) w[i] = p[i]; }

/* --- Lichtscheine --- */
static struct { s32 x, y, z; s16 r; u8 rest, dauer; u32 farbe; } sn[6]; static int sn_an;
void schein_neu(s32 x, s32 y, s32 z, int r, int dauer, u32 farbe) { sn[sn_an].x = x; sn[sn_an].y = y; sn[sn_an].z = z; sn[sn_an].r = (s16)r; sn[sn_an].rest = sn[sn_an].dauer = (u8)dauer; sn[sn_an].farbe = farbe; sn_an = (sn_an + 1) % 6; }
void schein(s32 x, s32 y, s32 z, int r, u32 f, int naeher) { u32 a; int t = punkt(x, y, z, &a); if (t < 260) return; s32 q = r * 320 / t; if (q > 78) q = 78; sprite(fach(x, y, z, naeher), (s16)a - q, ((s32)a >> 16) - q, 2 * q, 2 * q, 64, 64, 64, 64, PALD(P_SCHEIN), f, 1, VS_K); }
static u32 mal(u32 f, u32 k) { u32 w = 0; for (int i = 0; i < 24; i += 8) w |= ((f >> i & 255) * k >> 8) << i; return w; }

/* --- Funken: Striche in Flugrichtung, dazuzaehlend --- */
typedef struct { s32 x, y, z; s16 vx, vy, vz; u8 rest, dauer; } Funke; enum { NFU = 48 }; static Funke fu[NFU]; static int fu_an;
void funken_neu(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, int weit, int n) { for (; n > 0; n--) { u8 d = (u8)(9 + zufall(17)); fu[fu_an] = (Funke){x << 4, y << 4, z << 4, (s16)(vx + zufall(2 * weit + 1) - weit), (s16)(vy - zufall(weit + weit / 2 + 1)), (s16)(vz + zufall(2 * weit + 1) - weit), d, d}; fu_an = (fu_an + 1) % NFU; } }
static void funken_malen(void) {
    for (int i = 0; i < NFU; i++) { Funke *f = &fu[i]; if (!f->rest) continue; f->rest--; u32 a, b; s32 x = f->x >> 4, y = f->y >> 4, z = f->z >> 4; int t = punkt(x, y, z, &a); if (!eingefroren) { f->vy += 14; f->x += f->vx; f->y += f->vy; f->z += f->vz; if (f->y > -32) { f->y = -32; f->vy = (s16)(-f->vy / 2); f->vx = (s16)(f->vx * 5 / 8); f->vz = (s16)(f->vz * 5 / 8); } }
        if (t < 260) continue; punkt((f->x + f->vx / 2) >> 4, (f->y + f->vy / 2) >> 4, (f->z + f->vz / 2) >> 4, &b); if (a == b) b += 1; u32 k = f->rest * 256u / f->dauer; u32 *p = frei; p[1] = 0xe1000200 | M_ADD; p[2] = 0x52000000 | mal(0x103880, k); p[3] = a; p[4] = k > 150 ? 0xa0f0ff : mal(0x50b0ff, k + 60 > 255 ? 255 : k + 60); p[5] = b; ein(fach(x, y, z, 3), p, 5); frei += 6; }
}

/* --- Bewehrung: aus Bruchflaechen im Beton ragen verbogene Staebe. gitter.c ruft je Koerper auf, solange dessen Lage in der GTE steht --- */
enum { NEI = 72 }; static u16 eisen[NEI]; static int eisen_an; static u8 ei_kopf[MAXK], ei_nach[NEI];
void eisen_neu(int flaeche) { eisen[eisen_an] = (u16)flaeche; eisen_an = (eisen_an + 1) % NEI; }
void eisen_malen(int kn, u32 *kopf, const u8 *tab) {
    if (knapp && (kn || knapp > 1)) return;
    static const s8 no[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}, {0, -1, 0}};
    if (!kn) { for (int i = 0; i < MAXK; i++) ei_kopf[i] = 255; n_eisen = 0; if (mess_cpu < 1000000) for (int i = 0; i < (knapp ? NEI / 2 : NEI); i++) if (eisen[i]) { int k = fl[eisen[i]].k; ei_nach[i] = ei_kopf[k]; ei_kopf[k] = (u8)i; } }     /* das Haus kommt zuerst: nach Besitzern ordnen */
    for (int i = ei_kopf[kn]; i != 255 && n_eisen < (n_koerper > 2 ? 24 : 48); i = ei_nach[i]) { int nr = eisen[i]; const Fl *f = &fl[nr]; int c = PI(f->x, f->y, f->z); if (ART(f) != W_BBRUCH || fl_nr[c][f->d] != nr) { eisen[i] = 0; continue; } if (stoff[c + DO[f->d]] && !bes[c]) continue;
        s32 m[3]; mitte(c, m); const s8 *n = no[f->d]; int t1 = f->d < 2 ? 2 : 0, t2 = f->d < 4 ? 1 : 2; u32 h = (u32)nr * 0x9E3779B1u; int o = tab[f->x] + tab[0x20 + f->y] + tab[0x30 + f->z]; u32 *z = (u32 *)((u32)kopf + (u32)(o > 4 ? o - 4 : 0));
        for (int s = 0; s < 2; s++, h >>= 9) { s32 p[3], q[3]; for (int j = 0; j < 3; j++) p[j] = m[j] + n[j] * 26; p[t1] += s ? 17 : -15; p[t2] += (s32)(h & 15) - 8; for (int j = 0; j < 3; j++) q[j] = p[j] + n[j] * (22 + (s32)(h & 15)); u32 a, b, e; if (punkt(p[0], p[1], p[2], &a) < 200) continue;
            q[t1] += (s32)(h >> 4 & 7) - 3; punkt(q[0], q[1], q[2], &b); for (int j = 0; j < 3; j++) q[j] += n[j] * (8 + (s32)(h >> 2 & 7)); q[t1] += (s32)(h >> 3 & 31) - 16; q[t2] += (s32)(h >> 5 & 31) - 12; punkt(q[0], q[1], q[2], &e);
            u32 *w = frei; w[1] = 0x48304c80; w[2] = a; w[3] = b; w[4] = e; w[5] = 0x55555555; ein(z, w, 5); w += 6; w[1] = 0x48141c30; w[2] = a + 0x10000; w[3] = b + 0x10000; w[4] = e + 0x10000; w[5] = 0x55555555; ein(z, w, 5); frei += 12; n_eisen++; } }
}

/* --- Lichtbahnen: Wo ein Loch in Dach oder Wand die Sonne einlaesst, steht Staub im Licht. Richtung wie sonne() in licht.c --- */
static struct { u16 c; u8 lang; } bahn[8]; static int bahn_n;
static void bahnen_suchen(void) {            /* reihum 200 Zellen je Bild */
    static int q, n; for (int i = 0; i < 200; i++) { if (++q >= NC) { q = 0; bahn_n = n; n = 0; } if (n >= 8) continue; int c = nach_pi[q]; if (!heil[c] || stoff[c] || nachbar[c] || !(zl[c] & 1)) continue;
        int x = KX(c), y = KY(c), z = KZ(c), l = 0; { int r = (x > 0 && stoff[c - 1]) + (x < NX - 1 && stoff[c + 1]), o = (y > 0 && stoff[PI(x, y - 1, z)]) + (y < NY - 1 && stoff[PI(x, y + 1, z)]), v = (z > 0 && stoff[PI(x, y, z - 1)]) + (z < NZ - 1 && stoff[PI(x, y, z + 1)]); if (r + o + v < 2) continue; for (o = y + 2; o < NY && !stoff[PI(x, o, z)]; o++) {} if (o >= NY) continue; }     /* ein Loch braucht einen Rand, und darueber muss noch etwas stehen, sonst ist es nur freier Himmel */
        for (; l < 9; l++) { x++; y--; z += l & 1; if (y < 0 || x >= NX || z >= NZ) break; int e = PI(x, y, z); if (stoff[e] || (l < 2 && !innen[e])) break; } if (!l) continue; bahn[n].c = (u16)c; bahn[n++].lang = (u8)l; }
}
static void bahnen_malen(void) {
    static int auf; if (!bahn_n) auf = 0; else if (auf < 32) auf++; n_strahl = 0; s32 st = klemme(30 + (s32)dunst / 4, 0, 72) * auf >> 5; for (int i = 0; i < bahn_n; i++) { s32 p[3]; mitte(bahn[i].c, p); int l = bahn[i].lang; if (stoff[bahn[i].c]) continue; u32 f = (u32)st | (u32)(st * 3 / 4) << 8 | (u32)(st / 2) << 16; u32 *o = fach(p[0] + 32 * l, p[1] + 32 * l, p[2] + 16 * l, 1);
        for (int s = 0; s < 2; s++) { static const s8 q[2][3] = {{24, 22, 0}, {-8, 6, 28}}; u32 e[4]; int ok = 1; for (int j = 0; j < 4; j++) { int v = j & 1 ? 1 : -1, w = j & 2 ? l * 64 + 40 : 0; if (punkt(p[0] + v * q[s][0] + w, p[1] + v * q[s][1] + w, p[2] + v * q[s][2] + w / 2, &e[j]) < 260) ok = 0; } if (!ok) continue;
            u32 *k = frei; k[1] = 0xe1000200 | M_ADD; k[2] = 0x3a000000 | f; k[3] = e[0]; k[4] = f; k[5] = e[1]; k[6] = 0; k[7] = e[2]; k[8] = 0; k[9] = e[3]; ein(o, k, 9); frei += 10; n_strahl++; } }
}

/* --- Flammen: der Kern kennt nur Feuer im Haus. Loest sich ein brennender Block, brennt er hier 8 s auf dem Stueck weiter --- */
enum { NBR = 14 }; static struct { u16 c; s16 rest; u8 alter; } br[NBR];
static void flamme(int i, const s32 *p, int g) {
    u32 a; int t = punkt(p[0], p[1] + 30, p[2], &a); if (t < 230) return; s32 w = g * 320 / t, h = w * 3 / 2, x = (s16)a, y = (s32)a >> 16; u32 b = (bild_nr / 3 + (u32)i) & 3; u32 *f = fach(p[0], p[1], p[2], 3);
    sprite(f, x - w / 2, y - h, w, h, 96 + b * 32, 72, 32, 48, PALA(PA_FLAMME), 0x808080, 1, VS_T); if (mess_gpu < 1000000) sprite(f, x - w / 2 + (i & 1 ? w / 5 : -w / 5), y - h * 2 / 3, w * 2 / 3, h * 2 / 3, 96 + ((b + 2) & 3) * 32, 72, 32, 48, PALA(PA_FLAMME), 0x606060, 1, VS_T);
    if ((bild_nr + (u32)i * 5) % 11 == 0) staub_neu(p[0] + zufall(24) - 12, p[1] - 44, p[2], 26, -100 - zufall(40), 12, 18, 3); if ((bild_nr + (u32)i * 7) % 9 == 0) funken_neu(p[0], p[1] - 10, p[2], 6, -30, 0, 26, 1);
}
void NI feuer_malen(void) {
    static const s32 null[3]; s32 m[3] = {0, 0, 0}; int n = 0;
    for (int i = 0; i < lv_feuer.n; i++) { int c = nach_pi[lv_feuer.b[i].zelle], frei_ = -1, da = 0; for (int j = 0; j < NBR; j++) { if (br[j].rest && br[j].c == c) { br[j].rest = 240; br[j].alter = (u8)lv_feuer.b[i].alter; da = 1; } else if (!br[j].rest) frei_ = j; } if (!da && frei_ >= 0) { br[frei_].c = (u16)c; br[frei_].rest = 240; br[frei_].alter = (u8)lv_feuer.b[i].alter; } }
    for (int j = 0; j < NBR; j++) { if (!br[j].rest) continue; int c = br[j].c; if (!stoff[c]) { br[j].rest = 0; continue; } br[j].rest--; int al = br[j].alter, g = al < 30 ? 50 + al * 2 : 110; if (br[j].rest < 120) g = g * (br[j].rest + 20) / 140; s32 p[3]; zelle_welt(c, null, p); if (p[1] > -40) p[1] = -40; flamme(j, p, g); for (int q = 0; q < 3; q++) m[q] += p[q]; n++; }
    if (n) { int fl_ = 190 + (int)(bild_nr * 37 % 23) + n * 10; schein(m[0] / n, m[1] / n - 30, m[2] / n, fl_ > 330 ? 330 : fl_, 0x183868 + (bild_nr & 1) * 0x020408, 5); }
}

/* --- Nach dem Aufprall: Aus den Bruchkanten rieselt es noch ein paar Sekunden --- */
static void nachrieseln(void) {
    if (!ausklang) return; ausklang--; if (zufall(150) > ausklang + 20) return; int nr = 1 + zufall(MAXFL - 1); for (int v = 0; v < 24; v++) { nr = nr % (MAXFL - 1) + 1; const Fl *f = &fl[nr]; if (ART(f) != W_ZBRUCH && ART(f) != W_BBRUCH && ART(f) != W_HBRUCH && ART(f) != W_KALKBRUCH) continue; int c = PI(f->x, f->y, f->z); if (fl_nr[c][f->d] != nr || KY(c) < 1) continue;
        static const s8 no[6][3] = {{-36, 0, 0}, {36, 0, 0}, {0, 0, -36}, {0, 0, 36}, {0, 34, 0}, {0, -34, 0}}; s32 o[3] = {no[f->d][0], no[f->d][1], no[f->d][2]}, p[3]; zelle_welt(c, o, p); if (p[1] > -50) continue; splitter_neu(p[0], p[1], p[2], 0, 40, 0, ART(f) == W_BBRUCH ? 0x9098a0 : ART(f) == W_HBRUCH ? 0x5890c0 : 0x4868b0, 2); staub_neu(p[0], p[1], p[2], 0, 40, 0, 10, ART(f) == W_BBRUCH);
        if (ausklang % 23 == 0) { u32 a; klang(TON_RIESELN, 40 + ausklang / 4, punkt(p[0], p[1], p[2], &a) < 170 ? 160 : (s16)a, zufall(5) - 2); } return; }
}
/* --- Dunst: Solange viel Staub in der Luft ist, liegt warmes Licht ueber dem unteren Bild --- */
static void dunst_malen(u32 *o) {
    u32 ziel = n_staub_px >> 9; if (ziel > 200) ziel = 200; if (dunst < ziel) dunst += 2; else if (dunst && bild_nr & 1) dunst--; if (dunst < 24 || mess_gpu > 900000) return; u32 k = dunst, f = (k * 150 >> 8) | (k * 110 >> 8) << 8 | (k * 84 >> 8) << 16, *p = frei;
    p[1] = 0xe1000200 | 3 << 5; p[2] = 0x3a000000; p[3] = XY(-8, 70); p[4] = 0; p[5] = XY(328, 70); p[6] = f; p[7] = XY(-8, 190); p[8] = f; p[9] = XY(328, 190); ein(o, p, 9); frei += 10;
    p = frei; p[1] = 0xe1000200 | 3 << 5; p[2] = 0x2a000000 | f; p[3] = XY(-8, 190); p[4] = XY(328, 190); p[5] = XY(-8, 248); p[6] = XY(328, 248); ein(o, p, 6); frei += 7;
}
void NI wucht_malen(u32 *vorn) {
    for (int i = 0; i < 6; i++) if (sn[i].rest) { schein(sn[i].x, sn[i].y, sn[i].z, sn[i].r, mal(sn[i].farbe, sn[i].rest * 255u / sn[i].dauer), 6); if (!eingefroren) sn[i].rest--; }
    funken_malen(); feuer_malen(); bahnen_malen(); dunst_malen(vorn);
}
void wucht_schritt(void) { if (mess_cpu < 900000 && n_koerper < 3) bahnen_suchen(); nachrieseln(); }
void wucht_leeren(void) { for (int i = 0; i < 6; i++) sn[i].rest = 0; for (int i = 0; i < NFU; i++) fu[i].rest = 0; for (int i = 0; i < NEI; i++) eisen[i] = 0; for (int i = 0; i < NBR; i++) br[i].rest = 0; bahn_n = 0; dunst = 0; ausklang = 0; }
