/* Bruchlast: Statikkern. Grundlage: Lastfluss im Blockgitter. Schnittstelle: docs/VERTRAG.md
   Lasten laufen lagenweise abwaerts, seitlich entlang des kuerzesten Weges zum Boden. Hebelarme geben Momente.
   Je Lage gleicht jede Scheibe (biegesteif verbundene Bloecke) ihre Restmomente nach dem Hebelgesetz aus. */
#include "stoffe.h"

#define N ST_ZELLEN
#define L ST_LAGE
#define NX ST_NX
#define KLEIN (ST_PROFIL == ST_PROFIL_GB || ST_PROFIL == ST_PROFIL_SNES)

#if KLEIN
typedef s16 Kr; typedef u8 Li; typedef u8 Haeng;   /* Kraft/Moment, Platz in der Lage, haengende Last */
#define FX 0
#define KMAX 32000
#define HMAX 255
#else
typedef s32 Kr; typedef u16 Li; typedef u16 Haeng;
#define FX (ST_PROFIL == ST_PROFIL_PS1 ? 2 : 1)    /* Kraefte in 1/64 bzw. 1/32 Blockgewicht */
#define KMAX 500000
#define HMAX 65535
#endif
#if ST_PROFIL == ST_PROFIL_GB
#define EV 16
#elif ST_PROFIL == ST_PROFIL_SNES
#define EV 20
#else
#define EV 128
#endif

/* Block-Byte: Bit 0-2 Stoff, 3-4 Riss, 5 geaendert, 6 in der Schlange, 7 lose */
#define B_STOFF 7
#define B_NEU   32
#define B_WART  64
#define B_LOSE  128
/* Fugen-Byte: je 2 Bit fuer +x, +z, unten; 2 heil, 1 gerissen (nur Druck), 0 weg */
enum { F_X, F_Z, F_U };
enum { P_RUHE, P_SUCHE, P_FLUSS, P_SCHLUSS };

typedef struct { u16 zelle, gewicht; u8 dauer, neu; } Auflast;
#if ST_STAHLBAU
typedef struct { u16 zelle; s16 px, pz, ab; u8 an, schaden; } Seil;
#define FUESSE 8
#define FS 0x40                 /* Bit im Fugen-Byte: hier haengt ein Stab */
#define SEIL_LENKT 256          /* ab 16 Blockgewichten Zug zaehlt fuer die Fallrichtung nur noch das Seil */
#define FD 0x80                 /* Bit im Fugen-Byte: Stahlstuetze steht fast nur unter Druck. Nur so ein Bruch laesst das Haus zu ihr hin sinken, Biegung und Abheben nicht */
#define STAHL(x) x              /* nur mit Stahlbau */
#ifdef __GNUC__
#define SELTEN static __attribute__((noinline, cold))     /* haelt den Stahl aus den heissen Schleifen: der Befehlspuffer der PS1 fasst nur 4 KB */
#define HEISS static __attribute__((always_inline)) inline
#else
#define SELTEN static
#define HEISS static
#endif
#else
#define STAHL(x)
#define HEISS static
#endif
#ifndef ST_TEILBAR                 /* 1 = eine Lage kann mitten im Tick anhalten: nur n64/statik.c */
#define ST_TEILBAR 0
#endif
#if ST_TEILBAR
typedef struct {                    /* Zwischenwerte einer Scheibe */
  s32 RX, RZ, a, qx, qz, cx, cz, W, G, GX, GZ, XX, ZZ, XZ, zuviel; s16 e; u16 p, kipp; u8 rechne, risse, runde, amstab;
} Rest;
#define KOSTET(n) (S.teil -= (s32)(n))
#define WERK(n) (S.werk += (n), KOSTET(n))
#else
#define KOSTET(n) ((void)0)
#endif

static struct {
  u8 b[N], f_[NX + N], d[N], last[N];
#if KLEIN
  u8 schaden[1][N];
#else
  u8 schaden[3][N], hieb[N];
#endif
  Haeng h[N];                       /* Last, die an der Fuge nach OBEN haengt, 1/8 Blockgewicht */
  union {
    u16 q[N];                       /* Schlange der Wegsuche, Liste des Bruchstuecks */
    struct {
      Kr f[L], mx[L], mz[L];        /* Last und Moment der laufenden Lage */
      Kr sm[2][L], sv[2][L];        /* Moment und Querkraft je senkrechtem Schnitt */
      u8 sn[2][L], neu[N], tr[L];   /* Hoehe des Schnitts, neue Ausnutzung, Halte je Block */
      Li kette[L], kopf[256];
    } l;
  } u;
  StEreignis ev[EV]; u16 ev_a, ev_n;
  Auflast al[ST_AUFLASTEN];
  u32 boden, bodenneu, rate;
  u32 kehr[ST_FUGEN][4], grenz[ST_FUGEN][4];
  u16 q_a, q_n, grob, hol, hol_n, nummer, neu_ab, mx, mxalt, lose, bloecke, kontingent;
  u8 phase, topo, arbeit, unruhe, seit, gemeldet, y, bruch, folge, warte, voll[ST_NY];
  u8 wucht, wx0, wx1, wz0, wz1;     /* Nachfedern: Staerke 1/128 und Grundriss, in dem es wirkt */
#if ST_TEILBAR
  s32 werk;
#else
  u16 werk;                         /* Arbeit der letzten Lage in AE */
#endif
#if ST_STAHLBAU                    /* alles am Ende, damit die uebrigen Felder nah am Anfang bleiben (die PS1 erreicht 32 KB mit einem Befehl) */
  u8 quer, stahl, stab_n, zappel, nochmal;         /* quer: es gibt waagerechte Kraefte; stahl: Stahlbloecke (1), Staebe oder Seile (2) im Haus. 0 = alles wie ohne Stahlbau. nochmal: mitten im Durchgang hat sich etwas geaendert */
  Kr ph[2][L]; u8 frei[2][L];       /* waagerechte Kraft in x und z, freie Laenge der Stahlstuetzen */
  StStab stab[ST_STAEBE]; Seil seil[ST_SEILE];
  struct { u16 zelle, gang; } fuss[FUESSE]; u8 fuss_n; u16 gang;         /* zuletzt gebrochene Stahlstuetzen und in welchem Durchgang */
#endif
#if ST_TEILBAR
  s32 teil;                         /* so viel AE bleiben dieser Lage in diesem Tick; darunter haelt sie an */
  struct { u8 wo, wo_v, wo_n, wo_s; u16 dmin, dmax, d, z, zeile, k, n, von; Kr davor[NX]; Rest r; } t;   /* wo: Stelle der letzten Pause, 0 = von vorn */
  u8 geteilt; u32 pausen;
#endif
} S;
#define FZ(c) S.f_[(c) + NX]

#ifdef ST_ZAEHLEN
StZaehler st_zaehler;
#endif

