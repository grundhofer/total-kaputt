/* Bruchlast: eine Lage des Lastflusses und ein Schritt der Wegsuche. Kein eigenes Uebersetzungsteil: statik.c bindet diese Datei zweimal ein,
   einmal ohne Stahlbau (LAGE_STAHL 0, Namen wie bisher) und einmal mit (LAGE_STAHL 1, Namen mit _st). Welche Fassung laeuft, haengt am Haus:
   S.stahl ist 0, solange weder Stahlblock noch Stab noch Seil da ist. Haeuser ohne Stahl zahlen so nichts fuer den Stahlbau.
   Ohne Stahl rechnen beide Fassungen dasselbe. */
#undef STAHL
#if LAGE_STAHL
#define F(n) n##_st
#define STAHL(x) x
#else
#define F(n) n
#define STAHL(x)
#endif

/* ---- Wegsuche ---- */
static void F(suche_schritt)(void) {
  u16 c = S.u.q[S.q_a]; u8 a, d, f; const u8 *fv;
  if (++S.q_a == N) S.q_a = 0;
  S.q_n--; S.b[c] &= (u8)~B_WART;
  a = S.b[c] & B_STOFF; d = S.d[c]; f = FZ(c); fv = ST_FUGE_VON[a];
  ST_Z(besuche, 1); ST_Z(bindungen, 6);
  if (c < N - L && FZ(c + L) & 0x30) { u8 o = S.b[c + L] & B_STOFF; anstellen(c + L, d + (a == ST_GLAS && o != ST_GLAS ? K_GLAS : K_AB[fv[o]])); }
  if (f & 3) anstellen(c + 1, d + K_SEIT[fv[S.b[c + 1] & B_STOFF]]);
  if (FZ(c - 1) & 3) anstellen(c - 1, d + K_SEIT[fv[S.b[c - 1] & B_STOFF]]);
  if (f & 12) anstellen(c + NX, d + K_SEIT[fv[S.b[c + NX] & B_STOFF]]);
  if (FZ((s16)c - NX) & 12) anstellen(c - NX, d + K_SEIT[fv[S.b[c - NX] & B_STOFF]]);
  if ((f & 0x30) == 0x20 && c >= L) anstellen(c - L, d + K_AUF[fv[S.b[c - L] & B_STOFF]]);
  STAHL(if (f & 0x40) stab_suche(c, d);)
}
/* Festes Kontingent an Schritten: wie viele wirklich noetig sind, haengt von der Reihenfolge ab und duerfte sonst den Takt verschieben */
static s32 F(suchen)(s32 rest) { while (rest > 0 && (S.q_n || S.kontingent)) { if (S.q_n) F(suche_schritt)(); if (S.kontingent) S.kontingent--; rest -= 6; } return rest; }

/* ---- Hebelgesetz je Scheibe ---- */
/* Bruchmass einer waagerechten Fuge: Druckkraft n, Moment m, kante = Zuschlag am staerker gedrueckten Rand */
static void F(lagerfuge)(u16 c, u8 y, s32 n, u32 m, u32 kante, u16 kipp) {
  u8 t = (u8)F(fuge_unten)(c, y), heil = (FZ(c) & 0x30) == 0x20 STAHL(|| ANKERFUSS(c)); u16 u, w, nb = y ? c - L : ST_KEINE;
  if (n < 0) { if (!heil && !kipp) return; u = quot((u32)-n, t, G_ZUG); if (m) u += quot(m, t, G_MOMENT); }
  else {
    u = quot((u32)n + 6 * m + kante, t, G_DRUCK);
    if (m) { u32 b = heil ? ((u32)ST_FUGE[t].moment << FX) + (((u32)n * 43) >> 8) : ((u32)n >> 1) + (8u << FX); if (m * 8 > b) { w = anteil(m, b); if (w > u) u = w; } }
  }
  mass(c, F_U, nb, u > kipp ? u : kipp);
}
static u8 F(halt_steif)(u16 c, u8 y, u8 i) { STAHL(if (i == 1 && AM_STAB(c)) return 4;) return i == 0 && (!y || S.d[c - L] < y + 3) ? 4 : 1; }
static s32 F(halt_kraft)(u16 k, u16 c, u8 i) {
  if (i == 0) return S.u.l.f[k];
  STAHL(if (i == 1 && AM_STAB(c)) return stab_halt(c, 0);)
  if (i == 1) return (s32)((u32)S.h[c] << (1 + FX));
  i -= 2; { u8 r = i >> 1; return S.u.l.sv[r][i & 1 ? k : k - (r ? NX : 1)]; }
}
/* Kippt die ganze Scheibe ueber die Kante ihrer Auflager? (dx,dz) zeigt von der Mitte der Auflager zur Last.
   Treibend: Last mal Abstand vor der Kante. Haltend: Zugfestigkeit mal Abstand hinter der Kante. */
