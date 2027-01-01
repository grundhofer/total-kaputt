/* N64: eine Lage, die mitten im Tick anhalten kann. Wird von lage.h eingebunden, wie diese zweimal (ohne und mit Stahlbau).
   verteile(), scheibe(), scheiben() und lage() halten an festen Stellen (UEBER), legen ihre Zwischenwerte in S.t ab und rechnen im naechsten
   Tick weiter. Rechnung, Reihenfolge und Zuteilung sind sonst wie in lage.h. Aendert sich dort etwas, hier nachziehen.
   Mit -DST_TEILPROBE haelt jede Stelle wirklich an und rechnet sofort weiter: dann muss jede Pruefsumme der ungeteilten Fassung gleichen. */
#ifndef VERTEILE_DA                /* nur einmal: hier gibt es nichts mit Stahl */
#define VERTEILE_DA
#ifdef ST_TEILPROBE
#define UEBER 1
#else
#define UEBER (S.teil < 0)
#endif
/* Fortsetzen heisst: Schleife mit gemerktem Anfang neu beginnen, nie mitten hineinspringen. Spruenge in Schleifen kosteten hier bis 30 % [G] */
/* Nachbarn auf festem Halt gleichen ihre Druckkraft an (Schubsteifigkeit der Stossfuge). Das Moment daraus bekommt die Scheibe,
   sie schiebt den gleichmaessigen Anteil zurueck; geglaettet wird also nur, was schroff von Block zu Block springt. */
static u8 verteile(u8 y) {
  u16 base = (u16)y * L, k; Kr links = 0, *davor = S.t.davor; const u8 *B = S.b + base, *W = S.f_ + NX + base, *tr = S.u.l.tr; Kr *f = S.u.l.f, *mx = S.u.l.mx, *mz = S.u.l.mz; u8 vl = 0; u16 x = 0;
  /* f wird an Ort und Stelle ersetzt: links und davor halten die alten Werte, damit gespiegelt dasselbe herauskommt */
  u16 zeile, wo = S.t.wo_v;
  if (!wo) { for (k = 0; k < NX; k++) davor[k] = 0; S.t.zeile = 0; }
  for (zeile = S.t.zeile; zeile < L; zeile += NX) { if (UEBER && !(wo && zeile == S.t.zeile)) { S.t.zeile = zeile; S.t.wo_v = 1; return 0; }      /* links und vl sind am Zeilenanfang ohne Bedeutung: ueber den Rand gibt es keine Fuge */
  for (k = zeile; k < zeile + NX; k++) {
    s32 a = f[k], n = a, v; u8 b = B[k] & B_STOFF, t = b ? tr[k] & 1 : 0;
    if (b) KOSTET(6);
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
  } }
  S.werk += S.voll[y] * 6u;
  return 1;
}
#endif