#define K3(a, b, c) , a, b, c
/* Wegkosten je Fugenart: abwaerts, seitlich, aufwaerts (haengend) */
static const u8 K_AB[ST_FUGEN]   = {0, 1, 1, 1, 1, 2, 1 STAHL(K3(1, 1, 1))};
static const u8 K_SEIT[ST_FUGEN] = {0, 4, 3, 2, 4, 12, 0 STAHL(K3(2, 2, 0))};
static const u8 K_AUF[ST_FUGEN]  = {0, 8, 5, 4, 20, 30, 0 STAHL(K3(3, 5, 0))};
static const u8 W_SEIT[ST_FUGEN] = {0, 2, 2, 3, 2, 1, 0 STAHL(K3(3, 3, 0))};
#define K_GLAS 40     /* Mauerwerk auf Glas: nur wenn es keinen anderen Weg gibt */
#define W_AB 8
#define RESERVE (ST_PROFIL == ST_PROFIL_N64 ? 3 : 5)   /* so viel vom Budget bleibt frei, weil die Schaetzung ungenau ist */
#define LAGE_AE (L + L / 4 * 3 + 6)   /* feste Kosten je Lage */
#define AE_BLOCK 28   /* Kosten je Block und Lage im schlimmsten Fall, gemessen im Zaehlmodell */
/* Stellwerte, abgestimmt an den Szenen in kern/test und am Pruefmass, nicht an echten Haeusern */
#ifndef GROB
#define GROB 2047     /* ab sechzehnfacher Ueberlast bricht alles gleich schnell */
#endif
#ifndef LAWINE        /* ab dieser Ausnutzung (128 = Grenze) bricht in einer langen Kette alles gleich schnell. 0 = wie bisher */
#define LAWINE 200
#endif
#ifndef LAWINE_AB     /* so viele Brueche lang bleibt es beim gewohnten Knarren */
#define LAWINE_AB 10
#endif
#define ENTL 150      /* so weit entlastet ein Bruch die Fugen darueber */
#define KRUEMEL 8     /* kleinere Stuecke nehmen lose Nachbarn mit */
#define KETTE 225     /* bricht etwas, reissen Fugen ab diesem Schaden mit */
#ifndef KNAPP
#define KNAPP 6
#endif
#ifndef TICKS
#define TICKS 16      /* Ticks bis zum Bruch bei hoher Ueberlast */
#endif
#ifndef EILE          /* so viele Ticks schneller mit jedem weiteren Bruch derselben Kette. Vorher 1 */
#define EILE 1
#endif
#define STOSS 2       /* dasselbe, solange eine befristete Auflast wirkt */
#define HIEB 10       /* angeschlagene Bloecke: Ausnutzung bis 1/4 hoeher */
#define GLATT 40      /* Druckausgleich mit jedem Nachbarn je Lage, in 1/256 */
#define KANTE 3       /* Randzuschlag in Achteln des Drucksprungs zum Nachbarn */
#define WUCHT 128     /* reisst ein Stueck ab, zaehlt das Gewicht daneben kurz bis 1 + WUCHT/128 */
#define WUCHT_NAH 3   /* so viele Bloecke um das Stueck herum */
/* 4096 / n */
static const u16 REZ[32] = {0, 4096, 2048, 1365, 1024, 819, 683, 585, 512, 455, 410, 372, 341, 315, 293, 273, 256, 241, 228, 216, 205, 195, 186, 178, 171, 164, 158, 152, 146, 141, 137, 132};
/* 8192 / (32 + n) */
static const u8 REZ32[33] = {255, 248, 241, 234, 228, 221, 216, 210, 205, 200, 195, 191, 186, 182, 178, 174, 171, 167, 164, 161, 158, 155, 152, 149, 146, 144, 141, 139, 137, 134, 132, 130, 128};

/* ---- Kleinkram ---- */
static void leer(void *v, u32 n) { u8 *p = (u8 *)v; while (n--) *p++ = 0; }
static u8 gelenk(u8 a, u8 b) { return a != b && (a == ST_HOLZ || b == ST_HOLZ || a == ST_GLAS || b == ST_GLAS); }
static s32 betrag(s32 v) { return v < 0 ? -v : v; }
static Kr deckel(s32 v) { return (Kr)(v > KMAX ? KMAX : v < -KMAX ? -KMAX : v); }
static void melde(u8 art, u8 r, u16 c, u16 w) {
  StEreignis *e; u16 i;
  if (S.ev_n == EV) { if (++S.ev_a == EV) S.ev_a = 0; S.ev_n--; }
  i = S.ev_a + S.ev_n++; if (i >= EV) i -= EV;
  e = &S.ev[i]; e->art = art; e->richtung = r; e->zelle = c; e->wert = w;
}
static void neu(u16 c) { S.b[c] |= B_NEU; if (c < S.neu_ab) S.neu_ab = c; }
/* 128 * a / b ohne Division, hoechstens 4095 */
static u16 anteil(u32 a, u32 b) {
  if (b < 32) { a <<= 5; b <<= 5; if (b < 32) return a ? 4095 : 0; }
  if (a >= b << 5) return 4095;
  while (b >= 1024) { a >>= 4; b >>= 4; }
  while (b > 64) { a >>= 1; b >>= 1; }
  ST_Z(mult, 1);
  return (u16)((a * REZ32[b - 32]) >> 6);
}
/* 128 * v / Festigkeit, Kehrwerte beim Laden berechnet */
enum { G_DRUCK, G_ZUG, G_SCHUB, G_MOMENT };
static u16 grenze(u8 t, u8 w) { const StFuge *f = &ST_FUGE[t]; return w == G_DRUCK ? f->druck : w == G_ZUG ? f->zug : w == G_SCHUB ? f->schub : f->moment; }
static u16 quot(u32 v, u8 t, u8 w) { if (v >= S.grenz[t][w]) return 4095; ST_Z(mult, 1); return (u16)((v * S.kehr[t][w]) >> 13); }
/* hypot, grob: groesserer + 3/8 kleinerer */
static u32 beide(s32 x, s32 z) { u32 a = (u32)betrag(x), b = (u32)betrag(z); return a > b ? a + (b >> 2) + (b >> 3) : b + (a >> 2) + (a >> 3); }

static u8 hieb(u16 c) {
#if KLEIN
  return (u8)(FZ(c) & 0xC0);        /* zwei Bit: Viertel der Bruchenergie */
#else
  return S.hieb[c];
#endif
}

