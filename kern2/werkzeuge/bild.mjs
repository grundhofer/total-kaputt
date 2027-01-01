#!/usr/bin/env node
// Macht aus einer Aufzeichnung des Pruefstands einen Bilderbogen (PNG), wahlweise einen Film (MP4 ueber ffmpeg).
//   node werkzeuge/bild.mjs <kernordner|lauf.jsonl> [szene ...] [--extra=-DX] [--ziel=ordner] [--bilder=12] [--ticks=5,20,40] [--drehung=grad] [--farbe=last|stoff] [--film]
// Stehende Bloecke: Farbe = Ausnutzung, Striche = Risse. Bruchstuecke: Stofffarbe, fuer alle Kerne dasselbe einfache Bewegungsmodell.
import fs from 'node:fs'; import path from 'node:path'; import zlib from 'node:zlib'; import { spawn } from 'node:child_process';
import { baue, haeuser, lies, szenenFuer, sh, WURZEL, RASTER } from '../kern/test/bau.mjs';
const [NX, NY, NZ] = RASTER.PS1, L = NX * NZ, G = 1428 / 65536;
const arg = process.argv.slice(2), opt = Object.fromEntries(arg.filter(a => a.startsWith('--')).map(a => { const [k, ...v] = a.slice(2).split('='); return [k, v.join('=') || true]; })), pos = arg.filter(a => !a.startsWith('--'));
if (!pos.length) { console.error('Aufruf: node werkzeuge/bild.mjs <kernordner|lauf.jsonl> [szene ...]'); process.exit(2); }

