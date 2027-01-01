/* Bruchlast: Statikkern fuer SNES mit SA-1, Schnittstelle kern/include/statik.h.
   Reduzierte Form des gemeinsamen Kerns (Lastfluss lagenweise abwaerts). Was anders ist, steht in LIESMICH.md.
   Diese Datei ist das Mass: Der Assembler in heiss.py muss Bit fuer Bit dasselbe liefern.
   Regeln: alle Zahlen 16 Bit ausser an den mit s32 markierten Stellen; Rundung immer zur Null, sonst faellt gespiegelt anders. */
#include "statik.h"
#include "plan_kern.h"
#ifdef __CALYPSI__
#define RAM(a) ((u8 *)(a))
#define const const __far
#include "stoffe.h"
#undef const
#define TAB static const __far
extern s32 mul16(s16 a, s16 b);
extern s16 div16(s16 a, u16 b);          /* a / b, zur Null, b < 32768 */
extern void kopie(u16 ziel, u16 quelle, u16 n);      /* n Byte in Bank $41, Blockbefehl */
#define KOPIE(z, q) kopie(z, q, 2 * NX)
#else
#include "stoffe.h"
#define TAB static const
static u8 speicher_[ST_PROFIL == ST_PROFIL_SNES ? 0x10000 : 0x60000] __attribute__((aligned(8)));
#define RAM(a) (speicher_ + (a))
u8 *kern_speicher(void) { return speicher_; }
static s32 mul16(s16 a, s16 b) { return (s32)a * b; }
static s16 div16(s16 a, u16 b) { return (s16)(a / (s32)b); }
#define KOPIE(z, q) __builtin_memcpy(RAM(z), RAM(q), 2 * NX)
#endif
#ifdef __CALYPSI__
#define INNEN              /* damit der Pruefstand sie messen und der Assembler sie ersetzen kann */
#else
#define INNEN static
#endif
#ifndef BL_ASM
#define BL_ASM 0
#endif
#ifdef ST_ZAEHLEN
StZaehler st_zaehler;
#endif
#define NX ST_NX
#define NY ST_NY
#define NZ ST_NZ
#define W16(a) (*(u16 *)RAM(a))
#define S16(a) (*(s16 *)RAM(a))
#define B8(a)  (*RAM(a))
/* bleibende Felder je Zelle */
#define B(i)   B8(A_FELD(0) + (i))         /* Bit 0-2 Stoff, 3-4 Riss, 5 neu, 7 lose */
#define F(i)   B8(A_FELD(0) + 1 + (i))     /* Fugen, siehe J_ */
#define HB(i)  B8(A_FELD(1) + (i))         /* gesammelte Trefferenergie */
#define SU(i)  B8(A_FELD(1) + 1 + (i))     /* Schaden der Fuge nach unten */
#define SCHX(i) B8(A_FELD(2) + (i))
#define SCHZ(i) B8(A_FELD(2) + 1 + (i))
#define LAST(i) B8(A_FELD(3) + (i))
#define NEU(i) B8(A_FELD(3) + 1 + (i))
#define HG(i)  S16(A_FELD(4) + (i))        /* was unten an dieser Zelle haengt */
#define WEG(i) B8(A_FELD(5) + (i))         /* wohin die Last geht: Bit r = Richtung r; Bit 6 fest, Bit 7 schon in einer Scheibe */
/* je Saeule, gelten fuer die laufende Lage */
#define FK(k)  S16(A_SCH(0) + (k))
#define MX(k)  S16(A_SCH(1) + (k))
#define MZ(k)  S16(A_SCH(2) + (k))
#define SM(r, k) S16(A_SCH(3 + (r)) + (k))    /* Schnitt nach +x / +z: Moment, Querkraft, Hoehe, Tragfaehigkeiten */
#define SV(r, k) S16(A_SCH(5 + (r)) + (k))
#define SN(r, k) W16(A_SCH(7 + (r)) + (k))
#define CM(r, k) W16(A_SCH(9 + (r)) + (k))
#define CV(r, k) W16(A_SCH(11 + (r)) + (k))
/* Bitreihen: Bit x+1, Reihe r = (y+1)*16 + (z+1) */
#define BR(n, r) (*(Reihe *)RAM(A_BIT(n) + (r) * (u16)sizeof(Reihe)))
#define OCC(r) BR(0, r)
#define GLA(r) BR(1, r)
#define JX(r)  BR(2, r)
#define JZ(r)  BR(3, r)
#define JU(r)  BR(4, r)                    /* Fuge nach unten traegt (heil oder gerissen) */
#define JW(r)  BR(5, r)                    /* ... heil, nimmt auch Zug auf */
#define FE(r)  BR(6, r)                    /* steht senkrecht bis zum Boden */
#define GE(r)  BR(7, r)                    /* hat einen Weg zum Boden */
#define FR(r)  BR(8, r)                    /* Front der Suche */
#define FN(r)  BR(9, r)
#define TR(r)  (GE(r) & (Reihe)~GLA(r))
#define REIHE(y, z) ((u16)(((y) + 1) << 4 | ((z) + 1)))
#define IDX(r, x) ((u16)((r) * SZ + (x) * SX))      /* x schon um 1 verschoben */
enum { J_X = 1, J_XG = 2, J_Z = 4, J_ZG = 8, J_U = 16, J_UH = 32, J_UG = 64 };   /* da, Gelenk; unten: da, heil, Gelenk */
enum { M_FEST = 64, M_SCH = 128 };
#define LI(p) W16(A_LI + (p) * 2)
#define KL(p) W16(A_KL + (p) * 2)
#define STL(p) W16(A_ST + (p) * 2)
#define NL(p) W16(A_NL + (p) * 2)
#define VL(p) B8(A_VL + (p))
#define UE(p) W16(A_UE + (p) * 4)
#define US(p) W16(A_UE + 2 + (p) * 4)
/* Tabellen im RAM: je Fugenart * 2 */
#define T_MOM(t)   W16(A_TAB + (t) * 2)
#define T_SCHUB(t) W16(A_TAB + 16 + (t) * 2)
#define T_ZUG(t)   W16(A_TAB + 32 + (t) * 2)
#define K_DRUCK(t) S16(A_TAB + 48 + (t) * 2)      /* 131072 / Festigkeit */
#define K_ZUG(t)   S16(A_TAB + 64 + (t) * 2)
#define K_SCHUB(t) S16(A_TAB + 80 + (t) * 2)
#define K_MOM(t)   S16(A_TAB + 96 + (t) * 2)
#define T_ART(a, b) W16(A_TAB + 128 + ((u16)((a) << 3 | (b)) << 1))   /* Fugenart zweier Stoffe */
#define T_GEW(a)   W16(A_TAB + 256 + (a) * 2)
#define B_STOFF 7
#define B_NEU 32
#define B_LOSE 128
#define LOSE(v) ((u8)(v) > 127)   /* oberstes Bit; nicht "v & 128": Calypsi 5.19 prueft bei ausgelagerten u8 das Nachbarbyte */
#define EV 32
enum { P_RUHE, P_HAENG, P_A, P_B, P_C, P_SCHLUSS };
/* Stellwerte */
#define E_SEIT 3        /* so weit darf Last in der eigenen Lage seitlich laufen, bevor sie nach unten ausweicht */
#define TICKS 16
#define KNAPP 6
#define STOSS 2
#define GROB 2047
#define KETTE 225
#define ENTL 150
#define WUCHT 96
#define WUCHT_NAH 3
#define WUCHT_ALLE 5    /* solange der Rest nachfedert, wird alle so viele Ticks neu gerechnet */
#define KRUEMEL 8

typedef struct { u16 zelle, gewicht; u8 dauer, neu; } Auflast;
typedef struct {
  u16 li[NY + 1], ke[NY], kn[NY], hl[NY + 1], hl_e[NY + 1], vl, vl_e, lo_e;       /* KL liegt je Lage fest bei y * ST_LAGE, ke = Ende, kn = Zellen beim Suchen */
  u16 ue_n, akt_n, mx, p, nl_n, bloecke, lose;
  u8 haengt, wucht, wx0, wx1, wz0, wz1;                 /* bis hier kennt der Assembler die Lage */
  u16 nummer, hol, hol_n, q_n, seit, p2_;
  s32 boden, bodenneu;
  u8 topo, arbeit, gemeldet, phase, folge, schmutz[NY], ev_a, ev_n, stoss;
  s8 y; s16 bx, bz;               /* Ergebnis von loese() */
  Auflast al[ST_AUFLASTEN];
  StEreignis ev[EV];
  u8 stoff_i; u16 su_n, su_p, auf, sei; u32 su_m, su_x, su_y, su_z, ax, az, ssx, ssz; u8 x0, x1, z0, z1;      /* Suche eines Bruchstuecks, ueber mehrere Ticks teilbar */
} Zustand;
#define S (*(Zustand *)RAM(A_S))

