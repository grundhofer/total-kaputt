/* Nur Mac: spielt SNES-Level mit den C-Quellen des ROMs (Statikkern, grosses Stueck, Zellen, Regeln). Nur Bild, Ton und Pad fehlen; was dort
   Assembler ist und das Ergebnis aendert (fallen, ereignisse), steht unten in C nach. Ein Spieltakt = 2 Bilder = 1/30 s.
   spieler_snes ORDNER   ORDNER: haeuser.bin, blick.bin, vektoren.bin. Zeilen von stdin wie bei level/spieler.c, Weg nur als Zahlen:
   level =art,x,y,z,richtung,wert;... budget(Faktor in %) streuung saat - - - ende */
#include "welt.h"
#include <stdio.h>
#include <stdlib.h>
uint8_t R40[0x20000], IRAM[0x1000], DP[0x200], *R41, HAEUSER[SATZ_GR * 64], BLICK_[0x1000], VEKT[0x10000], LEERTAB[0x40000];
extern uint16_t ev_n, land_n; extern int8_t au_x[], au_d[]; extern uint16_t au_n;
/* ---- Assembler aus werkzeug/code.py, nur was zaehlt */
void strahlen(void) {} void alles_neu(void) {} void stempeln(void) {} void loeschen(void) {} void nachschlagen(uint16_t n) { D_QT = D_QH = 0; } void warteschlange(uint16_t p) {} void bild_neu(void) {}
void kopie40(uint16_t z, uint16_t q, uint16_t n) {}
void ereignisse(void) { uint16_t i; for (i = 0; i < ev_n; i += 4) WELT[EV[i >> 1]] = (uint8_t)EV[(i >> 1) + 1]; ev_n = 0; }
static uint16_t vm; static void landung(uint16_t c) { if (land_n >= 512) return; LAND[land_n >> 1] = c; LAND[(land_n >> 1) + 1] = vm; land_n += 4; }
static int spalte(uint16_t s) { uint8_t t[10], o = 0; int h; for (h = 0; h < 10; h++) t[h] = WELT[h * 256 + s]; if (t[0] & 128) landung(s);
  for (h = 1; h < 10; h++) if (t[h] & 128) { if (!t[h - 1]) { t[h - 1] = t[h]; t[h] = 0; } else if (!(t[h - 1] & 128)) landung((uint16_t)(h * 256 + s)); }
  for (h = 0; h < 10; h++) { WELT[h * 256 + s] = t[h]; o |= t[h]; } return o & 128; }
void fallen(void) { uint16_t i, n = 0, v; land_n = 0; for (i = 0; i < fl_n; i += 2) { uint16_t s = FL[i >> 1]; int da = 1; if (FW[s]) FW[s]--; else { FV[s] += D_GRAV; if (FV[s] > 250) FV[s] = 250; v = D_ZL ? FV[s] >> 1 : FV[s]; FF[s] += v; if (FF[s] >= 256) { FF[s] &= 255; vm = FV[s]; da = spalte(s); } } if (da) { FL[n >> 1] = s; n += 2; } } fl_n = n; }
/* ---- Klang: weg */
void klang_neu(void) {} void klang(uint16_t a, uint16_t b, uint16_t c, int16_t d) {} void klang_ereignis(uint16_t a, uint16_t b, uint16_t c) {} void klang_sprengung(uint16_t c) {} void klang_aufprall(uint16_t a, uint16_t b, uint16_t c) {} void klang_takt(void) {}
static uint16_t knall_t; uint16_t knall_da(void) { return knall_t && takt - knall_t < 40; }
uint16_t takt, level; const Ort ORT[64];