#if ST_STAHLBAU
SELTEN void stahl_weg(u16 c); SELTEN void stab_suche(u16 c, u16 d); SELTEN void stab_fuesse(void);
#endif
HEISS void weg_(u16 c) {           /* ohne die Frage nach Stahl */
  u8 i; S.b[c] = B_NEU; neu(c); S.last[c] = 0; S.d[c] = 255; S.h[c] = 0;
  FZ(c) = 0; if (c) FZ(c - 1) &= 0xFC; if (c >= NX) FZ(c - NX) &= 0xF3;
  if (c < N - L) FZ(c + L) &= 0xCF;
  if (c >= L) S.h[c - L] = 0;
#if KLEIN
  S.schaden[0][c] = 0; (void)i;
#else
  S.hieb[c] = 0; for (i = 0; i < 3; i++) S.schaden[i][c] = 0;
#endif
  S.topo = 1;
}
HEISS void weg(u16 c) { weg_(c); STAHL(if (S.stahl) stahl_weg(c);) }      /* ganz am Ende, dann muss weg() nichts retten */
HEISS void reisse(u16 c, u8 fu) {
  u8 s = (u8)(FZ(c) >> (2 * fu) & 3), nz = 0; if (!s) return;
  if (fu == F_U && s == 2) nz = 1;
  FZ(c) = (u8)((FZ(c) & ~(3 << (2 * fu))) | nz << (2 * fu));
  if (fu == F_U && c >= L) S.h[c - L] = 0;
  STAHL(if (fu == F_U && !nz && (S.b[c] & B_STOFF) == ST_STAHL) { S.fuss[S.fuss_n].zelle = c; S.fuss[S.fuss_n].gang = (u16)(S.gang | (FZ(c) & FD) << 8); S.fuss_n = (u8)((S.fuss_n + 1) % FUESSE); })
  S.topo = 1; melde(ST_E_BRUCH, fu == F_X ? ST_XP : fu == F_Z ? ST_ZP : ST_UNTEN, c, 0);
}

/* ---- Wegsuche: Abstand zum Boden ---- */
HEISS void anstellen(u16 c, u16 d) {
  if (d > 254) d = 254;
  if (d >= S.d[c]) return;
  S.d[c] = (u8)d; if (S.b[c] & B_WART) return;
  S.b[c] |= B_WART; { u16 e = S.q_a + S.q_n; if (e >= N) e -= N; S.u.q[e] = c; S.q_n++; }
}
static void suche_an(void) {
  u16 c, k; u8 y, n; S.q_a = S.q_n = 0; S.topo = 0; S.bloecke = 0; S.phase = P_SUCHE;
  { u8 *b = S.b, *d = S.d; for (y = 0; y < ST_NY; y++) { for (n = 0, k = L; k; k--, b++) { u8 v = *b; *d++ = 255; if (v) { *b = v & (u8)~(B_WART | B_LOSE); if (v & B_STOFF && n < 255) n++; } } S.voll[y] = n; S.bloecke += n; } }
  S.kontingent = (u16)(S.bloecke + S.bloecke / 2 + S.bloecke / 4);
  for (c = 0; c < L; c++) if (FZ(c) & 0x30) anstellen(c, 1);
  STAHL(stab_fuesse();)
  ST_Z(leer, N);
}

/* ---- Bruchmass ---- */
static void mass(u16 c, u8 fu, u16 n, u16 u) {   /* Fuge fu von c, Gegenblock n; 128 = Grenze */
  u8 v, w;
  v = hieb(c); if (n != ST_KEINE) { w = hieb(n); if (w > v) v = w; }
  if (v) { u += (u16)((u32)u * v >> HIEB); ST_Z(mult, 1); }
  w = u > 255 ? 255 : (u8)u;
  if (w > S.u.l.neu[c]) S.u.l.neu[c] = w;
  if (n != ST_KEINE && w > S.u.l.neu[n]) S.u.l.neu[n] = w;
  if (u <= 128) return;
  if (u > S.grob) u = S.grob;
  if (u > S.mx) S.mx = u;
  if (S.mxalt) {
    u8 *s = &S.schaden[KLEIN ? 0 : fu][c]; u32 z;
    if (*s == 255) return;
    if (u > S.mxalt) u = S.mxalt;
    z = *s + (((u32)(u - 128) * S.rate) >> 10) + 1; ST_Z(mult, 1);
    if (z >= 255) { z = 255; S.bruch = 1;
#if KLEIN
      reisse(c, fu); z = 0;
#endif
    }
    *s = (u8)z;
  }
}

/* Senkrechter Schnitt endet: n Fugen uebereinander tragen wie ein Balken der Hoehe n, also n mal die Summe der Momente */
static void schnitt(u8 r, u16 k, u16 yu) {
  u8 n = S.u.l.sn[r][k], i; u16 c = k + yu, s = r ? NX : 1; u32 m = 0, v = 0; u16 u, w;
  u32 bm = (u32)betrag(S.u.l.sm[r][k]), bv = (u32)betrag(S.u.l.sv[r][k]);
  S.u.l.sn[r][k] = 0; S.u.l.sm[r][k] = 0; S.u.l.sv[r][k] = 0;
  if (bm + bv < (4u << FX)) return;
  for (i = 0; i < n; i++, c += L) { const StFuge *t = &ST_FUGE[ST_FUGE_VON[S.b[c] & B_STOFF][S.b[c + s] & B_STOFF]]; m += t->moment * n; v += t->schub; }
  ST_Z(bindungen, n); ST_Z(mult, n); S.werk += 3u + 2u * n; KOSTET(3u + 2u * n);
  u = anteil(bm, m << FX); w = anteil(bv, v << FX); if (w > u) u = w;
  if (u < 8) return;
  /* oben zuerst: ueber dem Halt liegt dort der Zug */
  for (i = n; i; i--) { c -= L; mass(c, r ? F_Z : F_X, c + s, u); u -= (u16)(u >> 3); }
}

/* ---- Hebelgesetz je Scheibe ---- */
static s32 rs(s32 v, s16 e) { s32 h; if (e <= 0) return v; if (e > 30) return 0; h = (s32)1 << (e - 1); return v < 0 ? -((-v + h) >> e) : (v + h) >> e; }
static u16 fuge_unten(u16 c, u8 y) { return y ? ST_FUGE_VON[S.b[c] & B_STOFF][S.b[c - L] & B_STOFF] : ST_F_BODEN; }
#if ST_STAHLBAU
static u16 fuge_unten_st(u16 c, u8 y) { return y || (S.b[c] & B_STOFF) != ST_STAHL ? fuge_unten(c, y) : ST_F_FUSS; }      /* Stahl ist am Boden verschraubt */
#endif
/* Orte in halben Bloecken ab Rastermitte: gespiegelt heisst nur Vorzeichen getauscht, und C rundet zur Null hin */
#define ORT_X(k) ((s16)((s16)((k) % NX * 2 + 1) - NX))
#define ORT_Z(k) ((s16)((s16)((k) / NX * 2 + 1) - ST_NZ))
#define RUECKE(i, x, z) if (i > 1) { s8 v_ = i & 1 ? 1 : -1; if (i < 4) x += v_; else z += v_; }
/* Halte: 0 unten, 1 oben (haengt), 2-5 Gelenk seitlich. Fester Grund zaehlt vierfach */
#if !ST_TEILBAR
/* Nachbarn auf festem Halt gleichen ihre Druckkraft an (Schubsteifigkeit der Stossfuge). Das Moment daraus bekommt die Scheibe,
   sie schiebt den gleichmaessigen Anteil zurueck; geglaettet wird also nur, was schroff von Block zu Block springt. */
