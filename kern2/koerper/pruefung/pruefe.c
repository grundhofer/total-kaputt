/* Nur Mac: rechnet jede Szene nach und misst mit Gleitkomma unabhaengig vom Kern.
   pruefe            feste Szenen, eine Zeile je Szene, Rueckgabe 1 bei Verstoss
   pruefe zufall N   N Zufallsszenen
   pruefe eine NR    eine Szene mit Verlauf */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "szenen.h"
#include "stoffe.h"
#define G (1428.0 / 65536)
typedef struct { double e_auf, tief, haus, zitter, kipp, innen; int ruhe, verlust, koerper, bloecke, zerfallen, ueberlebt, wachmax, max_n, lasten, aufprall, geteilt, umkehr; double e0, eende, gleit, innen_max; int zitter_n; const char *falsch; u32 dauerlast; } Mass;
static Mass m; static int still; static double merk[KOE_KOERPER][3];
void pr_last(const KoeLast *l) { m.lasten++; if (l->dauer == 255) m.dauerlast += l->gewicht; }
void pr_ereignis(const KoeEreignis *e) { if (e->art == KOE_E_AUFPRALL) m.aufprall++; if (e->art == KOE_E_GETEILT) m.geteilt++; if (e->art == KOE_E_SCHUTT && e->wert > KOE_KLEIN) m.zerfallen++; }
static double lage(const KoeKoerper *k, double x, double y, double z, double *w) { double l[3] = {x - k->cm[0] / 1024., y - k->cm[1] / 1024., z - k->cm[2] / 1024.}; for (int i = 0; i < 3; i++) w[i] = k->pos[i] / 65536. + (k->R[i][0] * l[0] + k->R[i][1] * l[1] + k->R[i][2] * l[2]) / 16384.; return w[1]; }
/* Bewegungs- und Lageenergie aus den Bloecken selbst, in Blockgewicht mal Block */
static double energie(void) {
  double e = 0; int zahl[KOE_KOERPER] = {0};
  for (int k = 0; k < KOE_KOERPER; k++) { const KoeKoerper *q = koe_koerper(k); if (q->zustand < KOE_WACHT) continue; double w[3], v[3]; for (int i = 0; i < 3; i++) w[i] = q->w[i] / 262144.;
    for (int y = q->lo[1]; y <= q->hi[1]; y++) for (int z = q->lo[2]; z <= q->hi[2]; z++) for (int x = q->lo[0]; x <= q->hi[0]; x++) { int c = KOE_IDX(x, y, z); if (koe_wem(c) != k + 2) continue; zahl[k]++; double p[3], r[3], ma = ST_STOFF[koe_stoff(c)].gewicht / 16.; lage(q, x + .5, y + .5, z + .5, p); for (int i = 0; i < 3; i++) r[i] = p[i] - q->pos[i] / 65536.;
      v[0] = q->v[0] / 65536. + w[1] * r[2] - w[2] * r[1]; v[1] = q->v[1] / 65536. + w[2] * r[0] - w[0] * r[2]; v[2] = q->v[2] / 65536. + w[0] * r[1] - w[1] * r[0];
      e += ma * ((v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) / (2 * G) + p[1]) + ma * (w[0] * w[0] + w[1] * w[1] + w[2] * w[2]) / (12 * G); } }
  for (int i = 0; i < KOE_BROCKEN; i++) { const KoeBrocken *b = koe_brocken(i); if (!b->art) continue; double v = 0; for (int j = 0; j < 3; j++) v += pow(b->v[j] / 16384., 2); e += ST_STOFF[b->stoff].gewicht / 16. * (v / (2 * G) + b->pos[1] / 65536.); }
  return e;
}
static int erhalten(void) { const KoeZaehler *z = koe_zaehler(); u32 n = 0; for (int i = 0; i < KOE_ZELLEN; i++) n += koe_wem(i) != 0; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand == KOE_WACHT || k->zustand == KOE_RUHT) { int q = 0; for (int c = 0; c < KOE_ZELLEN; c++) q += koe_wem(c) == i + 2; if (q != k->n) return 99999; } } return (int)(n + z->brocken + z->schutt + z->draussen + z->staub) - (int)pr_gesamt; }
/* Liegt der Schwerpunkt ueber der Flaeche aller Stellen, an denen das Stueck etwas beruehrt? Rueckgabe: Abstand nach aussen */
static double huelle(int ki, double tol, int *stellen) {
  const KoeKoerper *q = koe_koerper(ki); static double pt[20000][2]; int n = 0; double sx = q->pos[0] / 65536., sz = q->pos[2] / 65536.;
  for (int y = q->lo[1]; y <= q->hi[1]; y++) for (int z = q->lo[2]; z <= q->hi[2]; z++) for (int x = q->lo[0]; x <= q->hi[0]; x++) if (koe_wem(KOE_IDX(x, y, z)) == ki + 2) for (int e = 0; e < 54 && n < 20000; e++) { static const double E[2][3] = {{0, .5, 1}, {.0625, .5, .9375}}; const double *o_ = E[e / 27]; double w[3], d = tol; lage(q, x + o_[e % 3], y + o_[e / 3 % 3], z + o_[e / 9 % 3], w);      /* Ecken und die um 1/16 Block eingerueckten Punkte des Moduls */
    int beruehrt = 0; for (int s = 0; s < 6 && !beruehrt; s++) { double u[3] = {w[0], w[1], w[2]}; if (s == 0) u[1] -= d; else if (s == 1) u[0] -= d; else if (s == 2) u[0] += d; else if (s == 3) u[2] -= d; else if (s == 4) u[2] += d; else { if (y != q->lo[1] && 0) continue; }
      int cx = floor(u[0]), cy = floor(u[1]), cz = floor(u[2]); if (u[1] < koe_schutt(cx, cz) / 16. || u[1] < 0) beruehrt = 1; else if (cx >= 0 && cy >= 0 && cz >= 0 && cx < KOE_NX && cy < KOE_NY && cz < KOE_NZ && koe_wem(KOE_IDX(cx, cy, cz)) == 1) beruehrt = 1;
      else for (int b = 0; b < KOE_KOERPER && !beruehrt; b++) { const KoeKoerper *o = koe_koerper(b); if (b == ki || o->zustand < KOE_WACHT || o->zustand > KOE_RUHT) continue; double l[3], g[3] = {u[0] - o->pos[0] / 65536., u[1] - o->pos[1] / 65536., u[2] - o->pos[2] / 65536.}; for (int j = 0; j < 3; j++) l[j] = (o->R[0][j] * g[0] + o->R[1][j] * g[1] + o->R[2][j] * g[2]) / 16384. + o->cm[j] / 1024.; int a = floor(l[0]), c = floor(l[1]), f = floor(l[2]); if (a >= 0 && c >= 0 && f >= 0 && a < KOE_NX && c < KOE_NY && f < KOE_NZ && koe_wem(KOE_IDX(a, c, f)) == b + 2) beruehrt = 1; } }
    if (beruehrt) { pt[n][0] = w[0] - sx; pt[n][1] = w[2] - sz; n++; } }
  /* und umgekehrt: Ecken von stehenden Bloecken und anderen Stuecken, die in eine Flaeche dieses Stuecks druecken */
#define TRIFFT(px, py, pz) for (int s = 0; s < 7 && n < 20000; s++) { double u[3] = {px, py, pz}; if (s < 6) u[s >> 1] += s & 1 ? tol : -tol; double g[3] = {u[0] - q->pos[0] / 65536., u[1] - q->pos[1] / 65536., u[2] - q->pos[2] / 65536.}, l[3]; for (int j = 0; j < 3; j++) l[j] = (q->R[0][j] * g[0] + q->R[1][j] * g[1] + q->R[2][j] * g[2]) / 16384. + q->cm[j] / 1024.; \
    int a = floor(l[0]), c = floor(l[1]), f = floor(l[2]); if (a >= 0 && c >= 0 && f >= 0 && a < KOE_NX && c < KOE_NY && f < KOE_NZ && koe_wem(KOE_IDX(a, c, f)) == ki + 2) { pt[n][0] = px - sx; pt[n][1] = pz - sz; n++; break; } }
  for (int c = 0; c < KOE_ZELLEN; c++) { int w = koe_wem(c), y = c / KOE_LAGE, z = c / KOE_NX % KOE_NZ, x = c % KOE_NX; if (w == 1) { if (fabs(x - sx) < 14 && fabs(z - sz) < 14) for (int e = 0; e < 4; e++) TRIFFT(x + (e & 1), y + 1., z + (e >> 1)) }
    else if (w > 1 && w != ki + 2) { const KoeKoerper *o = koe_koerper(w - 2); if (o->zustand < KOE_WACHT || o->zustand > KOE_RUHT) continue; for (int e = 0; e < 27; e++) { double p[3]; lage(o, x + .5 * (e % 3), y + .5 * (e / 3 % 3), z + .5 * (e / 9), p); TRIFFT(p[0], p[1], p[2]) } } }
  *stellen = n; if (!n) return 99; double aus = 0; for (int a = 0; a < 720; a++) { double cx = cos(a * M_PI / 360), cz = sin(a * M_PI / 360), mx = -1e9; for (int i = 0; i < n; i++) { double t = pt[i][0] * cx + pt[i][1] * cz; if (t > mx) mx = t; } if (-mx > aus) aus = -mx; } return aus;
}
static void tiefen(void) {
  for (int k = 0; k < KOE_KOERPER; k++) { const KoeKoerper *q = koe_koerper(k); if (q->zustand != KOE_WACHT && q->zustand != KOE_RUHT) continue; double t = 0, h = 0;
    for (int y = q->lo[1]; y <= q->hi[1]; y++) for (int z = q->lo[2]; z <= q->hi[2]; z++) for (int x = q->lo[0]; x <= q->hi[0]; x++) if (koe_wem(KOE_IDX(x, y, z)) == k + 2) { double w[3]; for (int e = 0; e < 8; e++) { lage(q, x + (e & 1), y + (e >> 1 & 1), z + (e >> 2), w); if (-w[1] > t) t = -w[1]; }
      if (q->zustand == KOE_RUHT) { lage(q, x + .5, y + .5, z + .5, w); int cx = floor(w[0]), cy = floor(w[1]), cz = floor(w[2]); if (cx >= 0 && cy >= 0 && cz >= 0 && cx < KOE_NX && cy < KOE_NY && cz < KOE_NZ && koe_wem(KOE_IDX(cx, cy, cz)) == 1) h++;
        for (int b = 0; b < KOE_KOERPER; b++) { const KoeKoerper *o = koe_koerper(b); if (b == k || o->zustand != KOE_RUHT) continue; double l[3], g[3] = {w[0] - o->pos[0] / 65536., w[1] - o->pos[1] / 65536., w[2] - o->pos[2] / 65536.}; for (int j = 0; j < 3; j++) l[j] = (o->R[0][j] * g[0] + o->R[1][j] * g[1] + o->R[2][j] * g[2]) / 16384. + o->cm[j] / 1024.; int a = floor(l[0]), c = floor(l[1]), f = floor(l[2]); if (a >= 0 && c >= 0 && f >= 0 && a < KOE_NX && c < KOE_NY && f < KOE_NZ && koe_wem(KOE_IDX(a, c, f)) == b + 2) { h++; break; } } } }
    if (t > m.tief) { if ((t > m.tief + .1 || t > .25) && getenv("KOE_TIEF")) { printf("   tick %u koerper %d n %d tief %.2f zust %d alter %d v %.3f w %.3f np %d nfest %d gest %d y %.2f\n", pr_tick, k, q->n, t, q->zustand, q->alter, q->v[1] / 65536., (abs(q->w[0]) + abs(q->w[1]) + abs(q->w[2])) / 262144., q->np, q->nfest, q->gestuetzt, q->pos[1] / 65536.); } m.tief = t; } if (h > m.innen) m.innen = h; }
}
/* Was ein Laie falsch nennen wuerde: langes Zittern auf der Stelle, Gleiten ohne langsamer zu werden */
static void laie(int neu) {
  static double vh[KOE_KOERPER][8]; static int lang[KOE_KOERPER], auf[KOE_KOERPER]; static u16 al[KOE_KOERPER]; if (neu) { memset(vh, 0, sizeof vh); memset(lang, 0, sizeof lang); memset(auf, 0, sizeof auf); return; }
  for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); double h = hypot(k->v[0], k->v[2]) / 65536., d = (abs(k->w[0]) + abs(k->w[1]) + abs(k->w[2])) / 262144. * k->radius / 256., s = h + fabs(k->v[1]) / 65536. + d; double *v = &vh[i][pr_tick & 7];
    if (k->zustand != KOE_WACHT || k->alter < al[i]) lang[i] = auf[i] = 0; al[i] = k->alter; if (k->zustand != KOE_WACHT) continue;
    if (s < .02 && s > 0) { if (++lang[i] > m.zitter_n) m.zitter_n = lang[i]; } else lang[i] = 0;
    auf[i] = k->gestuetzt ? auf[i] + 1 : 0; if (auf[i] > 8 && h > .01 && d < h / 2 && h > *v - 8 * G * .625 * .35) m.gleit += h; *v = h; }
}
/* Stecken Bloecke bewegter oder ruhender Stuecke ineinander? Mitten zaehlen. */
static double ineinander(void) {
  double h = 0; for (int k = 0; k < KOE_KOERPER; k++) { const KoeKoerper *q = koe_koerper(k); if (q->zustand != KOE_WACHT && q->zustand != KOE_RUHT) continue;
    for (int y = q->lo[1]; y <= q->hi[1]; y++) for (int z = q->lo[2]; z <= q->hi[2]; z++) for (int x = q->lo[0]; x <= q->hi[0]; x++) if (koe_wem(KOE_IDX(x, y, z)) == k + 2) { double w[3]; lage(q, x + .5, y + .5, z + .5, w);
      for (int b = 0; b < KOE_KOERPER; b++) { const KoeKoerper *o = koe_koerper(b); if (b == k || (o->zustand != KOE_WACHT && o->zustand != KOE_RUHT)) continue; double l[3], g[3] = {w[0] - o->pos[0] / 65536., w[1] - o->pos[1] / 65536., w[2] - o->pos[2] / 65536.}; for (int j = 0; j < 3; j++) l[j] = (o->R[0][j] * g[0] + o->R[1][j] * g[1] + o->R[2][j] * g[2]) / 16384. + o->cm[j] / 1024.; int a = floor(l[0]), c = floor(l[1]), f = floor(l[2]); if (a >= 0 && c >= 0 && f >= 0 && a < KOE_NX && c < KOE_NY && f < KOE_NZ && koe_wem(KOE_IDX(a, c, f)) == b + 2) { h++; break; } } } }
  return h;
}
/* Was in den eigenen Szenen herauskommen muss */
static void erwartung(u32 nr) {
  double oben = 0, masse = 0; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand == KOE_WACHT || k->zustand == KOE_RUHT) { masse += k->masse; if (k->pos[1] / 65536. > oben) oben = k->pos[1] / 65536.; } }
  if (nr == 15 || nr == 16) { double w = 12.5; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (nr == 15 && k->zustand > KOE_BAUT && k->stoff == ST_BETON && k->pos[0] / 65536. > w) w = k->pos[0] / 65536.; } for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (pr_tick < 40 && k->zustand == KOE_WACHT && k->stoff == ST_ZIEGEL && k->pos[0] / 65536. > w + .3) m.falsch = "durchgeschossen"; } }
  if (nr == 10 && pr_tick == 400 && oben < 4.1)      /* je Lage hoechstens 0,1 Block eingesunken */
    m.falsch = "Stapel ineinander gefallen";
  if (nr == 11 && pr_tick == 499) { int u = 0, o = 0; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand == KOE_RUHT) { u += k->pos[1] < 3 * 65536; o += k->pos[1] > 5 * 65536; } } if (!u || !o) m.falsch = "nicht unten im Loch und oben darauf"; }
  if (nr == 18 && pr_tick == 299 && fabs(m.dauerlast - masse) > .3 * masse) m.falsch = "Gewicht kommt nicht dauerhaft im Haus an";
  if (nr == 12 && m.gleit > .3) m.falsch = "rutscht ohne Grund";
}
static int lauf(u32 nr, int laut) {
  double e[12]; int fertig[KOE_KOERPER] = {0}, spaet = 0; memset(&m, 0, sizeof m); still = 0; memset(merk, 0, sizeof merk); pr_start(nr); for (int i = 0; i < 12; i++) e[i] = 1e18; m.e0 = energie(); double hoch = 0;
  static double wv[KOE_KOERPER][3]; memset(wv, 0, sizeof wv); laie(1);
  while (pr_schritt()) {
    int wach = 0, bew = 0, g = erhalten(); if (g && !m.verlust) m.verlust = g; double en = energie(), mx = 1e18; if (en > m.e0) m.e0 = en; int start = 0; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand == KOE_WACHT && k->alter <= 1 && k->eltern == 255) start = 1; }
    if (start) for (int i = 0; i < 12; i++) e[i] = 1e18;
    { double lo = -1e18; for (int i = 0; i < 12; i++) if (e[i] > lo) lo = e[i]; mx = lo; } if (en - mx > m.e_auf) m.e_auf = en - mx; if (en - e[(pr_tick + 11) % 12] > hoch) hoch = en - e[(pr_tick + 11) % 12]; e[pr_tick % 12] = en; m.eende = en;
    for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->n > m.max_n) m.max_n = k->n; wach += k->zustand == KOE_WACHT; bew += k->zustand == KOE_WACHT || k->zustand == KOE_ZERFAELLT || k->zustand == KOE_BAUT;
      if (k->zustand == KOE_RUHT && !fertig[i]) { int st; double a = huelle(i, .13, &st); fertig[i] = 1; if (a > m.kipp) m.kipp = a; if (laut) printf("  tick %u: %d ruht, n %d, Schwerpunkt %.2f ausserhalb (%d Stellen), lager %d\n", pr_tick, i, k->n, a, st, k->lager); } if (k->zustand != KOE_RUHT) fertig[i] = 0;
      if (k->zustand == KOE_WACHT && k->ruhe > 1) for (int j = 0; j < 3; j++) { double w = k->w[j] / 262144. * k->radius / 256.; if (w * wv[i][j] < 0 && fabs(w) + fabs(wv[i][j]) > .004) m.umkehr++; wv[i][j] = w; } }
    const KoeZaehler *z = koe_zaehler(); int fl = 0; for (int i = 0; i < KOE_BROCKEN; i++) fl += koe_brocken(i)->art == 1; (void)z; if (wach > m.wachmax) m.wachmax = wach; if (bew || fl) spaet = pr_tick; tiefen(); laie(0); { double q = ineinander(); if (q > m.innen_max) m.innen_max = q; } erwartung(nr);
    if (laut && pr_tick % 10 == 0) { printf("%4u E %9.1f wach %2d brocken %3u schutt %3u", pr_tick, en, wach, z->brocken, z->schutt); for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand == KOE_WACHT) printf(" [%d n%d y%.1f v%.3f w%.3f s%d]", i, k->n, k->pos[1] / 65536., k->v[1] / 65536., (abs(k->w[0]) + abs(k->w[1]) + abs(k->w[2])) / 262144., k->gestuetzt); } puts(""); }
  }
  for (int i = 0; i < KOE_KOERPER; i++) if (koe_koerper(i)->zustand == KOE_RUHT) { int st; double a = huelle(i, .13, &st); if (a > m.kipp) m.kipp = a; if (laut && a > .1) printf("  Ende: %d liegt, Schwerpunkt %.2f ausserhalb (%d Stellen)\n", i, a, st); }      /* auch am Schluss muss alles gestuetzt sein */
  for (int i = 0; i < KOE_BROCKEN; i++) { const KoeBrocken *b = koe_brocken((u16)i); int x = b->pos[0] >> 16, y = b->pos[1] >> 16, z = b->pos[2] >> 16; if (b->art == 2 && (u32)x < KOE_NX && (u32)y < KOE_NY && (u32)z < KOE_NZ && koe_wem((u16)KOE_IDX(x, y, z)) == 1 && !m.falsch) m.falsch = "loser Block klebt in der Wand"; }
  m.ruhe = spaet; if (nr < PR_ANZAHL && spaet + 1 >= (int)pr_tick && !m.falsch) m.falsch = "kommt nicht zur Ruhe"; const KoeZaehler *z = koe_zaehler(); for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand) { m.koerper++; m.bloecke += k->n; } } m.haus = hoch; (void)z;
  return m.verlust || m.tief > (nr == 19 || nr == 20 ? .8 : .3) || m.kipp > .2 || m.falsch;      /* 19 und 20: die aufschlagende Vorderkante darf 0,75 Block einsinken, sie wird dabei zermahlen (KOE_TIEF) */
}
static int vgl(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
int main(int n, char **v) {
  if (n > 2 && !strcmp(v[1], "eine")) { u32 q = 0; while (q < PR_ANZAHL && strcmp(PR_NAME[q], v[2])) q++; if (q == PR_ANZAHL) q = atoi(v[2]); int r = lauf(q, 1); if (m.falsch) printf("FALSCH: %s\n", m.falsch); printf("E+ %.3f (je Tick %.3f) tief %.3f kipp %.3f innen %.0f ruhe %d verlust %d zerfallen %d umkehr %d\n", m.e_auf, m.haus, m.tief, m.kipp, m.innen, m.ruhe, m.verlust, m.zerfallen, m.umkehr); return r; }
  if (n > 2 && !strcmp(v[1], "hash")) { int N = atoi(v[2]), ab_ = n > 3 ? atoi(v[3]) : 0; for (int i = 0; i < N; i++) { u32 q = i < (int)PR_ANZAHL ? i : 1000 + ab_ + i - PR_ANZAHL; pr_start(q); while (pr_schritt()) ; printf("%u %08x\n", q, pr_hash()); } return 0; }
  if (n > 2 && !strcmp(v[1], "zufall")) { int N = atoi(v[2]), ab_ = n > 3 ? atoi(v[3]) : 0, schlecht = 0, zerf = 0, spaet = 0, letzte = 0; static double t[20][100000]; double sum = 0; if (N > 100000) N = 100000;
    for (int i = 0; i < N; i++) { int r = lauf(1000 + ab_ + i, 0); double e = m.e0 > 1 ? m.e_auf / m.e0 : 0; t[0][i] = m.tief; t[1][i] = m.kipp; t[2][i] = m.ruhe; t[3][i] = e; t[4][i] = m.innen; t[5][i] = m.umkehr; t[6][i] = m.innen_max; t[7][i] = m.zitter_n; t[8][i] = m.gleit; sum += m.ruhe; zerf += m.zerfallen > 0; if (e > .02) printf("  %d: Energie +%.3f\n", 1000 + ab_ + i, e); if (m.ruhe >= 1199) { spaet++; letzte = 1000 + ab_ + i; } if (r) { if (schlecht++ < 40) printf("  %d: tief %.3f kipp %.3f verlust %d %s\n", 1000 + ab_ + i, m.tief, m.kipp, m.verlust, m.falsch ? m.falsch : ""); } }
    for (int i = 0; i < 9; i++) qsort(t[i], N, sizeof(double), vgl); static const char *W[] = {"tief unter Boden (Block)", "Schwerpunkt ausserhalb", "Tick der letzten Bewegung", "Energieanstieg / Anfang", "Bloecke ineinander in Ruhe", "Umkehren vor der Ruhe", "Bloecke ineinander, bewegt", "Ticks Zittern am Stueck", "Gleiten ohne Bremsen (Block)"};
    for (int i = 0; i < 9; i++) printf("%-28s Mitte %.4f  95 %% %.4f  99,9 %% %.4f  hoechstens %.4f\n", W[i], t[i][N / 2], t[i][N * 95 / 100], t[i][(int)(N * .999)], t[i][N - 1]);
    printf("Szenen %d, Verstoesse %d, nicht fertig %d (%d), mit Notzerfall %d, im Mittel Ruhe nach %.0f Ticks\n", N, schlecht, spaet, letzte, zerf, sum / N); return schlecht || spaet; }
  int f = 0; printf("%-12s %5s %5s %6s %7s %7s %6s %6s %5s %5s %5s %5s %5s %5s %6s %6s %s\n", "Szene", "Block", "groB", "Ruhe", "E+12", "E+1", "tief", "kipp", "innen", "umk", "wach", "teil", "notz", "in-b", "zitter", "gleit", "Verlust");
  for (u32 i = 0; i < PR_ANZAHL; i++) { int r = lauf(i, 0); f |= r; printf("%-12s %5u %5d %6d %7.3f %7.3f %6.3f %6.3f %5.0f %5d %5d %5d %5d %5.0f %6d %6.2f %d%s%s\n", PR_NAME[i], pr_gesamt, m.max_n, m.ruhe, m.e_auf, m.haus, m.tief, m.kipp, m.innen, m.umkehr, m.wachmax, m.geteilt, m.zerfallen, m.innen_max, m.zitter_n, m.gleit, m.verlust, r ? "  <-- VERSTOSS " : "", m.falsch ? m.falsch : ""); }
  return f;
}