/* ---- Bild und Schrift ---- */
const FONT = Object.fromEntries('0:3E5149453E 1:00427F4000 2:4261514946 3:2141454B31 4:1814127F10 5:2745454539 6:3C4A494930 7:0171090503 8:3649494936 9:064949291E A:7E1111117E B:7F49494936 C:3E41414122 D:7F4141221C E:7F49494941 F:7F09090901 G:3E4149497A H:7F0808087F I:00417F4100 J:2040413F01 K:7F08142241 L:7F40404040 M:7F020C027F N:7F0408107F O:3E4141413E P:7F09090906 Q:3E4151215E R:7F09192946 S:4649494931 T:01017F0101 U:3F4040403F V:1F2040201F W:3F4038403F X:6314081463 Y:0708700807 Z:6151494543 -:0808080808 .:0060600000 ,:0050300000 /:2010080402 _:4040404040 %:2313086462 (:001C224100 ):0041221C00 +:08083E0808 =:1414141414'.split(' ').map(s => [s[0], s.slice(2).match(/../g).map(h => parseInt(h, 16))])); FONT[':'] = [0, 0x36, 0x36, 0, 0];
class Bild {
  constructor(b, h, f = [24, 26, 30]) { this.b = b; this.h = h; this.p = new Uint8Array(b * h * 3); for (let i = 0; i < b * h; i++) this.p.set(f, i * 3); this.t = new Float32Array(b * h).fill(1e9); }
  text(x, y, s, m = 1, f = [230, 230, 230]) { for (const c of s.toUpperCase()) { const g = FONT[c]; if (g) for (let i = 0; i < 5; i++) for (let j = 0; j < 7; j++) if (g[i] >> j & 1) this.kasten(x + i * m, y + j * m, m, m, f); x += 6 * m; } }
  kasten(x, y, b, h, f) { for (let j = Math.max(0, y); j < Math.min(this.h, y + h); j++) for (let i = Math.max(0, x); i < Math.min(this.b, x + b); i++) this.p.set(f, (j * this.b + i) * 3); }
  setze(q, x, y) { for (let j = 0; j < q.h; j++) this.p.set(q.p.subarray(j * q.b * 3, (j + 1) * q.b * 3), ((y + j) * this.b + x) * 3); }
  png() { const roh = Buffer.alloc((this.b * 3 + 1) * this.h); for (let j = 0; j < this.h; j++) Buffer.from(this.p.buffer, j * this.b * 3, this.b * 3).copy(roh, j * (this.b * 3 + 1) + 1);
    const st = (t, d) => { const o = Buffer.alloc(12 + d.length); o.writeUInt32BE(d.length); o.write(t, 4, 'latin1'); d.copy(o, 8); o.writeUInt32BE(zlib.crc32(o.subarray(4, 8 + d.length)) >>> 0, 8 + d.length); return o; }; const k = Buffer.alloc(13); k.writeUInt32BE(this.b); k.writeUInt32BE(this.h, 4); k[8] = 8; k[9] = 2;
    return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), st('IHDR', k), st('IDAT', zlib.deflateSync(roh, { level: 6 })), st('IEND', Buffer.alloc(0))]); }
}
/* ---- Zeichnen ---- */
const STOFF = [[0, 0, 0], [176, 84, 60], [190, 146, 84], [150, 152, 156], [140, 200, 220]];
const SKALA = [[0, [58, 92, 160]], [0.35, [64, 170, 150]], [0.65, [226, 200, 70]], [0.85, [240, 130, 40]], [1, [225, 40, 40]], [2, [255, 60, 220]]];
function skala(v) { for (let i = 1; i < SKALA.length; i++) if (v <= SKALA[i][0]) { const [a, fa] = SKALA[i - 1], [b, fb] = SKALA[i], t = (v - a) / (b - a); return fa.map((q, k) => q + (fb[k] - q) * t); } return SKALA.at(-1)[1]; }
const SEITEN = [[0, -1], [0, 1], [2, -1], [2, 1], [1, -1], [1, 1]], HELL = [0.72, 0.8, 0.88, 0.66, 0.45, 1.0];
function kamera(grad, b, h) {
  const w = grad * Math.PI / 180, n = 0.42, c = Math.cos(w), s = Math.sin(w), cn = Math.cos(n), sn = Math.sin(n), D = 46, f = h * 1.95, M = [NX / 2, NY * 0.36, NZ / 2];
  return p => { const x = p[0] - M[0], y = p[1] - M[1], z = p[2] - M[2], a = c * x + s * z, t = -s * x + c * z, v = cn * y + sn * t, tt = D + cn * t - sn * y; return [b / 2 + a * f / tt, h / 2 - v * f / tt, tt]; };
}
function viereck(B, cam, e, farbe, muster) {   // e: 4 Ecken, u/v 0..1
  const q = e.map(cam), fl = (q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[2][0] - q[0][0]) * (q[1][1] - q[0][1]); if (Math.abs(fl) < 1e-6) return; const uv = [[0, 0], [1, 0], [1, 1], [0, 1]];
  for (const [i0, i1, i2] of [[0, 1, 2], [0, 2, 3]]) { const a = q[i0], b = q[i1], c = q[i2], F = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]); if (!F) continue;
    const x0 = Math.max(0, Math.floor(Math.min(a[0], b[0], c[0]))), x1 = Math.min(B.b - 1, Math.ceil(Math.max(a[0], b[0], c[0]))), y0 = Math.max(0, Math.floor(Math.min(a[1], b[1], c[1]))), y1 = Math.min(B.h - 1, Math.ceil(Math.max(a[1], b[1], c[1])));
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) { const px = x + 0.5, py = y + 0.5, w1 = ((px - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (py - a[1])) / F, w2 = ((b[0] - a[0]) * (py - a[1]) - (px - a[0]) * (b[1] - a[1])) / F, w0 = 1 - w1 - w2; if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      const t = w0 * a[2] + w1 * b[2] + w2 * c[2], k = y * B.b + x; if (t >= B.t[k]) continue; B.t[k] = t; const u = w0 * uv[i0][0] + w1 * uv[i1][0] + w2 * uv[i2][0], v = w0 * uv[i0][1] + w1 * uv[i1][1] + w2 * uv[i2][1], m = muster(u, v); B.p[k * 3] = farbe[0] * m; B.p[k * 3 + 1] = farbe[1] * m; B.p[k * 3 + 2] = farbe[2] * m; } }
}
const rand = (u, v) => Math.min(u, v, 1 - u, 1 - v) < 0.06 ? 0.55 : 1;
const riss = n => (u, v) => { const r = rand(u, v); if (!n) return r; const z = Math.abs(((u * 7) % 1) - 0.5) * 0.2, d = Math.abs(v - 0.5 - (u - 0.5) * 0.9 + z), e = Math.abs(u - 0.4 + (v - 0.5) * 0.7 - z); return d < 0.035 * n || (n > 1 && e < 0.03 * n) ? 0.08 : r; };
function wuerfel(B, cam, m, R, farbe, muster, sicht = 63, hoehe = 1) {
  for (let s = 0; s < 6; s++) { if (!(sicht >> s & 1)) continue; const [ax, v] = SEITEN[s], a1 = (ax + 1) % 3, a2 = (ax + 2) % 3, e = [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([p, q]) => { const l = [0, 0, 0]; l[ax] = v / 2; l[a1] = p / 2; l[a2] = q / 2; l[1] *= hoehe; return R ? [0, 1, 2].map(i => m[i] + R[i][0] * l[0] + R[i][1] * l[1] + R[i][2] * l[2]) : [m[0] + l[0], m[1] + l[1], m[2] + l[2]]; });
    viereck(B, cam, e, farbe.map(f => f * HELL[s]), muster); }
}
/* ---- Bewegung: kippen um die Kante bis 50 Grad, dann freier Flug; beim ersten Beruehren zerfaellt das Stueck in Bloecke, die einzeln liegen bleiben ---- */
const drehung = (a, w) => { const c = Math.cos(w), s = Math.sin(w), t = 1 - c, [x, y, z] = a; return [[t * x * x + c, t * x * y - s * z, t * x * z + s * y], [t * x * y + s * z, t * y * y + c, t * y * z - s * x], [t * x * z - s * y, t * y * z + s * x, t * z * z + c]]; };
const mal = (R, v) => R.map(r => r[0] * v[0] + r[1] * v[1] + r[2] * v[2]), kreuz = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
class Welt {
  constructor(stoff) { this.stoff = [...stoff]; this.koerper = []; this.einzeln = []; this.schutt = new Map(); this.liegt = []; }
  boden(x, z, y) { const cx = Math.floor(x), cz = Math.floor(z); let h = this.schutt.get(cx + ',' + cz) ?? 0; if (cx >= 0 && cx < NX && cz >= 0 && cz < NZ) for (let k = Math.min(NY - 1, Math.floor(y)); k >= 0; k--) if (this.stoff[cx + NX * (cz + NZ * k)]) { h = Math.max(h, k + 1); break; } return h; }
  neu(s, stoffe) { const q = s.b.map((c, i) => ({ s: stoffe[i], p: [c % NX + 0.5, Math.floor(c / L) + 0.5, Math.floor(c / NX) % NZ + 0.5] })), sp = s.s.map(v => v / 256), k = Math.hypot(...s.k) ? s.k.map(v => v / Math.hypot(...s.k)) : [0, 0], dp = s.d.map(v => v / 256), achse = [k[1], 0, -k[0]];
    let th = 0, dd = 1; if (s.kippt) { const h = (sp[0] - dp[0]) * k[0] + (sp[2] - dp[2]) * k[1], v = Math.max(0.5, sp[1] - dp[1]); dd = Math.hypot(h, v); th = Math.atan2(h, v); }
    this.koerper.push({ q, sp, dp, achse, kippt: !!s.kippt, th: Math.max(th, 0.03), phi: 0, om: 0, dd, v: [0, 0, 0], w: s.kippt ? 0 : (k[0] || k[1]) ? 0.012 : 0 }); }
  lage(k) { const R = drehung(k.achse, k.phi); return { R, p: k.q.map(b => { const m = mal(R, b.p.map((v, i) => v - (k.kippt ? k.dp : k.o)[i])); return m.map((v, i) => v + (k.kippt ? k.dp : k.sp)[i]); }) }; }
  schritt() {
    for (const k of this.koerper) {
      if (!k.kippt && !k.o) k.o = [...k.sp];
      if (k.kippt) { k.om += 0.75 * G / k.dd * Math.sin(Math.min(Math.PI / 2, k.th + k.phi)); k.phi += k.om; if (k.phi > 0.87) { const r = mal(drehung(k.achse, k.phi), k.sp.map((v, i) => v - k.dp[i])); k.v = kreuz(k.achse.map(a => a * k.om), r); k.o = [...k.sp]; k.sp = r.map((v, i) => v + k.dp[i]); k.kippt = false; k.w = k.om; } }
      else { k.v[1] -= G; k.sp = k.sp.map((v, i) => v + k.v[i]); k.phi += k.w; }
      const l = this.lage(k); k.zeit = (k.zeit ?? 0) + 1; const nah = k.kippt ? k.phi > 0.12 : true;
      if (nah && l.p.some(p => p[1] - 0.45 < this.boden(p[0], p[2], p[1]))) { const om = k.achse.map(a => a * (k.kippt ? k.om : k.w)), m = k.kippt ? k.dp : k.sp; k.weg = true;
        l.p.forEach((p, i) => { const v = kreuz(om, p.map((q, j) => q - m[j])); this.einzeln.push({ s: k.q[i].s, p, v: k.kippt ? v : v.map((q, j) => q + k.v[j]), R: l.R }); }); }
    }
    this.koerper = this.koerper.filter(k => !k.weg); this.einzeln.sort((a, b) => a.p[1] - b.p[1]);
    for (const e of this.einzeln) { e.v[1] -= G; e.v[0] *= 0.99; e.v[2] *= 0.99; const x = e.p[0] + e.v[0], z = e.p[2] + e.v[2]; if (e.p[1] - 0.5 >= this.boden(x, z, e.p[1]) - 0.01) { e.p[0] = x; e.p[2] = z; } e.p[1] += e.v[1];
      const h = this.boden(e.p[0], e.p[2], e.p[1] + 1); if (e.p[1] - 0.3 <= h) { let c = [Math.floor(e.p[0]), Math.floor(e.p[2])], b = h; for (let n = 0; n < 4; n++) { let bes = null; for (const [a, d] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const q = this.boden(c[0] + a + 0.5, c[1] + d + 0.5, b); if (q < b - 0.9 && (!bes || q < bes[0])) bes = [q, c[0] + a, c[1] + d]; } if (!bes) break; b = bes[0]; c = [bes[1], bes[2]]; }
        const key = c.join(','); this.schutt.set(key, b + 0.55); this.liegt.push({ s: e.s, p: [c[0] + 0.5, b + 0.28, c[1] + 0.5] }); e.weg = true; } }
    this.einzeln = this.einzeln.filter(e => !e.weg);
  }
  get bewegt() { return this.koerper.length + this.einzeln.length; }
}
function zeichne(W, last, ris, b, h, grad, farbart) {
  const B = new Bild(b, h, [30, 33, 38]), cam = kamera(grad, b, h);
  for (let x = -6; x < NX + 6; x += 2) for (let z = -6; z < NZ + 6; z += 2) viereck(B, cam, [[x, 0, z], [x + 2, 0, z], [x + 2, 0, z + 2], [x, 0, z + 2]], ((x + z) / 2) & 1 ? [58, 62, 60] : [66, 70, 68], () => 1);
  const voll = (x, y, z) => x >= 0 && x < NX && y >= 0 && y < NY && z >= 0 && z < NZ && W.stoff[x + NX * (z + NZ * y)];
  for (let c = 0; c < W.stoff.length; c++) if (W.stoff[c]) { const x = c % NX, y = Math.floor(c / L), z = Math.floor(c / NX) % NZ; let s = 0; SEITEN.forEach(([a, v], i) => { const n = [x, y, z]; n[a] += v; if (!voll(...n)) s |= 1 << i; });
    if (s) wuerfel(B, cam, [x + 0.5, y + 0.5, z + 0.5], null, farbart === 'stoff' ? STOFF[W.stoff[c]] : skala(last[c] / 128), riss(ris[c]), s); }
  for (const k of W.koerper) { if (!k.kippt && !k.o) k.o = [...k.sp]; const l = W.lage(k); l.p.forEach((p, i) => wuerfel(B, cam, p, l.R, STOFF[k.q[i].s], rand)); }
  for (const e of W.einzeln) wuerfel(B, cam, e.p, e.R, STOFF[e.s], rand);
  for (const e of W.liegt) wuerfel(B, cam, e.p, null, STOFF[e.s].map(v => v * 0.75), rand, 63, 0.55);
  return B;
}
/* ---- Ablauf einer Aufzeichnung ---- */
const BLICK = { seite_links: -35, seite_rechts: 35, seite_vorn: 30, kerbe_xm: -40, klein_seite: -35 };
async function bogen(datei, id, ziel, kern) {
  const a = lies(fs.readFileSync(datei, 'utf8')), stoff = [], sz = szenenFuer('PS1').find(s => s.id === id), hs = JSON.parse(fs.readFileSync(path.join(WURZEL, 'haeuser/erzeugt/haeuser.json'), 'utf8'))[sz.haus];
  for (let i = 0; i < NX * NY * NZ; i++) stoff[i] = 0; hs.stoff.forEach((s, c) => { stoff[c % hs.nx + NX * (Math.floor(c / hs.nx) % hs.nz + NZ * Math.floor(c / hs.nx / hs.nz))] = s; });
  const akt = a.ticks.find(t => t.a)?.t ?? 1, erst = a.ticks.find(t => t.st.length)?.t ?? null, grad = opt.drehung ? +opt.drehung : BLICK[id] ?? 30, lastSt = a.ticks.findLast(t => t.st.length)?.t ?? null;
  const lauf = (malen, bis) => { const W = new Welt(stoff); let last = [], ris = []; const nimm = t => { if (t.l) { last = t.l.match(/../g).map(h => parseInt(h, 16)); ris = [...t.r].map(Number); } }; nimm(a.kopf); let ende = null, n = hs.bloecke, gef = 0;
    for (let t = 1; t <= bis; t++) { const z = a.ticks[t - 1]; W.schritt(); if (z) { for (const c of z.weg) W.stoff[c] = 0; for (const s of z.st) { const st = s.b.map(c => W.stoff[c]); for (const c of s.b) W.stoff[c] = 0; W.neu(s, st); gef += s.b.length; } nimm(z); n = z.n; } malen?.(t, W, last, ris, n, gef); if (lastSt && t > lastSt && !W.bewegt && ende === null) { ende = t; if (!malen) return ende; } } return ende ?? bis; };
  const schluss = lauf(null, (lastSt ?? akt + 60) + 400), bis = lastSt ? schluss + 5 : Math.min(a.ticks.length, akt + 120);
  const anz = +(opt.bilder ?? 12); let wahl;
  if (opt.ticks) wahl = String(opt.ticks).split(',').map(Number); else if (!erst) wahl = Array.from({ length: anz }, (_, i) => Math.round(1 + (bis - 1) * i / (anz - 1)));
  else { const v = Math.max(2, Math.round(anz / 3)); wahl = [Math.max(1, akt - 2)]; for (let i = 0; i < v; i++) wahl.push(Math.round(akt + 1 + (erst - akt - 2) * i / v)); const r = anz - wahl.length; for (let i = 0; i < r; i++) wahl.push(Math.round(erst + 1 + (bis - erst - 1) * Math.pow(i / (r - 1), 1.3))); }
  wahl = [...new Set(wahl)].sort((x, y) => x - y);
  const b = 420, h = 315, sp = 4, ze = Math.ceil(wahl.length / sp), K = 34, F = 26, blatt = new Bild(b * sp, K + ze * h + F); blatt.text(8, 10, `${kern}  ${id}: ${sz.haus}`, 2);
  let film = null; if (opt.film) { film = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '640x480', '-r', '30', '-i', '-', '-pix_fmt', 'yuv420p', '-crf', '20', path.join(ziel, id + '.mp4')], { stdio: ['pipe', 'inherit', 'inherit'] }); }
  lauf((t, W, last, ris, n, gef) => { if (film) { const f = zeichne(W, last, ris, 640, 480, grad, opt.farbe); f.text(8, 8, `TICK ${t}  ${(t / 30).toFixed(1)} S`, 2); film.stdin.write(Buffer.from(f.p.buffer)); }
    const i = wahl.indexOf(t); if (i < 0) return; const f = zeichne(W, last, ris, b, h, grad, opt.farbe); f.text(6, 6, `TICK ${t}  ${(t / 30).toFixed(1)} S${t >= akt ? `  +${t - akt}` : ''}`, 2); f.text(6, h - 14, `STEHT ${n}  GEFALLEN ${gef}`, 1, [190, 190, 190]); f.kasten(b - 1, 0, 1, h, [12, 12, 14]); f.kasten(0, h - 1, b, 1, [12, 12, 14]); blatt.setze(f, (i % sp) * b, K + Math.floor(i / sp) * h); }, bis);
  const y = K + ze * h + 8; blatt.text(8, y + 2, 'AUSNUTZUNG  0'); for (let i = 0; i < 260; i++) blatt.kasten(96 + i, y, 1, 11, skala(i / 260 * 1.25).map(Math.round)); blatt.text(362, y + 2, '125 % UND MEHR (MAGENTA)   SCHWARZE STRICHE = RISSE   BRUCHSTUECKE UND SCHUTT IN STOFFFARBE'); 
  if (film) { film.stdin.end(); await new Promise(r => film.on('close', r)); }
  const p = path.join(ziel, id + '.png'); fs.writeFileSync(p, blatt.png()); console.log(p);
}
if (pos[0].endsWith('.jsonl')) { const id = path.basename(pos[0], '.jsonl'), z = opt.ziel ?? path.dirname(pos[0]); fs.mkdirSync(z, { recursive: true }); await bogen(pos[0], id, z, path.basename(path.resolve(pos[0], '../../..'))); }
else {
  await haeuser(); const extra = opt.extra ? [opt.extra] : [], e = await baue(pos[0], { arten: ['nativ'], extra }), L2 = szenenFuer('PS1'); if (!e.nativ) { console.error(e.nativ_fehler); process.exit(1); }
  const ziel = opt.ziel ?? path.join(e.ordner, 'bilder'); fs.mkdirSync(ziel, { recursive: true });
  for (const id of pos.length > 1 ? pos.slice(1) : ['tisch_pfeiler', 'seite_links', 'seite_vorn', 'kragarme_last', 'sturz_weg', 'kerbe_xp', 'nachbar_bleibt', 'sprengung']) { const i = L2.findIndex(s => s.id === id); if (i < 0) { console.error('unbekannte Szene ' + id); process.exit(2); } const r = await sh(e.nativ, [String(i), '1'], { timeout: 300000 }); if (!r.ok) { console.error(id, r.err); process.exitCode = 1; continue; } const d = path.join(ziel, id + '.jsonl'); fs.writeFileSync(d, r.aus); await bogen(d, id, ziel, e.name); if (!opt.behalten) fs.unlinkSync(d); }
}