/* 1 = fertig, 0 = angehalten */
#define RX r.RX
#define RZ r.RZ
#define W r.W
#define G r.G
#define GX r.GX
#define GZ r.GZ
#define XX r.XX
#define ZZ r.ZZ
#define XZ r.XZ
static u8 F(scheibe)(u8 y, u16 von, u16 bis) {
  u16 base = (u16)y * L, p, k, c, n = 0; u8 i, t, g; Rest r;
  Kr *kf = S.u.l.f, *kx = S.u.l.mx, *kz = S.u.l.mz; u8 *tr = S.u.l.tr; const Li *kette = S.u.l.kette; const u8 *W_ = S.f_ + NX + base;
  u8 wo = S.t.wo_s, erst = 1;       /* 0 Anfang, 1 Runden, 2 Uebertragen */
  if (wo) r = S.t.r; else {
  { Rest leer_ = {0}; r = leer_; }
  STAHL(if (S.quer) quer(y, von, bis);)      /* nur hier am Anfang: nach einer Pause duerfte weder quer() noch stab_leer() noch einmal laufen */
  for (p = von; p < bis; p++) { k = kette[p]; RX += kx[k]; RZ += kz[k]; if (tr[k] & 0x3F) n++; STAHL(if (tr[k] & 2 && AM_STAB(base + k)) r.amstab = 1;) }
  ST_Z(besuche, (bis - von) * 2); S.werk += (bis - von) * 5u; KOSTET((bis - von) * 5u);
  if (!n) return 1;
  r.rechne = (u32)(betrag(RX) + betrag(RZ)) > ((u32)n << (FX + 1)) STAHL(|| r.amstab);
  if (r.rechne) {
    { s32 TX = 0, TZ = 0, TW = 0;
    RX *= 2; RZ *= 2; S.werk += (bis - von) * 8u + 40; KOSTET((bis - von) * 8u + 40);
    for (p = von; p < bis; p++) { k = kette[p]; c = base + k; t = tr[k] & 0x3F;
      for (i = 0; t; i++, t >>= 1) if (t & 1) { s32 x = ORT_X(k), z = ORT_Z(k), gx, gz; RUECKE(i, x, z) g = F(halt_steif)(c, y, i); if (g == 4) { gx = x * 4; gz = z * 4; } else { gx = x; gz = z; }
        G += g; GX += gx; GZ += gz; XX += gx * x; ZZ += gz * z; XZ += gx * z; ST_Z(mult, 3);
        STAHL(if (i == 1 && AM_STAB(c)) { s32 f = stab_leer(c); W += f; RX += f * x; RZ += f * z; ST_Z(mult, 2); })      /* Staebe teilen nach dem Hebelgesetz, nicht nach dem Weg */
        if (!i) { s32 q = kf[k]; TW += q; TX += q * x; TZ += q * z; ST_Z(mult, 2); } }
      if ((W_[k] & 0x30) == 0x10 STAHL(&& !ANKERFUSS(c))) r.risse = 1; }
    if (TW > 0 STAHL(&& !r.amstab)) r.kipp = F(kippt)(y, von, bis, RX, RZ, TX + RX - TW * (GX / G), TZ + RZ - TW * (GZ / G)); }
  } }
  if (wo < 2) {
    if (r.rechne) for (; r.runde < 6 && G; r.runde++) {
      if (UEBER && !(wo && erst)) { S.t.r = r; S.t.wo_s = 1; return 0; }
      erst = 0;
      {
      s32 X, Z, xx, zz, xz, m, det; u8 nochmal = 0; s16 l = 0, kk = 0;
      s32 gx = GX * 16, gz = GZ * 16, ux, uz;
      s32 a, qx, qz, cx, cz; s16 e;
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
      r.a = a; r.qx = qx; r.qz = qz; r.cx = cx; r.cz = cz; r.e = e;
      if (!r.risse) break;
      /* gerissene Fugen ziehen nicht: herausnehmen und den Rest neu verteilen */
      ST_Z(besuche, bis - von); S.werk += (bis - von) * 3u + 8; KOSTET((bis - von) * 3u + 8);
      for (p = von; p < bis; p++) { k = kette[p]; c = base + k; if (tr[k] & 1 && (W_[k] & 0x30) == 0x10 STAHL(&& !ANKERFUSS(c))) {
        s32 x = ORT_X(k), z = ORT_Z(k), f = kf[k]; g = F(halt_steif)(c, y, 0); ST_Z(mult, 3);
        if (f + g * (a + rs(qx * (x * 16 - cx), e) + rs(qz * (z * 16 - cz), e)) < 0) {
          tr[k] = (tr[k] & 0xFE) | 0x40; kf[k] = 0; nochmal = 1;
          W += f; RX += f * x; RZ += f * z; G -= g; GX -= g * x; GZ -= g * z; XX -= g * x * x; ZZ -= g * z * z; XZ -= g * x * z; ST_Z(mult, 8); } } }
      if (!nochmal) break;
      }
    }
    r.p = von;
  }
#undef RX
#undef RZ
#undef W
#undef G
#undef GX
#undef GZ
#undef XX
#undef ZZ
#undef XZ
  for (erst = wo == 2; r.p < bis; r.p += 16) {
  if (UEBER && !erst) { S.t.r = r; S.t.wo_s = 2; return 0; }
  erst = 0;
  { u16 bis_ = r.p + 16 < bis ? r.p + 16 : bis; const s32 a = r.a, qx = r.qx, qz = r.qz, cx = r.cx, cz = r.cz; const s16 e = r.e; const u16 kipp = r.kipp; const u8 rechne = r.rechne;
  for (p = r.p; p < bis_; p++) { s32 mx = 0, mz = 0; k = kette[p]; c = base + k; t = tr[k] & 0x3F;
    for (i = 0; t; i++, t >>= 1) if (t & 1) {
      s32 f = F(halt_kraft)(k, c, i), bx = 0, bz = 0, dv = 0;
      if (rechne) { s32 x = ORT_X(k), z = ORT_Z(k); RUECKE(i, x, z) g = F(halt_steif)(c, y, i);
        dv = a + rs(qx * (x * 16 - cx), e) + rs(qz * (z * 16 - cz), e); bx = qx; bz = qz; if (g == 4) { dv *= 4; bx *= 4; bz *= 4; }
        bx = rs((bx * 683) / 256, e); bz = rs((bz * 683) / 256, e); ST_Z(mult, 4); }
      f = deckel(f + dv);
      STAHL(if (i == 1 && AM_STAB(c)) { r.zuviel += f - stab_halt(c, dv); continue; })
      if (i == 0) { kf[k] = (Kr)f; mx = deckel(bx); mz = deckel(bz); if (kipp) { F(lagerfuge)(c, y, f, beide(mx, mz), 0, kipp); tr[k] &= 0x7F; } }
      else if (i == 1) { u8 q = ST_FUGE_VON[S.b[c] & B_STOFF][S.b[c + L] & B_STOFF]; mass(c + L, F_U, c, quot((u32)betrag(f), q, G_ZUG) + quot(beide(bx, bz), q, G_MOMENT)); }
      else { u8 ri = (i - 2) >> 1, vor = i & 1; u16 s = ri ? NX : 1, nk = vor ? k + s : k - s, ku = vor ? k : nk; u8 q = ST_FUGE_VON[S.b[c] & B_STOFF][S.b[base + nk] & B_STOFF];
        mass(base + ku, ri ? F_Z : F_X, base + ku + s, quot((u32)betrag(f), q, G_SCHUB)); S.u.l.sv[ri][ku] = deckel(dv); }
    }
    if (!(tr[k] & 1)) { kf[k] = 0; if (kipp && tr[k] & 0x40) F(lagerfuge)(c, y, 0, 0, 0, kipp); }
    kx[k] = (Kr)mx; kz[k] = (Kr)mz;
  } } }
  STAHL(if (r.zuviel) stab_rest(von, bis, r.zuviel);)
  return 1;
}
#define ENDE (KLEIN ? 0x80 : 0x8000)
#define SICHERN(m) { S.t.k = k; S.t.n = n; S.t.von = von; S.t.wo_n = m; return 0; }
static u8 F(scheiben)(u8 y) {
  u16 base = (u16)y * L, k, a = 0, n = 0, von = 0; u8 r;
  u8 wo = S.t.wo_n;                 /* 0 Anfang, 1 haengende Scheiben, 2 die uebrigen, 3 Lagerfugen */
  if (wo == 1 || wo == 2) { k = S.t.k; n = S.t.n; von = S.t.von; if (!F(scheibe)(y, von, wo == 1 ? n : k + 1)) return 0; if (wo == 1) n = a = von; else von = k + 1; k++; } else k = 0;
  if (wo < 2) {
  for (; k < L; k++) if (S.b[base + k] & B_STOFF && !(S.u.l.tr[k] & 0x80)) {
    u8 fest = 0; von = n; S.u.l.kette[n++] = (Li)k; S.u.l.tr[k] |= 0x80;
    while (a < n) { u16 j = S.u.l.kette[a++], c = base + j; u8 f = FZ(c), b = S.b[c] & B_STOFF; fest |= S.u.l.tr[j] & 1;
      ST_Z(besuche, 1); ST_Z(bindungen, 4);
#define REIN(bed, m) if ((bed) && !(S.u.l.tr[m] & 0x80) && !gelenk(b, S.b[base + (m)] & B_STOFF)) { S.u.l.tr[m] |= 0x80; S.u.l.kette[n++] = (Li)(m); }
      REIN(FZ(c - 1) & 3, j - 1) REIN(f & 3, j + 1) REIN(FZ((s16)c - NX) & 12, j - NX) REIN(f & 12, j + NX) }
    if (!fest) { S.t.wo_s = 0; if (!F(scheibe)(y, von, n)) SICHERN(1) n = a = von; }      /* nur angehaengte Scheiben zuerst */
    else S.u.l.kette[n - 1] |= ENDE;
  }
  von = k = 0; }
  if (wo < 3) {
  for (; k < n; k++) if (S.u.l.kette[k] & ENDE) { S.u.l.kette[k] &= (Li)~ENDE; S.t.wo_s = 0; if (!F(scheibe)(y, von, k + 1)) SICHERN(2) von = k + 1; }
  /* Ausgleich an den Gelenken erst jetzt weitergeben, sonst zaehlt die Reihenfolge der Scheiben */
  for (k = 0; k < L; k++) if (S.u.l.tr[k] & 0x3C) for (r = 0; r < 4; r++) if (S.u.l.tr[k] >> (r + 2) & 1) {
    u16 s = r > 1 ? NX : 1, nk = r & 1 ? k + s : k - s; Kr *v = &S.u.l.sv[r >> 1][r & 1 ? k : nk]; if (S.u.l.tr[nk] & 1) S.u.l.f[nk] = deckel((s32)S.u.l.f[nk] + *v); *v = 0; }
  /* Lagerfugen erst mit den fertigen Kraeften pruefen: am Rand eines Druckgefaelles ist die Pressung hoeher als im Mittel des Blocks */
  S.t.zeile = 0; }
  for (von = S.t.zeile; von < L; von += NX) { if (UEBER && !(wo == 3 && von == S.t.zeile)) { S.t.zeile = von; S.t.wo_n = 3; return 0; }
  for (k = von; k < von + NX; k++) if ((S.u.l.tr[k] & 0x81) == 0x81) { KOSTET(4);
    u16 c = base + k; u8 b = S.b[c] & B_STOFF; s32 f = S.u.l.f[k], g = f, w; ST_Z(bindungen, 4);
#define TIEF(bed, m) if ((bed) && S.u.l.tr[m] & 1 && !gelenk(b, S.b[base + (m)] & B_STOFF)) { w = S.u.l.f[m]; if (w < g) g = w; }
    TIEF(FZ(c - 1) & 3, k - 1) TIEF(FZ(c) & 3, k + 1) TIEF(FZ((s16)c - NX) & 12, k - NX) TIEF(FZ(c) & 12, k + NX)
    if (g < 0) g = 0;
    if ((FZ(c) & 0x30) == 0x10) g = f;      /* der Rand ist schon zerdrueckt, jetzt zaehlt die ganze Fuge */
    F(lagerfuge)(c, y, f, beide(S.u.l.mx[k], S.u.l.mz[k]), f > g ? (u32)(f - g) * KANTE >> 3 : 0, STAHL(S.quer ? quer_schub(c, y, k, f) :) 0);
    STAHL(if (b == ST_STAHL) { if (f > 4 * (s32)beide(S.u.l.mx[k], S.u.l.mz[k])) FZ(c) |= FD; else FZ(c) &= (u8)~FD; knick(c, y, k, f); })
  } }
  S.werk += S.voll[y] * 4u;
  if (!y) for (k = 0; k < L; k++) if (S.b[k] & B_STOFF) S.bodenneu += (u32)(s32)S.u.l.f[k];
  return 1;
}


