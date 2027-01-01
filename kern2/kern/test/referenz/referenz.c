/* Pruefmass, KEIN Spielkern: 6 Freiheitsgrade je Block, Gleitkomma, bei jeder Aenderung voll geloest (CG).
   Zeigt, dass die Pruefungen mit reiner Statik erfuellbar sind. Bricht absichtlich die Regeln (double, Laufzeit).
   Fuge: 2 heil, 1 gerissen (nur noch Kontakt: Druck, Reibung, Moment bis N/2), 0 weg. */
#include "stoffe.h"
#define N ST_ZELLEN
#define NL ST_LAGE
#define EV 256
#define ABS(a) __builtin_fabs(a)
#define WURZEL(a) __builtin_sqrt(a)
typedef struct { u16 a, b; u8 d; double e, g, i; } Stab;
static struct {
  u8 stoff[N], fz[4][N], neu[N], rissv[N], st[N];       /* fz: +x,+z,+y,Boden */
  float schaden[4][N], mass[4][N], anz[N];
  double u[N * 6];
  u16 al_z[ST_AUFLASTEN], al_g[ST_AUFLASTEN]; u8 al_t[ST_AUFLASTEN];
  float hieb[N];                                        /* aufgesammelter Treffer-Schaden */
  StEreignis ev[EV]; u16 ev_a, ev_n;
  u16 stueck_nr, hol, hol_nr; u8 schmutz, topo, ruhig, ruhe_gemeldet; u16 lose_n, grp;
  double boden; u16 rest; u32 seit;
} S;
static Stab stab[4 * N]; static u32 nstab;
static double f[N * 6], r[N * 6], z[N * 6], p[N * 6], q[N * 6], D[N * 6];
static u16 stapel[N];
#ifdef ST_ZAEHLEN
StZaehler st_zaehler;
#endif
static const s16 SCHR[3] = {1, ST_NX, NL};
static const u8 ACHSE[4] = {0, 2, 1, 1};

