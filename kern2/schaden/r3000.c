/* Kopie aus koerper/pruefung/r3000.c; neu: FUNK waehlt die gemessene Funktion, hash dezimal (= Schaden in 100 Euro) */
/* Zaehlmodell R3000A (MIPS I, ganzzahlig). Keine Messung auf einer Konsole.
   Je Befehl 1 Takt, RAM lesen 5, i-Cache 4 KB direkt / Fehler 7, Schreibpuffer 4 Eintraege zu je 4 Takten,
   mult 6/9/13 nach erstem Faktor, div 36. Nicht enthalten: DMA-Konflikte, Interrupts, Speicherauffrischung.
   Kopie von kern/test/mips/r3000.c mit anderer Auswertung: Takte je koe_tick und je Funktion (ohne aufgerufene).
   r3000 <elf> <szene> [vorsichtig] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef uint32_t u32; typedef int32_t s32; typedef uint64_t u64;
#define RAM (8u << 20)      /* groesser als die PS1, damit auch zu grosse Kerne laufen; der Verbrauch wird gemeldet */
static uint8_t *ram; static u32 R[32], HI, LO, pc, npc, tag[256], stapel_tief = 0xffffffff; static u64 takt, frei, puffer[4], ins; static int pz;
static int LES = 5, FEHL = 7;
#define NF 32
static struct { char name[40]; u32 adr; u64 max, sum, n; u32 max_i; } F[NF]; static int nf, tief[NF]; static u32 rueck[64], welche[64]; static u64 anfang[64]; static int kt;
static u32 pt, pe; static u64 *eig; static int an_; /* Takte je Befehlsadresse */
static void aus(const char *t, u32 a) { fprintf(stderr, "r3000: %s %08x bei pc %08x\n", t, a, pc); exit(3); }
static uint8_t *ptr(u32 a) { u32 p = a & 0x1fffffff; if (p >= RAM) aus("Adresse", a); return ram + p; }
static void lad(void) { takt += LES - 1; }
static void schr(void) { u64 v = puffer[(pz + 3) & 3], s; if (puffer[pz] > takt) takt = puffer[pz]; s = (v > takt ? v : takt) + 4; puffer[pz] = s; pz = (pz + 1) & 3; }
static u32 w4(u32 a) { u32 v; if (a & 3) aus("krumme Adresse", a); memcpy(&v, ptr(a), 4); return v; }
static u32 lauf(u32 ein, u32 a0) {
  R[4] = a0; R[31] = 0xdead0000; R[29] = 0x801ffff0; pc = ein; npc = pc + 4;
  while (pc != 0xdead0000) {
    int k; if (kt && pc == rueck[kt - 1] ) { int f = welche[--kt]; u64 d = takt - anfang[kt]; F[f].sum += d; if (d > F[f].max) { F[f].max = d; F[f].max_i = F[f].n; } F[f].n++; }
    for (k = 0; k < nf; k++) if (F[k].adr == pc && kt < 64) { rueck[kt] = R[31]; welche[kt] = k; anfang[kt++] = takt; }
    u64 t0 = takt; u32 pc0 = pc; u32 l = pc >> 4 & 255; if (tag[l] != pc >> 4) { tag[l] = pc >> 4; takt += FEHL; }
    u32 i = w4(pc), c = pc; pc = npc; npc += 4; takt++; ins++; if (R[29] < stapel_tief) stapel_tief = R[29];
    u32 op = i >> 26, rs = i >> 21 & 31, rt = i >> 16 & 31, rd = i >> 11 & 31, sh = i >> 6 & 31, f = i & 63, ui = i & 0xffff; s32 im = (int16_t)i; u32 a = R[rs] + im, ziel = c + 4 + ((u32)im << 2);
    switch (op) {
    case 0: switch (f) {
      case 0: R[rd] = R[rt] << sh; break; case 2: R[rd] = R[rt] >> sh; break; case 3: R[rd] = (s32)R[rt] >> sh; break;
      case 4: R[rd] = R[rt] << (R[rs] & 31); break; case 6: R[rd] = R[rt] >> (R[rs] & 31); break; case 7: R[rd] = (s32)R[rt] >> (R[rs] & 31); break;
      case 8: npc = R[rs]; break; case 9: { u32 q = R[rs]; R[rd] = c + 8; npc = q; } break;
      case 16: case 18: if (frei > takt) takt = frei; R[rd] = f == 16 ? HI : LO; break; case 17: HI = R[rs]; break; case 19: LO = R[rs]; break;
      case 24: case 25: { s32 v = R[rs]; u32 b = f == 24 && v < 0 ? ~v : v; frei = takt + (b < 0x800 ? 6 : b < 0x100000 ? 9 : 13); u64 q = f == 24 ? (u64)((int64_t)v * (s32)R[rt]) : (u64)R[rs] * R[rt]; LO = q; HI = q >> 32; } break;
      case 26: frei = takt + 36; if (!R[rt]) { LO = (s32)R[rs] < 0 ? 1 : 0xffffffff; HI = R[rs]; } else if (R[rs] == 0x80000000 && R[rt] == 0xffffffff) { LO = R[rs]; HI = 0; } else { LO = (s32)R[rs] / (s32)R[rt]; HI = (s32)R[rs] % (s32)R[rt]; } break;
      case 27: frei = takt + 36; if (!R[rt]) { LO = 0xffffffff; HI = R[rs]; } else { LO = R[rs] / R[rt]; HI = R[rs] % R[rt]; } break;
      case 32: case 33: R[rd] = R[rs] + R[rt]; break; case 34: case 35: R[rd] = R[rs] - R[rt]; break; case 36: R[rd] = R[rs] & R[rt]; break; case 37: R[rd] = R[rs] | R[rt]; break;
      case 38: R[rd] = R[rs] ^ R[rt]; break; case 39: R[rd] = ~(R[rs] | R[rt]); break; case 42: R[rd] = (s32)R[rs] < (s32)R[rt]; break; case 43: R[rd] = R[rs] < R[rt]; break;
      default: aus("Befehl nicht in MIPS I", i); } break;
    case 1: { int n = (s32)R[rs] < 0, j = rt & 1 ? !n : n; if (rt & 16) R[31] = c + 8; if (j) npc = ziel; } break;
    case 2: npc = (c & 0xf0000000) | (i & 0x3ffffff) << 2; break; case 3: R[31] = c + 8; npc = (c & 0xf0000000) | (i & 0x3ffffff) << 2; break;
    case 4: if (R[rs] == R[rt]) npc = ziel; break; case 5: if (R[rs] != R[rt]) npc = ziel; break; case 6: if ((s32)R[rs] <= 0) npc = ziel; break; case 7: if ((s32)R[rs] > 0) npc = ziel; break;
    case 8: case 9: R[rt] = a; break; case 10: R[rt] = (s32)R[rs] < im; break; case 11: R[rt] = R[rs] < (u32)im; break; case 12: R[rt] = R[rs] & ui; break; case 13: R[rt] = R[rs] | ui; break; case 14: R[rt] = R[rs] ^ ui; break; case 15: R[rt] = ui << 16; break;
    case 32: lad(); R[rt] = (int8_t)*ptr(a); break; case 36: lad(); R[rt] = *ptr(a); break;
    case 33: case 37: { uint16_t v; if (a & 1) aus("krumme Adresse", a); lad(); memcpy(&v, ptr(a), 2); R[rt] = op == 33 ? (u32)(int16_t)v : v; } break;
    case 35: lad(); R[rt] = w4(a); break;
    case 34: { lad(); u32 w = w4(a & ~3u); int s = (3 - (a & 3)) * 8; R[rt] = (R[rt] & ((1u << s) - 1)) | w << s; } break;
    case 38: { lad(); u32 w = w4(a & ~3u); int s = (a & 3) * 8; R[rt] = s ? (R[rt] & 0xffffffffu << (32 - s)) | w >> s : w; } break;
    case 40: schr(); *ptr(a) = R[rt]; break; case 41: if (a & 1) aus("krumme Adresse", a); schr(); memcpy(ptr(a), &R[rt], 2); break; case 43: if (a & 3) aus("krumme Adresse", a); schr(); memcpy(ptr(a), &R[rt], 4); break;
    case 42: { schr(); u32 w = w4(a & ~3u); int s = (3 - (a & 3)) * 8; w = s ? (w & 0xffffffffu << (32 - s)) | R[rt] >> s : R[rt]; memcpy(ptr(a & ~3u), &w, 4); } break;
    case 46: { schr(); u32 w = w4(a & ~3u); int s = (a & 3) * 8; w = (w & ((1u << s) - 1)) | R[rt] << s; memcpy(ptr(a & ~3u), &w, 4); } break;
    default: aus("Befehl nicht in MIPS I", i); }
    R[0] = 0; if (pc0 >= pt && pc0 < pe) eig[(pc0 - pt) >> 2] += takt - t0;
  }
  while (kt) { int f = welche[--kt]; u64 d = takt - anfang[kt]; F[f].sum += d; if (d > F[f].max) { F[f].max = d; F[f].max_i = F[f].n; } F[f].n++; }
  return R[2];
}
typedef struct { char n[40]; u32 a, g; u64 t, spitze; } Sy; static Sy sy[400]; static int ns;
static int vg(const void *a, const void *b) { const Sy *x = a, *y = b; return x->spitze < y->spitze ? 1 : x->spitze > y->spitze ? -1 : 0; }
int main(int c, char **v) {
  FILE *f = fopen(v[1], "rb"); static uint8_t b[8 << 20]; size_t n = f ? fread(b, 1, sizeof b, f) : 0; if (n < 52) return 2; ram = calloc(RAM, 1); int profil = c > 3 && strchr(v[3], 'p') != 0;
  if (c > 3 && strchr(v[3], 'v')) { LES = 7; FEHL = 10; }
  u32 ph, shoff; uint16_t pn, sn; memcpy(&ph, b + 28, 4); memcpy(&shoff, b + 32, 4); memcpy(&pn, b + 44, 2); memcpy(&sn, b + 48, 2);
  for (int i = 0; i < pn; i++) { u32 h[8]; memcpy(h, b + ph + 32 * i, 32); if (h[0] == 1) { memcpy(ptr(h[2]), b + h[1], h[4]); if (h[6] & 1) { pt = h[2]; pe = h[2] + h[4]; } } }
  eig = calloc((pe - pt) / 4 + 1, 8); u32 start = 0, schritt = 0, hash = 0;
  for (int i = 0; i < sn; i++) { u32 s[10]; memcpy(s, b + shoff + 40 * i, 40); if (s[1] != 2) continue; u32 t[10]; memcpy(t, b + shoff + 40 * s[6], 40);
    for (u32 o = 0; o < s[5]; o += 16) { u32 y[3]; memcpy(y, b + s[4] + o, 12); const char *nm = (char *)b + t[4] + y[0]; int typ = b[s[4] + o + 12] & 15; if (typ != 2) continue;
      if (!strcmp(nm, "pr_start")) start = y[1]; if (!strcmp(nm, "pr_schritt")) schritt = y[1]; if (!strcmp(nm, "pr_hash")) hash = y[1]; if (!strcmp(nm, getenv("FUNK") ? getenv("FUNK") : "koe_tick")) { strcpy(F[0].name, nm); F[0].adr = y[1]; nf = 1; }
      if (ns < 400) { strncpy(sy[ns].n, nm, 39); sy[ns].a = y[1]; sy[ns++].g = y[2]; } } }
  lauf(start, atoi(v[2])); F[0].max = F[0].sum = F[0].n = 0; static u64 h[8192]; int nt = 0, mt = 0; u64 mx = 0; u64 *vor = calloc((pe - pt) / 4 + 1, 8);
  for (;;) { u64 s0 = F[0].sum; memcpy(vor, eig, (pe - pt) * 2); if (!lauf(schritt, 0)) break; u64 d = F[0].sum - s0; h[nt++] = d; if (c > 3 && strchr(v[3], 't')) printf("T %d %llu\n", nt, (unsigned long long)d);
    if (d > mx) { mx = d; mt = nt; for (int i = 0; i < ns; i++) { sy[i].spitze = 0; for (u32 a = sy[i].a; a < sy[i].a + sy[i].g; a += 4) sy[i].spitze += eig[(a - pt) >> 2] - vor[(a - pt) >> 2]; } } }
  u32 hs = lauf(hash, 0); u64 su = 0; int akt = 0; for (int i = 0; i < nt; i++) if (h[i] > 6000) { su += h[i]; akt++; } for (int i = 1; i < nt; i++) for (int j = i; j && h[j] < h[j - 1]; j--) { u64 q = h[j]; h[j] = h[j - 1]; h[j - 1] = q; }
  printf("hash %u ticks %d spitze %llu (tick %d) 99%% %llu 95%% %llu mittel bei Bewegung %llu stapel %u\n", hs, nt, (unsigned long long)mx, mt, (unsigned long long)h[nt * 99 / 100], (unsigned long long)h[nt * 95 / 100], (unsigned long long)(akt ? su / akt : 0), 0x801ffff0u - stapel_tief);
  if (profil) { qsort(sy, ns, sizeof *sy, vg); for (int i = 0; i < 16 && sy[i].spitze; i++) printf("   %-18s %7llu  (Code %u)\n", sy[i].n, (unsigned long long)sy[i].spitze, sy[i].g); }
  return 0;
}