static u16 F(kippt)(u8 y, u16 von, u16 bis, s32 RX, s32 RZ, s32 dx, s32 dz) {
  u16 p, k, base = (u16)y * L; s32 kante = -1000000, m, treib, halt = 0; const Li *kette = S.u.l.kette; const u8 *tr = S.u.l.tr;
  m = betrag(dx); if (betrag(dz) > m) m = betrag(dz);
  while (m > 1023) { m >>= 4; dx = rs(dx, 4); dz = rs(dz, 4); } while (m > 63) { m >>= 1; dx = rs(dx, 1); dz = rs(dz, 1); }
  for (p = von; p < bis; p++) { k = kette[p]; if (tr[k] & 1) { s32 q = ORT_X(k) * dx + ORT_Z(k) * dz; if (q > kante) kante = q; ST_Z(mult, 2); } }
  kante += m; treib = RX / (4 << FX) * dx + RZ / (4 << FX) * dz;
  for (p = von; p < bis; p++) { k = kette[p]; if (tr[k] & 1) { u16 c = base + k; s32 q = kante - ORT_X(k) * dx - ORT_Z(k) * dz; treib -= (S.u.l.f[k] >> (FX + 2)) * q; if ((FZ(c) & 0x30) == 0x20) halt += (ST_FUGE[F(fuge_unten)(c, y)].zug >> 2) * q; ST_Z(mult, 4); } }
  if (treib <= 0 || treib < halt) return 0;
  k = anteil((u32)treib, (u32)halt + 1); return k;
}
#if ST_TEILBAR
#include "lage_n64.h"
#else
static void F(scheibe)(u8 y, u16 von, u16 bis) {
  u16 base = (u16)y * L, p, k, c, n = 0; s32 RX = 0, RZ = 0, a = 0, qx = 0, qz = 0, cx = 0, cz = 0; s16 e = 0; u8 i, t, g, rechne, risse = 0; u16 kipp = 0;
  Kr *kf = S.u.l.f, *kx = S.u.l.mx, *kz = S.u.l.mz; u8 *tr = S.u.l.tr; const Li *kette = S.u.l.kette; const u8 *W_ = S.f_ + NX + base;
  STAHL(u8 amstab = 0; s32 zuviel = 0; if (S.quer) quer(y, von, bis);)      /* amstab: ein Stab haelt mit, dann kippt nichts ueber die Kante der Auflager */
  for (p = von; p < bis; p++) { k = kette[p]; RX += kx[k]; RZ += kz[k]; if (tr[k] & 0x3F) n++; STAHL(if (tr[k] & 2 && AM_STAB(base + k)) amstab = 1;) }
  ST_Z(besuche, (bis - von) * 2); S.werk += (bis - von) * 5u;
  if (!n) return;
  rechne = (u32)(betrag(RX) + betrag(RZ)) > ((u32)n << (FX + 1)) STAHL(|| amstab);
  if (rechne) {
    s32 W = 0, G = 0, GX = 0, GZ = 0, XX = 0, ZZ = 0, XZ = 0, TX = 0, TZ = 0, TW = 0; u8 runde;
    RX *= 2; RZ *= 2; S.werk += (bis - von) * 8u + 40;
    for (p = von; p < bis; p++) { k = kette[p]; c = base + k; t = tr[k] & 0x3F;
      for (i = 0; t; i++, t >>= 1) if (t & 1) { s32 x = ORT_X(k), z = ORT_Z(k), gx, gz; RUECKE(i, x, z) g = F(halt_steif)(c, y, i); if (g == 4) { gx = x * 4; gz = z * 4; } else { gx = x; gz = z; }
        G += g; GX += gx; GZ += gz; XX += gx * x; ZZ += gz * z; XZ += gx * z; ST_Z(mult, 3);
        STAHL(if (i == 1 && AM_STAB(c)) { s32 f = stab_leer(c); W += f; RX += f * x; RZ += f * z; ST_Z(mult, 2); })      /* Staebe teilen nach dem Hebelgesetz, nicht nach dem Weg */
        if (!i) { s32 q = kf[k]; TW += q; TX += q * x; TZ += q * z; ST_Z(mult, 2); } }
      if ((W_[k] & 0x30) == 0x10 STAHL(&& !ANKERFUSS(c))) risse = 1; }
    if (TW > 0 STAHL(&& !amstab)) kipp = F(kippt)(y, von, bis, RX, RZ, TX + RX - TW * (GX / G), TZ + RZ - TW * (GZ / G));
    for (runde = 0; runde < 6 && G; runde++) {
      s32 X, Z, xx, zz, xz, m, det; u8 nochmal = 0; s16 l = 0, kk = 0;
      s32 gx = GX * 16, gz = GZ * 16, ux, uz;
      cx = gx / G; cz = gz / G; a = W / G; ux = gx - G * cx; uz = gz - G * cz;     /* ux, uz: Rundungsrest der Mitte */
      X = RX * 16 - W * cx; Z = RZ * 16 - W * cz;
      xx = XX * 256 - gx * cx - ux * cx + G * 85; zz = ZZ * 256 - gz * cz - uz * cz + G * 85; xz = XZ * 256 - gz * cx - ux * cz;
      m = xx > zz ? xx : zz; while (m > 65535) { m >>= 4; kk += 4; } while (m > 4095) { m >>= 1; kk++; }
      xx = rs(xx, kk); zz = rs(zz, kk); xz = rs(xz, kk); if (xx < 1) xx = 1; if (zz < 1) zz = 1;
      m = betrag(X); if (betrag(Z) > m) m = betrag(Z);
      while (m >= 131072) { m >>= 1; l--; }
      while (m && m < 65536) { m <<= 1; l++; }
      if (l < 0) { X = rs(X, -l); Z = rs(Z, -l); } else { X *= (s32)1 << l; Z *= (s32)1 << l; }
      det = xx * zz - xz * xz; { s32 v = xx > zz ? xx : zz; if (det < v) det = v; }
      qx = (X * zz - Z * xz) / det; qz = (Z * xx - X * xz) / det; e = l + kk; ST_Z(div, 5); ST_Z(mult, 17);
      if (qx > 262143) qx = 262143; if (qx < -262143) qx = -262143; if (qz > 262143) qz = 262143; if (qz < -262143) qz = -262143;
      while (e < 0) { e++; if (betrag(qx) < 131072) qx *= 2; if (betrag(qz) < 131072) qz *= 2; }
      if (!risse) break;
      /* gerissene Fugen ziehen nicht: herausnehmen und den Rest neu verteilen */
      ST_Z(besuche, bis - von); S.werk += (bis - von) * 3u + 8;
      for (p = von; p < bis; p++) { k = kette[p]; c = base + k; if (tr[k] & 1 && (W_[k] & 0x30) == 0x10 STAHL(&& !ANKERFUSS(c))) {
        s32 x = ORT_X(k), z = ORT_Z(k), f = kf[k]; g = F(halt_steif)(c, y, 0); ST_Z(mult, 3);
        if (f + g * (a + rs(qx * (x * 16 - cx), e) + rs(qz * (z * 16 - cz), e)) < 0) {
          tr[k] = (tr[k] & 0xFE) | 0x40; kf[k] = 0; nochmal = 1;
          W += f; RX += f * x; RZ += f * z; G -= g; GX -= g * x; GZ -= g * z; XX -= g * x * x; ZZ -= g * z * z; XZ -= g * x * z; ST_Z(mult, 8); } } }
      if (!nochmal) break;
    }
  }
  for (p = von; p < bis; p++) { s32 mx = 0, mz = 0; k = kette[p]; c = base + k; t = tr[k] & 0x3F;
    for (i = 0; t; i++, t >>= 1) if (t & 1) {
      s32 f = F(halt_kraft)(k, c, i), bx = 0, bz = 0, dv = 0;
      if (rechne) { s32 x = ORT_X(k), z = ORT_Z(k); RUECKE(i, x, z) g = F(halt_steif)(c, y, i);
        dv = a + rs(qx * (x * 16 - cx), e) + rs(qz * (z * 16 - cz), e); bx = qx; bz = qz; if (g == 4) { dv *= 4; bx *= 4; bz *= 4; }
        bx = rs((bx * 683) / 256, e); bz = rs((bz * 683) / 256, e); ST_Z(mult, 4); }
      f = deckel(f + dv);
      STAHL(if (i == 1 && AM_STAB(c)) { zuviel += f - stab_halt(c, dv); continue; })
      if (i == 0) { kf[k] = (Kr)f; mx = deckel(bx); mz = deckel(bz); if (kipp) { F(lagerfuge)(c, y, f, beide(mx, mz), 0, kipp); tr[k] &= 0x7F; } }
      else if (i == 1) { u8 q = ST_FUGE_VON[S.b[c] & B_STOFF][S.b[c + L] & B_STOFF]; mass(c + L, F_U, c, quot((u32)betrag(f), q, G_ZUG) + quot(beide(bx, bz), q, G_MOMENT)); }
      else { u8 r = (i - 2) >> 1, vor = i & 1; u16 s = r ? NX : 1, nk = vor ? k + s : k - s, ku = vor ? k : nk; u8 q = ST_FUGE_VON[S.b[c] & B_STOFF][S.b[base + nk] & B_STOFF];
        mass(base + ku, r ? F_Z : F_X, base + ku + s, quot((u32)betrag(f), q, G_SCHUB)); S.u.l.sv[r][ku] = deckel(dv); }
    }
    if (!(tr[k] & 1)) { kf[k] = 0; if (kipp && tr[k] & 0x40) F(lagerfuge)(c, y, 0, 0, 0, kipp); }
    kx[k] = (Kr)mx; kz[k] = (Kr)mz;
  }
  STAHL(if (zuviel) stab_rest(von, bis, zuviel);)
}
#define ENDE (KLEIN ? 0x80 : 0x8000)
static void F(scheiben)(u8 y) {
  u16 base = (u16)y * L, k, a = 0, n = 0, von; u8 r;
  for (k = 0; k < L; k++) if (S.b[base + k] & B_STOFF && !(S.u.l.tr[k] & 0x80)) {
    u8 fest = 0; von = n; S.u.l.kette[n++] = (Li)k; S.u.l.tr[k] |= 0x80;
    while (a < n) { u16 j = S.u.l.kette[a++], c = base + j; u8 f = FZ(c), b = S.b[c] & B_STOFF; fest |= S.u.l.tr[j] & 1;
      ST_Z(besuche, 1); ST_Z(bindungen, 4);
#define REIN(bed, m) if ((bed) && !(S.u.l.tr[m] & 0x80) && !gelenk(b, S.b[base + (m)] & B_STOFF)) { S.u.l.tr[m] |= 0x80; S.u.l.kette[n++] = (Li)(m); }
      REIN(FZ(c - 1) & 3, j - 1) REIN(f & 3, j + 1) REIN(FZ((s16)c - NX) & 12, j - NX) REIN(f & 12, j + NX) }
    if (!fest) { F(scheibe)(y, von, n); n = a = von; }      /* nur angehaengte Scheiben zuerst */
    else S.u.l.kette[n - 1] |= ENDE;
  }
  for (von = 0, k = 0; k < n; k++) if (S.u.l.kette[k] & ENDE) { S.u.l.kette[k] &= (Li)~ENDE; F(scheibe)(y, von, k + 1); von = k + 1; }
  /* Ausgleich an den Gelenken erst jetzt weitergeben, sonst zaehlt die Reihenfolge der Scheiben */
  for (k = 0; k < L; k++) if (S.u.l.tr[k] & 0x3C) for (r = 0; r < 4; r++) if (S.u.l.tr[k] >> (r + 2) & 1) {
    u16 s = r > 1 ? NX : 1, nk = r & 1 ? k + s : k - s; Kr *v = &S.u.l.sv[r >> 1][r & 1 ? k : nk]; if (S.u.l.tr[nk] & 1) S.u.l.f[nk] = deckel((s32)S.u.l.f[nk] + *v); *v = 0; }
  /* Lagerfugen erst mit den fertigen Kraeften pruefen: am Rand eines Druckgefaelles ist die Pressung hoeher als im Mittel des Blocks */
  for (k = 0; k < L; k++) if ((S.u.l.tr[k] & 0x81) == 0x81) {
    u16 c = base + k; u8 b = S.b[c] & B_STOFF; s32 f = S.u.l.f[k], g = f, w; ST_Z(bindungen, 4);
#define TIEF(bed, m) if ((bed) && S.u.l.tr[m] & 1 && !gelenk(b, S.b[base + (m)] & B_STOFF)) { w = S.u.l.f[m]; if (w < g) g = w; }
    TIEF(FZ(c - 1) & 3, k - 1) TIEF(FZ(c) & 3, k + 1) TIEF(FZ((s16)c - NX) & 12, k - NX) TIEF(FZ(c) & 12, k + NX)
    if (g < 0) g = 0;
    if ((FZ(c) & 0x30) == 0x10) g = f;      /* der Rand ist schon zerdrueckt, jetzt zaehlt die ganze Fuge */
    F(lagerfuge)(c, y, f, beide(S.u.l.mx[k], S.u.l.mz[k]), f > g ? (u32)(f - g) * KANTE >> 3 : 0, STAHL(S.quer ? quer_schub(c, y, k, f) :) 0);
    STAHL(if (b == ST_STAHL) { if (f > 4 * (s32)beide(S.u.l.mx[k], S.u.l.mz[k])) FZ(c) |= FD; else FZ(c) &= (u8)~FD; knick(c, y, k, f); })
  }
  S.werk += S.voll[y] * 4u;
  if (!y) for (k = 0; k < L; k++) if (S.b[k] & B_STOFF) S.bodenneu += (u32)(s32)S.u.l.f[k];
}

