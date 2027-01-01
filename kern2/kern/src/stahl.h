/* Bruchlast: Stahlbau. Wird von statik.c mitten im Kern eingebunden, kein eigenes Uebersetzungsteil.
   Staebe sind zusaetzliche Kanten im Lastfluss: ein Knoten ohne festen Grund gibt Last an das Stabende, das naeher am Boden liegt.
   Nach unten = Druck, nach oben = Zug. Waagerechte Kraefte (Seil, schraege Staebe) laufen je Lage durch S.ph nach unten und
   erzeugen dabei das Moment. Ohne Stab, Seil und Stahlblock laeuft hiervon nichts: dann gilt die Fassung von lage.h ohne Stahl. */
#ifndef WERK                     /* Kosten melden, in AE. Die N64-Fassung zieht sie zugleich vom Rest dieses Ticks ab */
#define WERK(n) (S.werk += (n))
#endif
#define STAB_WEG 2              /* Umweg gegenueber senkrecht. Muss > 0 sein, sonst naehme ein Stab einer heilen Stuetze die Last weg */
#define STAB_W 3                /* Gewicht bei der Teilung, wie eine Stahlfuge zur Seite */
#define HAENGT_BIS 8            /* ein reiner Zugstab haelt auch, wenn sein oberes Ende so viel weiter vom Boden weg ist als das untere */
#define STAB_AUS 3              /* so viele Staebe entlasten einen Knoten hoechstens */
#define RAHMEN 3                /* Anteil 1/2^n der waagerechten Kraft, den die Stuetzen trotz Verband auf Biegung tragen */
#define FREI_AB 5               /* ab dieser freien Laenge wird Knicken geprueft */
#define VORHER 2                /* so viele Durchgaenge frueher gebrochen: zaehlt beim Kippen nicht mehr als Halt */
#define KNICK 2048u             /* Knicklast einer Stuetze: KNICK Blockgewichte / Laenge^2. 5: 82, 8: 32, 12: 14 */
/* je Stabart: Zug, Druck (1/16 Blockgewicht, laengs), Knicklast mal Laenge^2 */
static const u16 STAB[ST_STABARTEN][3] = { {320, 0, 0}, {1280, 1280, 9600}, {0, 1920, 48000} };

static u16 wurzel(u32 v);
#define KANN_DRUCK(s) ((s)->kd && !((s)->zu & ST_S_GEKNICKT))
#define KANN_ZUG(s)   ((s)->kz)
#define ALLE_STAEBE(i, s) for (i = 0, s = S.stab; i < S.stab_n; i++, s++) if (s->zu)

/* ---- Wegsuche ---- */
SELTEN void stab_suche(u16 c, u16 d) {
  u8 i; StStab *s; ST_Z(bindungen, S.stab_n);
  ALLE_STAEBE(i, s) {
    if (s->b == c && !(s->zu & ST_S_FUSS) && KANN_DRUCK(s)) anstellen(s->a, (u16)(d + s->dy + STAB_WEG));
    if (s->a == c && KANN_ZUG(s) && !(s->zu & ST_S_FUSS)) anstellen(s->b, (u16)(d + STAB_WEG));
  }
}
SELTEN void stab_fuesse(void) { u8 i; StStab *s; ALLE_STAEBE(i, s) if (s->zu & ST_S_FUSS && KANN_DRUCK(s)) anstellen(s->a, (u16)(s->a / L + STAB_WEG)); }