/* ---- Kleinkram ---- */
static u16 zu_i(u16 c) { u16 y = 0, z = 0; while (c >= ST_LAGE) { c -= ST_LAGE; y += SY; } while (c >= NX) { c -= NX; z += SZ; } return y + z + c * 2 + SY + SZ + SX; }
static u16 zu_c(u16 i) { u16 y = i / SY - 1, z = i % SY / SZ - 1, x = i % SZ / 2 - 1; return ST_IDX(x, y, z); }
#define YY(i) ((u16)((i) / SY - 1))
#define COL(i) ((u16)((i) % SY))
static u16 betrag(s16 v) { return v < 0 ? -v : v; }
static s16 ab8(s32 v) { return v < 0 ? -(s16)((u32)-v >> 8) : (s16)(v >> 8); }      /* / 256 zur Null */
static s16 mitte(s16 m, u16 g) { return betrag(m) < 2048 ? div16(m * 16, g) : div16(m * 8, g) * 2; }      /* Schwerpunkt der Halte in 1/16 */
static s16 teil(s16 b) { s16 q = (s16)(mul16(b < 0 ? -b : b, 684) >> 16); return b < 0 ? -q : q; }
static s16 deckel(s32 v) { return (s16)(v > 30000 ? 30000 : v < -30000 ? -30000 : v); }
static s16 plus(s16 a, s16 b) { s32 v = (s32)a + b; return (s16)(v > 32767 ? 32767 : v < -32768 ? -32767 : v); }
static void melde(u8 art, u8 r, u16 i, u16 w) {
  StEreignis *e; u8 n;
  if (S.ev_n == EV) { if (++S.ev_a == EV) S.ev_a = 0; S.ev_n--; }
  n = S.ev_a + S.ev_n++; if (n >= EV) n -= EV;
  e = &S.ev[n]; e->art = art; e->richtung = r; e->zelle = art == ST_E_RUHE ? 0 : zu_c(i); e->wert = w;
}
static void neu(u16 i) { if (!(B(i) & B_NEU)) { B(i) |= B_NEU; NL(S.nl_n) = i; S.nl_n++; } }
static u8 gelenk(u8 a, u8 b) { return a != b && (a == ST_HOLZ || b == ST_HOLZ || a == ST_GLAS || b == ST_GLAS); }
static u16 art(u16 i, u16 o) { return T_ART(B(i) & B_STOFF, B(o) & B_STOFF); }
static u16 art_unten(u16 i) { return i < 2 * SY ? ST_F_BODEN : art(i, i - SY); }
/* 128 * a / b, hoechstens GROB */
static u16 anteil(u16 a, u16 b) {
  if (!b) return a ? GROB : 0;
  while (b >= 256) { a >>= 1; b >>= 1; }
  while (b < 128 && a < 16384) { a <<= 1; b <<= 1; }
  if (a >= (b << 4)) return GROB;
  ST_Z(div, 1);
  if (a < (b << 1)) return (u16)div16((s16)(a << 6), b) << 1;
  return (u16)div16((s16)(a << 3), b) << 4;
}
/* 128 * v / Festigkeit ueber den Kehrwert */
static u16 quot(u16 v, s16 kehr) { s32 q; if (v > 32767) v = 32767; q = mul16((s16)v, kehr) >> 10; ST_Z(mult, 1); return q > GROB ? GROB : (u16)q; }
static u16 beide(s16 x, s16 z) { u16 a = betrag(x), b = betrag(z); return a > b ? a + (b >> 2) + (b >> 3) : b + (a >> 2) + (a >> 3); }

/* ---- Bloecke und Fugen aendern ---- */
static void bits_weg(u16 i) {
  u16 r = i / SZ; Reihe m = (Reihe)~((Reihe)1 << (i % SZ / 2));
  OCC(r) &= m; GLA(r) &= m; JX(r) &= m; JX(r) &= (Reihe)(m >> 1 | (Reihe)1 << (sizeof(Reihe) * 8 - 1)); JZ(r) &= m; JZ(r - 1) &= m; JU(r) &= m; JW(r) &= m; JU(r + 16) &= m; JW(r + 16) &= m;
}
static void weg(u16 i) {
  B(i) &= B_NEU; neu(i); F(i) = 0; HB(i) = SU(i) = SCHX(i) = SCHZ(i) = LAST(i) = 0;
  F(i - SX) &= ~(J_X | J_XG); F(i - SZ) &= ~(J_Z | J_ZG); F(i + SY) &= ~(J_U | J_UH | J_UG);
  bits_weg(i); S.topo = 1; S.schmutz[YY(i)] = 1;
}
/* fu: 0 = +x, 1 = +z, 2 = unten */
static void reisse(u16 i, u8 fu) {
  u16 r = i / SZ; Reihe m = (Reihe)~((Reihe)1 << (i % SZ / 2)); u8 f = F(i);
  if (fu == 0) { if (!(f & J_X)) return; F(i) = f & ~(J_X | J_XG); JX(r) &= m; SCHX(i) = 0; }
  else if (fu == 1) { if (!(f & J_Z)) return; F(i) = f & ~(J_Z | J_ZG); JZ(r) &= m; SCHZ(i) = 0; }
  else { if (!(f & J_U)) return; SU(i) = 0; JW(r) &= m; if (f & J_UH) F(i) = f & ~J_UH; else { F(i) = f & ~(J_U | J_UG); JU(r) &= m; } }
  S.topo = 1; if (fu < 2) S.schmutz[YY(i)] = 1; melde(ST_E_BRUCH, fu == 0 ? ST_XP : fu == 1 ? ST_ZP : ST_UNTEN, i, 0);
}

/* ---- Wege: in Bitreihen. Je Lage zuerst, was senkrecht bis zum Boden steht, dann ringsum Schritt fuer Schritt ---- */
static u16 anhaengen(u16 n, u16 r, Reihe m, Reihe xm, Reihe xp, Reihe zm, Reihe zp, u8 rest) {
  u16 i = r * SZ + SX; Reihe b = 2;
  for (m &= (Reihe)~(Reihe)1; m >= b && b; b <<= 1, i += SX) if (m & b) { u8 w = rest; if (xm & b) w |= 1; if (xp & b) w |= 2; if (zm & b) w |= 4; if (zp & b) w |= 8; LI(n) = i; n++; WEG(i) = w; ST_Z(besuche, 1); }
  return n;
}
#if BL_ASM
extern u16 breite(u16 n, u16 y, u16 seit);
#else
static u16 breite(u16 n, u8 y, u8 seit) {          /* Front FR seitlich ausbreiten; seit: nach so vielen Schritten darf Last auch nach unten */
  u8 z, e = 0, mehr; u16 r0 = REIHE(y, 0);
  for (;;) {
    mehr = 0;
    if (e == seit) { u16 r = r0; for (z = 0; z < NZ; z++, r++) { Reihe o = OCC(r) & (Reihe)~GE(r) & JU(r) & GE(r - 16); if (seit != 254) o &= (Reihe)~GLA(r - 16); if (o) { GE(r) |= o; FR(r) |= o & (Reihe)~GLA(r); n = anhaengen(n, r, o, 0, 0, 0, 0, 1 << ST_UNTEN); mehr = 1; } } seit = seit == 254 ? 255 : 254; }      /* 254: jetzt darf auch Glas darunter tragen */
    { u16 r = r0; ST_Z(bindungen, NZ);
      for (z = 0; z < NZ; z++, r++) {
        Reihe o = OCC(r) & (Reihe)~GE(r), xm, xp, zm, zp, m; FN(r) = 0; if (!o) continue;
        xm = (Reihe)((FR(r) & JX(r)) << 1) & o; xp = FR(r) >> 1 & JX(r) & o; zm = FR(r - 1) & JZ(r - 1) & o; zp = FR(r + 1) & JZ(r) & o;
        m = xm | xp | zm | zp; if (m) { FN(r) = m; n = anhaengen(n, r, m, xm, xp, zm, zp, 0); mehr = 1; } } }
    { u16 r = r0; for (z = 0; z < NZ; z++, r++) { Reihe m = FN(r); GE(r) |= m; FR(r) = m & (Reihe)~GLA(r); } }
    e++;
    if (!mehr) { if (seit == 255) return n; e = seit; }     /* seitlich geht nichts mehr: jetzt nach unten */
  }
}
#endif
#if BL_ASM
extern Reihe wege_a(void);
#else
static Reihe wege_a(void) {                            /* was von unten her steht */
  u8 y, z; u16 n = 0, r; Reihe offen = 0;
  for (y = 0; y < NY; y++) {
    S.li[y] = n; r = REIHE(y, 0);
    for (z = 0; z < NZ; z++, r++) {
      Reihe f = OCC(r) & JU(r); if (y) f &= FE(r - 16) & (Reihe)((Reihe)~GLA(r - 16) | GLA(r));
      FE(r) = f; GE(r) = f; FR(r) = f & (Reihe)~GLA(r); if (f) n = anhaengen(n, r, f, 0, 0, 0, 0, 1 << ST_UNTEN | M_FEST);
    }
    n = breite(n, y, E_SEIT);
    r = REIHE(y, 0); for (z = 0; z < NZ; z++, r++) offen |= OCC(r) & (Reihe)~GE(r);
  }
  S.li[NY] = n; return offen;
}
#endif
INNEN void wege(void) {
  u8 y, z, nochmal; u16 n, r; Reihe offen = wege_a(); n = S.li[NY];
  S.vl = S.vl_e = n; S.haengt = 0; S.lose = 0;
  S.lo_e = n; if (!offen) return;
  /* Haengendes: von oben nach unten, Traeger ist die Zelle darueber */
  for (y = NY; y--;) {
    S.hl[y] = n; if (y == NY - 1) { S.hl_e[y] = n; continue; }
    offen = 0; r = REIHE(y, 0);
    for (z = 0; z < NZ; z++, r++) { Reihe o = OCC(r) & (Reihe)~GE(r) & JW(r + 16) & GE(r + 16); FR(r) = o & (Reihe)~GLA(r); if (o) { offen = 1; GE(r) |= o; n = anhaengen(n, r, o, 0, 0, 0, 0, 1 << ST_OBEN); S.haengt = 1; } }
    if (offen) n = breite(n, y, 255);
    S.hl_e[y] = n;
  }
  /* Was auf Haengendem steht oder sonst verschlungen ist: nur Gewicht und Zug, Druck, Schub zum naechsten Halt, keine Momente. Glas haelt hier nichts */
  S.vl = n;
  do {
    nochmal = 0;
    for (y = 0; y < NY; y++) for (r = REIHE(y, 0), z = 0; z < NZ; z++, r++) {
      Reihe o = OCC(r) & (Reihe)~GE(r), g, m; u8 q; if (!o) continue;
      for (q = 0; q < 6; q++) {
        if (q == 0) g = (Reihe)((TR(r) & JX(r)) << 1); else if (q == 1) g = TR(r) >> 1 & JX(r); else if (q == 2) g = TR(r - 1) & JZ(r - 1); else if (q == 3) g = TR(r + 1) & JZ(r); else if (q == 4) g = y ? TR(r - 16) & JU(r) : 0; else g = TR(r + 16) & JW(r + 16);
        g &= o; if (!g) continue; o &= (Reihe)~g; GE(r) |= g; nochmal = 1; S.haengt = 1;
        { u16 i = r * SZ + SX; for (m = 2; m && m <= g; m <<= 1, i += SX) if (g & m) { WEG(i) = 0; LI(n) = i; VL(n - S.vl) = q; n++; } }
      } }
  } while (nochmal);
  S.vl_e = n;
  for (y = 0; y < NY; y++) for (r = REIHE(y, 0), z = 0; z < NZ; z++, r++) { Reihe o = OCC(r) & (Reihe)~GE(r), b; u16 i = r * SZ + SX; if (o) for (b = 2; b && b <= o; b <<= 1, i += SX) if (o & b) { B(i) |= B_LOSE; LI(n) = i; n++; S.lose++; } }
  S.lo_e = n;
}
/* Scheiben: in einer Lage biegesteif verbundene Zellen. Nur Lagen, in denen sich etwas geaendert hat. KL: letzte Zelle einer Scheibe hat Bit 0 */
#define REIN(bed, ziel) if (bed) { o = ziel; if (!LOSE(WEG(o))) { WEG(o) |= M_SCH; KL(n) = o; n++; } }
#if BL_ASM
extern void scheiben_finden(u8 y);
#else
INNEN void scheiben_finden(u8 y) {
  u16 a = (u16)y * ST_LAGE, n = a, p, e = S.li[y + 1]; u16 q;
  /* Reihenfolge der Zellen in LI haengt von den Wegen ab, die der Scheiben nur von der Lage: deshalb ueber die Reihen suchen */
  for (p = S.li[y]; p < e; p++) WEG(LI(p)) &= (u8)~M_SCH;
  for (p = S.li[y]; p < e; p++) {
    u16 s = LI(p); if (LOSE(WEG(s))) continue;
    WEG(s) |= M_SCH; KL(n) = s; q = n++;
    while (q < n) {
      u16 i = KL(q), o; u8 f = F(i); q++; ST_Z(besuche, 1); ST_Z(bindungen, 4);
      REIN((f & (J_X | J_XG)) == J_X, i + SX) REIN((F(i - SX) & (J_X | J_XG)) == J_X, i - SX) REIN((f & (J_Z | J_ZG)) == J_Z, i + SZ) REIN((F(i - SZ) & (J_Z | J_ZG)) == J_Z, i - SZ)
    }
    KL(n - 1) |= 1;
  }
  S.ke[y] = n; S.kn[y] = e - S.li[y];
}
#endif