static struct { int t, faktor, letzt, erst, gross, gross_t, bewegt, ziel_t, nb_t, kosten, stuecke; uint32_t zuf; struct { uint16_t c, st, an; } lad[16]; int nl, zt; char wohin[400]; uint8_t anfang[2560]; } P;
static uint32_t zufall(uint32_t n) { P.zuf = P.zuf * 1664525u + 1013904223u; return (P.zuf >> 16) % n; }
static void schritt(void) {
  int i, k = k_an || k_bau || fl_n || BRIEF.stand; uint16_t vorher = k_bau; P.t++; takt++;
  if (P.zt >= 0) for (i = 0; i < P.nl; i++) { if (!P.lad[i].an) continue; if (P.t == P.zt + 47 * P.lad[i].st) { P.lad[i].an = 0; P.letzt = P.t; sprengen(P.lad[i].c); } else if (!im_haus(P.lad[i].c)) P.lad[i].an = 0; }
  bedienen(); feuer_takt();
  b_takt((uint16_t)((k_an || fl_n ? 320 : 650) * P.faktor / 100)); kern_lesen();
  if (k_bau && !vorher) { extern uint16_t achse, rueck, gerade, teile; P.stuecke++; if (P.erst < 0) P.erst = P.t; if (teile > P.gross) { P.gross = teile; P.gross_t = P.t; } if (strlen(P.wohin) < 360) sprintf(P.wohin + strlen(P.wohin), "%d:%d%s ", P.t, teile, gerade ? "gerade" : achse ? rueck ? "z+" : "z-" : rueck ? "x-" : "x+"); }
  if (fl_n && P.erst < 0 && BRIEF.fiel) P.erst = P.t;
  X_STEHT = BRIEF.steht; X_BODEN = BRIEF.boden; X_RUHT = BRIEF.ruht && !fl_n && !k_an && !k_bau;
  stueck_schritt();
  if (fl_n) { if (k_an && takt & 1) landungen(); else { fallen(); if (!k_an) landungen(); spalten_neu(); } stoesse_abgeben(); } else stoesse_abgeben();
  ereignisse(); stueck_bau(); ereignisse(); regeln_takt();
  if (k_an || k_bau || fl_n) P.bewegt = P.t; if (P.ziel_t < 0 && X_GEFALLEN >= X_ZIEL) P.ziel_t = P.t; if (P.nb_t < 0 && nb_weg) P.nb_t = P.t; (void)k;
}
static int arbeitet(void) { int i; if (!X_RUHT || br_n || BRIEF.stand || BRIEF.ae_n) return 1; if (P.zt >= 0) for (i = 0; i < P.nl; i++) if (P.lad[i].an) return 1; return 0; }
typedef struct { int art, x, y, z, r, w; } Schritt;
static Schritt weg[400]; static int weg_n;
static uint16_t zelle(const Schritt *s) { return (uint16_t)(s->y << 8 | (10 - s->z) << 4 | (s->x + 1)); }
static void eingriff(int art, uint16_t c, int r) { X_PRUEF_R = (uint16_t)r; X_PRUEF = (uint16_t)(0x8000 | art << 12 | c); P.letzt = P.t; X_ERGEBNIS = 0; }
/* zu zweit: beide Seiten nehmen irgendeine erlaubte Handlung an einem Block, den man sehen kann. erst: >= 0 legt die erste Handlung fest (Art << 12 | Zelle) */
static int offen(uint16_t c) { static const int16_t um[5] = {1, -1, 16, -16, 256}; int i; for (i = 0; i < 5; i++) if (c + um[i] >= 2560 || !WELT[c + um[i]]) return 1; return 0; }
static void zu_zweit(int erst, int ende) {
  int zuege = 0, seit = 0, lang[64] = {0}, i; SP.zz.phase = ZZ_WAHL;
  while (P.t < ende && !X_ERGEBNIS) {
    schritt(); if (SP.zz.phase != ZZ_WAHL || !X_RUHT || SP.zz.takt < 3) continue; if (zuege && zuege <= 64) lang[zuege - 1] = P.t - seit;
    { static uint16_t w[6000], c; int n = 0, a, h; const zz8 *v = SP.zz.vorrat[SP.zz.dran];
      if (!zuege && erst >= 0) w[n++] = (uint16_t)erst;
      else for (c = 0; c < 2560; c++) if (im_haus(c) && offen(c)) for (a = 0; a < 3; a++) { h = c >> 8; if (a && !v[a]) continue; if (zz_darf(&SP.zz, (zz8)a, (zz8)h)) w[n++] = (uint16_t)(a << 12 | c); }
      if (!n) break; c = w[zufall((uint32_t)n)]; a = c >> 12; c &= 0xfff; zuege++; seit = P.t;
      zweit_zug((uint16_t)a, c); if (!a) hammerschlag(c, 3, 60); else if (a == 1) k_treffer(c, 3, 180); else sprengen(c); } }
  printf("{\"sieger\":%d,\"zuege\":%d,\"gef\":%d,\"nb\":%d,\"t\":%d,\"ergebnis\":%d,\"lang\":[", X_SIEGER, zuege, X_GEFALLEN, nb_weg, P.t, X_ERGEBNIS); for (i = 0; i < zuege && i < 64; i++) printf("%s%d", i ? "," : "", lang[i]); puts("]}"); fflush(stdout);
}
/* Bloecke im Bild ohne etwas darunter, die der Kern nicht (mehr) kennt */
static void geister(void) { int geist = 0, h, i; uint16_t c; static int kz[2560]; memset(kz, 0, sizeof kz); for (i = 0; i < 800; i++) if (st_zelle((u16)i)) kz[vor((uint16_t)((i / 100) << 8 | (10 - i / 10 % 10) << 4 | (i % 10 + 1)))] = 1; printf("\"geist\":["); for (c = 256; c < 2560; c++) { h = WELT[c] & 31; if (WELT[c] && !WELT[c - 256] && WELT[c] != 255 && !IST_SCHUTT(h) && !(h >= 19 && h <= 24) && !(c < 2048 && kz[c])) printf("%s[%d,%d,%d,%d]", geist++ ? "," : "", (zur(c) & 15) - 1, c >> 8, 10 - (zur(c) >> 4 & 15), WELT[c]); } printf("],"); }
static void warte(int n, int streu) { n += streu > 0 ? (int)zufall((uint32_t)streu + 1) : -streu; while (n-- > 0) schritt(); }
int main(int argc, char **argv) {
  static char z[20000], w[18000]; const char *n[3] = {"haeuser.bin", "blick.bin", "vektoren.bin"}; uint8_t *q[3] = {HAEUSER, BLICK_, VEKT}; int i, j, g[3] = {sizeof HAEUSER, sizeof BLICK_, sizeof VEKT};
  for (i = 0; i < 3; i++) { char p[1200]; FILE *f; snprintf(p, sizeof p, "%s/%s", argv[1], n[i]); f = fopen(p, "rb"); if (!f) { perror(p); return 2; } if (!fread(q[i], 1, (size_t)g[i], f)) return 2; fclose(f); }
  while (fgets(z, sizeof z, stdin)) {
    int lv, bud, streu, saat, ende, heil = 0, a[6], k; char b1[8]; int l1, l2; char *p; uint16_t c; if (sscanf(z, "%d %17999s %d %d %d %7s %d %d %d", &lv, w, &bud, &streu, &saat, b1, &l1, &l2, &ende) != 9) { puts("{\"fehler\":1}"); fflush(stdout); continue; }
    for (weg_n = 0, p = w + 1; sscanf(p, "%d,%d,%d,%d,%d,%d;%n", a, a + 1, a + 2, a + 3, a + 4, a + 5, &k) == 6; p += k) { memcpy(&weg[weg_n++], a, sizeof a); }
    memset(&P, 0, sizeof P); P.faktor = bud; P.zuf = (uint32_t)saat * 7919u + 13; P.erst = P.zt = P.ziel_t = P.nb_t = -1; memset(R40, 0, sizeof R40); memset(IRAM, 0, sizeof IRAM); memset(DP, 0, sizeof DP); R41 = kern_speicher();
    level = (uint16_t)(lv - 1); takt = (uint16_t)saat; welt_laden(level); k_an = k_bau = 0; D_TIEF = 255; D_GRAV = 12; blick_setzen(0); BRIEF.haus = level; b_laden(); X_STEHT = X_VOLL = BRIEF.steht; X_MODUS = b1[0] == 'z' ? MO_ZWEIT : b1[0] == 'd' ? MO_SCHADEN : 0; X_BEGINNT = l2; regeln_neu(); werkzeug_neu(); X_WERKZEUG = 9; memcpy(P.anfang, WELT, 2560);
    for (i = 0; i < 60; i++) schritt(); { StStueck s; (void)s; for (i = 0; i < 800; i++) { int v = st_last((u16)i); if (st_zelle((u16)i) && v > heil) heil = v; } }
    if (modus == MO_ZWEIT) { zu_zweit(l1, ende); continue; }
    k = BRIEF.masse == BRIEF.masse_voll && !nb_weg && X_RUHT; for (i = 0; i < 3; i++) vorrat[i] = 0; gegeben[0] = gegeben[1] = gegeben[2] = 0;
    for (i = 0; i < weg_n && P.t < ende; i++) { Schritt *s = &weg[i]; c = zelle(s); if (b1[0] == 'n' && P.ziel_t >= 0) break;
      vorrat[0] = 9;                                    /* solange noch etwas kommt, wertet das Spiel nicht "steht noch" */
      if (s->art == 0) { warte(15, streu); for (j = s->w; j > 0; j -= 2) { eingriff(j > 1 ? 1 : 4, c, s->r); P.kosten += j > 1 ? 2 : 1; warte(12, 0); } }
      else if (s->art == 1) { warte(45, streu); eingriff(2, c, s->r); P.kosten += 4; warte(12, 0); }
      else if (s->art > 4) { warte(20, streu); vorrat[3] = vorrat[4] = 9; eingriff(7, c, s->art == 6 ? 4 : s->r); P.kosten += 3; warte(12, 0); vorrat[3] = vorrat[4] = 0; }
      else if (modus == MO_SCHADEN && s->art == 2) { warte(5, streu); eingriff(5, c, s->w - 1); warte(1, 0); }
      else if (modus == MO_SCHADEN && s->art == 3) { warte(9, streu); eingriff(6, 0, 0); while (P.t < ende && !X_ERGEBNIS) schritt(); break; }
      else if (s->art == 2) { warte(20, streu); if (P.nl < 16) { P.lad[P.nl].c = c; P.lad[P.nl].st = (uint16_t)(s->w - 1); P.lad[P.nl++].an = 1; } P.kosten += 6; }
      else { int ruhe = 0; if (s->art == 3) { warte(9, streu); P.zt = P.t + 1; } X_EINGRIFFE = X_EINGRIFFE + 1; while (ruhe < 30 && P.t < ende) { schritt(); ruhe = arbeitet() ? 0 : ruhe + 1; } if (s->art == 3) { P.zt = -1; P.nl = 0; } } }
    if (modus == MO_SCHADEN) { while (P.t < ende && !X_ERGEBNIS) schritt(); putchar('{'); geister(); printf("\"geld\":%d,\"t\":%d,\"ergebnis\":%d,\"da\":[", SP.geld, P.t, X_ERGEBNIS); for (i = 0; i < SP.dinge; i++) printf("%s[%d,%d,%d,%d]", i ? "," : "", SP.da[i], SP.fort[i], SP.geld_je[i], SP.ganz[i]);
      printf("],\"stuecke\":%d,\"gross\":%d,\"wohin\":\"%s\"}\n", P.stuecke, P.gross, P.wohin); fflush(stdout); continue; }
    vorrat[0] = 0; X_ERGEBNIS = 0; { int ruhe = 0, m = 0; while (P.t < ende && ruhe < 120 && m < 600) { schritt(); ruhe = arbeitet() ? 0 : ruhe + 1; m = k_an || k_bau || fl_n || BRIEF.stand || br_n ? 0 : m + 1; } }
    { int sch = 0; printf("{\"schutt\":["); for (c = 0; c < 256; c++) { int h = 0; for (i = 0; i < 10; i++) { uint8_t v = WELT[c + 256 * i]; h += v && v != 255 && IST_SCHUTT(v & 31); } if (h && (c & 15) && c > 15) { printf("%s[%d,%d,%d]", sch++ ? "," : "", (c & 15) - 1, 10 - (c >> 4), h * 16); } }
      for (i = 0; i < au_n; i++) printf("%s[%d,%d,16]", sch++ ? "," : "", au_x[i] - 1, 10 - au_d[i]); printf("],"); i = 0; { int v, m = 0; for (i = 0; i < 800; i++) if (st_zelle((u16)i) && (v = st_last((u16)i)) > m) m = v; printf("\"spitze\":%d,", m * 100 / 128); } }
    geister();
    printf("\"band\":%d,\"aussen\":%d,", band_ab, sch_draussen * 100 / (sch_menge ? sch_menge : 1));
    printf("\"gef\":%d,\"kern\":%d,\"nb\":%d,\"treff\":0,\"kosten\":%d,\"letzt\":%d,\"bewegt\":%d,\"ziel_t\":%d,\"nb_t\":%d,\"erst\":%d,\"gross\":%d,\"gross_t\":%d,\"stuecke\":%d,\"ende\":%d,\"ruht\":%d,\"heil\":%d,\"blieb\":%d,\"ergebnis\":%d,\"wohin\":\"%s\"}\n",
      X_GEFALLEN, 100 - BRIEF.masse * 100 / BRIEF.masse_voll, nb_weg, P.kosten, P.letzt, P.bewegt, P.ziel_t, P.nb_t, P.erst, P.gross, P.gross_t, P.stuecke, P.t, P.t < ende, heil * 100 / 128, k, X_ERGEBNIS, P.wohin); fflush(stdout);
  }
  return 0;
}