HEISS void verteile(u8 y) {
  u16 base = (u16)y * L, k; Kr links = 0, davor[NX]; const u8 *B = S.b + base, *W = S.f_ + NX + base, *tr = S.u.l.tr; Kr *f = S.u.l.f, *mx = S.u.l.mx, *mz = S.u.l.mz; u8 vl = 0; u16 x = 0;
  /* f wird an Ort und Stelle ersetzt: links und davor halten die alten Werte, damit gespiegelt dasselbe herauskommt */
  for (k = 0; k < NX; k++) davor[k] = 0;
  for (k = 0; k < L; k++) {
    s32 a = f[k], n = a, v; u8 b = B[k] & B_STOFF, t = b ? tr[k] & 1 : 0;
    if (t) {
      ST_Z(besuche, 1); ST_Z(bindungen, 4);
      if (vl) { v = (links - a) * GLATT / 256; n += v; mx[k] = deckel(mx[k] - (v > 0 ? v : 0)); }
      if (k >= NX && W[k - NX] & 12 && tr[k - NX] & 1 && !gelenk(b, B[k - NX] & B_STOFF)) { v = (davor[x] - a) * GLATT / 256; n += v; mz[k] = deckel(mz[k] - (v > 0 ? v : 0)); }
      if ((vl = W[k] & 3 && tr[k + 1] & 1 && !gelenk(b, B[k + 1] & B_STOFF))) { v = (f[k + 1] - a) * GLATT / 256; n += v; mx[k] = deckel(mx[k] + (v > 0 ? v : 0)); }
      if (W[k] & 12 && tr[k + NX] & 1 && !gelenk(b, B[k + NX] & B_STOFF)) { v = (f[k + NX] - a) * GLATT / 256; n += v; mz[k] = deckel(mz[k] + (v > 0 ? v : 0)); }
      ST_Z(mult, 4);
      f[k] = deckel(n);
    } else vl = 0;
    links = (Kr)a; davor[x] = (Kr)a; if (++x == NX) x = 0;
  }
  S.werk += S.voll[y] * 6u;
}
#endif

/* ---- Eine Lage: Last sammeln, seitlich verteilen, Scheiben ausgleichen, nach unten geben ---- */
static u8 innen(u16 k) { u8 z = 0; while (k >= NX) { k -= NX; z++; } return k >= S.wx0 && k <= S.wx1 && z >= S.wz0 && z <= S.wz1; }
#if ST_STAHLBAU
u8 st_fugen(u16 c);
#define AM_STAB(c) (FZ(c) & FS && ((c) >= N - L || (FZ((c) + L) & 0x30) != 0x20 || S.d[(c) + L] >= S.d[c]))      /* Halt 1 ist hier ein Stab, kein Block darueber */
#define ANKERFUSS(c) (S.stahl & 1 && (S.b[c] & B_STOFF) == ST_STAHL)      /* angerissen zieht Stahl noch: er ist verschraubt, nicht gemauert */
#if ST_STAHL_KLEIN && defined __GNUC__ && !defined __clang__      /* PS1: der Stahlteil auf Groesse statt auf Tempo uebersetzt, sonst passt das Spiel nicht in 2 MB */
#pragma GCC push_options
#pragma GCC optimize ("Os")
SELTEN void anstellen_st(u16 c, u16 d) { anstellen(c, d); }
SELTEN void reisse_st(u16 c, u8 fu) { reisse(c, fu); }
#define anstellen anstellen_st
#define reisse reisse_st
#endif
#include "stahl.h"
#define LAGE_STAHL 1
#include "lage.h"
#if ST_STAHL_KLEIN && defined __GNUC__ && !defined __clang__
#undef anstellen
#undef reisse
#pragma GCC pop_options
#endif
#endif
#define LAGE_STAHL 0
#include "lage.h"
#undef STAHL
#if ST_STAHLBAU
#define STAHL(x) x
#else
#define STAHL(x)
#endif

/* ---- Ablauf ---- */
static void fluss_an(void) {
  { u16 k; u8 r; Kr *q = S.u.l.f; for (k = 0; k < L; k++) { q[k] = 0; S.u.l.mx[k] = 0; S.u.l.mz[k] = 0; }
    for (r = 0; r < 2; r++) for (k = 0; k < L; k++) { S.u.l.sm[r][k] = 0; S.u.l.sv[r][k] = 0; S.u.l.sn[r][k] = 0; }
    leer(S.u.l.neu, N); for (k = 0; k < 256; k++) S.u.l.kopf[k] = 0; }
  STAHL(if (S.stahl) stahl_an();)
  S.grob = GROB; if (LAWINE && S.folge >= LAWINE_AB) { u16 g = (u16)(LAWINE + 2048u / (S.folge - LAWINE_AB + 1u)); if (g < GROB) S.grob = g; }      /* je laenger die Kette laeuft, desto mehr Fugen reissen zugleich */
  S.y = ST_NY; S.phase = P_FLUSS; S.mx = 0; S.bodenneu = 0; S.unruhe = 0; S.bruch = 0; S.rate = 0;
  if (!S.mxalt) S.folge = 0;
  else {
    /* Ticks bis zum Bruch der schlimmsten Fuge: hohe Ueberlast TICKS, knappe bis 17 mehr */
    u16 t = S.mxalt > 230 ? TICKS : TICKS + (230 - S.mxalt) / KNAPP; u8 i; u16 je = S.seit ? S.seit : 1;
    for (i = 0; i < ST_AUFLASTEN; i++) if (S.al[i].dauer && S.al[i].dauer != 255) { t -= TICKS - STOSS; if (je > 2) je = 2; break; }   /* Stoss: wirkt kurz, bricht dafuer schneller */
    if (S.folge > 1 && t > 4) t = t > 4 + S.folge * EILE ? t - S.folge * EILE : 4;   /* einmal in Bewegung, geht es schneller */
    if (je > t) je = t;
    S.rate = (261120u / t * je) / (S.mxalt - 128); ST_Z(div, 3);
  }
  S.seit = 0;
}
static void rissig(u16 c, u8 s) {
  u8 r = s > 170 ? 3 : s > 85 ? 2 : 1, b = S.b[c];
  if (b & B_STOFF && r > (b >> 3 & 3)) { S.b[c] = (u8)((b & ~24) | r << 3); neu(c); melde(ST_E_RISS, 0, c, S.last[c]); }
}
static void schluss_lage(u8 y) {
  u16 c = (u16)y * L, e = c + L; u8 i, b, f, s; const u8 *N_ = S.u.l.neu;
  for (; c < e; c++) {
    b = S.b[c]; if (!(b & B_STOFF)) { ST_Z(leer, 1); continue; }
    ST_Z(besuche, 1);
    { u8 v = S.last[c], w = N_[c], z;
      if (v != w) { z = w > v ? (u8)(v + ((w - v + 1) >> 1)) : (u8)(v - ((v - w + 1) >> 1)); if (z > v ? z - v > 2 : v - z > 2) S.unruhe = 1; if (v < 96 && z >= 96) melde(ST_E_KNARREN, 0, c, z); S.last[c] = z; } }
#if KLEIN
    s = S.schaden[0][c]; if (s > 13) rissig(c, s);
    (void)i; (void)f;
#else
    if (S.mx) for (f = FZ(c), i = 0; i < 3; i++) {
      s = S.schaden[i][c]; if (s <= 13 || !(f >> (2 * i) & 3)) continue;
      rissig(c, s); if (i < 2) rissig(c + (i ? NX : 1), s); else if (y) rissig(c - L, s);
      if (s == 255 || (S.bruch && s >= KETTE)) {
        S.schaden[i][c] = 0; reisse(c, i); neu(c);
        if (i == F_U) { u16 o = c + L; while (o < N && FZ(o) & 0x30) { if (S.schaden[F_U][o] > ENTL) S.schaden[F_U][o] = ENTL; o += L; } }   /* der Bruch entlastet die Fugen darueber */
      }
    }
#endif
  }
}
static void stoeren(void) { if (S.phase == P_SUCHE) S.topo = 1;      /* sonst ginge die angefangene Wegsuche verloren und Geloestes schwebte: pruefung/suche.c */
#if ST_TEILBAR
  S.t.wo = 0;
#endif
  S.phase = P_RUHE; S.arbeit = 1; S.mxalt = 0; S.gemeldet = 0; }