/* ---- Bruchmass ---- */
static void mass(u16 i, u8 fu, u16 o, u16 u) {        /* Fuge fu von i, Gegenblock o (0 = Boden); 128 = Grenze */
  u8 v = HB(i), w; if (o) { w = HB(o); if (w > v) v = w; }
  if (v) { w = v > 63 ? 255 : v << 2; u += (u16)(mul16((s16)u, w) >> 10); ST_Z(mult, 1); }     /* angeschlagen: bis 1/4 schwaecher */
  w = u > 255 ? 255 : (u8)u;
  if (w > NEU(i)) NEU(i) = w; if (w > NEU(o)) NEU(o) = w;       /* o = 0: Randzelle, die liest keiner */
  if (u <= 128) return;
  if (u > GROB) u = GROB; if (u > S.mx) S.mx = u;
  if (S.ue_n < UE_MAX) { UE(S.ue_n) = i | (fu & 1); US(S.ue_n) = u | (fu >> 1) << 15; S.ue_n++; }
}
static void schnitt(u16 kr, u8 y) {                   /* Fugen uebereinander tragen wie ein Balken: n mal die Summe der Momente */
  u8 r = kr & 1, n, j; u16 k = kr & ~1u, s = r ? SZ : SX, u, w, i, c; n = SN(r, k); SN(r, k) = 0;
  c = CM(r, k); u = 0; for (j = 0; j < n; j++) u += c;
  u = anteil(betrag(SM(r, k)), u); w = anteil(betrag(SV(r, k)), CV(r, k)); if (w > u) u = w; ST_Z(bindungen, n);
  if (u < 8) return;
  i = k + (y + n) * SY;                                /* oberste Fuge zuerst: ueber dem Halt liegt dort der Zug */
  for (; n; n--, i -= SY) { mass(i, r, i + s, u); u -= u >> 3; }
}

/* ---- Eine Lage, Teil 1: Last sammeln und seitlich zum Halt tragen ---- */
#if BL_ASM
extern void lage_last(u16 a, u16 e, u16 mit_haeng);     /* u16: 8-Bit-Argumente legt Calypsi auf den Stapel */
#else
INNEN void lage_last(u16 a, u16 e, u8 mit_haeng) {
  u16 p;
  for (p = a; p < e; p++) {
    u16 i = LI(p), k = COL(i); s16 g = T_GEW(B(i) & B_STOFF); ST_Z(besuche, 1);
    if (S.wucht) { u16 x = k % SZ, z = k / SZ; if (x >= S.wx0 && x <= S.wx1 && z >= S.wz0 && z <= S.wz1) g += (s16)(mul16(g, S.wucht) >> 7); }
    FK(k) += g + (mit_haeng ? HG(i) : 0);
  }
}
#endif
#define AKT(n) W16(A_UE + UE_MAX * 4 + (n) * 2)       /* offene Schnitte: Saeule | Richtung */
#if BL_ASM
extern void lage_fluss(u16 a, u16 e);
#else
INNEN void lage_fluss(u16 a, u16 e) {                 /* setzt haengt Bit 1, wenn Gelenke im Spiel sind */
  u16 p; S.haengt &= ~2;
  for (p = e; p-- > a;) {
    u16 i = LI(p), k; u8 w = WEG(i) & 15, m, n, r; s16 V, X, Z; if (!w) continue;
    k = COL(i); n = 0; for (m = w; m; m &= m - 1) n++;
    V = FK(k); X = MX(k); Z = MZ(k); FK(k) = 0; MX(k) = MZ(k) = 0;
    if (n == 2) { V /= 2; X /= 2; Z /= 2; } else if (n == 3) { V = div16(V, 3); X = div16(X, 3); Z = div16(Z, 3); } else if (n == 4) { V /= 4; X /= 4; Z /= 4; }
    /* Der Rest der Teilung verfaellt (rund 5 % der Last): so faellt gespiegelt gebaut auch gespiegelt */
    ST_Z(bindungen, n);
    for (r = 0; r < 4; r++) if (w & 1 << r) {
      u8 q = r >> 1; u16 s = q ? SZ : SX, o = r & 1 ? k + s : k - s, ku = r & 1 ? k : o, iu = r & 1 ? i : i - s; u8 f = F(iu);
      s16 h = V / 2, bx = X, bz = Z, b;
      if (f & (q ? J_ZG : J_XG)) {                                        /* Gelenk: nur Querkraft; das Moment um den Nachbarn bleibt in der Scheibe */
        SV(q, ku) = V; S.haengt |= 2; if (q) bz = plus(bz, r & 1 ? -V : V); else bx = plus(bx, r & 1 ? -V : V);
        MX(k) = plus(MX(k), bx); MZ(k) = plus(MZ(k), bz);
      } else {
        if (!SN(q, ku)) { SN(q, ku) = 0x8000; AKT(S.akt_n) = ku | q; S.akt_n++; SM(q, ku) = 0; SV(q, ku) = 0; CM(q, ku) = 0; CV(q, ku) = 0; }   /* 0x8000: neu, noch ohne Lage */
        b = q ? bz : bx;
        if (r & 1) { SM(q, ku) = plus(SM(q, ku), plus(b, -h)); SV(q, ku) += V; b = plus(b, -V); } else { SM(q, ku) = plus(SM(q, ku), plus(b, h)); SV(q, ku) -= V; b = plus(b, V); }
        if (q) bz = b; else bx = b;
        MX(o) = plus(MX(o), bx); MZ(o) = plus(MZ(o), bz);
      }
      FK(o) += V;
    }
  }
}
#endif
#if BL_ASM
extern void lage_schnitte(u8 y);
#else
INNEN void lage_schnitte(u8 y) {                     /* offene Schnitte: diese Lage dazu, und geht es darunter weiter? */
  u16 j, n = 0;
  for (j = 0; j < S.akt_n; j++) {
    u16 kr = AKT(j), k = kr & ~1u, i = k + (y + 1) * SY, t; u8 r = kr & 1, da = r ? J_Z : J_X, g = r ? J_ZG : J_XG; u16 s = r ? SZ : SX;
    t = art(i, i + s); SN(r, k) = (SN(r, k) & 0x7fff) + 1; CM(r, k) += T_MOM(t); CV(r, k) += T_SCHUB(t); ST_Z(bindungen, 1);
    if (y && (F(i) & (J_UH | J_UG)) == J_UH && (F(i + s) & (J_UH | J_UG)) == J_UH && (F(i - SY) & (da | g)) == da) { AKT(n) = kr; n++; }
    else schnitt(kr, y);
  }
  S.akt_n = n;
}
#endif

