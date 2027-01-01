/* Nur Mac: zeichnet eine Szene. film <szene> <ordner> [von bis schritt] -> PPM-Bilder; film <szene> - -> Rohbilder nach stdout */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "szenen.h"
enum { B = 1280, H = 720, SM = 1536 };
static float zb[B * H], sm[SM * SM], bild[B * H][3], P[3][4]; static float cam[3];
typedef struct { float p[3], r, a, v[3]; int alt; } Puff; static Puff puff[600]; static int np_;
void pr_last(const KoeLast *l) { (void)l; }
static float zf(void) { return rand() / (float)RAND_MAX; }
static void staub(float x, float y, float z, int n, float g) { while (n--) { Puff *q = &puff[np_++ % 600]; q->p[0] = x + (zf() - .5f) * g * 2; q->p[1] = y + zf() * .5f; q->p[2] = z + (zf() - .5f) * g * 2; q->r = .5f + zf() * .5f * g; q->a = .55f; q->alt = 1; float w = zf() * 6.28f; q->v[0] = cosf(w) * .09f * g; q->v[2] = sinf(w) * .09f * g; q->v[1] = .02f + .03f * zf(); } }
void pr_ereignis(const KoeEreignis *e) { float x = e->ort[0] / 256.f, y = e->ort[1] / 256.f, z = e->ort[2] / 256.f; if (e->art == KOE_E_AUFPRALL) staub(x, y, z, e->staerke / 16, .4f + e->staerke / 110.f); if (e->art == KOE_E_GETEILT) staub(x, y, z, 5, 1.2f); if (e->art == KOE_E_BROCKEN) staub(x, y - .4f, z, 1, .3f); if (e->art == KOE_E_SCHUTT) staub(x, y, z, 6, 1.f); }
static const float SO[3] = {-.42f, .78f, -.46f}; static float SU[3], SV[3];
static void norm(float *v) { float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); for (int i = 0; i < 3; i++) v[i] /= l; }
static void kreuz(const float *a, const float *b, float *c) { c[0] = a[1] * b[2] - a[2] * b[1]; c[1] = a[2] * b[0] - a[0] * b[2]; c[2] = a[0] * b[1] - a[1] * b[0]; }
static void blick(const float *a, const float *z, float brenn) { float f[3] = {z[0] - a[0], z[1] - a[1], z[2] - a[2]}, o[3] = {0, 1, 0}, r[3], u[3]; norm(f); kreuz(o, f, r); norm(r); kreuz(f, r, u); memcpy(cam, a, 12); for (int i = 0; i < 3; i++) { P[0][i] = r[i] * brenn; P[1][i] = u[i] * brenn; P[2][i] = f[i]; } }
static void proj(const float *w, float *o) { float d[3] = {w[0] - cam[0], w[1] - cam[1], w[2] - cam[2]}; float x = P[0][0] * d[0] + P[0][1] * d[1] + P[0][2] * d[2], y = P[1][0] * d[0] + P[1][1] * d[1] + P[1][2] * d[2], z = P[2][0] * d[0] + P[2][1] * d[1] + P[2][2] * d[2]; o[2] = z; if (z < .1f) z = .1f; o[0] = B / 2 + x / z * H; o[1] = H / 2 - y / z * H; }
static void sproj(const float *w, float *o) { float d[3] = {w[0] - 12, w[1] - 4, w[2] - 6}; o[0] = SM / 2 + (d[0] * SU[0] + d[1] * SU[1] + d[2] * SU[2]) * SM / 56; o[1] = SM / 2 + (d[0] * SV[0] + d[1] * SV[1] + d[2] * SV[2]) * SM / 56; o[2] = d[0] * SO[0] + d[1] * SO[1] + d[2] * SO[2]; }
static float schatten(const float *w) { float o[3]; sproj(w, o); float s = 0; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) { int x = (int)(o[0] + i * 1.2f), y = (int)(o[1] + j * 1.2f); if (x < 0 || y < 0 || x >= SM || y >= SM || sm[y * SM + x] < o[2] + .12f) s += 1; } return s / 9; }
static const float FARBE[9][3] = {{.36f, .37f, .34f}, {.62f, .27f, .17f}, {.62f, .45f, .25f}, {.58f, .57f, .54f}, {.45f, .62f, .68f}, {.30f, .36f, .42f}, {.42f, .33f, .28f}, {.95f, .55f, .08f}, {.12f, .12f, .12f}};      /* 5 Stahl, 6 Schutthaufen, 7 Stuetze und glatter Stab, 8 Seil */
static void viereck(float e[4][3], const float *n, int st, float ton, int modus) {
  float q[4][3]; for (int i = 0; i < 4; i++) if (modus) sproj(e[i], q[i]); else proj(e[i], q[i]); int BB = modus ? SM : B, HH = modus ? SM : H; if (!modus && (q[0][2] < .5f || q[1][2] < .5f || q[2][2] < .5f || q[3][2] < .5f)) return;
  if (!modus) { float d[3] = {cam[0] - e[0][0], cam[1] - e[0][1], cam[2] - e[0][2]}; if (d[0] * n[0] + d[1] * n[1] + d[2] * n[2] <= 0) return; }
  static const float U[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
  for (int t = 0; t < 2; t++) { int k[3] = {0, 1 + t, 2 + t}; float *a = q[k[0]], *b = q[k[1]], *c = q[k[2]], F = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]); if (fabsf(F) < 1e-5f) continue;
    int x0 = fmaxf(0, floorf(fminf(a[0], fminf(b[0], c[0])))), x1 = fminf(BB - 1, ceilf(fmaxf(a[0], fmaxf(b[0], c[0])))), y0 = fmaxf(0, floorf(fminf(a[1], fminf(b[1], c[1])))), y1 = fminf(HH - 1, ceilf(fmaxf(a[1], fmaxf(b[1], c[1]))));
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float px = x + .5f, py = y + .5f, w1 = ((px - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (py - a[1])) / F, w2 = ((b[0] - a[0]) * (py - a[1]) - (px - a[0]) * (b[1] - a[1])) / F, w0 = 1 - w1 - w2; if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      if (modus) { float d = w0 * a[2] + w1 * b[2] + w2 * c[2]; if (d > sm[y * SM + x]) sm[y * SM + x] = d; continue; }
      float iz = w0 / a[2] + w1 / b[2] + w2 / c[2], d = 1 / iz; if (d >= zb[y * B + x]) continue; zb[y * B + x] = d;
      float g0 = w0 / a[2] * d, g1 = w1 / b[2] * d, g2 = w2 / c[2] * d, w[3], u = g0 * U[k[0]][0] + g1 * U[k[1]][0] + g2 * U[k[2]][0], v = g0 * U[k[0]][1] + g1 * U[k[1]][1] + g2 * U[k[2]][1]; for (int i = 0; i < 3; i++) w[i] = g0 * e[k[0]][i] + g1 * e[k[1]][i] + g2 * e[k[2]][i];
      float l = n[0] * SO[0] + n[1] * SO[1] + n[2] * SO[2], s = l > 0 ? l * schatten((float[3]){w[0] + n[0] * .05f, w[1] + n[1] * .05f, w[2] + n[2] * .05f}) : 0, f = 1;
      if (st == 1) { float vv = v * 4, uu = u * 2 + ((int)vv & 1) * .5f; f = fmodf(vv, 1) < .14f || fmodf(uu, 1) < .07f ? .72f : .93f + .14f * fmodf((int)vv * 7.3f + (int)uu * 3.7f, 1); } else if (st == 2) f = fmodf(v * 3, 1) < .1f ? .7f : 1; else if (st == 3 || st == 4) f = fminf(fminf(u, 1 - u), fminf(v, 1 - v)) < .035f ? .75f : 1;
      else if (st == 0) { f = ((int)floorf(w[0] / 2) + (int)floorf(w[2] / 2)) & 1 ? .96f : 1.04f; }
      float hi = .34f + .2f * n[1]; for (int i = 0; i < 3; i++) { static const float SK[3] = {.85f, .95f, 1.15f}, SW[3] = {1.25f, 1.1f, .88f}; bild[y * B + x][i] = FARBE[st][i] * ton * f * (hi * SK[i] + 1.05f * s * SW[i]); } } }
}
static void quader(const float *m, const float R[3][3], const float *h, int st, float ton, int sicht, int modus) {
  for (int f = 0; f < 6; f++) if (sicht >> f & 1) { int a = f >> 1, b = a == 1 ? 0 : a == 0 ? 2 : 0, c = 3 - a - b; float s = f & 1 ? 1 : -1, e[4][3], n[3]; static const float Q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (int i = 0; i < 3; i++) n[i] = R[i][a] * s; for (int k = 0; k < 4; k++) for (int i = 0; i < 3; i++) e[k][i] = m[i] + R[i][a] * s * h[a] + R[i][b] * Q[k][0] * h[b] + R[i][c] * Q[k][1] * h[c]; viereck(e, n, st, ton, modus); }
}
static float hs(int v) { u32 q = (u32)v * 2654435761u; q ^= q >> 13; return (q & 1023) / 1023.f; }
/* Stahlbau: spieler.c liefert Enden in Weltkoordinaten. art 0 Zugstab, 1 Strebe, 2 Stuetze, 3 Seil, 4 ausgeknickt */
int lv_linien(int i, float a[3], float b[3], int *art, float *glut);
static void balken(const float *a, const float *b, float d, int st, float ton, int modus) {
  float R[3][3], u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, l = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]), h[3] = {d, l / 2, d}, m[3], q[3] = {0, 0, 1}, s[3], t[3]; if (l < .01f) return; norm(u); if (fabsf(u[2]) > .9f) { q[2] = 0; q[0] = 1; }
  kreuz(u, q, s); norm(s); kreuz(s, u, t); for (int i = 0; i < 3; i++) { R[i][0] = s[i]; R[i][1] = u[i]; R[i][2] = t[i]; m[i] = (a[i] + b[i]) / 2; } quader(m, R, h, st, ton, 63, modus);
}
static void linien(int modus) {
  float a[3], b[3], g; int art; for (int i = 0; lv_linien(i, a, b, &art, &g); i++) { if (art < 0) continue; int st = art == 3 ? 8 : art == 2 ? 7 : 5; float d = art == 2 ? .13f : art == 3 ? .06f : art ? .11f : .07f;
    if (art == 4) { float m[3]; for (int j = 0; j < 3; j++) m[j] = (a[j] + b[j]) / 2; m[2] -= .9f; m[1] -= .3f; balken(a, m, .11f, 5, 1.5f, modus); balken(m, b, .11f, 5, 1.5f, modus); continue; }
    balken(a, b, d, st, art == 2 ? 1 : 1.5f, modus); if (g > 0) { float m[3], n[3]; for (int j = 0; j < 3; j++) { m[j] = a[j] + (b[j] - a[j]) * .46f; n[j] = a[j] + (b[j] - a[j]) * .54f; } balken(m, n, d + .05f, 7, 1 + g, modus); } }
}
static void szene(int modus) {
  linien(modus);
  static const float E[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, HB[3] = {.5f, .5f, .5f}; static const int DX[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
  if (!modus) { float n[3] = {0, 1, 0}; for (int z = -24; z < 40; z += 4) for (int x = -24; x < 52; x += 4) { float e[4][3] = {{x, 0, z}, {x + 4, 0, z}, {x + 4, 0, z + 4}, {x, 0, z + 4}}; viereck(e, n, 0, 1, 0); } }
  for (int y = 0; y < KOE_NY; y++) for (int z = 0; z < KOE_NZ; z++) for (int x = 0; x < KOE_NX; x++) { int c = KOE_IDX(x, y, z), w = koe_wem(c); if (!w) continue; int s = 0; for (int f = 0; f < 6; f++) { int X = x + DX[f][0], Y = y + DX[f][1], Z = z + DX[f][2]; if (X < 0 || Y < 0 || Z < 0 || X >= KOE_NX || Y >= KOE_NY || Z >= KOE_NZ || koe_wem(KOE_IDX(X, Y, Z)) != w) s |= 1 << f; } if (!s) continue;
      float ton = .88f + .24f * hs(c); if (w == 1 || koe_koerper(w - 2)->zustand == KOE_BAUT) { float m[3] = {x + .5f, y + .5f, z + .5f}; quader(m, E, HB, koe_stoff(c), ton, s, modus); }
      else { const KoeKoerper *k = koe_koerper(w - 2); float R[3][3], l[3] = {x + .5f - k->cm[0] / 1024.f, y + .5f - k->cm[1] / 1024.f, z + .5f - k->cm[2] / 1024.f}, m[3]; for (int i = 0; i < 3; i++) { for (int j = 0; j < 3; j++) R[i][j] = k->R[i][j] / 16384.f; m[i] = k->pos[i] / 65536.f + R[i][0] * l[0] + R[i][1] * l[1] + R[i][2] * l[2]; } if (getenv("KOE_BUNT")) ton *= k->zustand == KOE_RUHT ? .6f : 1.2f; quader(m, R, HB, koe_stoff(c), ton, s, modus); } }
  for (int i = 0; i < KOE_BROCKEN; i++) { const KoeBrocken *b = koe_brocken(i); if (!b->art) continue; float m[3], a = b->dreh * .1f, w = a + (b->art == 1 ? b->alter * .12f : 0), R[3][3] = {{cosf(a) * cosf(w), -sinf(w), sinf(a) * cosf(w)}, {cosf(a) * sinf(w), cosf(w), sinf(a) * sinf(w)}, {-sinf(a), 0, cosf(a)}}, h[3] = {.5f, .42f, .46f}; for (int j = 0; j < 3; j++) m[j] = b->pos[j] / 65536.f; quader(m, R, h, b->stoff, .85f + .3f * hs(b->zelle), 63, modus); }
  for (int z = -KOE_RAND; z < KOE_NZ + KOE_RAND; z++) for (int x = -KOE_RAND; x < KOE_NX + KOE_RAND; x++) { float hh = koe_schutt(x, z) / 16.f; if (hh <= 0) continue; for (int l = 0; l < 5; l++) { float q = hs(x * 91 + z * 777 + l * 13), a = q * 6.28f, w = (hs(l + x * 5 + z) - .5f) * .9f, R[3][3] = {{cosf(a) * cosf(w), -sinf(w) * cosf(a), sinf(a)}, {sinf(w), cosf(w), 0}, {-sinf(a) * cosf(w), sinf(a) * sinf(w), cosf(a)}}, h[3] = {.42f + .1f * q, .2f, .3f}, m[3] = {x + .5f + (hs(l * 7 + x) - .5f) * .7f, hh - .16f - .1f * (l & 1), z + .5f + (hs(l * 3 + z * 11 + x) - .5f) * .7f}; if (m[1] < .12f) m[1] = .12f; quader(m, R, h, l % 5 == 4 ? 2 : 1, .7f + .35f * q, 63, modus); }
      if (hh > .5f) { float m[3] = {x + .5f, hh * .5f - .15f, z + .5f}, h[3] = {.5f, hh * .5f - .15f, .5f}; quader(m, E, h, 6, .8f, 63, modus); } }
}
static void puffs(void) { for (int i = 0; i < 600; i++) { Puff *q = &puff[i]; if (!q->alt) continue; if (q->alt++ > 70) { q->alt = 0; continue; } for (int j = 0; j < 3; j++) { q->p[j] += q->v[j]; q->v[j] *= .94f; } q->r += .02f; float o[3]; proj(q->p, o); if (o[2] < 1) continue; float r = q->r / o[2] * H * P[1][1] * 1.02f, a = q->a * (q->alt < 5 ? q->alt / 5.f : 1 - q->alt / 72.f) * .5f; int x0 = fmaxf(0, o[0] - r), x1 = fminf(B - 1, o[0] + r), y0 = fmaxf(0, o[1] - r), y1 = fminf(H - 1, o[1] + r);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float dx = (x - o[0]) / r, dy = (y - o[1]) / r, d = 1 - dx * dx - dy * dy; if (d <= 0) continue; float t = (zb[y * B + x] - o[2] + q->r) / q->r; t = t < 0 ? 0 : t > 1 ? 1 : t; d = a * d * t; float h = .62f + .16f * (-dy); bild[y * B + x][0] += (h * 1.05f - bild[y * B + x][0]) * d; bild[y * B + x][1] += (h * .98f - bild[y * B + x][1]) * d; bild[y * B + x][2] += (h * .88f - bild[y * B + x][2]) * d; } } }
int main(int n, char **v) {
  u32 nr = 0; int von = 0, bis = 99999, sch = 1; while (nr < PR_ANZAHL && strcmp(PR_NAME[nr], v[1])) nr++; if (nr == PR_ANZAHL) nr = atoi(v[1]); if (n > 5) { von = atoi(v[3]); bis = atoi(v[4]); sch = atoi(v[5]); }
  float a[3] = {3, 9, -13}, z[3] = {10, 2.5, 5}, br = 1.25f; if (nr == 3) { a[0] = 2; a[1] = 13; a[2] = -26; z[0] = 13; z[1] = 4; } if (nr == 9) { a[0] = -8; a[1] = 11; a[2] = -27; z[0] = 9; z[2] = 2; } if (nr == 2) { a[0] = 9; z[0] = 17; z[1] = 4; a[1] = 9; a[2] = -14; }
  if (getenv("KOE_BLICK")) sscanf(getenv("KOE_BLICK"), "%f,%f,%f,%f,%f,%f,%f", a, a + 1, a + 2, z, z + 1, z + 2, &br);
  blick(a, z, br); float o[3] = {0, 1, 0}; float s3[3]; memcpy(s3, SO, 12); norm(s3); kreuz(o, s3, SU); norm(SU); kreuz(s3, SU, SV);
  pr_start(nr); static unsigned char aus[B / 2 * H / 2 * 3];
  do { int malen = (int)pr_tick >= von && ((int)pr_tick - von) % sch == 0; if ((int)pr_tick > bis) break; if (malen) for (int i = 0; i < B * H; i++) { zb[i] = 1e9f; float t = (i / B) / (float)H; bild[i][0] = .62f + .2f * t; bild[i][1] = .7f + .14f * t; bild[i][2] = .8f + .04f * t; }
    if (malen) { for (int i = 0; i < SM * SM; i++) sm[i] = -1e9f; szene(1); szene(0); } puffs(); if (!malen) continue;
    for (int y = 0; y < H / 2; y++) for (int x = 0; x < B / 2; x++) for (int c = 0; c < 3; c++) { float s = bild[2 * y * B + 2 * x][c] + bild[2 * y * B + 2 * x + 1][c] + bild[(2 * y + 1) * B + 2 * x][c] + bild[(2 * y + 1) * B + 2 * x + 1][c]; s = powf(fminf(1, s / 4), .85f) * 255; aus[(y * B / 2 + x) * 3 + c] = s; }
    if (v[2][0] == '-') fwrite(aus, 1, sizeof aus, stdout); else { char t[500]; snprintf(t, 500, "%s/%04d.ppm", v[2], (int)pr_tick); FILE *f = fopen(t, "wb"); fprintf(f, "P6 %d %d 255\n", B / 2, H / 2); fwrite(aus, 1, sizeof aus, f); fclose(f); }
  } while (pr_schritt());
  return 0;
}