/* ---- Eine Lage: Last sammeln, seitlich verteilen, Scheiben ausgleichen, nach unten geben ---- */
/* 1 = fertig, 0 = angehalten: S.t und S.u.l halten den Stand */
static u8 F(lage)(u8 y) {
  u16 base = (u16)y * L, k; u16 dmin = 255, dmax = 0, d; u8 i, oben = y < ST_NY - 1;
  const u8 *B = S.b + base, *D = S.d + base, *W = S.f_ + NX + base; Kr *f = S.u.l.f, *mx = S.u.l.mx, *mz = S.u.l.mz; u8 *tr = S.u.l.tr, *n0 = S.u.l.sn[0], *n1 = S.u.l.sn[1]; Li *kette = S.u.l.kette, *kopf = S.u.l.kopf; Haeng *H = S.h + base;
  const u8 feder = S.wucht;
  /* 1. Last sammeln, Schnitte fortsetzen, nach Abstand ordnen */
  u8 wo = S.t.wo, erst; u16 zeile; Li z = 0;      /* 0 Anfang, 1 Sammeln, 2 Verteilen, 3 Druckausgleich, 4 Scheiben */
  if (!wo) { ST_Z(leer, L); S.t.zeile = 0; } else { dmin = S.t.dmin; dmax = S.t.dmax; }
  if (wo < 2) {
  for (zeile = S.t.zeile; zeile < L; zeile += NX) { if (UEBER && !(wo && zeile == S.t.zeile)) { S.t.zeile = zeile; S.t.dmin = dmin; S.t.dmax = dmax; S.t.wo = 1; return 0; }
  for (k = zeile; k < zeile + NX; k++) {
    u8 b = B[k] & B_STOFF, fu, bis, steif; s32 g;
    STAHL(if (!b && S.quer) S.ph[0][k] = S.ph[1][k] = 0;)
    if (!b) { if (n0[k]) schnitt(0, k, base + L); if (n1[k]) schnitt(1, k, base + L); tr[k] = 0; f[k] = 0; mx[k] = 0; mz[k] = 0; continue; }
    ST_Z(besuche, 1); KOSTET(7);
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
  } }
  S.t.dmin = dmin; S.t.dmax = dmax;
  S.werk += S.voll[y] * 7u;
  for (i = 0; i < ST_AUFLASTEN; i++) { const Auflast *a = &S.al[i]; if (a->dauer && a->zelle >= base && a->zelle - base < L && (S.b[a->zelle] & B_STOFF)) f[a->zelle - base] = deckel((s32)f[a->zelle - base] + ((s32)a->gewicht << FX)); }
  STAHL(if (S.quer) seile_lage(base);)
  }
  /* 2. Von fern nach nah: jeder Block gibt seine Last an die Nachbarn, die naeher am Boden sind */
  erst = wo == 2;
  if (erst) { d = S.t.d; z = (Li)S.t.z; } else d = dmax;
  if (wo < 3 && dmax) for (; d >= dmin; d--) {
    if (!erst) { z = kopf[d]; if (!z) continue; kopf[d] = 0; }
    for (; z; z = kette[k]) {
      if (UEBER && !erst) { S.t.d = d; S.t.z = z; S.t.wo = 2; return 0; }
      erst = 0;
      {
      u8 fu, a, w[4], wu = 0, wo = 0, sum = 0, t = 0; u16 haengt = 0; s32 F, X, Z, Rx, Rz; const u8 *fv;
      STAHL(u8 sl[STAB_AUS]; u8 sn;)
      S.werk += 5; KOSTET(5); k = z - 1; fu = W[k]; a = B[k] & B_STOFF; fv = ST_FUGE_VON[a];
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
  }
  if (wo < 3) S.t.wo_v = 0;
  if (wo < 4) { if (!verteile(y)) { S.t.wo = 3; return 0; } S.t.wo_n = 0; }
  if (!F(scheiben)(y)) { S.t.wo = 4; return 0; }
  S.t.wo = 0; return 1;
}
#undef SICHERN