/* ---- Teil 2: Hebelgesetz je Scheibe ---- */
typedef struct { u16 i; s8 x, z; u8 g, r; } Halt;  /* Ort in halben Bloecken ab Rastermitte; r: 0 unten, 1 oben, 2-5 Gelenk zur Seite, Ort ist dann der Nachbar */
#define HALTE (2 * ST_LAGE)
#define HA(n) (*(Halt *)RAM(A_TAB + 0x200 + (n) * 6))
#if !BL_ASM
static void lagerfuge(u16 i, s16 n, u16 m, u16 kipp) {
  u16 t = art_unten(i), u; u8 heil = (F(i) & J_UH) != 0; u16 o = i < 2 * SY ? 0 : i - SY;
  if (n < 0) { if (!heil) u = 0; else { u = quot(-n, K_ZUG(t)); if (m) u += quot(m, K_MOM(t)); } }
  else {
    u32 d = (u32)n + 6u * (u32)m; u = quot(d > 32767 ? 32767 : (u16)d, K_DRUCK(t));
    if (m) { u16 b = heil ? T_MOM(t) + (n >> 3) + (n >> 5) : (n >> 1) + 8, w = anteil(m, b); if (w > u) u = w; }
  }
  mass(i, 2, o, u > kipp ? u : kipp);
}
/* Kippt die ganze Scheibe ueber die Kante ihrer Auflager? QX, QZ: erstes Moment eines Viertels der Last, W das Viertel, cx, cz: Mitte der Halte in 1/16 */
static u16 kippt(u16 nh, s16 W, s32 QX, s32 QZ, s16 cx, s16 cz) {
  s32 ex = QX - mul16(W, cx) / 16, ez = QZ - mul16(W, cz) / 16, a = ex < 0 ? -ex : ex, b = ez < 0 ? -ez : ez, treib; s16 dx, dz, kante = -32000; u16 p, halt = 0; u8 l = 0;
  if (W <= 0 || a + b <= W - (W >> 3)) return 0;       /* Last weniger als einen halben Block neben der Mitte: kann nicht kippen */
  if (b > a) a = b;
  while (a >= 32) { a >>= 1; l++; }
  b = l ? (s32)1 << (l - 1) : 0; dx = (s16)(ex < 0 ? -((-ex + b) >> l) : (ex + b) >> l); dz = (s16)(ez < 0 ? -((-ez + b) >> l) : (ez + b) >> l);
  for (p = 0; p < nh; p++) { s16 q = (s16)mul16(HA(p).x, dx) + (s16)mul16(HA(p).z, dz); if (q > kante) kante = q; }
  ST_Z(mult, 4 * nh);
  { u16 m = betrag(dx); if (betrag(dz) > m) m = betrag(dz); kante += m - (m >> 3); }      /* die Kante traegt nicht bis ganz aussen: 1/16 Block weniger */
  treib = mul16((s16)(QX / 16), dx) + mul16((s16)(QZ / 16), dz) - (mul16(W, kante) / 16);
  if (treib <= 0) return 0;
  for (p = 0; p < nh; p++) if (HA(p).r == 0) { u16 i = HA(p).i; if (F(i) & J_UH) { u16 q = kante - (s16)mul16(HA(p).x, dx) - (s16)mul16(HA(p).z, dz); q = (u16)(mul16((s16)q, (s16)(T_ZUG(art_unten(i)) >> 3)) >> 4); halt = halt + q < halt ? 65535 : halt + q; } }
  /* halt steht in 1/128 (Zug/8, dann /16), treib in 1/64 */
  treib >>= 1; return anteil(treib > 65535 ? 65535 : (u16)treib, halt == 65535 ? halt : halt + 1);
}
static void loese(s32 ex, s32 ez, s32 xx, s32 zz, s32 xz);
INNEN void scheibe(u16 a, u16 e, u8 wo) {            /* wo: Bit der Halte in WEG, ST_UNTEN oder ST_OBEN */
  u16 p, nh = 0, risse = 0, fest = 0; s32 RX = 0, RZ = 0; s16 W = 0, W1 = 0; s32 VX = 0, VZ = 0; u16 G = 0, XX = 0, ZZ = 0; s16 XZ = 0, GX = 0, GZ = 0;
  for (p = a; p < e; p++) {
    u16 i = KL(p) & ~1u, k = COL(i); u8 w = WEG(i), r; s8 x, z;
    if (!(w & (1 << wo)) && !(w & 15 && S.haengt & 2)) continue;
    x = (s8)((s8)(k % SZ) - 1 - NX); z = (s8)((s8)(k / SZ * 2) - 1 - NZ);
    ST_Z(besuche, 1);
    if (w & 1 << wo) { Halt *h = &HA(nh); u8 g = w & M_FEST ? 4 : 1; s16 f = FK(k), v = f / 4, gx = x * g, gz = z * g; nh++; FK(k) = f - v; W1 += v; VX += mul16(v, x); VZ += mul16(v, z); h->i = i; h->x = x; h->z = z; h->g = g; h->r = wo == ST_OBEN; if (!(F(i) & J_UH)) risse = 1; fest = 1;
      W += f; G += g; GX += gx; GZ += gz; XX += gx * x; ZZ += gz * z; XZ += gx * z; RX += MX(k); RZ += MZ(k); ST_Z(mult, 2); }
    else for (r = 0; r < 4; r++) if (w & 1 << r && F(r & 1 ? i : i - (r > 1 ? SZ : SX)) & (r > 1 ? J_ZG : J_XG)) {
      Halt *h = &HA(nh); s8 hx = x, hz = z; if (r < 2) hx += r & 1 ? 2 : -2; else hz += r & 1 ? 2 : -2; nh++; h->i = i; h->x = hx; h->z = hz; h->g = 1; h->r = r + 2;
      G++; GX += hx; GZ += hz; XX += hx * hx; ZZ += hz * hz; XZ += hx * hz; if (w & 1 << r) { RX += MX(k); RZ += MZ(k); MX(k) = MZ(k) = 0; } }
  }
  if (!nh) return;
  if (nh == 1 && HA(0).r == 0) { u16 i = HA(0).i, k = COL(i); FK(k) = W; lagerfuge(i, W, beide(MX(k), MZ(k)), 0); return; }
  {
    s16 bx = 0, bz = 0, cx, cz, aq = 0; u16 kipp = 0; u8 runde; s16 mx, mz;
    /* Ein Viertel der Last verteilt sich starr ueber die Scheibe, drei Viertel bleiben, wo der Lastfluss sie hinbringt */
    RX = 2 * RX; RZ = 2 * RZ;
    { s32 EX = RX + VX, EZ = RZ + VZ;
    for (runde = 0; G; runde++) {
      s32 xx, zz, xz; u8 nochmal = 0;
      cx = mitte(GX, G); cz = mitte(GZ, G); aq = div16(W1 * 2, G) * 2; ST_Z(div, 5);
      if (!runde && fest && wo == ST_UNTEN) { kipp = kippt(nh, W1, RX / 4 + VX, RZ / 4 + VZ, cx, cz); }
{ s16 qx = (s16)((mul16(cx, cx) + 8) >> 4), qz = (s16)((mul16(cz, cz) + 8) >> 4), qm = (s16)(mul16(cx, cz) / 16);      /* um die gerundete Mitte, sonst wird der Rundungsfehler gross */
        xx = (s32)XX * 16 - mul16(GX, cx) * 2 + mul16(G, qx) + (s32)G * 5; zz = (s32)ZZ * 16 - mul16(GZ, cz) * 2 + mul16(G, qz) + (s32)G * 5; xz = (s32)XZ * 16 - mul16(GX, cz) - mul16(GZ, cx) + mul16(G, qm); }
      loese(EX - mul16(W1, cx) / 16, EZ - mul16(W1, cz) / 16, xx, zz, xz); bx = S.bx; bz = S.bz;
      if (!risse || runde == 5) break;
      for (p = 0; p < nh; p++) if (HA(p).r == 0 && HA(p).g) {
        Halt *h = &HA(p); u16 k = COL(h->i); s16 t; if (F(h->i) & J_UH) continue;
        t = ab8(mul16(bx, h->x * 16 - cx) + mul16(bz, h->z * 16 - cz)) + aq; if (h->g == 1) t = t / 4; ST_Z(mult, 2);
        if (FK(k) + t < 0) { s16 f = FK(k), gx = h->x * h->g, gz = h->z * h->g; FK(k) = 0; W1 += f; EX += mul16(f, h->x); EZ += mul16(f, h->z); G -= h->g; GX -= gx; GZ -= gz; XX -= gx * h->x; ZZ -= gz * h->z; XZ -= gx * h->z; h->g = 0; nochmal = 1; }
      }
      if (!nochmal) break;
    } }
    mx = teil(bx); mz = teil(bz);      /* Anteil, den der Block selbst als Moment traegt: g*b/6 */
    for (p = 0; p < nh; p++) {
      Halt *h = &HA(p); u16 i = h->i, k = COL(i); s16 t = 0, nx = 0, nz = 0;
      if (h->g) { t = ab8(mul16(bx, h->x * 16 - cx) + mul16(bz, h->z * 16 - cz)) + aq; nx = mx; nz = mz; if (h->g == 1) { t = t / 4; nx = mx / 4; nz = mz / 4; } ST_Z(mult, 2); }
      if (h->r == 0) { s16 f = FK(k) + t; if (f < 0 && !(F(i) & J_UH)) f = 0; FK(k) = f; MX(k) = nx; MZ(k) = nz; lagerfuge(i, f, beide(nx, nz), kipp); }
      else if (h->r == 1) { u16 o = i + SY, q = art(i, o); s16 f = FK(k) + t; mass(o, 2, i, quot(betrag(f), K_ZUG(q)) + quot(beide(nx, nz), K_MOM(q))); HG(o) += f; FK(k) = 0; MX(k) = MZ(k) = 0; }
      else { u8 r = h->r - 2, q = r >> 1; u16 s = q ? SZ : SX, o = r & 1 ? i + s : i - s, iu = r & 1 ? i : o; s16 v = SV(q, COL(iu)); mass(iu, q, iu + s, quot(betrag(v + t), K_SCHUB(art(i, o)))); FK(COL(o)) += t; }
    }
  }
}
/* 2x2-Gleichung: b in 1/64 je halbem Block. ex, ez erstes Moment; xx.. in 1/16. Zwei Ziffern reichen, die Lasten selbst sind nicht genauer */
static s16 quot64(s32 z, s32 n) {                     /* 1024 * z / n, hoechstens 12000 */
  u8 minus = z < 0, l = 0; u16 a, b, q; if (minus) z = -z; if (!z) return 0;
  while (n >= 256) { n >>= 1; l++; } while (n < 128) { n <<= 1; l--; }          /* n in 128..255, z / n * 2^-l */
  l = 10 - l; while (z >= 32768) { z >>= 1; l++; } while (z < 16384) { z <<= 1; l--; }
  a = (u16)z; b = (u16)n; q = (u16)div16((s16)a, b);  ST_Z(div, 1);             /* 64..256 */
  if ((s8)l > 6) q = 12000; else if ((s8)l >= 0) { q <<= l; if (q > 12000) q = 12000; } else { l = -l; q = l > 15 ? 0 : (q + (1 << (l - 1))) >> l; }
  return minus ? -(s16)q : (s16)q;
}
static void loese(s32 ex, s32 ez, s32 xx, s32 zz, s32 xz) {
  if (xz > -16 && xz < 16) { S.bx = quot64(ex, xx); S.bz = quot64(ez, zz); return; }
  { s32 m = xx > zz ? xx : zz, a = ex < 0 ? -ex : ex, b = ez < 0 ? -ez : ez, det; u8 k = 0, l = 0;
    while (m >= 256) { m >>= 1; k++; } if (a < b) a = b; while (a >= 32768) { a >>= 1; l++; }
    if (k) { xx = (xx + ((s32)1 << (k - 1))) >> k; zz = (zz + ((s32)1 << (k - 1))) >> k; xz = xz < 0 ? -((-xz + ((s32)1 << (k - 1))) >> k) : (xz + ((s32)1 << (k - 1))) >> k; }
    if (l) { ex = ex < 0 ? -(-ex >> l) : ex >> l; ez = ez < 0 ? -(-ez >> l) : ez >> l; }
    if (xx < 1) xx = 1; if (zz < 1) zz = 1; det = xx * zz - xz * xz; if (det < (xx > zz ? xx : zz)) det = xx > zz ? xx : zz; ST_Z(mult, 7);
    a = mul16((s16)ex, (s16)zz) - mul16((s16)ez, (s16)xz); b = mul16((s16)ez, (s16)xx) - mul16((s16)ex, (s16)xz);
    /* a/det * 2^(l-k): auf den Nenner legen, solange Platz ist */
    if (k > l) det <<= k - l; else { a *= (s32)1 << (l - k); b *= (s32)1 << (l - k); }
    S.bx = quot64(a, det); S.bz = quot64(b, det); }
}
#endif
#if BL_ASM
extern void scheiben_oben(u16 a, u16 e);
extern void scheiben_schnell(u16 a, u16 e);           /* scheibe() fuer alle Scheiben einer Lage mit Halt nach unten oder zur Seite */
#endif
INNEN void lage_scheiben(u8 y) {
  u16 ka = (u16)y * ST_LAGE, e = S.ke[y];
#if BL_ASM
  scheiben_schnell(ka, e);
#else
  u16 p, a; u8 lauf;
  for (lauf = S.haengt & 2 ? 0 : 1; lauf < 2; lauf++) for (a = p = ka; p < e; p++) if (KL(p) & 1) {
    if (S.haengt & 2) { u16 q; u8 fest = 0; for (q = a; q <= p; q++) if (WEG(KL(q) & ~1u) & 1 << ST_UNTEN) { fest = 1; break; } if (fest != lauf) { a = p + 1; continue; } }
    scheibe(a, p + 1, ST_UNTEN); a = p + 1;
  }
#endif
}