/* ---- Lastfluss ---- */
/* waagerechte Kraft h (Richtung r) an Zelle k dieser Lage: ein halber Hebel hier, ein ganzer in jeder tieferen */
static void quer_an(u8 r, u16 k, s32 h) { Kr *m = r ? S.u.l.mz : S.u.l.mx; S.ph[r][k] = deckel((s32)S.ph[r][k] + h); m[k] = deckel((s32)m[k] + h / 2); }
/* Stabkraft v (senkrechter Anteil, + Druck) zieht waagerecht von a nach b, am oberen Ende umgekehrt */
static void schraeg(const StStab *s, u16 k, s32 v) {
  if (!v) return;
  if (s->hx) { quer_an(0, k, (v / 16 * s->hx) / 16); ST_Z(mult, 1); }
  if (s->hz) { quer_an(1, k, (v / 16 * s->hz) / 16); ST_Z(mult, 1); }
}
/* Was bringen die Staebe der Zelle c mit? Von oben: Druck aus diesem Durchgang. Von unten: Zug aus dem letzten, wie S.h */
SELTEN s32 stab_ankunft(u16 c, u16 k) {
  u8 i; StStab *s; s32 g = 0; ST_Z(bindungen, S.stab_n); WERK(2u + S.stab_n / 4u);
  ALLE_STAEBE(i, s) {
    if (s->a == c) { g += s->vz; schraeg(s, k, s->vz); }                                   /* Zug: a wird zu b hin gezogen */
    else if (s->b == c && !(s->zu & ST_S_FUSS)) { g += s->v; schraeg(s, k, s->v - s->vz); }
  }
  return g;
}
/* Welche Staebe entlasten die Zelle c mit Abstand d? */
SELTEN u8 stab_aus(u16 c, u16 d, u8 *li) {
  u8 i, n = 0; StStab *s; ST_Z(bindungen, S.stab_n); WERK(2u + S.stab_n / 4u);
  ALLE_STAEBE(i, s) if (n < STAB_AUS) {
    if (s->a == c && KANN_DRUCK(s) && (s->zu & ST_S_FUSS || S.d[s->b] < d)) li[n++] = i;
    else if (s->b == c && !(s->zu & ST_S_FUSS) && KANN_ZUG(s) && S.d[s->a] < d + (STAB[s->art][1] ? 0 : HAENGT_BIS)) li[n++] = i;
  }
  return n;
}
SELTEN void stab_nimmt(u8 i, u16 c, u16 k, s32 V) {
  StStab *s = &S.stab[i]; if (V < 0 && !(s->a == c ? KANN_ZUG(s) : KANN_DRUCK(s))) V = 0;      /* abhebend: eine Strebe haelt auch nach unten fest */
  if (s->a == c) { s->v += V; schraeg(s, k, -V); } else s->vn = V;
}
/* Staebe als Halt einer Scheibe: Kraft lesen (dv = 0) oder den Ausgleich aus dem Hebelgesetz dazugeben */
SELTEN s32 stab_halt(u16 c, s32 dv) {
  u8 li[STAB_AUS], n = stab_aus(c, S.d[c], li), i; s32 g = 0;
  for (i = 0; i < n; i++) { StStab *s = &S.stab[li[i]]; s32 *v = s->a == c ? &s->v : &s->vn;
    if (dv) { s32 e = dv / n; if (*v + e < 0 && !(s->a == c ? KANN_ZUG(s) : KANN_DRUCK(s))) e = *v < 0 ? 0 : -*v; ST_Z(div, 1); *v += e; if (s->a == c) schraeg(s, c % L, -e); } g += *v; }
  return g;
}
SELTEN s32 stab_leer(u16 c) {
  u8 li[STAB_AUS], n = stab_aus(c, S.d[c], li), i; s32 g = 0;
  for (i = 0; i < n; i++) { StStab *s = &S.stab[li[i]]; s32 *v = s->a == c ? &s->v : &s->vn; g += *v; if (s->a == c) schraeg(s, c % L, *v); *v = 0; }
  return g;
}
/* Ein Zugstab drueckt nicht: was er nach dem Hebelgesetz abgeben sollte und nicht hat, nehmen die Auflager darunter, sonst ginge Gewicht verloren oder entstuende */
SELTEN void stab_rest(u16 von, u16 bis, s32 v) {
  u16 p, n = 0, k; for (p = von; p < bis; p++) if (S.u.l.tr[S.u.l.kette[p]] & 1) n++;
  if (!n) return; v /= n; ST_Z(div, 1); WERK((bis - von) * 2u);
  for (p = von; p < bis; p++) { k = S.u.l.kette[p]; if (S.u.l.tr[k] & 1) S.u.l.f[k] = deckel((s32)S.u.l.f[k] + v); }
}
/* Waagerechte Kraft einer Scheibe: die Verbaende nehmen fast alles, der Rest geht gleichmaessig in die Stuetzen darunter */
SELTEN void quer(u8 y, u16 von, u16 bis) {
  const Li *kette = S.u.l.kette; const u8 *tr = S.u.l.tr; u16 base = (u16)y * L, p, k, n = 0; u8 r; s32 sum[2] = {0, 0}, ort[2] = {0, 0}; u8 li[8]; u16 wo[8]; u8 m, i, j;
  for (p = von; p < bis; p++) { k = kette[p]; sum[0] += S.ph[0][k]; sum[1] += S.ph[1][k]; if (tr[k] & 1) { n++; ort[0] += k % NX; ort[1] += k / NX; } }
  ST_Z(besuche, bis - von); WERK((bis - von) * 2u);
  if (!n) {      /* haengender Knoten: der Schub ginge ueber die Stuetze nach oben in die Decke. Das rechnet der Kern nicht, er faellt weg */
    for (p = von; p < bis; p++) S.ph[0][kette[p]] = S.ph[1][kette[p]] = 0; return; }
  for (r = 0; r < 2; r++) {
    s32 P = sum[r], q; StStab *s; m = 0;
    if (betrag(P) >= (4 << FX)) {
      for (p = von; p < bis; p++) { k = kette[p]; if (!(FZ(base + k) & FS)) continue; ST_Z(bindungen, S.stab_n); WERK(S.stab_n / 4u);
        ALLE_STAEBE(i, s) if (m < 8 && s->a == base + k && !(s->zu & ST_S_FUSS) && (r ? s->dz && !s->dx : s->dx && !s->dz)) { s8 d = r ? s->dz : s->dx; if ((d > 0) == (P > 0) ? KANN_DRUCK(s) : KANN_ZUG(s)) { li[m] = i; wo[m++] = k; } } }
      if (m) {
        q = (P - P / (1 << RAHMEN)) / m; ST_Z(div, 1);
        for (j = 0; j < m; j++) { s32 V; s = &S.stab[li[j]]; k = wo[j]; V = (q / 16 * (s32)s->qv) / 16; if ((r ? s->dz : s->dx) < 0) V = -V; ST_Z(mult, 1);
          s->v += V; quer_an(r, k, -q); P -= q;
          if (tr[k] & 1) S.u.l.f[k] = deckel((s32)S.u.l.f[k] - V);
          else { s32 e = V / n; Kr *M[2]; u8 a; u16 t; M[0] = S.u.l.mx; M[1] = S.u.l.mz; ST_Z(div, 3);      /* Knoten ohne Stuetze: Last gleichmaessig auf die Stuetzen der Scheibe, das Moment dazu */
            for (t = von; t < bis; t++) if (tr[kette[t]] & 1) S.u.l.f[kette[t]] = deckel((s32)S.u.l.f[kette[t]] - e);
            for (a = 0; a < 2; a++) M[a][k] = deckel((s32)M[a][k] - e * ((s32)(a ? k / NX : k % NX) * n - ort[a])); } }
      }
    }
    q = P / n; ST_Z(div, 1);
    for (p = von; p < bis; p++) { k = kette[p]; S.ph[r][k] = tr[k] & 1 ? (Kr)q : 0; }
  }
}
/* Schub einer Lagerfuge aus waagerechter Kraft */
SELTEN u16 quer_schub(u16 c, u8 y, u16 k, s32 n) {
  u32 v = beide(S.ph[0][k], S.ph[1][k]); if (v < (2u << FX)) return 0;
  return anteil(v, ((u32)ST_FUGE[fuge_unten_st(c, y)].schub << FX) + (u32)(n > 0 ? n / 2 : 0));
}