/* Der Rest federt nach, wenn neben ihm etwas abreisst */
static void federn(void) {
  u16 c; u8 x = 0, z = 0, w = S.lose > WUCHT ? WUCHT : (u8)S.lose;
  if (!S.wucht) { S.wx0 = S.wz0 = 255; S.wx1 = S.wz1 = 0; }
  if (w > S.wucht) S.wucht = w;
  for (c = 0; c < N; c++) {
    if (S.b[c] & B_LOSE) { u8 a = x > WUCHT_NAH ? x - WUCHT_NAH : 0, b = z > WUCHT_NAH ? z - WUCHT_NAH : 0; if (a < S.wx0) S.wx0 = a; if (b < S.wz0) S.wz0 = b; if (x + WUCHT_NAH > S.wx1) S.wx1 = x + WUCHT_NAH; if (z + WUCHT_NAH > S.wz1) S.wz1 = z + WUCHT_NAH; }
    if (++x == NX) { x = 0; if (++z == ST_NZ) z = 0; }
  }
  ST_Z(leer, N);
}
void st_tick(u16 budget) {
  s32 voll = budget - budget / RESERVE, rest = voll; u8 i;
  for (i = 0; i < ST_AUFLASTEN; i++) { Auflast *a = &S.al[i];    /* befristete Lasten altern je Tick, wirken aber mindestens vier ganze Durchgaenge */
    if (a->dauer && a->dauer != 255) { if (a->dauer > 1) a->dauer--; else if (!a->neu) { a->dauer = 0; S.arbeit = 1; } } }
  if (S.hol != ST_KEINE) return;             /* Uebergabe laeuft noch */
  if (S.warte) { S.warte = 0; return; }      /* dieser Tick gehoert der Uebergabe */
  if (S.seit < 60) S.seit++;
  for (;;) {
    if (S.phase == P_RUHE) {
      if (S.topo || S.lose) { if (rest < ST_ZELLEN / 4 && rest != voll) return; suche_an(); rest -= ST_ZELLEN / 4; }
      else if (S.arbeit) { if (!S.seit) return; if (rest < ST_ZELLEN / 5 && rest != voll) return; fluss_an(); rest -= ST_ZELLEN / 5; }
      else { if (!S.gemeldet) { S.gemeldet = 1; melde(ST_E_RUHE, 0, 0, 0); } return; }
    } else if (S.phase == P_SUCHE) {
      u16 c;
      rest = STAHL(S.stahl ? suchen_st(rest) :) suchen(rest);
      if (S.q_n || S.kontingent) return;
      S.lose = 0; for (c = 0; c < N; c++) if (S.b[c] & B_STOFF && S.d[c] == 255) { S.b[c] |= B_LOSE; S.lose++; }
      if (S.lose) { federn(); rest -= ST_ZELLEN / 6; }
      ST_Z(leer, N); rest -= ST_ZELLEN / 6; S.phase = P_RUHE; S.arbeit = 1;
      if (S.lose) { S.warte = rest < S.lose * (s32)5; return; }     /* grosse Stuecke bekommen den naechsten Tick fuer sich */
    } else {
      /* Eine Lage wird nie unterbrochen: nur anfangen, wenn sie im schlimmsten Fall noch hineinpasst */
#if ST_TEILBAR      /* eine angefangene Lage geht immer weiter */
      u16 grenze_ae = S.phase == P_FLUSS ? LAGE_AE + S.voll[S.t.wo ? 0 : S.y - 1] * AE_BLOCK STAHL(+ (S.quer ? L : 0)) : L / 2 + S.voll[S.y] * 3;
      if (!S.t.wo && rest < grenze_ae && rest != voll) return;
#else
      u16 grenze_ae = S.phase == P_FLUSS ? LAGE_AE + S.voll[S.y - 1] * AE_BLOCK STAHL(+ (S.quer ? L : 0)) : L / 2 + S.voll[S.y] * 3;
      if (rest < grenze_ae && rest != voll) return;
#endif
      if (S.phase == P_FLUSS) {
#if ST_TEILBAR
        if (!S.t.wo) { S.werk = LAGE_AE; S.teil = rest - LAGE_AE; S.y--; S.geteilt = 0; } else S.teil = voll;
#ifdef ST_TEILPROBE
        while (!(STAHL(S.stahl ? lage_st(S.y) :) lage(S.y))) S.pausen++;
#else
        if (!(STAHL(S.stahl ? lage_st(S.y) :) lage(S.y))) { S.geteilt = 1; S.pausen++; return; }
#endif
        if (S.geteilt) rest = S.teil; else rest -= S.werk;
#else
        S.werk = LAGE_AE; S.y--; STAHL(if (S.stahl) lage_st(S.y); else) lage(S.y); rest -= S.werk;
#endif
        if (!S.y) { u8 r; u16 k; for (r = 0; r < 2; r++) for (k = 0; k < L; k++) if (S.u.l.sn[r][k]) schnitt(r, k, 0); STAHL(if (S.stahl) { staebe_ende(); seile_ende(); }) S.phase = P_SCHLUSS; } }
      else {
        rest -= grenze_ae; schluss_lage(S.y++);
        if (S.y == ST_NY) {
          S.phase = P_RUHE; S.boden = S.bodenneu; if (S.bruch && S.folge < 200) S.folge++; S.mxalt = S.mx; S.arbeit = S.unruhe || S.mx || S.wucht STAHL(|| S.nochmal);
          S.wucht -= (u8)((S.wucht + 7) >> 3);
          for (i = 0; i < ST_AUFLASTEN; i++) { Auflast *a = &S.al[i]; if (a->dauer && a->dauer != 255) { if (a->neu) a->neu--; S.arbeit = 1; } }
        }
      }
    }
  }
}

