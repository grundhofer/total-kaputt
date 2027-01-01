/* Zaehlmodell R3000A (MIPS I, ganzzahlig). Keine Messung auf einer Konsole.
   Je Befehl 1 Takt, RAM lesen 5, i-Cache 4 KB direkt / Fehler 7, Schreibpuffer 4 Eintraege zu je 4 Takten,
   mult 6/9/13 nach erstem Faktor, div 36. Nicht enthalten: DMA-Konflikte, Interrupts, Speicherauffrischung.
   r3000 <elf> <szene> [vorsichtig]  -> JSON: Takte je Aufruf der Kernfunktionen, Pruefsumme */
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
    u32 l = pc >> 4 & 255; if (tag[l] != pc >> 4) { tag[l] = pc >> 4; takt += FEHL; }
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
    R[0] = 0;
  }
  while (kt) { int f = welche[--kt]; u64 d = takt - anfang[kt]; F[f].sum += d; if (d > F[f].max) { F[f].max = d; F[f].max_i = F[f].n; } F[f].n++; }
  return R[2];
}
int main(int c, char **v) {
  FILE *f = fopen(v[1], "rb"); static uint8_t b[8 << 20]; size_t n = f ? fread(b, 1, sizeof b, f) : 0; if (n < 52) return 2; ram = calloc(RAM, 1);
  if (c > 3) { LES = 7; FEHL = 10; }
  u32 ph, shoff; uint16_t pn, sn; memcpy(&ph, b + 28, 4); memcpy(&shoff, b + 32, 4); memcpy(&pn, b + 44, 2); memcpy(&sn, b + 48, 2);
  for (int i = 0; i < pn; i++) { u32 h[8]; memcpy(h, b + ph + 32 * i, 32); if (h[0] == 1) memcpy(ptr(h[2]), b + h[1], h[4]); }
  u32 start = 0, schritt = 0, hash = 0;
  for (int i = 0; i < sn; i++) { u32 s[10]; memcpy(s, b + shoff + 40 * i, 40); if (s[1] != 2) continue; u32 t[10]; memcpy(t, b + shoff + 40 * s[6], 40);
    for (u32 o = 0; o < s[5]; o += 16) { u32 y[2]; memcpy(y, b + s[4] + o, 8); const char *nm = (char *)b + t[4] + y[0]; int typ = b[s[4] + o + 12] & 15;
      if (!strcmp(nm, "sz_start")) start = y[1]; if (!strcmp(nm, "sz_schritt")) schritt = y[1]; if (!strcmp(nm, "sz_hash")) hash = y[1];
      if (typ == 2 && !strncmp(nm, "st_", 3) && b[s[4] + o + 12] >> 4 == 1 && nf < NF) { strncpy(F[nf].name, nm, 39); F[nf++].adr = y[1]; } } }
  if (!start || !schritt || !hash) return 2;
  int i, tk = -1; lauf(start, atoi(v[2])); u64 laden = takt;
  for (i = 0; i < nf; i++) { if (!strcmp(F[i].name, "st_tick")) tk = i; F[i].max = F[i].sum = F[i].n = 0; }
  /* je Tick: alles ausser den Leseroutinen des Treibers */
  static const char *LESEN[] = {"st_zelle", "st_last", "st_riss", "st_fugen", "st_verformung"}; u64 mt = 0, st = 0; int nt = 0, mti = 0; u64 tmax = 0; (void)tk; (void)tief; (void)tmax;
  for (;;) { u64 vor = 0, nach = 0; int j; for (i = 0; i < nf; i++) { for (j = 0; j < 5; j++) if (!strcmp(F[i].name, LESEN[j])) break; if (j == 5) vor += F[i].sum; }
    if (!lauf(schritt, 0)) break;
    for (i = 0; i < nf; i++) { for (j = 0; j < 5; j++) if (!strcmp(F[i].name, LESEN[j])) break; if (j == 5) nach += F[i].sum; }
    nt++; st += nach - vor; if (nach - vor > mt) { mt = nach - vor; mti = nt; } }
  printf("{\"hash\":\"%08x\",\"laden\":%llu,\"ticks\":%d,\"alles_max\":%llu,\"alles_max_tick\":%d,\"alles_mittel\":%llu,\"stapel\":%u,\"f\":{", lauf(hash, 0), (unsigned long long)laden, nt, (unsigned long long)mt, mti, (unsigned long long)(nt ? st / nt : 0), 0x801ffff0u - stapel_tief);
  int e = 1; for (i = 0; i < nf; i++) if (F[i].n) { printf("%s\"%s\":{\"n\":%llu,\"max\":%llu,\"bei\":%u,\"mittel\":%llu}", e ? "" : ",", F[i].name, (unsigned long long)F[i].n, (unsigned long long)F[i].max, F[i].max_i, (unsigned long long)(F[i].sum / F[i].n)); e = 0; }
  printf("}}\n"); return 0;
}