/* ---- Haengende Gruppen: vor dem Hauptlauf, von unten nach oben ---- */
static void haengendes(void) {
  u8 y; u16 p;
  for (p = 0; p < S.vl_e; p++) HG(LI(p)) = 0;
  for (p = S.vl_e; p-- > S.vl;) {                      /* zuletzt Erreichtes gibt zuerst ab */
    u16 i = LI(p), o; s16 g = HG(i) + (s16)T_GEW(B(i) & B_STOFF); u8 q = VL(p - S.vl);
    o = q == 0 ? i - SX : q == 1 ? i + SX : q == 2 ? i - SZ : q == 3 ? i + SZ : q == 4 ? i - SY : i + SY;
    HG(o) = deckel((s32)HG(o) + g);
    if (q < 4) mass(q & 1 ? i : o, q >> 1, q & 1 ? o : i, quot(g, K_SCHUB(art(i, o)))); else if (q == 4) mass(i, 2, o, quot(g, K_DRUCK(art(i, o)))); else mass(o, 2, i, quot(g, K_ZUG(art(i, o))));
  }
  for (y = 0; y < NY - 1; y++) if (S.hl[y] != S.hl_e[y]) {
    u16 a = S.hl[y], e = S.hl_e[y], n, q, s; u8 alt = S.haengt; lage_last(a, e, 1); lage_fluss(a, e); lage_schnitte(y); 
    while (S.akt_n) { S.akt_n--; if (SN(AKT(S.akt_n) & 1, AKT(S.akt_n) & ~1u)) schnitt(AKT(S.akt_n), y); }
    /* Scheiben der haengenden Zellen hinter die uebrigen legen */
    for (p = a; p < e; p++) WEG(LI(p)) &= (u8)~M_SCH;
    for (p = a; p < e; p++) if (!LOSE(WEG(LI(p)))) {
      s = n = ST_ZELLEN; WEG(LI(p)) |= M_SCH; KL(n) = LI(p); q = n++;
      while (q < n) { u16 i = KL(q), o; u8 f = F(i); q++; REIN((f & (J_X | J_XG)) == J_X, i + SX) REIN((F(i - SX) & (J_X | J_XG)) == J_X, i - SX) REIN((f & (J_Z | J_ZG)) == J_Z, i + SZ) REIN((F(i - SZ) & (J_Z | J_ZG)) == J_Z, i - SZ) }
#if BL_ASM
      KL(n - 1) |= 1; scheiben_oben(s, n);              /* Endmarke wie bei den Scheiben der Lage */
#else
      scheibe(s, n, ST_OBEN);
#endif
    }
    for (p = a; p < e; p++) { u16 k = COL(LI(p)); FK(k) = 0; MX(k) = MZ(k) = 0; }
    S.haengt = alt;
  }
}