/* ---- Eingriffe ---- */
void st_laden(const StHaus *h) {
  u16 x, y, z, c; const u8 *q = h->stoff; leer(&S, sizeof S);
  for (y = 0; y < h->ny; y++) for (z = 0; z < h->nz; z++) for (x = 0; x < h->nx; x++) S.b[ST_IDX(x + h->ox, y, z + h->oz)] = *q++;
  for (c = 0, y = 0; y < ST_NY; y++) for (z = 0; z < ST_NZ; z++) for (x = 0; x < NX; x++, c++) if (S.b[c] & B_STOFF) {
    u8 f = 0; if (x < NX - 1 && S.b[c + 1] & B_STOFF) f |= 2; if (z < ST_NZ - 1 && S.b[c + NX] & B_STOFF) f |= 8; if (!y || S.b[c - L] & B_STOFF) f |= 0x20;
    FZ(c) = f; S.b[c] |= B_NEU; STAHL(if ((S.b[c] & B_STOFF) == ST_STAHL) S.stahl |= 1;)
  }
  { u8 t, w; for (t = 1; t < ST_FUGEN; t++) for (w = 0; w < 4; w++) { u32 g = (u32)grenze(t, w) << FX; S.grenz[t][w] = g << 5; S.kehr[t][w] = 1048576u / g; } }
  S.hol = ST_KEINE; S.topo = 1; S.arbeit = 1; S.gemeldet = 1;
#ifdef ST_PROBE_STAHL               /* nur zum Pruefen: Haeuser ohne Stahl durch die Fassung mit Stahl schicken, das Ergebnis muss gleich sein */
  S.stahl |= 4;
#endif
}
u8 st_ruht(void) { return S.phase == P_RUHE && !S.topo && !S.arbeit && !S.lose; }
void st_entfernen(u16 c) { if (c < N && S.b[c] & B_STOFF) { weg(c); stoeren(); } }
/* liefert die uebrige Energie */
static u16 schlag(u16 c, u16 e) {
  u8 b = S.b[c] & B_STOFF, r; u16 voll, h; if (!b || !e) return 0;
  voll = ST_STOFF[b].bruchenergie;
#if KLEIN
  h = (u16)((hieb(c) >> 6) * (voll >> 2)); 
#else
  h = S.hieb[c];                        /* gemerkt in 1/255 der Bruchenergie */
  h = (u16)((u32)h * voll / 255);
#endif
  if (e >= voll - h) { melde(ST_E_ZERSTOERT, 0, c, b); weg(c); stoeren(); return e - (voll - h); }
  h += e;
#if KLEIN
  r = 0; while (h >= (voll >> 2) && r < 3) { h -= voll >> 2; r++; }
  FZ(c) = (u8)((FZ(c) & 63) | r << 6); h = (u16)r * 64;
#else
  h = (u16)(((u32)h * 255 + voll - 1) / voll); S.hieb[c] = (u8)h;
#endif
  r = h > 170 ? 3 : h > 85 ? 2 : 1; if (r > (S.b[c] >> 3 & 3)) { S.b[c] = (u8)((S.b[c] & ~24) | r << 3); melde(ST_E_RISS, 0, c, S.last[c]); }
  neu(c); stoeren(); return 0;
}
static u8 rand(u16 c, u8 r) {   /* liegt hinter der Seite r noch das Raster? */
  u8 x = c % NX, z = c / NX % ST_NZ;
  return r == ST_XM ? x > 0 : r == ST_XP ? x < NX - 1 : r == ST_ZM ? z > 0 : r == ST_ZP ? z < ST_NZ - 1 : r == ST_UNTEN ? c >= L : c < N - L;
}
static const s16 SCHR[6] = {-1, 1, -NX, NX, -L, L};
void st_treffer(u16 c, u8 r, u16 e) {
  while (c < N && e) { e = schlag(c, e) >> 1; if (r > 5 || !rand(c, r)) return; c = (u16)(c + SCHR[r]); }
}
void st_sprengung(u16 c, u8 rh, u16 energie) {
  static const u8 W2[] = {0, 2, 3, 3, 4, 4, 5, 5, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 11, 12, 12, 12};  /* 2*Wurzel, gerundet */
  s16 x0 = c % NX, z0 = c / NX % ST_NZ, y0 = c / L, x, y, z, r = (s16)((rh + 1) >> 1); u16 je; if (!rh || c >= N) return;
  je = energie / rh;
#define AB(m) (r > (m) ? -(m) : -r)
#define BIS(m) (r > (m) ? (m) : r)
  for (y = AB(y0); y <= BIS(ST_NY - 1 - y0); y++) for (z = AB(z0); z <= BIS(ST_NZ - 1 - z0); z++) for (x = AB(x0); x <= BIS(NX - 1 - x0); x++) {
    u16 q = (u16)(x * x + y * y + z * z), a; if (4 * q >= (u16)rh * rh) continue;
    a = q <= 36 ? W2[q] : (u16)rh - 1; if (a >= rh) a = rh - 1;
    schlag(ST_IDX(x0 + x, y0 + y, z0 + z), je * (rh - a));
  }
}
void st_trennen(u16 c, u8 r) {
  u16 o = c; u8 fu = r >> 1; if (c >= N || r > 5 || !(S.b[c] & B_STOFF)) return;
  if (r != ST_UNTEN && !rand(c, r)) return;
  if (r < 4 && !(r & 1)) o = (u16)(c + SCHR[r]);
  if (r == ST_OBEN) o = c + L;
  if ((FZ(o) >> (2 * fu) & 3) == 2) { reisse(o, fu); neu(o); stoeren(); }
}
void st_auflast(u16 c, u16 g, u8 t) {
  u8 i, m = 0; if (c >= N) return;
  if (!t) { for (i = 0; i < ST_AUFLASTEN; i++) if (S.al[i].dauer == 255 && S.al[i].zelle == c) { S.al[i].dauer = 0; S.arbeit = 1; } return; }      /* Dauerlast zuruecknehmen */
  for (i = 0; i < ST_AUFLASTEN; i++) { if (!S.al[i].dauer) { m = i; break; } if (S.al[i].gewicht < S.al[m].gewicht) m = i; }
  if (S.al[m].dauer && S.al[m].gewicht >= g) return;
  S.al[m].zelle = c; S.al[m].gewicht = g; S.al[m].dauer = t; S.al[m].neu = 5; S.arbeit = 1; S.gemeldet = 0;
}

