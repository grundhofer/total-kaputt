/* Nativer Lauf einer Szene mit Aufzeichnung: pruefling <szene> <abstand der Bilder>  -> JSON-Zeilen auf stdout
   pruefling hash <szene>  -> nur Pruefsumme.  Beobachtet von aussen: Erhaltung, Schweben, Aenderungsliste. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "szenen.h"
static u8 war[ST_ZELLEN], schatten_s[ST_ZELLEN], schatten_r[ST_ZELLEN]; static u16 schweb_v[ST_ZELLEN], schweb_f[ST_ZELLEN];
static char pst[1 << 20], pev[1 << 20]; static int nst, nev, im_stueck, soll_block, aktion;
static u32 fehl_block, start_n, n_stueck, n_zerst, n_zerst_aktion;
static u8 geholt[ST_ZELLEN];
void sz_m_stueck(const StStueck *s) {
  if (im_stueck) { nst += sprintf(pst + nst, "]}"); if (soll_block) fehl_block++; }
  nst += sprintf(pst + nst, "%s{\"nr\":%u,\"n\":%u,\"m\":%u,\"s\":[%d,%d,%d],\"d\":[%d,%d,%d],\"k\":[%d,%d],\"kippt\":%u,\"b\":[", nst ? "," : "", s->nummer, s->bloecke, (unsigned)s->masse, s->sx, s->sy, s->sz, s->dx, s->dy, s->dz, s->kx, s->kz, s->kippt);
  im_stueck = 1; soll_block = s->bloecke;
}
void sz_m_block(const StBlock *b) {
  if (b->zelle >= ST_ZELLEN || !war[b->zelle] || war[b->zelle] != b->stoff || geholt[b->zelle] || st_zelle(b->zelle)) fehl_block++; else geholt[b->zelle] = 1;
  if (nst < (int)sizeof pst - 200) nst += sprintf(pst + nst, "%s%u", pst[nst - 1] == '[' ? "" : ",", b->zelle);
  soll_block--;
}
void sz_m_ereignis(const StEreignis *e) { if (nev < (int)sizeof pev - 200) nev += sprintf(pev + nev, "%s[%u,%u,%u,%u]", nev ? "," : "", e->art, e->richtung, e->zelle, e->wert); }
void sz_m_aktion(const Aktion *a) { (void)a; aktion = 1; }

/* Was hat keinen Weg zum Boden? fug=0: nur Beruehrung der Bloecke, fug=1: ueber gemeldete Fugen */
static u16 schweben(u16 *alter, int fug) {
  static u16 st[ST_ZELLEN]; static u8 ok[ST_ZELLEN]; int n = 0, i; u16 mx = 0; memset(ok, 0, sizeof ok);
  for (i = 0; i < ST_LAGE; i++) if (st_zelle(i) && (!fug || st_fugen(i) >> ST_UNTEN & 1)) { ok[i] = 1; st[n++] = i; }
  while (n) { int c = st[--n], x = c % ST_NX, z = c / ST_NX % ST_NZ, y = c / ST_LAGE, f = fug ? st_fugen(c) : 63;
    int frei[6] = {x > 0, x < ST_NX - 1, z > 0, z < ST_NZ - 1, y > 0, y < ST_NY - 1}, off[6] = {-1, 1, -ST_NX, ST_NX, -ST_LAGE, ST_LAGE};
    for (i = 0; i < 6; i++) if (frei[i] && f >> i & 1 && st_zelle(c + off[i]) && !ok[c + off[i]]) { ok[c + off[i]] = 1; st[n++] = c + off[i]; } }
  for (i = 0; i < ST_ZELLEN; i++) { if (st_zelle(i) && !ok[i]) alter[i]++; else alter[i] = 0; if (alter[i] > mx) mx = alter[i]; }
  return mx;
}
static void bild(void) {
  int i; printf(",\"l\":\""); for (i = 0; i < ST_ZELLEN; i++) printf("%02x", st_zelle(i) ? st_last(i) : 0);
  printf("\",\"r\":\""); for (i = 0; i < ST_ZELLEN; i++) putchar('0' + (st_zelle(i) ? st_riss(i) : 0)); putchar('"');
}
int main(int c, char **v) {
  if (c > 2 && !strcmp(v[1], "hash")) { sz_start(atoi(v[2])); while (sz_schritt()) {} printf("%08x\n", sz_hash()); return 0; }
  if (c > 2 && !strcmp(v[1], "sichern")) {    /* Zustand mitten im Lauf sichern, weiterrechnen, zurueck, nochmal */
    static u8 alt[1 << 22]; u32 gr, h1, h2; int i, n; u8 *z; sz_start(atoi(v[2])); for (i = 0; i < 40; i++) sz_schritt();
    z = st_zustand(&gr); if (gr > sizeof alt) return 4; memcpy(alt, z, gr); h1 = h2 = 0;
    for (n = 0; n < 60; n++) { st_tick(ST_BUDGET); for (i = 0; i < ST_ZELLEN; i++) h1 = h1 * 31 + st_last(i) + st_zelle(i) + st_riss(i); StStueck s; StBlock b; while (st_stueck(&s)) while (st_stueck_block(&b)) h1 = h1 * 31 + b.zelle; }
    memset(z, 0xA5, gr); memcpy(z, alt, gr);
    for (n = 0; n < 60; n++) { st_tick(ST_BUDGET); for (i = 0; i < ST_ZELLEN; i++) h2 = h2 * 31 + st_last(i) + st_zelle(i) + st_riss(i); StStueck s; StBlock b; while (st_stueck(&s)) while (st_stueck_block(&b)) h2 = h2 * 31 + b.zelle; }
    printf("%d\n", h1 == h2); return 0; }
  u32 g; int abst = atoi(v[2]), i; u16 sv = 0, sf = 0; u32 fehl_neu = 0, k_max = 0, k_max_t = 0; double k_sum = 0; u32 b_max = 0; StZaehler zmax = {0, 0, 0, 0, 0};
  sz_start(atoi(v[1])); st_zustand(&g);
  for (i = 0; i < ST_ZELLEN; i++) if ((war[i] = st_zelle(i))) start_n++;
  for (;;) { u16 a = st_aenderung(); if (a == ST_KEINE) break; schatten_s[a] = st_zelle(a); schatten_r[a] = st_riss(a); }
  printf("{\"kopf\":1,\"nx\":%d,\"ny\":%d,\"nz\":%d,\"laden\":%u,\"ruht\":%u,\"n\":%u,\"zustand\":%u,\"bodenlast\":%u", ST_NX, ST_NY, ST_NZ, sz.laden_ticks, st_ruht(), start_n, g, st_bodenlast());
  bild(); printf("}\n");
  for (;;) {
    nst = nev = im_stueck = aktion = 0; memset(geholt, 0, sizeof geholt); StZaehler za = st_zaehler;
    if (!sz_schritt()) break;
    if (im_stueck) { nst += sprintf(pst + nst, "]}"); if (soll_block) fehl_block++; }
    StZaehler zd = {st_zaehler.besuche - za.besuche, st_zaehler.bindungen - za.bindungen, st_zaehler.leer - za.leer, st_zaehler.mult - za.mult, st_zaehler.div - za.div};
    u32 k = ST_KOSTEN(zd); k_sum += k; if (k > k_max) { k_max = k; k_max_t = sz.tick; zmax = zd; } if (zd.besuche > b_max) b_max = zd.besuche;
    int n = 0, erst = 1; printf("{\"t\":%u,\"a\":%d,\"weg\":[", sz.tick, aktion);
    for (i = 0; i < ST_ZELLEN; i++) { u8 j = st_zelle(i); if (j) n++;
      if (j && j != war[i]) fehl_block++;                       /* Block aus dem Nichts oder Stoff gewechselt */
      if (war[i] && !j) { if (geholt[i]) n_stueck++; else { n_zerst++; if (aktion) n_zerst_aktion++; printf("%s%d", erst ? "" : ",", i); erst = 0; } }
      war[i] = j; }
    for (i = 0; i < 2 * ST_ZELLEN; i++) { u16 a = st_aenderung(); if (a == ST_KEINE) break; schatten_s[a] = st_zelle(a); schatten_r[a] = st_riss(a); }
    for (i = 0; i < ST_ZELLEN; i++) if (schatten_s[i] != st_zelle(i) || (st_zelle(i) && schatten_r[i] != st_riss(i))) fehl_neu++;
    u16 q = schweben(schweb_v, 0); if (q > sv) sv = q; q = schweben(schweb_f, 1); if (q > sf) sf = q;
    printf("],\"n\":%d,\"st\":[%s],\"ev\":[%s],\"k\":%u,\"bl\":%u,\"ruht\":%u", n, pst + 0 * (pst[nst] = 0), pev + 0 * (pev[nev] = 0), k, st_bodenlast(), st_ruht());
    if (sz.tick % abst == 0 || sz.tick == 1) bild();
    printf("}\n");
  }
  int rest = 0; for (i = 0; i < ST_ZELLEN; i++) if (st_zelle(i)) rest++;
  printf("{\"ende\":1,\"hash\":\"%08x\",\"start\":%u,\"rest\":%d,\"stuecke\":%u,\"zerstoert\":%u,\"zerst_aktion\":%u,\"fehl_block\":%u,\"fehl_neu\":%u,\"schweb_v\":%u,\"schweb_f\":%u,\"k_max\":%u,\"k_max_t\":%u,\"k_mittel\":%.0f,\"b_max\":%u,\"zmax\":[%u,%u,%u,%u,%u]}\n",
    sz_hash(), start_n, rest, n_stueck, n_zerst, n_zerst_aktion, fehl_block, fehl_neu, sv, sf, k_max, k_max_t, k_sum / (sz.tick ? sz.tick : 1), b_max, zmax.besuche, zmax.bindungen, zmax.leer, zmax.mult, zmax.div);
  return 0;
}