/* ---- Ablauf ---- */
static void rissig(u16 i, u8 s) {
  u8 r = s > 170 ? 3 : s > 85 ? 2 : 1, b = B(i);
  if (b & B_STOFF && r > (b >> 3 & 3)) { B(i) = (b & ~24) | r << 3; neu(i); melde(ST_E_RISS, 0, i, LAST(i)); }
}
static void federn(void) {
  u8 y, z, w = S.lose > WUCHT ? WUCHT : (u8)S.lose; u16 r;
  if (!S.wucht) { S.wx0 = S.wz0 = 255; S.wx1 = S.wz1 = 0; }
  if (w > S.wucht) S.wucht = w;
  for (y = 0; y < NY; y++) for (z = 0, r = REIHE(y, 0); z < NZ; z++, r++) { Reihe o = OCC(r) & (Reihe)~GE(r); u8 x; if (!o) continue;
    for (x = 1; x <= NX; x++) if (o >> x & 1) { u8 a = x > WUCHT_NAH ? (x - WUCHT_NAH) * 2 : 0; if (a < S.wx0) S.wx0 = a; a = (x + WUCHT_NAH) * 2; if (a > S.wx1) S.wx1 = a; }
    { u8 a = z + 1 > WUCHT_NAH ? z + 1 - WUCHT_NAH : 0; if (a < S.wz0) S.wz0 = a; a = z + 1 + WUCHT_NAH; if (a > S.wz1) S.wz1 = a; } }
}
static void leeren(void) {                             /* abgebrochener Lauf: Reste aus den Lagenfeldern */
  u16 k, p; for (k = 0; k < A_SCH(1) - A_SCH(0); k += 2) FK(k) = MX(k) = MZ(k) = 0;
  for (k = 0; k < S.akt_n; k++) SN(AKT(k) & 1, AKT(k) & ~1u) = 0; S.akt_n = 0;
  for (p = 0; p < S.vl_e; p++) NEU(LI(p)) = 0;
}
static void lauf_an(void) {
  u8 i; S.mx = 0; S.ue_n = 0; S.akt_n = 0; S.bodenneu = 0; S.arbeit = 0; S.p = 0; S.seit = 0; S.stoss = 0;
  for (i = 0; i < ST_AUFLASTEN; i++) if (S.al[i].dauer) { S.al[i].neu = 0; if (S.al[i].dauer != 255) S.stoss = 1; }
  S.phase = S.haengt & 1 ? P_HAENG : P_A; S.y = NY - 1;
}
#if BL_ASM
extern u16 werte_a(u16 n);
#endif
INNEN void lauf_aus(void) {                           /* alle Lagen fertig: Anzeige uebernehmen, Schaden je Tick festlegen */
  u16 p, n = S.vl_e, t, rate, je;
#if BL_ASM
  { u16 q = werte_a(n); for (p = 0; p < q; p++) { u16 i = STL(p); melde(ST_E_KNARREN, 0, i, LAST(i)); } }
#else
  for (p = 0; p < n; p++) { u16 i = LI(p); u8 w = NEU(i), v = LAST(i); NEU(i) = 0; LAST(i) = w; if (v < 96 && w >= 96) melde(ST_E_KNARREN, 0, i, w); ST_Z(besuche, 1); }
#endif
  S.boden = S.bodenneu; S.phase = P_RUHE; if (S.wucht) S.wucht -= (S.wucht + 3) >> 2;
  if (!S.ue_n) { S.folge = 0; return; }
  t = S.mx > 230 ? TICKS : TICKS + (230 - S.mx) / KNAPP;
  if (S.stoss) t -= TICKS - STOSS;
  if (S.folge > 1 && t > 4) t = t > 4 + S.folge ? t - S.folge : 4;
  je = S.mx - 128; rate = (u16)((255u * 32u) / t);      /* 1/32 Schaden je Tick fuer die schlimmste Fuge */
  for (p = 0; p < S.ue_n; p++) { u16 u = US(p), s; u8 hoch = u >> 15; u = (u & 32767) - 128;
    s = anteil(u, je); if (s > 128) s = 128; s = (u16)(mul16((s16)s, (s16)rate) >> 7); s = (s + 16) >> 5; if (!s) s = 1; US(p) = s | (u16)hoch << 15; ST_Z(div, 1); }
}
INNEN void kriechen(void) {
  u16 p, n = S.ue_n; u8 bruch = 0; ST_Z(besuche, n);
  for (p = 0; p < n; p++) {
    u16 e = UE(p), i = e & ~1u, s = US(p); u8 fu = (e & 1) | (s >> 15 ? 2 : 0), *z = fu == 0 ? &SCHX(i) : fu == 1 ? &SCHZ(i) : &SU(i); u16 v = *z; u8 alt = (u8)v;
    v += (u8)s; if (v >= 255) { v = 255; bruch = 1; } *z = (u8)v;
    if (v > 13 && (alt <= 13 || (v > 85 && alt <= 85) || (v > 170 && alt <= 170))) { rissig(i, (u8)v); if (fu == 0) rissig(i + SX, (u8)v); else if (fu == 1) rissig(i + SZ, (u8)v); else if (i >= 2 * SY) rissig(i - SY, (u8)v); }
  }
  if (!bruch) return;
  for (p = 0; p < n; p++) {
    u16 e = UE(p), i = e & ~1u; u8 fu = (e & 1) | (US(p) >> 15 ? 2 : 0), v = fu == 0 ? SCHX(i) : fu == 1 ? SCHZ(i) : SU(i);
    if (v >= KETTE) { reisse(i, fu); neu(i); if (fu == 2) { u16 o = i + SY; while (F(o) & J_U) { if (SU(o) > ENTL) SU(o) = ENTL; o += SY; } } }
  }
  if (S.folge < 200) S.folge++;
}
#define AE_WEGE   600
#define AE_ZELLE  10
void st_tick(u16 budget) {
  s32 rest = budget; u8 i, erst = 1;
  if (S.seit < 60) S.seit++;
  for (i = 0; i < ST_AUFLASTEN; i++) { Auflast *a = &S.al[i];
    if (a->dauer && a->dauer != 255) { if (a->dauer > 1) a->dauer--; else if (!a->neu && S.phase == P_RUHE && !S.topo && !S.ue_n) { a->dauer = 0; S.arbeit = 1; } else if (!a->neu && ++a->neu > 60) a->dauer = 0; } }
  if (S.hol != ST_KEINE) return;
  if (S.phase == P_RUHE && !S.topo && S.ue_n) kriechen();
  for (;;) {
    if (S.phase == P_RUHE || S.topo) {
      if (S.topo) {
        if (!erst && rest < AE_WEGE) return;
        S.topo = 0; if (S.phase != P_RUHE) leeren(); wege(); for (i = 0; i < NY; i++) if (S.schmutz[i] || S.kn[i] != S.li[i + 1] - S.li[i]) { scheiben_finden(i); S.schmutz[i] = 0; } rest -= AE_WEGE; erst = 0; S.phase = P_RUHE; S.arbeit = 1; S.ue_n = 0; S.gemeldet = 0;
        if (S.lose) { federn(); return; }
      } else if (S.arbeit || (S.wucht && S.seit >= WUCHT_ALLE)) { lauf_an(); }
      else { if (!S.ue_n && !S.wucht && !S.gemeldet) { S.gemeldet = 1; melde(ST_E_RUHE, 0, 0, 0); } return; }
      continue;
    }
    { u16 n = S.li[S.y + 1] - S.li[S.y], k = n * AE_ZELLE + 20; if (!erst && rest < (s32)k) return; rest -= k; erst = 0; }
    switch (S.phase) {
      case P_HAENG: haengendes(); S.phase = P_A; break;
      case P_A: { u16 a = S.li[S.y], e = S.li[S.y + 1]; lage_last(a, e, S.haengt & 1);
        for (i = 0; i < ST_AUFLASTEN; i++) { const Auflast *l = &S.al[i]; if (l->dauer && YY(l->zelle) == (u8)S.y && B(l->zelle) & B_STOFF && WEG(l->zelle)) FK(COL(l->zelle)) = deckel((s32)FK(COL(l->zelle)) + l->gewicht); }
        lage_fluss(a, e); lage_schnitte(S.y); S.phase = P_B; break; }
      case P_B: lage_scheiben(S.y);
        if (!S.y) { u16 p; for (p = 0; p < S.li[1]; p++) { u16 k = COL(LI(p)); S.bodenneu += FK(k); FK(k) = 0; MX(k) = MZ(k) = 0; } S.phase = P_SCHLUSS; } else { S.y--; S.phase = P_A; } break;
      default: S.y = 0; lauf_aus(); return;
    }
  }
}