static void leer(void *v, u32 n) { u8 *b = v; while (n--) *b++ = 0; }
static void melde(u8 art, u8 ri, u16 c, u16 w) {
  if (S.ev_n == EV) { S.ev_a = (S.ev_a + 1) % EV; S.ev_n--; }
  StEreignis *e = &S.ev[(S.ev_a + S.ev_n++) % EV]; e->art = art; e->richtung = ri; e->zelle = c; e->wert = w;
}
/* Nachbar in Richtung ri; liefert Feldnummer und Index der Fuge */
static int fuge(u16 c, u8 ri, u8 *d, u16 *k, u16 *n) {
  int x = c % ST_NX, zz = c / ST_NX % ST_NZ, y = c / NL;
  static const s16 off[6] = {-1, 1, -ST_NX, ST_NX, -NL, NL};
  if (ri == ST_UNTEN && !y) { *d = 3; *k = c; *n = ST_KEINE; return 1; }
  if ((ri == 0 && !x) || (ri == 1 && x == ST_NX - 1) || (ri == 2 && !zz) || (ri == 3 && zz == ST_NZ - 1) || (ri == 5 && y == ST_NY - 1)) return 0;
  *n = c + off[ri]; *d = ri >> 1; *k = ri & 1 ? c : *n; return 1;
}
static const StFuge *art(u8 d, u16 k) {
  return d == 3 ? &ST_FUGE[ST_F_BODEN] : &ST_FUGE[ST_FUGE_VON[S.stoff[k]][S.stoff[k + SCHR[d]]]];
}
static void weg(u16 c) {
  u8 ri, d; u16 k, n; S.stoff[c] = 0; S.neu[c] = 1; S.anz[c] = 0; S.rissv[c] = 0;
  for (ri = 0; ri < 6; ri++) if (fuge(c, ri, &d, &k, &n)) S.fz[d][k] = 0;
  for (ri = 0; ri < 6; ri++) S.u[6 * c + ri] = 0;
  S.schmutz = S.topo = 1;
}
static void bruch(u8 d, u16 k, u8 ganz) {
  if (!S.fz[d][k]) return;
  S.fz[d][k] = (ganz || d < 2 || S.fz[d][k] == 1) ? 0 : 1; S.schaden[d][k] = 0; S.mass[d][k] = 0;
  S.schmutz = S.topo = 1; S.neu[k] = 1;
  melde(ST_E_BRUCH, d == 3 ? ST_UNTEN : (u8)(2 * d + 1), k, 0);
}
/* ---- Loeser ---- */
static void kraft(const Stab *s, const double *v, double *F) {
  int ax = ACHSE[s->d]; double ra[3] = {0, 0, 0}, h = s->d == 3 ? -0.5 : 0.5;
  const double *a = v + 6 * s->a, *b = s->d == 3 ? 0 : v + 6 * s->b; int c, c1 = (ax + 1) % 3, c2 = (ax + 2) % 3;
  /* w x r mit r = h*e_ax: Anteil c1 = w[c2]*h, Anteil c2 = -w[c1]*h */
  ra[c1] = a[3 + c2] * h; ra[c2] = -a[3 + c1] * h;
  for (c = 0; c < 3; c++) { F[c] = -(a[c] + ra[c]); F[3 + c] = -a[3 + c]; }
  if (b) { ra[c1] = -b[3 + c2] * h; ra[c2] = b[3 + c1] * h; for (c = 0; c < 3; c++) { F[c] += b[c] + ra[c]; F[3 + c] += b[3 + c]; } }
  for (c = 0; c < 3; c++) { F[c] *= c == ax ? s->e : s->g; F[3 + c] *= s->i; }
}
static void mal(const double *v, double *y) {
  u32 k; for (k = 0; k < 6 * N; k++) y[k] = v[k] * 1e-5;
  for (k = 0; k < nstab; k++) {
    const Stab *s = &stab[k]; double F[6], *ya = y + 6 * s->a; kraft(s, v, F);
    int c, ax = ACHSE[s->d], c1 = (ax + 1) % 3, c2 = (ax + 2) % 3; double h = s->d == 3 ? -0.5 : 0.5;
    /* r x F: Anteil c1 = -h*F[c2], Anteil c2 = h*F[c1] */
    for (c = 0; c < 6; c++) ya[c] -= F[c];
    ya[3 + c1] += h * F[c2]; ya[3 + c2] -= h * F[c1];
    if (s->d != 3) { double *yb = y + 6 * s->b; for (c = 0; c < 6; c++) yb[c] += F[c]; yb[3 + c1] += h * F[c2]; yb[3 + c2] -= h * F[c1]; }
  }
}
static void loese(void) {
  u32 k, it; int c; double rz = 0, fn = 0; nstab = 0;
  for (k = 0; k < 6 * N; k++) { f[k] = 0; D[k] = 1e-5; }
  for (k = 0; k < N; k++) if (S.stoff[k]) f[6 * k + 1] = -ST_STOFF[S.stoff[k]].gewicht;
  for (k = 0; k < ST_AUFLASTEN; k++) if (S.al_t[k] && S.stoff[S.al_z[k]]) f[6 * S.al_z[k] + 1] -= S.al_g[k];
  for (c = 0; c < 4; c++) for (k = 0; k < N; k++) if (S.fz[c][k]) {
    Stab *s = &stab[nstab++]; const StFuge *t = art(c, k); int j, e; s->a = k; s->b = c == 3 ? k : k + SCHR[c]; s->d = c;
    s->e = t->e * 16.0; s->g = t->g * 16.0; s->i = t->i * 16.0 + 0.2;
    for (e = 0; e < (c == 3 ? 1 : 2); e++) for (j = 0; j < 3; j++) { double *y = D + 6 * (e ? s->b : s->a);
      y[j] += j == ACHSE[c] ? s->e : s->g; y[3 + j] += s->i + (j == ACHSE[c] ? 0 : s->g / 4); }
  }
  mal(S.u, q);
  for (k = 0; k < 6 * N; k++) { r[k] = f[k] - q[k]; z[k] = r[k] / D[k]; p[k] = z[k]; rz += r[k] * z[k]; fn += f[k] * f[k] / D[k]; }
  for (it = 0; it < 2500 && rz > 1e-9 * fn; it++) {
    double pq = 0, al, rn = 0, be; mal(p, q); for (k = 0; k < 6 * N; k++) pq += p[k] * q[k]; if (pq <= 0) break; al = rz / pq;
    for (k = 0; k < 6 * N; k++) { S.u[k] += al * p[k]; r[k] -= al * q[k]; z[k] = r[k] / D[k]; rn += r[k] * z[k]; }
    be = rn / rz; rz = rn; for (k = 0; k < 6 * N; k++) p[k] = z[k] + be * p[k];
  }
  ST_Z(besuche, it * (N / 3)); ST_Z(bindungen, it * nstab);
  S.boden = 0;
  for (k = 0; k < nstab; k++) {
    const Stab *s = &stab[k]; const StFuge *t = art(s->d, s->a); double F[6], n, v2 = 0, m = 0, zug, druck, schub, dr; int ax = ACHSE[s->d]; u8 zu = S.fz[s->d][s->a];
    kraft(s, S.u, F); if (s->d == 3) for (c = 0; c < 6; c++) F[c] = c == 1 ? -F[c] : F[c];
    n = F[ax]; for (c = 0; c < 3; c++) if (c != ax) { v2 += F[c] * F[c]; m += F[3 + c] * F[3 + c]; } m = WURZEL(m); dr = n < 0 ? -n : 0;
    if (s->d == 3) S.boden += -n;
    if (t->i == 0) m = 0;
    if (zu == 2) zug = n > 0 ? n / t->zug + m / t->moment : m / (t->moment + dr / 6);
    else zug = n > 0.5 ? 2 : m / (dr / 2 + 0.5);
    druck = dr / t->druck + 6 * m / t->druck; schub = WURZEL(v2) / (t->schub + dr / 2);
    if (druck > zug) zug = druck; if (schub > zug) zug = schub; S.mass[s->d][s->a] = zug;
  }
  /* Mechanismus: was unbegrenzt ausweicht, hat keinen Halt */
  for (k = 0; k < N; k++) S.st[k] = S.stoff[k] && (ABS(S.u[6 * k]) > 1000 || ABS(S.u[6 * k + 1]) > 1000 || ABS(S.u[6 * k + 2]) > 1000);
  for (c = 0; c < 4; c++) for (k = 0; k < N; k++) if (S.fz[c][k] && (c == 3 ? S.st[k] : S.st[k] != S.st[k + SCHR[c]])) S.mass[c][k] = 1e6;
}
/* ---- Zusammenhang ---- */
static u16 fuelle(u16 c, u8 marke) {
  u16 n = 1, i = 0, k, nb; u8 ri, d; stapel[0] = c; S.st[c] = marke;
  while (i < n) { c = stapel[i++]; for (ri = 0; ri < 6; ri++) if (fuge(c, ri, &d, &k, &nb) && d != 3 && S.fz[d][k] && S.stoff[nb] && !S.st[nb]) { S.st[nb] = marke; stapel[n++] = nb; } }
  return n;
}
static void lose(void) {
  u16 k; leer(S.st, N); for (k = 0; k < NL; k++) if (S.stoff[k] && S.fz[3][k] && !S.st[k]) fuelle(k, 1);
  S.lose_n = 0; for (k = 0; k < N; k++) if (S.stoff[k] && !S.st[k]) S.lose_n++;
}
/* ---- Schnittstelle ---- */
void st_laden(const StHaus *h) {
  u16 x, y, zz, c; u8 d; leer(&S, sizeof S);
  for (y = 0; y < h->ny; y++) for (zz = 0; zz < h->nz; zz++) for (x = 0; x < h->nx; x++) S.stoff[ST_IDX(x + h->ox, y, zz + h->oz)] = h->stoff[x + h->nx * (zz + h->nz * y)];
  for (c = 0; c < N; c++) if (S.stoff[c]) { u8 ri; u16 k, n; S.neu[c] = 1; for (ri = 0; ri < 6; ri++) if (fuge(c, ri, &d, &k, &n) && (d == 3 || S.stoff[n])) S.fz[d][k] = 2; }
  S.schmutz = 1; S.hol = ST_KEINE; S.ruhe_gemeldet = 1;
}
u8 st_ruht(void) { return S.ruhig; }
void st_entfernen(u16 c) { if (c < N && S.stoff[c]) weg(c); }
static void schlag(u16 c, double e) {     /* unter der Bruchenergie: Anteil sammelt sich */
  if (!S.stoff[c]) return; S.hieb[c] += e / ST_STOFF[S.stoff[c]].bruchenergie; S.neu[c] = 1;
  if (S.hieb[c] >= 1) { melde(ST_E_ZERSTOERT, 0, c, S.stoff[c]); weg(c); }
}
void st_treffer(u16 c, u8 ri, u16 energie) {
  double e = energie; u8 d; u16 k, n;
  while (c < N && S.stoff[c] && e >= 1) { double b = ST_STOFF[S.stoff[c]].bruchenergie * (1 - S.hieb[c]); schlag(c, e); if (e < b) break; e = (e - b) / 2; if (!fuge(c, ri, &d, &k, &n) || d == 3) break; c = n; }
}
void st_sprengung(u16 c, u8 rh, u16 energie) {
  int x0 = c % ST_NX, z0 = c / ST_NX % ST_NZ, y0 = c / NL, x, y, zz; double R = rh / 2.0;
  for (y = 0; y < ST_NY; y++) for (zz = 0; zz < ST_NZ; zz++) for (x = 0; x < ST_NX; x++) { double a = WURZEL((double)((x - x0) * (x - x0) + (y - y0) * (y - y0) + (zz - z0) * (zz - z0))); if (a < R) schlag(ST_IDX(x, y, zz), energie * (R - a) / R); }
}
void st_trennen(u16 c, u8 ri) { u8 d; u16 k, n; if (S.stoff[c] && fuge(c, ri, &d, &k, &n) && S.fz[d][k] == 2) bruch(d, k, 0); }
void st_auflast(u16 c, u16 g, u8 t) { u8 i; for (i = 0; i < ST_AUFLASTEN; i++) if (!S.al_t[i]) { S.al_z[i] = c; S.al_g[i] = g; S.al_t[i] = t; S.schmutz = 1; return; } }
void st_tick(u16 budget) {
  u16 k; u8 d, arbeit = 0, was = S.schmutz; (void)budget;
  for (d = 0; d < ST_AUFLASTEN; d++) if (S.al_t[d] && S.al_t[d] != 255 && !--S.al_t[d]) S.schmutz = 1;
  if (S.topo) { lose(); S.topo = 0; }
  if (S.schmutz && !S.lose_n) { S.schmutz = 0; loese(); }
  leer(S.st, N);
  double mx = 1, unruhe = 0; for (d = 0; d < 4; d++) for (k = 0; k < N; k++) if (S.fz[d][k] && S.mass[d][k] > mx) mx = S.mass[d][k];
  for (d = 0; d < 4; d++) for (k = 0; k < N; k++) if (S.fz[d][k]) {
    double m = S.mass[d][k]; double a = m * 128; u8 i;
    if (m > 1) { double t = (m - 1) / (mx - 1) / (mx > 1.8 ? 12 : 12 + (1.8 - mx) * 40); arbeit = 1;   /* die schlimmste Fuge zuerst */
      S.schaden[d][k] += t; if (S.schaden[d][k] >= 1) { bruch(d, k, m >= 1e6); continue; } }
    if (a > 255) a = 255; i = (u8)a; if (i > S.st[k]) S.st[k] = i; if (d < 3 && i > S.st[k + SCHR[d]]) S.st[k + SCHR[d]] = i;
    i = S.schaden[d][k] > 0.66 ? 3 : S.schaden[d][k] > 0.33 ? 2 : S.schaden[d][k] > 0.05 ? 1 : 0;
    if (i > S.rissv[k]) { S.rissv[k] = i; S.neu[k] = 1; melde(ST_E_RISS, 0, k, S.st[k]); }
  }
  for (k = 0; k < N; k++) { float v = S.anz[k], w = v + (S.st[k] - v) / 4, du = w - v; if (du < 0) du = -du; if (du > unruhe) unruhe = du; if (v < 96 && w >= 96) melde(ST_E_KNARREN, 0, k, (u16)w); S.anz[k] = w; }
  S.ruhig = !arbeit && unruhe < 0.2 && !S.schmutz && !S.topo && !S.lose_n && !was;
  if (!S.ruhig) S.ruhe_gemeldet = 0; else if (!S.ruhe_gemeldet) { S.ruhe_gemeldet = 1; melde(ST_E_RUHE, 0, 0, 0); }
}
u8 st_zelle(u16 c) { return c < N ? S.stoff[c] : 0; }
u8 st_fugen(u16 c) { u8 ri, d, o = 0; u16 k, n; if (S.stoff[c]) for (ri = 0; ri < 6; ri++) if (fuge(c, ri, &d, &k, &n) && S.fz[d][k]) o |= 1 << ri; return o; }
u8 st_last(u16 c) { float v = S.anz[c]; return v > 255 ? 255 : (u8)v; }
u8 st_riss(u16 c) { u8 h = S.hieb[c] > 0.66 ? 3 : S.hieb[c] > 0.33 ? 2 : S.hieb[c] > 0; return h > S.rissv[c] ? h : S.rissv[c]; }
void st_verformung(u16 c, s8 *o) { u8 i; for (i = 0; i < 3; i++) { double v = S.u[6 * c + i] * 64; o[i] = v > 127 ? 127 : v < -127 ? -127 : (s8)v; } }
u16 st_aenderung(void) { u16 k; for (k = 0; k < N; k++) if (S.neu[k]) { S.neu[k] = 0; return k; } return ST_KEINE; }
u32 st_bodenlast(void) { return (u32)(S.boden + 0.5); }
u8 st_ereignis(StEreignis *e) { if (!S.ev_n) return 0; *e = S.ev[S.ev_a]; S.ev_a = (S.ev_a + 1) % EV; S.ev_n--; return 1; }