/* ---- Eine Lage: Last sammeln, seitlich verteilen, Scheiben ausgleichen, nach unten geben ---- */
static void F(lage)(u8 y) {
  u16 base = (u16)y * L, k; u16 dmin = 255, dmax = 0, d; u8 i, oben = y < ST_NY - 1;
  const u8 *B = S.b + base, *D = S.d + base, *W = S.f_ + NX + base; Kr *f = S.u.l.f, *mx = S.u.l.mx, *mz = S.u.l.mz; u8 *tr = S.u.l.tr, *n0 = S.u.l.sn[0], *n1 = S.u.l.sn[1]; Li *kette = S.u.l.kette, *kopf = S.u.l.kopf; Haeng *H = S.h + base;
  const u8 feder = S.wucht;
  /* 1. Last sammeln, Schnitte fortsetzen, nach Abstand ordnen */
  ST_Z(leer, L);
  for (k = 0; k < L; k++) {
    u8 b = B[k] & B_STOFF, fu, bis, steif; s32 g;
    STAHL(if (!b && S.quer) S.ph[0][k] = S.ph[1][k] = 0;)
    if (!b) { if (n0[k]) schnitt(0, k, base + L); if (n1[k]) schnitt(1, k, base + L); tr[k] = 0; f[k] = 0; mx[k] = 0; mz[k] = 0; continue; }
    ST_Z(besuche, 1);
    fu = W[k]; bis = 0;
    if (n0[k] | n1[k]) bis = (W[k + L] & 0x30) == 0x20 && !gelenk(b, B[k + L] & B_STOFF);
    steif = fu & 3 && !gelenk(b, B[k + 1] & B_STOFF);
    if (n0[k] && !(steif && bis && (W[k + L + 1] & 0x30) == 0x20 && !gelenk(B[k + 1] & B_STOFF, B[k + L + 1] & B_STOFF))) schnitt(0, k, base + L);
    if (steif) n0[k]++;
    steif = fu & 12 && !gelenk(b, B[k + NX] & B_STOFF);
    if (n1[k] && !(steif && bis && (W[k + L + NX] & 0x30) == 0x20 && !gelenk(B[k + NX] & B_STOFF, B[k + L + NX] & B_STOFF))) schnitt(1, k, base + L);
    if (steif) n1[k]++;
    g = (s32)ST_STOFF[b].gewicht << FX;
    if (feder && innen(k)) { g += (g * feder) >> 7; ST_Z(mult, 1); }
    g += f[k];
    if (y && S.h[base - L + k]) g += (s32)((u32)S.h[base - L + k] << (1 + FX));
    STAHL(if (S.quer) { mx[k] = deckel((s32)mx[k] + S.ph[0][k]); mz[k] = deckel((s32)mz[k] + S.ph[1][k]); if (fu & FS) g += stab_ankunft(base + k, k); })
    d = D[k]; tr[k] = 0; if (d == 255) { f[k] = 0; continue; }
    f[k] = deckel(g);
    if (d == y + 1u) { tr[k] = 1; H[k] = 0; continue; }         /* fester Grund darunter: alles geht senkrecht weiter */
    if (d < dmin) dmin = d; if (d > dmax) dmax = d;
    kette[k] = kopf[d]; kopf[d] = (Li)(k + 1);
  }
  S.werk += S.voll[y] * 7u;
  for (i = 0; i < ST_AUFLASTEN; i++) { const Auflast *a = &S.al[i]; if (a->dauer && a->zelle >= base && a->zelle - base < L && (S.b[a->zelle] & B_STOFF)) f[a->zelle - base] = deckel((s32)f[a->zelle - base] + ((s32)a->gewicht << FX)); }
  STAHL(if (S.quer) seile_lage(base);)
  /* 2. Von fern nach nah: jeder Block gibt seine Last an die Nachbarn, die naeher am Boden sind */
  if (dmax) for (d = dmax; d >= dmin; d--) {
    Li z = kopf[d]; if (!z) continue; kopf[d] = 0;
    for (; z; z = kette[k]) {
      u8 fu, a, w[4], wu = 0, wo = 0, sum = 0, t = 0; u16 haengt = 0; s32 F, X, Z, Rx, Rz; const u8 *fv;
      STAHL(u8 sl[STAB_AUS]; u8 sn;)
      S.werk += 5; k = z - 1; fu = W[k]; a = B[k] & B_STOFF; fv = ST_FUGE_VON[a];
      ST_Z(besuche, 1); ST_Z(bindungen, 5);
      if (fu & 0x30 && (!y || S.d[base + k - L] + (a != ST_GLAS && (S.b[base + k - L] & B_STOFF) == ST_GLAS ? K_GLAS - 1 : 0) < d)) { wu = W_AB; t = 1; }
#define SEITE(j, bed, n) w[j] = 0; if (bed) { u8 e = D[n]; if (e < d) { u8 q = fv[B[n] & B_STOFF]; w[j] = W_SEIT[q]; if (d - e < K_SEIT[q] && w[j] > 1) w[j] = 1; sum += w[j]; } }
      SEITE(0, W[(s16)k - 1] & 3, (s16)k - 1)
      SEITE(1, fu & 3, k + 1)
      SEITE(2, W[(s16)k - NX] & 12, (s16)k - NX)
      SEITE(3, fu & 12, k + NX)
      if (oben && (W[k + L] & 0x30) == 0x20 && D[k + L] < d) { wo = 1; t |= 2; }
      STAHL(sn = fu & FS ? stab_aus(base + k, d, sl) : 0;)
      if (sum | wo STAHL(| sn)) {
        s32 rz = REZ[sum + wu + wo STAHL(+ sn * STAB_W)], fr;
        F = f[k]; X = mx[k]; Z = mz[k]; Rx = X; Rz = Z; fr = F;
        if (sum) for (i = 0; i < 4; i++) if (w[i]) {
          u8 r = i >> 1, vor = i & 1; u16 s = r ? NX : 1, n = vor ? k + s : k - s, ku = vor ? k : n; s32 an = w[i] * rz, V = (F * an) >> 12; Kr *sv = &S.u.l.sv[r][ku];
          ST_Z(mult, 2);
          if (gelenk(a, B[n] & B_STOFF)) { *sv = (Kr)V; t |= (u8)(4 << i); }     /* Gelenk: nur Querkraft, das Moment bleibt in der Scheibe */
          else {
            s32 ax = 0, az = 0, h = V / 2, bm; Kr *sm = &S.u.l.sm[r][ku];
            if (X) { ax = X * an / 4096; Rx -= ax; ST_Z(mult, 1); }
            if (Z) { az = Z * an / 4096; Rz -= az; ST_Z(mult, 1); }
            bm = r ? az : ax; if (vor) { *sm = deckel(*sm + bm - h); *sv = deckel((s32)*sv + V); bm -= V; } else { *sm = deckel(*sm + bm + h); *sv = deckel((s32)*sv - V); bm += V; }
            if (r) az = bm; else ax = bm;
            mx[n] = deckel(mx[n] + ax); mz[n] = deckel(mz[n] + az);
          }
          f[n] = deckel((s32)f[n] + V); fr -= V;
        }
        STAHL(for (i = 0; i < sn; i++) { s32 V = i + 1 == sn && !wu && !wo ? fr : (F * STAB_W * rz) >> 12; stab_nimmt(sl[i], base + k, k, V); fr -= V; } if (sn && AM_STAB(base + k)) t |= 2; X = mx[k] - X; Z = mz[k] - Z; Rx += X; Rz += Z;)     /* X, Z: Moment aus schraegen Staeben */
        if (wo) { s32 V = wu ? (F * rz) >> 12 : fr; u32 e; if (V < 0) V = 0; e = (u32)V >> (1 + FX); if (e > HMAX) e = HMAX; haengt = (u16)e; fr -= V; }
        f[k] = (Kr)fr; mx[k] = (Kr)Rx; mz[k] = (Kr)Rz;
      }
      if (haengt != H[k]) { if (haengt > H[k] + 1u || H[k] > haengt + 1u) S.unruhe = 1; H[k] = (Haeng)haengt; }
      tr[k] = t;
    }
  }
  verteile(y);
  F(scheiben)(y);
}
#endif

#undef F
#undef ENDE
#undef REIN
#undef TIEF
#undef SEITE
#undef LAGE_STAHL