/* ---- Eingriffe ---- */
static void lies_tabellen(void) {
  u8 t, a, b; for (t = 0; t < ST_FUGEN; t++) { u16 d = ST_FUGE[t].druck, z = ST_FUGE[t].zug, s = ST_FUGE[t].schub, m = ST_FUGE[t].moment; u32 k;
    T_MOM(t) = m; T_SCHUB(t) = s; T_ZUG(t) = z; if (!t) continue;
#define KEHR(ziel, w) k = (131072u + (w) / 2) / (w); ziel(t) = (s16)(k > 32767 ? 32767 : k);
    KEHR(K_DRUCK, d) KEHR(K_ZUG, z) KEHR(K_SCHUB, s) KEHR(K_MOM, m) }
  T_GEW(5) = 2; for (a = 0; a < 8; a++) T_ART(5, a) = T_ART(a, 5) = a ? a == 5 ? ST_F_BETON : a == ST_GLAS ? ST_F_GLAS : ST_F_AUFLAGER : 0;      /* Stoff 5: Stahl der Stuetzen */
  for (a = 0; a < ST_STOFFE; a++) { T_GEW(a) = ST_STOFF[a].gewicht; for (b = 0; b < ST_STOFFE; b++) T_ART(a, b) = ST_FUGE_VON[a][b]; }
}
static void alles_leer(void) {
  u16 i;
  for (i = 0; i < A_FELD(6) - A_FELD(0); i += 2) W16(A_FELD(0) + i) = 0;
  for (i = 0; i < A_SCH(13) - A_SCH(0); i += 2) W16(A_SCH(0) + i) = 0;
  for (i = 0; i < A_BIT(10) - A_BIT(0); i += 2) W16(A_BIT(0) + i) = 0;
  for (i = 0; i < sizeof(Zustand); i++) RAM(A_S)[i] = 0;
}
void st_laden(const StHaus *h) {
  u16 i, r; u8 x, y, z; const u8 *q = h->stoff;
  alles_leer();
  lies_tabellen();
  for (y = 0; y < h->ny; y++) for (z = 0; z < h->nz; z++) for (x = 0; x < h->nx; x++) { u8 s = *q++; if (s) B(IDX(REIHE(y, z + h->oz), x + h->ox + 1)) = s; }
  for (y = 0; y < NY; y++) for (z = 0; z < NZ; z++) for (r = REIHE(y, z), x = 1; x <= NX; x++) { u8 s, f = 0; Reihe m = (Reihe)1 << x; i = IDX(r, x); s = B(i); if (!s) continue;
    OCC(r) |= m; if (s == ST_GLAS) GLA(r) |= m; S.bloecke++;
    if (B(i + SX) & B_STOFF) { f |= J_X; JX(r) |= m; if (gelenk(s, B(i + SX) & B_STOFF)) f |= J_XG; }
    if (B(i + SZ) & B_STOFF) { f |= J_Z; JZ(r) |= m; if (gelenk(s, B(i + SZ) & B_STOFF)) f |= J_ZG; }
    if (!y || B(i - SY) & B_STOFF) { f |= J_U | J_UH; JU(r) |= m; JW(r) |= m; if (y && gelenk(s, B(i - SY) & B_STOFF)) f |= J_UG; }
    F(i) = f; neu(i); }
  S.hol = ST_KEINE; S.topo = 1; S.gemeldet = 1; for (i = 0; i < NY; i++) S.schmutz[i] = 1;
}
/* Zug zurueck: gemerkt wird nur, was sich nicht neu rechnen laesst; Wege und Lasten entstehen im naechsten Tick wieder */
/* seitliche Fugen: untere vier Lagen in A_SI2, obere in A_SI3 */
#define SI_FUGE(n) ((n) < ST_ZELLEN ? A_SI2 + (n) : A_SI3 + (n) - ST_ZELLEN)
void st_sichern(void) {
  u16 i, n = 0; u8 y, z;
  for (y = 0; y < NY; y++) for (z = 0; z < NZ; z++, n += 2 * NX) {
    i = REIHE(y, z) * SZ + SX;
    KOPIE(A_SI1 + n, A_FELD(0) + i); KOPIE(A_SI1 + 2 * ST_ZELLEN + n, A_FELD(1) + i); KOPIE(SI_FUGE(n), A_FELD(2) + i);
  }
}
void st_zurueck(void) {
  u16 i, r, n = 0, nr = S.nummer; u8 y, z, x;
  alles_leer(); S.nummer = nr;
  for (y = 0; y < NY; y++) for (z = 0; z < NZ; z++) for (r = REIHE(y, z), i = r * SZ + SX, x = 1; x <= NX; x++, i += SX, n += 2) {
    Reihe b = (Reihe)1 << x; u8 s, f;
    W16(A_FELD(0) + i) = W16(A_SI1 + n); W16(A_FELD(1) + i) = W16(A_SI1 + 2 * ST_ZELLEN + n); W16(A_FELD(2) + i) = W16(SI_FUGE(n));
    B(i) &= 31; s = B(i) & B_STOFF; f = F(i); if (!s) continue;
    S.bloecke++; OCC(r) |= b; if (s == ST_GLAS) GLA(r) |= b;
    if (f & J_X) JX(r) |= b; if (f & J_Z) JZ(r) |= b; if (f & J_U) JU(r) |= b; if (f & J_UH) JW(r) |= b;
  }
  S.hol = ST_KEINE; S.topo = 1; S.gemeldet = 1; for (i = 0; i < NY; i++) S.schmutz[i] = 1;
}
u8 st_ruht(void) { return S.phase == P_RUHE && !S.topo && !S.arbeit && !S.lose && !S.ue_n && !S.wucht; }
static void stoeren(void) { S.gemeldet = 0; }
void st_entfernen(u16 c) { u16 i; if (c >= ST_ZELLEN) return; i = zu_i(c); if (B(i) & B_STOFF) { weg(i); stoeren(); } }
static u16 schlag(u16 i, u16 e) {                      /* liefert die uebrige Energie */
  u8 b = B(i) & B_STOFF, r; u16 voll, h; if (!b || !e) return 0;
  voll = b == 5 ? 100 : ST_STOFF[b].bruchenergie; h = HB(i);
  if (e >= voll - h) { melde(ST_E_ZERSTOERT, 0, i, b); weg(i); stoeren(); return e - (voll - h); }
  h += e; HB(i) = (u8)h; r = h * 3 > voll * 2 ? 3 : h * 3 > voll ? 2 : 1;
  if (r > (B(i) >> 3 & 3)) { B(i) = (B(i) & ~24) | r << 3; melde(ST_E_RISS, 0, i, LAST(i)); }
  neu(i); stoeren(); S.arbeit = 1; return 0;
}
static s16 schritt(u8 r) { return r == ST_XM ? -SX : r == ST_XP ? SX : r == ST_ZM ? -SZ : r == ST_ZP ? SZ : r == ST_UNTEN ? -SY : SY; }
static u8 im_raster(u16 i) { u16 y = i / SY, z = i % SY / SZ, x = i % SZ / 2; return y >= 1 && y <= NY && z >= 1 && z <= NZ && x >= 1 && x <= NX; }
void st_treffer(u16 c, u8 r, u16 e) {
  u16 i; if (c >= ST_ZELLEN) return; i = zu_i(c);
  while (e) { e = schlag(i, e) >> 1; if (r > 5) return; i += schritt(r); if (!im_raster(i)) return; }
}
void st_sprengung(u16 c, u8 rh, u16 energie) {
  TAB u8 W2[] = {0, 2, 3, 3, 4, 4, 5, 5, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 11, 12, 12, 12};   /* 2*Wurzel, gerundet */
  s16 x0, y0, z0, x, y, z, m; u16 je, i0, ex; if (!rh || c >= ST_ZELLEN) return;
  i0 = zu_i(c); y0 = YY(i0); z0 = i0 % SY / SZ - 1; x0 = i0 % SZ / 2 - 1; m = (rh + 1) >> 1; je = energie / rh;
  for (y = y0 > m ? -m : -y0; y <= m && y0 + y < NY; y++) for (z = z0 > m ? -m : -z0; z <= m && z0 + z < NZ; z++) for (x = x0 > m ? -m : -x0; x <= m && x0 + x < NX; x++) {
    u16 q = (u16)(x * x + y * y + z * z), a; if (rh < 32 && 4 * q >= (u16)rh * rh) continue;
    a = q <= 36 ? W2[q] : (u16)rh - 1; if (a >= rh) a = rh - 1; ex = 0; for (a = rh - a; a; a--) ex += je;
    schlag((u16)(i0 + x * SX + z * SZ + y * SY), ex);
  }
}
/* ---- Stuetzen und Seil (nur diese Fassung) ---- */
#define STAHL 5
u16 st_index(u16 c) { return zu_i(c); }
u8 st_setzen(u16 i, u8 s) {
  u16 r = i / SZ, o = i + SY, u = i - SY; Reihe m = (Reihe)1 << (i % SZ / 2); u8 f = 0; if (B(i) & B_STOFF) return 0;
  B(i) = (B(i) & B_NEU) | s; HB(i) = SU(i) = SCHX(i) = SCHZ(i) = LAST(i) = NEU(i) = 0; S.bloecke++; OCC(r) |= m;
  if (i < 2 * SY || B(u) & B_STOFF) { f = J_U; if (i < 2 * SY || (B(u) & B_STOFF) == s) f |= J_UH; else f |= J_UG; JU(r) |= m; if (f & J_UH) JW(r) |= m; }
  F(i) = f;                                            /* seitlich haelt sie nichts, und oben drueckt sie nur: kein Zug, kein Moment */
  if (B(o) & B_STOFF) { SU(o) = 0; if ((B(o) & B_STOFF) == s) { F(o) |= J_U | J_UH; JW(r + 16) |= m; } else F(o) = (F(o) & ~J_UH) | J_U | J_UG; JU(r + 16) |= m; }
  neu(i); S.topo = 1; S.schmutz[YY(i)] = 1; if (YY(i) < NY - 1) S.schmutz[YY(i) + 1] = 1; S.gemeldet = 0; return 1;
}
void st_last_fest(u16 i, u16 g) {
  u8 n, m = 255; for (n = 0; n < ST_AUFLASTEN; n++) { if (S.al[n].dauer == 255 && S.al[n].zelle == i) { m = n; break; } if (!S.al[n].dauer) m = n; }
  if (m == 255) return; S.al[m].zelle = i; S.al[m].gewicht = g; S.al[m].dauer = g ? 255 : 0; S.al[m].neu = 0; S.arbeit = 1; S.gemeldet = 0;
}
u8 st_gehoert(u16 i) { return B(i) & B_STOFF && WEG(i) == 0x55; }
void st_trennen(u16 c, u8 r) {
  u16 i, o; if (c >= ST_ZELLEN || r > 5) return; i = zu_i(c); if (!(B(i) & B_STOFF)) return;
  o = r == ST_XM ? i - SX : r == ST_ZM ? i - SZ : r == ST_OBEN ? i + SY : i;
  if (r < 4 ? F(o) & (r < 2 ? J_X : J_Z) : F(o) & J_UH) { reisse(o, r >> 1); neu(o); stoeren(); }
}
void st_auflast(u16 c, u16 g, u8 t) {
  u8 n, m = 0; if (c >= ST_ZELLEN || !t) return; if (g > 8000) g = 8000;
  for (n = 0; n < ST_AUFLASTEN; n++) { if (!S.al[n].dauer) { m = n; break; } if (S.al[n].gewicht < S.al[m].gewicht) m = n; }
  if (S.al[m].dauer && S.al[m].gewicht >= g) return;
  S.al[m].zelle = zu_i(c); S.al[m].gewicht = g; S.al[m].dauer = t; S.al[m].neu = 1; S.arbeit = 1; S.gemeldet = 0;
}