u8 st_stueck(StStueck *s) {
  u16 k, n, i, auf = 0, sei = 0; double m = 0, x = 0, y = 0, zz = 0, ax = 0, az = 0, sx = 0, sz = 0, ay = 0, sy = 0, kx, kz, l, w = 0;
  if (S.hol != ST_KEINE) return 0;
  if (S.topo || S.lose_n) { lose(); S.topo = 0; }
  if (!S.lose_n) return 0;
  for (k = 0; k < N; k++) if (S.stoff[k] && !S.st[k]) break;
  if (k == N) return 0;
  n = fuelle(k, 2);
  for (i = 0; i < n; i++) {
    u16 c = stapel[i]; double g = ST_STOFF[S.stoff[c]].gewicht, cx = c % ST_NX, cz = c / ST_NX % ST_NZ, cy = c / NL; u8 ri, d; u16 kk, nb;
    m += g; x += g * cx; y += g * cy; zz += g * cz;
    if (c < NL || (S.stoff[c - NL] && S.st[c - NL] != 2)) { auf++; ax += cx; az += cz; ay += cy; }
    for (ri = 0; ri < 4; ri++) if (fuge(c, ri, &d, &kk, &nb) && S.stoff[nb] && S.st[nb] == 1) { sei++; sx += cx + (ri == 0 ? -0.5 : ri == 1 ? 0.5 : 0); sz += cz + (ri == 2 ? -0.5 : ri == 3 ? 0.5 : 0); sy += cy; }
  }
  x /= m; y /= m; zz /= m;
  if (!auf) { ax = sx; az = sz; ay = sy + sei * 0.5; w = sei; } else w = auf;
  if (w > 0) { ax /= w; az /= w; ay /= w; } else { ax = x; az = zz; ay = y; }
  kx = x - ax; kz = zz - az; l = WURZEL(kx * kx + kz * kz);
  s->kx = s->kz = 0; if (l > 0.05) { s->kx = (s8)(kx / l * 127); s->kz = (s8)(kz / l * 127); }
  /* Drehpunkt: aeusserster Auflagerblock in Kipprichtung, dessen Aussenkante */
  if (auf && l > 0.05) { double best = -1e9, b; kx /= l; kz /= l;
    for (i = 0; i < n; i++) { u16 c = stapel[i]; if (c < NL || (S.stoff[c - NL] && S.st[c - NL] != 2)) { b = (c % ST_NX) * kx + (c / ST_NX % ST_NZ) * kz; if (b > best) { best = b; ay = c / NL; } } }
    b = best + 0.5 - (ax * kx + az * kz); ax += kx * b; az += kz * b; }
  s->nummer = ++S.stueck_nr; s->bloecke = n; s->masse = (u32)m; s->kippt = auf && l > 0.05;
  s->sx = (s16)((x + 0.5) * 256); s->sy = (s16)((y + 0.5) * 256); s->sz = (s16)((zz + 0.5) * 256);
  s->dx = (s16)((ax + 0.5) * 256); s->dy = (s16)(ay * 256); s->dz = (s16)((az + 0.5) * 256);
  S.hol = 0; S.hol_nr = n; melde(ST_E_GELOEST, 0, k, s->nummer); return 1;
}
u8 st_stueck_block(StBlock *b) {
  u16 k; if (S.hol == ST_KEINE) return 0;
  for (k = S.hol; k < N; k++) if (S.stoff[k] && S.st[k] == 2) { u8 t = S.topo; b->zelle = k; b->stoff = S.stoff[k]; weg(k); S.topo = t; S.st[k] = 0; S.hol = k + 1; S.lose_n--; return 1; }
  S.hol = ST_KEINE; return 0;
}
void *st_zustand(u32 *g) { *g = sizeof S; return &S; }