/* ---- Ausknicken: eine Stahlstuetze zwischen zwei Halten in derselben Richtung. Halt gibt ein Nachbarblock ausser Glas oder ein schraeger Stab ---- */
static u8 gehalten(u16 c, u8 r) {
  u16 s = r ? NX : 1; u8 m = r ? 12 : 3, i; StStab *t;
  if (FZ(c) & m && (S.b[c + s] & B_STOFF) != ST_GLAS) return 1;
  if (FZ((s32)c - s) & m && (S.b[c - s] & B_STOFF) != ST_GLAS) return 1;
  if (FZ(c) & FS) ALLE_STAEBE(i, t) if ((t->a == c || (t->b == c && !(t->zu & ST_S_FUSS))) && (r ? t->dz : t->dx)) return 1;
  return 0;
}
SELTEN void knick(u16 c, u8 y, u16 k, s32 n) {
  u8 r, len = 0, l; ST_Z(bindungen, 4); WERK(2);
  for (r = 0; r < 2; r++) {
    if (gehalten(c, r)) { S.frei[r][k] = 0; continue; }
    l = ++S.frei[r][k]; if (l <= len || l < FREI_AB) continue;
    if (!y || (S.b[c - L] & B_STOFF) != ST_STAHL || gehalten(c - L, r)) len = l;             /* hier endet das freie Stueck, unten ist die Last am groessten */
  }
  if (len && n > 0) { u32 q = (u32)n * len * len; u16 u; ST_Z(mult, 2);                      /* 128 * n * l^2 / KNICK */
    q = (q >> (4 + FX)) * (128u * 256u / (KNICK / 16u)) >> 12; u = q > 4095 ? 4095 : (u16)q;
    if (u > 40) mass((u16)(c + L * (len / 2)), F_U, (u16)(c + L * (len / 2 - 1)), u); }
}