/* ---- Lesen ---- */
u8 st_zelle(u16 c) { return c < ST_ZELLEN ? B(zu_i(c)) & B_STOFF : 0; }
u8 st_fugen(u16 c) {
  u16 i; u8 o = 0, f; if (c >= ST_ZELLEN) return 0; i = zu_i(c); if (!(B(i) & B_STOFF)) return 0; f = F(i);
  if (F(i - SX) & J_X) o |= 1; if (f & J_X) o |= 2; if (F(i - SZ) & J_Z) o |= 4; if (f & J_Z) o |= 8; if (f & J_U) o |= 16; if (F(i + SY) & J_U) o |= 32; return o;
}
u8 st_feld_b(u16 i) { return B(i) & 31; }
u8 st_feld_last(u16 i) { return LAST(i); }
u8 st_last(u16 c) { return c < ST_ZELLEN ? LAST(zu_i(c)) : 0; }
u8 st_riss(u16 c) { return c < ST_ZELLEN ? B(zu_i(c)) >> 3 & 3 : 0; }
void st_verformung(u16 c, s8 *o) { (void)c; o[0] = o[1] = o[2] = 0; }
u16 st_aenderung_i(void) { u16 i; if (!S.nl_n) return 0; i = NL(--S.nl_n); B(i) &= (u8)~B_NEU; return i; }
u16 st_aenderung(void) { u16 i = st_aenderung_i(); return i ? zu_c(i) : ST_KEINE; }
u32 st_bodenlast(void) { return (u32)S.boden; }
u8 st_ereignis(StEreignis *e) { if (!S.ev_n) return 0; *e = S.ev[S.ev_a]; if (++S.ev_a == EV) S.ev_a = 0; S.ev_n--; return 1; }

/* ---- Bruchstuecke: aus dem gemeinsamen Kern, auf dieses Raster umgeschrieben ---- */
static u16 wurzel(u32 v) { u32 r = 0, b = (u32)1 << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (u16)r; }
#define SUCHT (ST_KEINE - 1)
#define NIMM(o) { B(o) &= (u8)~B_LOSE; WEG(o) = 0x55; STL(n) = o; n++; }
#define TEIL(o) (WEG(o) == 0x55)
#define SEIT(o_, fuge, dx, dz) o = B(o_); if (o & B_STOFF) { if (LOSE(o)) { if (fuge) NIMM(o_) } else if (!TEIL(o_)) { S.sei++; S.ssx += 2 * cx + 1 + (dx); S.ssz += 2 * cz + 1 + (dz); } }
u8 st_stueck_teil(StStueck *s, u16 menge) {           /* hoechstens so viele Bloecke suchen: 0 nichts da, 1 Kopf fertig, 2 noch nicht fertig */
  u16 i, n, p, m, l; s32 x, y, z, kx, kz, hx, hz, hy = 0; u8 r;
  if (S.hol == ST_KEINE) {
    if (!S.lose || S.phase != P_RUHE) return 0;
    for (p = S.hol_n > S.vl_e ? S.hol_n : S.vl_e; p < S.lo_e; p++) if (LOSE(B(LI(p)))) break;
    S.hol_n = p; if (p >= S.lo_e) { S.lose = 0; S.hol_n = 0; return 0; }
    i = LI(p); n = 0;
    for (p = S.vl_e; p < S.lo_e; p++) WEG(LI(p)) = 0;
    NIMM(i)
    S.su_p = S.auf = S.sei = 0; S.su_m = S.su_x = S.su_y = S.su_z = S.ax = S.az = S.ssx = S.ssz = 0; S.x0 = S.z0 = 255; S.x1 = S.z1 = 0; S.hol = SUCHT;
  } else if (S.hol != SUCHT) return 0; else n = S.su_n;
  for (p = S.su_p; p < n; p++) {
    u8 g, f, o, cx, cz, cy; if (!menge) { S.su_p = p; S.su_n = n; return 2; } menge--;
    i = STL(p); g = (u8)T_GEW(B(i) & B_STOFF); f = F(i); cy = YY(i); cx = i % SZ / 2 - 1; cz = i % SY / SZ - 1;
    S.su_m += g; S.su_x += (u16)mul16(g, cx); S.su_y += (u16)mul16(g, cy); S.su_z += (u16)mul16(g, cz); ST_Z(besuche, 1); ST_Z(bindungen, 6); ST_Z(mult, 3);
    if (!cy || (B(i - SY) & B_STOFF && !(LOSE(B(i - SY))) && !TEIL(i - SY))) { S.auf++; S.ax += cx; S.az += cz; if (cx < S.x0) S.x0 = cx; if (cx > S.x1) S.x1 = cx; if (cz < S.z0) S.z0 = cz; if (cz > S.z1) S.z1 = cz; }
    SEIT(i - SX, F(i - SX) & J_X, -1, 0) SEIT(i + SX, f & J_X, 1, 0) SEIT(i - SZ, F(i - SZ) & J_Z, 0, -1) SEIT(i + SZ, f & J_Z, 0, 1)
    if (f & J_U && LOSE(B(i - SY))) NIMM(i - SY) if (LOSE(B(i + SY)) && F(i + SY) & J_U) NIMM(i + SY)
    if (p + 1 == n && n < KRUEMEL) { u16 j; for (j = 0; j < n; j++) { u16 v = STL(j); for (r = 0; r < 6; r++) { u16 w = v + schritt(r); if (LOSE(B(w))) NIMM(w) } } }
  }
  m = (u16)S.su_m; s->bloecke = n; s->masse = m; s->nummer = ++S.nummer;
  x = (s32)((S.su_x * 256 + m / 2) / m + 128); y = (s32)((S.su_y * 256 + m / 2) / m + 128); z = (s32)((S.su_z * 256 + m / 2) / m + 128);
  s->sx = (s16)x; s->sy = (s16)y; s->sz = (s16)z;
  if (S.auf) { hx = (s32)(S.ax * 256 / S.auf + 128); hz = (s32)(S.az * 256 / S.auf + 128); }
  else if (S.sei) { hx = (s32)(S.ssx * 128 / S.sei); hz = (s32)(S.ssz * 128 / S.sei); hy = y; }
  else { hx = x; hz = z; hy = y; }
  kx = x - hx; kz = z - hz; l = wurzel((u32)(kx * kx + kz * kz)); ST_Z(div, 7);
  s->kx = s->kz = 0; s->kippt = 0;
  if (l > 12) {
    s->kx = (s8)(kx * 127 / l); s->kz = (s8)(kz * 127 / l);
    if (S.auf) { s32 best = -100000; for (p = 0; p < n; p++) { i = STL(p); if (i < 2 * SY || (B(i - SY) & B_STOFF && !(LOSE(B(i - SY))) && !TEIL(i - SY))) { s32 w = mul16((s16)(i % SZ / 2 - 1), s->kx) + mul16((s16)(i % SY / SZ - 1), s->kz); if (w > best) { best = w; hy = (s32)YY(i) * 256; } } }
      best = best * 2 + 1; { s16 kk = s->kx < 0 ? -s->kx : s->kx, kl = s->kz < 0 ? -s->kz : s->kz; s32 d = ((best - 1) * 128 + 128 * (s32)(kk > kl ? kk : kl) + 128 * (s32)(s->kx + s->kz) - hx * s->kx - hz * s->kz) / 127; hx += d * s->kx / 127; hz += d * s->kz / 127; }
      if (hx < S.x0 * 256) hx = S.x0 * 256; if (hx > S.x1 * 256 + 256) hx = S.x1 * 256 + 256; if (hz < S.z0 * 256) hz = S.z0 * 256; if (hz > S.z1 * 256 + 256) hz = S.z1 * 256 + 256;
      s->kippt = 1; }
  } else if (S.auf) hy = (s32)YY(STL(0)) * 256;
  s->dx = (s16)hx; s->dy = (s16)hy; s->dz = (s16)hz;
  S.q_n = n; S.p = 0; S.hol = 0; melde(ST_E_GELOEST, 0, STL(0), s->nummer);
  return 1;
}
u8 st_stueck(StStueck *s) { u8 r; while ((r = st_stueck_teil(s, 1000)) == 2) continue; return r; }
u16 st_stueck_i(void) {                                /* naechster Block als Index des Kerns, 0 = fertig; er verlaesst dabei das Raster */
  u16 i; if (S.hol) return 0;
  while (S.p < S.q_n) { i = STL(S.p); S.p++; if (!(B(i) & B_STOFF)) continue; { u8 t = S.topo; WEG(i) = 0; S.stoff_i = B(i) & B_STOFF; weg(i); S.topo = t; } S.lose--; return i; }
  S.hol = ST_KEINE; if (!S.lose) S.hol_n = 0;
  return 0;
}
u8 st_stueck_block(StBlock *b) { u16 i = st_stueck_i(); if (!i) return 0; b->zelle = zu_c(i); b->stoff = S.stoff_i; return 1; }
void *st_zustand(u32 *g) { *g = A_ENDE - A_S; return RAM(A_S); }