/* ---- Lesen ---- */
u8 st_zelle(u16 c) { return c < N ? S.b[c] & B_STOFF : 0; }
u8 st_fugen(u16 c) {
  u8 o = 0; if (c >= N || !(S.b[c] & B_STOFF)) return 0;
  if (FZ(c - 1) & 3) o |= 1; if (FZ(c) & 3) o |= 2; if (FZ((s16)c - NX) & 12) o |= 4; if (FZ(c) & 12) o |= 8;
  if (FZ(c) & 0x30) o |= 16; if (c < N - L && FZ(c + L) & 0x30) o |= 32; return o;
}
u8 st_last(u16 c) { return c < N ? S.last[c] : 0; }
u8 st_riss(u16 c) { return c < N ? S.b[c] >> 3 & 3 : 0; }
/* Durchhang: Last mal Umweg zum Boden, nur Optik */
void st_verformung(u16 c, s8 *o) {
  u16 y, w; o[0] = o[1] = o[2] = 0; if (c >= N || !(S.b[c] & B_STOFF) || S.d[c] == 255) return;
  y = c / L + 1; w = S.d[c] > y ? S.d[c] - y : 0; if (w > 24) w = 24; o[1] = (s8)-(s16)(((u16)S.last[c] * w) >> 8);
}
u16 st_aenderung(void) { u16 c; for (c = S.neu_ab; c < N; c++) if (S.b[c] & B_NEU) { S.b[c] &= (u8)~B_NEU; S.neu_ab = c; return c; } S.neu_ab = N; return ST_KEINE; }
u32 st_bodenlast(void) { return S.boden >> FX; }
u8 st_ereignis(StEreignis *e) { if (!S.ev_n) return 0; *e = S.ev[S.ev_a]; if (++S.ev_a == EV) S.ev_a = 0; S.ev_n--; return 1; }

/* ---- Bruchstuecke ---- */
static u16 wurzel(u32 v) { u32 r = 0, b = (u32)1 << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (u16)r; }
#if ST_STAHLBAU
/* Hat diese Stahlstuetze deutlich vor der letzten nachgegeben? Dann neigt sich das Haus schon zu ihr hin, und sie ist kein Halt mehr */
SELTEN u8 zuerst(u16 c) {
  u8 i; u16 neu_ = 0, mein = 0; if ((S.b[c] & B_STOFF) != ST_STAHL) return 0;
  for (i = 0; i < ST_SEILE; i++) if (S.seil[i].an && beide(S.seil[i].px, S.seil[i].pz) >= SEIL_LENKT) return 0;      /* ein straffes Seil gibt die Richtung vor */
  for (i = 0; i < FUESSE; i++) { u16 g = S.fuss[i].gang & 0x7FFF, z = S.fuss[i].zelle; if (g > neu_) neu_ = g; if (S.fuss[i].gang & 0x8000 && z >= c && z % L == c % L && (!mein || g < mein)) mein = g; }
  return mein && neu_ > mein + VORHER;
}
/* Ein Seil am losen Stueck zieht es weiter: der Zug wirkt wie ein verschobener Schwerpunkt */
SELTEN void seil_zieht(s32 *kx, s32 *kz, u32 m) {
  u8 i; for (i = 0; i < ST_SEILE; i++) if (S.seil[i].an && S.b[S.seil[i].zelle] & B_WART) { s32 ho = (s32)(S.seil[i].zelle / L - S.u.q[0] / L) * 256; *kx += S.seil[i].px * ho / (s32)m; *kz += S.seil[i].pz * ho / (s32)m; }
}
#endif
HEISS u8 stueck(StStueck *s, const u8 stahl) {      /* wird zweimal eingesetzt: ohne Stahl faellt jede Frage danach schon beim Uebersetzen weg */
  (void)stahl;
  u16 c, n = 0, i; u32 m = 0, x = 0, y = 0, z = 0; u32 ax = 0, az = 0, sx = 0, sz = 0; u16 auf = 0, sei = 0, l; u8 x0 = 255, x1 = 0, z0 = 255, z1 = 0; s32 kx, kz, hx, hz, hy = 0; u8 r;
  if (S.hol != ST_KEINE || !S.lose || S.warte || S.phase != P_RUHE) return 0;
  for (c = S.hol_n; c < N; c++) if (S.b[c] & B_LOSE) break;
  if (c == N) { S.lose = 0; S.hol_n = 0; return 0; }
  S.hol_n = c; S.u.q[n++] = c; S.b[c] = (S.b[c] & (u8)~B_LOSE) | B_WART;
  for (i = 0; i < n; i++) {
    u8 g, f, o, cx, cz, cy; c = S.u.q[i]; g = ST_STOFF[S.b[c] & B_STOFF].gewicht; f = FZ(c); cy = c / L; l = c - (u16)cy * L; cx = l % NX; cz = l / NX;
    m += g; x += g * cx; y += g * cy; z += g * cz; ST_Z(besuche, 1); ST_Z(bindungen, 6); ST_Z(mult, 3);
    o = cy ? S.b[c - L] : 1;
    if (o & B_STOFF && !(o & (B_LOSE | B_WART)) STAHL(&& !(stahl && zuerst(c)))) { auf++; ax += cx; az += cz; if (cx < x0) x0 = cx; if (cx > x1) x1 = cx; if (cz < z0) z0 = cz; if (cz > z1) z1 = cz; }
#define NIMM(nn) { S.b[nn] = (S.b[nn] & (u8)~B_LOSE) | B_WART; S.u.q[n++] = (nn); }
    /* Nachbar lose und verbunden: gehoert dazu. Steht er noch, haengt das Stueck seitlich an ihm */
#define SEIT(bed, nn, fuge, dx, dz) if (bed) { o = S.b[nn]; if (o & B_LOSE) { if (fuge) NIMM(nn) } else if (o & B_STOFF && !(o & B_WART)) { sei++; sx += 2 * cx + 1 + (dx); sz += 2 * cz + 1 + (dz); } }
    SEIT(cx, c - 1, FZ(c - 1) & 3, -1, 0) SEIT(cx < NX - 1, c + 1, f & 3, 1, 0) SEIT(cz, c - NX, FZ((s16)c - NX) & 12, 0, -1) SEIT(cz < ST_NZ - 1, c + NX, f & 12, 0, 1)
    if (f & 0x30 && cy && S.b[c - L] & B_LOSE) NIMM(c - L) if (c < N - L && S.b[c + L] & B_LOSE && FZ(c + L) & 0x30) NIMM(c + L)
    if (i + 1 == n && n < KRUEMEL) {      /* Kruemel nehmen lose Nachbarn mit, damit weniger Koerper entstehen */
      u16 j; for (j = 0; j < n; j++) { u8 q; u16 v = S.u.q[j]; for (q = 0; q < 6; q++) if (rand(v, q) && S.b[(u16)(v + SCHR[q])] & B_LOSE) NIMM((u16)(v + SCHR[q])) } }
  }
  s->bloecke = n; s->masse = m; s->nummer = ++S.nummer;
  /* Orte in 1/256 Block */
  x = (x * 256 + m / 2) / m + 128; y = (y * 256 + m / 2) / m + 128; z = (z * 256 + m / 2) / m + 128;
  s->sx = (s16)x; s->sy = (s16)y; s->sz = (s16)z;
  if (auf) { hx = (s32)(ax * 256 / auf + 128); hz = (s32)(az * 256 / auf + 128); }
  else if (sei) { hx = (s32)(sx * 128 / sei); hz = (s32)(sz * 128 / sei); hy = (s32)y; }
  else { hx = (s32)x; hz = (s32)z; hy = (s32)y; }
  kx = (s32)x - hx; kz = (s32)z - hz;
  STAHL(if (stahl) seil_zieht(&kx, &kz, m);)
  l = wurzel((u32)(kx * kx + kz * kz)); ST_Z(div, 7);
  s->kx = s->kz = 0; s->kippt = 0;
  if (l > 12) {
    s->kx = (s8)(kx * 127 / l); s->kz = (s8)(kz * 127 / l); 
    if (auf) { s32 best = -100000000; for (i = 0; i < n; i++) { c = S.u.q[i]; r = c < L || (S.b[c - L] & B_STOFF && !(S.b[c - L] & (B_LOSE | B_WART))); STAHL(if (stahl && zuerst(c)) r = 0;) if (r) { s32 w; u16 q = c % L; w = (s32)(q % NX) * s->kx + (s32)(q / NX) * s->kz; if (w > best) { best = w; hy = (s32)(c / L) * 256; } } }
      /* Aussenkante des vordersten aufliegenden Blocks */
      best = best * 2 + (best > -100000000 ? 1 : 0); { s32 d = ((best - 1) * 128 + 128 * (betrag(s->kx) > betrag(s->kz) ? betrag(s->kx) : betrag(s->kz)) + 128 * (s->kx + s->kz) - hx * s->kx - hz * s->kz) / 127; hx += d * s->kx / 127; hz += d * s->kz / 127; }
      if (hx < x0 * 256) hx = x0 * 256; if (hx > x1 * 256 + 256) hx = x1 * 256 + 256; if (hz < z0 * 256) hz = z0 * 256; if (hz > z1 * 256 + 256) hz = z1 * 256 + 256;
      s->kippt = 1; }
  } else if (auf) hy = (s32)(S.u.q[0] / L) * 256;
  s->dx = (s16)hx; s->dy = (s16)hy; s->dz = (s16)hz;
  S.q_n = n; S.q_a = 0; S.hol = 0; melde(ST_E_GELOEST, 0, S.u.q[0], s->nummer);
  return 1;
}
STAHL(SELTEN u8 stueck_st(StStueck *s) { return stueck(s, 1); })
u8 st_stueck(StStueck *s) { STAHL(if (S.stahl) return stueck_st(s);) return stueck(s, 0); }
HEISS u8 stueck_block(StBlock *b, const u8 stahl) {
  u16 c; u8 t; (void)stahl; if (S.hol == ST_KEINE) return 0;
  while (S.q_a < S.q_n) { c = S.u.q[S.q_a++]; if (!(S.b[c] & B_STOFF)) continue; b->zelle = c; b->stoff = S.b[c] & B_STOFF; t = S.topo; weg_(c); STAHL(if (stahl) stahl_weg(c);) S.topo = t; S.lose--; return 1; }
  S.hol = ST_KEINE; if (!S.lose) S.hol_n = 0;
  return 0;
}
STAHL(SELTEN u8 stueck_block_st(StBlock *b) { return stueck_block(b, 1); })
u8 st_stueck_block(StBlock *b) { STAHL(if (S.stahl) return stueck_block_st(b);) return stueck_block(b, 0); }
void *st_zustand(u32 *g) { *g = sizeof S; return &S; }
#if ST_STAHLBAU