/* ---- Ende des Durchgangs: Kraft und Bruch je Stab, Anker der Seile ---- */
static void stab_los(u8 i) {
  StStab *s = &S.stab[i], *t; u8 j, a = 0, b = 0; if (!s->zu) return;
  { u16 ca = s->a, cb = s->b; u8 fuss = s->zu & ST_S_FUSS; s->zu = 0; s->n = 0; s->last = 0;
    ALLE_STAEBE(j, t) { if (t->a == ca || (t->b == ca && !(t->zu & ST_S_FUSS))) a = 1; if (t->a == cb || (t->b == cb && !(t->zu & ST_S_FUSS))) b = 1; }
    if (!a) FZ(ca) &= (u8)~FS; if (!b && !fuss) FZ(cb) &= (u8)~FS; }
  while (S.stab_n && !S.stab[S.stab_n - 1].zu) S.stab_n--;
  S.topo = 1;
}
static void staebe_an_zelle(u16 c) { u8 i; for (i = S.stab_n; i--;) if (S.stab[i].zu && (S.stab[i].a == c || (S.stab[i].b == c && !(S.stab[i].zu & ST_S_FUSS)))) stab_los(i); }
static u8 reift(u8 *schaden, u16 u) {      /* wie mass(): Schaden waechst mit der Ueberlast. 1 = jetzt */
  u32 z; if (u <= 128) { *schaden = 0; return 0; }
  if (u > S.grob) u = S.grob; if (u > S.mx) S.mx = u; if (!S.mxalt) return 0; if (u > S.mxalt) u = S.mxalt;
  z = *schaden + (((u32)(u - 128) * S.rate) >> 10) + 1; if (z < 255) { *schaden = (u8)z; return 0; }
  *schaden = 0; S.bruch = 1; return 1;
}
static void ruck(u32 v) { u32 w = v >> (4 + FX); S.wx0 = S.wz0 = 0; S.wx1 = NX - 1; S.wz1 = ST_NZ - 1; if (w > 48) w = 48; if (w > S.wucht) S.wucht = (u8)w; }    /* ein gespannter Stab reisst: alles zuckt */
SELTEN void staebe_ende(void) {
  u8 i, zahm; StStab *s; WERK(S.stab_n * 2u);
  if (S.mx || S.topo) S.zappel = 0; else if (S.zappel < 255) S.zappel++;       /* Durchgaenge ohne Bruch: Kraefte, die im Kreis laufen, werden erst gedaempft, dann gelten sie als ruhig */
  zahm = S.zappel > 8;
  for (i = S.stab_n; i--;) { s = &S.stab[i]; if (!s->zu) continue;
    { s32 n = s->v - s->vz; u32 b = (u32)betrag(n), k = n > 0 ? s->kd : s->kz; u16 u = 0; u8 w;
      s->n = n / (1 << FX); ST_Z(mult, 2);
      if (b) { u32 q = (b >> 4) * k >> 9; q = q > 4095 ? 4095 : q * s->voll >> 8; u = q > 4095 ? 4095 : (u16)q; }
      if (s->zu & ST_S_FUSS && n > 0) S.bodenneu += (u32)n;
      if (betrag(s->vn - s->vz) > (2 << FX) && S.zappel < 80) S.unruhe = 1; s->vz = zahm ? (s->vz + s->vn) / 2 : s->vn;
      w = u > 255 ? 255 : (u8)u; if ((w > s->last + 2 || s->last > w + 2) && S.zappel < 80) S.unruhe = 1; if (s->last < 96 && w >= 96) melde(ST_E_KNARREN, 0, s->a, w); s->last = w;
      if (reift(&s->schaden, u)) {
        if (n > 0 && KANN_ZUG(s)) { s->zu |= ST_S_GEKNICKT; S.topo = 1; melde(ST_E_STAB_KNICKT, 0, s->a, i); }
        else { melde(n > 0 ? ST_E_STAB_KNICKT : ST_E_STAB_REISST, 0, s->a, i); stab_los(i); }
        ruck(b);
      } } }
}
static u16 anker_last(const Seil *q) {     /* Zug gegen die Fugen des Ankerblocks: haelt er im Haus? */
  u16 c = q->zelle; u8 r, b = S.b[c] & B_STOFF, x = betrag(q->px) >= betrag(q->pz); u32 halt = 0; u8 f = st_fugen(c);
  static const s16 W[6] = {-1, 1, -NX, NX, -L, L};
  for (r = 0; r < 6; r++) if (f >> r & 1) { const StFuge *t = &ST_FUGE[r == ST_UNTEN && c < L ? fuge_unten_st(c, 0) : ST_FUGE_VON[b][S.b[c + W[r]] & B_STOFF]]; halt += (r < 2 ? x : r < 4 ? !x : 0) ? t->zug : t->schub; }
  return anteil(beide(q->px, q->pz), halt + 1);
}
SELTEN void stahl_weg(u16 c) { u8 i; if (S.stab_n) staebe_an_zelle(c); for (i = 0; i < ST_SEILE; i++) if (S.seil[i].an && S.seil[i].zelle == c) S.seil[i].an = 0; }
SELTEN void seile_lage(u16 base) {
  u8 i; for (i = 0; i < ST_SEILE; i++) { const Seil *q = &S.seil[i]; u16 k = q->zelle - base; if (!q->an || q->zelle < base || k >= L) continue;
    quer_an(0, k, (s32)q->px * (1 << FX)); quer_an(1, k, (s32)q->pz * (1 << FX)); S.u.l.f[k] = deckel((s32)S.u.l.f[k] + (s32)q->ab * (1 << FX)); }
}
SELTEN void seile_ende(void) {
  u8 i; for (i = 0; i < ST_SEILE; i++) { Seil *q = &S.seil[i]; if (!q->an) continue;
    if (reift(&q->schaden, anker_last(q))) { u16 c = q->zelle; q->an = 0; melde(ST_E_ANKER, 0, c, i); melde(ST_E_ZERSTOERT, 0, c, S.b[c] & B_STOFF); weg(c); S.arbeit = 1; } }
}
SELTEN void stahl_an(void) {               /* Anfang eines Durchgangs */
  u8 i, r; u16 k; StStab *s; S.nochmal = 0; if (S.gang < 32000) S.gang++; S.quer = S.stab_n != 0; for (i = 0; i < ST_SEILE; i++) S.quer |= S.seil[i].an;
  if (S.quer || S.stahl) for (r = 0; r < 2; r++) for (k = 0; k < L; k++) { S.ph[r][k] = 0; S.frei[r][k] = 0; }
  ALLE_STAEBE(i, s) { s->v = 0; s->vn = 0; }
}