/* ---- Stahlbau: Aufrufe von aussen ---- */
u8 st_stab(u16 a, u16 b, u8 art) {
  u8 i, fuss = 0; StStab *s; s16 dx, dz, dy; u32 l2; u16 len, k; if (a >= N || b >= N || art >= ST_STABARTEN) return 255;
  if (a / L < b / L) { u16 t = a; a = b; b = t; }
  dy = (s16)(a / L - b / L); dx = (s16)((s16)(b % NX) - (s16)(a % NX)); dz = (s16)((s16)(b / NX % ST_NZ) - (s16)(a / NX % ST_NZ));
  if (!dy || !(S.b[a] & B_STOFF)) return 255;
  if (!(S.b[b] & B_STOFF)) { if (b >= L || art != ST_STUETZE) return 255; fuss = ST_S_FUSS; }
  for (i = 0; i < ST_STAEBE && S.stab[i].zu; i++) { }
  if (i == ST_STAEBE) return 255;
  s = &S.stab[i]; leer(s, sizeof *s); s->a = a; s->b = b; s->dx = (s8)dx; s->dz = (s8)dz; s->dy = (u8)dy; s->art = art; s->zu = (u8)(ST_S_DA | fuss); s->voll = 256;
  l2 = (u32)(dx * dx + dy * dy + dz * dz); len = wurzel(l2 << 12);                          /* 1/64 Block */
  { u32 z = ((u32)STAB[art][0] << FX) * (u32)dy, d = STAB[art][1]; k = (u16)(STAB[art][2] / l2); if (k < d) d = k; d = (d << FX) * (u32)dy;
    s->kz = z ? ((u32)len << 14) / z : 0; s->kd = d ? ((u32)len << 14) / d : 0; }             /* Ausnutzung = Kraft * k / 2^13 */
  { u16 q = wurzel((u32)(dx * dx + dz * dz) << 8);                                            /* 1/16 Block */
    s->hx = (s16)(dx * 256 / dy); s->hz = (s16)(dz * 256 / dy); s->qv = q ? (u16)((u16)dy * 4096u / q) : 0; }   /* waagerecht je senkrecht und umgekehrt, 1/256 */
  FZ(a) |= FS; if (!fuss) FZ(b) |= FS; if (i >= S.stab_n) S.stab_n = (u8)(i + 1);
  S.stahl |= 2; S.topo = 1; stoeren(); return i;
}
void st_stab_weg(u8 i) { if (i < ST_STAEBE && S.stab[i].zu) { stab_los(i); stoeren(); } }
u8 st_stab_brennen(u8 i, u8 m) {
  StStab *s; if (i >= ST_STAEBE || !S.stab[i].zu) return 1; s = &S.stab[i];
  if (s->schnitt + m >= 255) { u32 v = (u32)betrag(s->n) << FX; melde(ST_E_STAB_REISST, 0, s->a, i); stab_los(i); if (v > (64u << FX)) ruck(v); stoeren(); return 1; }
  s->schnitt = (u8)(s->schnitt + m); s->voll = (u16)(65535u / (256u - s->schnitt)); S.arbeit = S.nochmal = 1; return 0;
}
const StStab *st_stab_lesen(u8 i) { return i < ST_STAEBE && S.stab[i].zu ? &S.stab[i] : 0; }
void st_seil(u8 i, u16 c, s16 px, s16 pz, s16 ab) {
  Seil *q; if (i >= ST_SEILE) return; q = &S.seil[i];
  if (c >= N || !(S.b[c] & B_STOFF) || !(px || pz || ab)) { if (q->an) { q->an = 0; S.arbeit = S.nochmal = 1; S.gemeldet = 0; } return; }
  if (!q->an || q->zelle != c) q->schaden = 0;
  q->zelle = c; q->px = px; q->pz = pz; q->ab = ab; q->an = 1; S.stahl |= 2; S.arbeit = S.nochmal = 1; S.gemeldet = 0;
}
u8 st_seil_fest(u8 i) { return i < ST_SEILE && S.seil[i].an; }
#endif
