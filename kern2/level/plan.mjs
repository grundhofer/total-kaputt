// Liest die Baulisten aus LISTEN.md und rechnet alles aus, was in die Tabellen kommt.
import fs from 'node:fs'; import path from 'node:path'; import {fileURLToPath} from 'node:url';
export const HIER = path.dirname(fileURLToPath(import.meta.url)), PROJEKT = path.resolve(HIER, "..");      // kern2: eigene Quellen
export const ENTWURF = process.env.LV_ENTWURF ?? path.join(HIER, 'LISTEN.md');
export const PROFIL = {      // SNES: eigener Kern, konsolen/snes/gross/kern
  PS1: {nr: 2, kern: [24, 12, 12], szene: [24, 12, 12], budget: [6700, 3000], koe: [24, 12, 12]},
  N64: {nr: 3, kern: [24, 16, 24], szene: [24, 16, 24], budget: [16000, 8000]}};
export const STOFF = {'.': 0, Z: 1, H: 2, B: 3, G: 4, S: 5}, GEWICHT = [0, 16, 4, 20, 2, 6], BRUCH = [0, 60, 40, 240, 4, 600], STABART = {ZUG: 0, STREBE: 1};
const RICHT = {'x-': 0, 'x+': 1, 'z-': 2, 'z+': 3, u: 4, o: 5}, D = [[-1, 0, 0], [1, 0, 0], [0, 0, -1], [0, 0, 1], [0, -1, 0], [0, 1, 0]];
const ber = s => { const m = String(s).match(/^(-?\d+)(?:-(-?\d+))?$/); if (!m) throw Error('Bereich ' + s); return [+m[1], +(m[2] ?? m[1])]; };
const wandKaesten = (s, x, y, z) => [{s, w: 1, k: [...x, ...y, ...z]}];

/* Nachbarn stehen in der Liste nur als Kasten. Hier werden sie gebaut: duenne Mauer voll, sonst Ziegelwaende, Betondecken alle 4 Lagen, Dach aus Holz (ueber 5 Lagen) oder Beton */
function nachbarBauen(x, y, z, glas) {
  if (glas) return [...wandKaesten(4, x, y, z), {s: 4, w: 0, k: [...x, y[1], y[1], ...z]}];      // Gewaechshaus
  const dx = x[1] - x[0] + 1, dz = z[1] - z[0] + 1, h = y[1] - y[0] + 1, r = [];
  if (Math.min(dx, dz) < 3) return [{s: 1, w: 0, k: [...x, ...y, ...z]}];
  r.push(...wandKaesten(1, x, y, z)); if (h > 5) for (let q = y[0] + 3; q < y[1] - 1; q += 4) r.push({s: 3, w: 0, k: [...x, q, q, ...z]});
  r.push({s: h > 5 ? 2 : 3, w: 0, k: [...x, y[1], y[1], ...z]}); return r;
}
const felder = t => { const [x, y, z] = t.split('/').map(ber), o = []; for (let j = y[0]; j <= y[1]; j++) for (let k = z[0]; k <= z[1]; k++) for (let i = x[0]; i <= x[1]; i++) o.push([i, j, k]); return o; };
export const KOSTEN = {K: 4, L: 6, B: 12, S: 2, W: 8, U: 3};
export function schritte(text) {
  const o = [];
  for (const a of text.split(/\s*,\s+/).filter(Boolean)) {
    const t = a.trim().split(/\s+/);
    if (t[0] === 'ZUEND') { o.push({art: 'Z'}); continue; } if (t[0] === 'RUHE') { o.push({art: 'R'}); continue; }
    /* Stahlbau: BRENNE x/y/z (Stahlblock), SCHNEIDE x/y/z-x/y/z (Stab), SEIL x/y/z x- 40 (Zug in Bloecken; 0 = los), STUETZE x/y/z (steht auf dem naechsten Halt darunter), FORT x/y/z (Stuetze darunter wegnehmen) */
    if (t[0] === 'BRENNE') { for (const [i, j, k] of felder(t[1])) o.push({art: 'B', p: [i, j, k], r: 0, n: 1}); continue; }
    if (t[0] === 'SCHNEIDE') { const [a, b] = t[1].split('-').map(q => q.split('/').map(Number)); o.push({art: 'S', p: a, q: b, r: 0, n: 1}); continue; }
    if (t[0] === 'SEIL') { o.push({art: 'W', p: t[1].split('/').map(Number), r: RICHT[t[2]] ?? 0, n: +(t[3] ?? 0) / 2}); continue; }
    if (t[0] === 'STUETZE' || t[0] === 'FORT') { for (const p of felder(t[1])) o.push({art: t[0] === 'FORT' ? 'F' : 'U', p, r: 0, n: 1}); continue; }
    if (!'HKL'.includes(t[0])) throw Error('Schritt ' + a);
    const [x, y, z] = t[1].split('/').map(ber), r = t.map(q => RICHT[q]).find(q => q !== undefined) ?? 3, mal = +(t.find(q => /^\d+x$/.test(q))?.slice(0, -1) ?? 2);
    for (let j = y[0]; j <= y[1]; j++) for (let k = z[0]; k <= z[1]; k++) for (let i = x[0]; i <= x[1]; i++)
      o.push({art: t[0], p: [i, j, k], r, n: t[0] === 'H' ? mal : t[0] === 'L' ? +(t.slice(2).find(q => /^\d$/.test(q)) ?? 1) : 1});
  }
  return o;
}
export const kosten = s => s.reduce((n, a) => n + (a.art === 'H' ? a.n : a.art === 'W' && !a.n ? 0 : KOSTEN[a.art] ?? 0), 0);
export const anzahl = (s, a) => s.filter(q => q.art === a).reduce((n, q) => n + (a === 'H' ? q.n : 1), 0);

export function fuellen(kaesten, m = new Map()) {
  for (const {s, w, k: [x0, x1, y0, y1, z0, z1]} of kaesten) for (let y = y0; y <= y1; y++) for (let z = z0; z <= z1; z++) for (let x = x0; x <= x1; x++) {
    if (w && x !== x0 && x !== x1 && z !== z0 && z !== z1) continue; const c = x + ',' + y + ',' + z; if (s) m.set(c, s); else m.delete(c); }
  return m;
}

export function lies(text) {
  const L = []; let c = null; text = text.slice(text.indexOf('## Anhang'));
  for (let z of text.split('\n')) {
    z = z.trim(); let m;
    if (m = z.match(/^@(\d+) (SNES|PS1|N64) (.*)$/)) { c = {nr: +m[1], p: m[2], name: m[3].replace(/\b(feuer|ladung3)\b/g, '').trim(), feuer: /\bfeuer\b/.test(m[3]) ? 1 : 0, radius: /\bladung3\b/.test(m[3]) ? 3 : 5, haus: [], nb: [], stab: [], rette: [], wege: [], T: {}, sandwort: 'vorn'}; L.push(c); continue; }
    if (!c || !z) continue; if (/^```/.test(z)) { c = null; continue; }
    if (m = z.match(/^(W?)([.ZHBGS]) (\S+) (\S+) (\S+)$/)) { c.haus.push({s: STOFF[m[2]], w: m[1] ? 1 : 0, k: [...ber(m[3]), ...ber(m[4]), ...ber(m[5])]}); continue; }
    if (m = z.match(/^(ZUG|STREBE) (\S+) (\S+)$/)) { c.stab.push([STABART[m[1]], ...m[2].split('/').map(Number), ...m[3].split('/').map(Number)]); continue; }
    if (m = z.match(/^R (\S+) (\S+) (\S+)$/)) { c.rette.push({s: 1, w: 0, k: [...ber(m[1]), ...ber(m[2]), ...ber(m[3])]}); continue; }
    if (m = z.match(/^N (\S+) (\S+) (\S+)( G)?$/)) { c.nb.push([ber(m[1]), ber(m[2]), ber(m[3]), ...(m[4] ? [4] : [])]); continue; }
    if (m = z.match(/^([A-Z]): (.*)$/)) { c.wege.push({name: m[1], text: m[2], s: schritte(m[2])}); continue; }
    if (m = z.match(/^T (.*)$/)) { for (const q of m[1].split(/\s+/)) { const [k, v] = q.split('='); c.T[k] = +v; } continue; }
    if (m = z.match(/^SAND (vorn|links|unten|seiten|ecke|rechts)$/)) { c.sandwort = m[1]; continue; }
    if (m = z.match(/^KAM (.*)$/)) { c.kam = Object.fromEntries(m[1].split(/\s+/).map(q => q.split('=')).map(([k, v]) => [k, +v])); continue; }
    throw Error(`Zeile nicht verstanden (${c.nr} ${c.p}): ${z}`);
  }
  for (const l of L) rechne(l); return L;
}

/* Sieht eine Kamera diese Zelle? Laeuft vom Punkt zum Auge und meldet das erste Hindernis. */
function frei(welt, p, richt, weit) {
  const n = Math.ceil(weit / .1); for (let i = 1; i <= n; i++) { const q = [0, 1, 2].map(j => p[j] + richt[j] * i * .1); if (q[1] > 17) return true; if (q[1] < 0) return false; if (welt.has(q.map(Math.floor).join())) return false; } return true;
}
const punkte = (c, f) => { const a = f >> 1 === 0 ? 0 : f >> 1 === 1 ? 2 : 1, s = f & 1 ? 1.001 : -.001, r = []; for (const u of [.2, .5, .8]) for (const v of [.2, .5, .8]) { const q = [c[0] + u, c[1] + v, c[2] + v]; if (a === 0) { q[0] = c[0] + s; q[1] = c[1] + u; } else if (a === 1) { q[1] = c[1] + s; q[2] = c[2] + v; } else { q[2] = c[2] + s; } r.push(q); } return r; };
export const SNES_BLICK = [[1, 1, -1], [-1, 1, -1], [-1, 1, 1], [1, 1, 1]];      // zum Auge hin; dreh 0: vorn+rechts, 1: links+vorn, 2: hinten+links, 3: rechts+hinten
function blicke(l) {
  if (l.p === 'SNES') return SNES_BLICK.map((d, i) => ({i, d, weit: 25}));
  const o = [], m = l.blick, W = l.p === 'PS1' ? [-200, 50, 3, 35] : [-180, 179, 5, 60];
  for (const n of [4, 8, 14, 20, 28, 35, 45, 58]) if (n >= W[2] && n <= W[3]) for (let a = W[0]; a <= W[1]; a += 10) for (const w of l.p === 'PS1' ? [18, 24, 31] : [15, 22, 34]) {
    const g = a * Math.PI / 180, h = n * Math.PI / 180; o.push({i: a, n, auge: [m[0] + Math.sin(g) * Math.cos(h) * w, m[1] + Math.sin(h) * w, m[2] - Math.cos(g) * Math.cos(h) * w]}); }
  return o;
}
export function sichtbar(l, welt, c) {      // Liste der Blicke, die Zelle c treffen koennen
  const r = []; if (!welt.has(c.join())) return r;
  for (const b of blicke(l)) { let ok = false;
    for (let f = 0; f < 6 && !ok; f++) { if (f === 4 || welt.has(c.map((v, i) => v + D[f][i]).join())) continue;
      for (const p of punkte(c, f)) { let d = b.d, w = b.weit; if (b.auge) { d = b.auge.map((v, i) => v - p[i]); w = Math.hypot(...d); d = d.map(v => v / w); } else if (l.p === 'SNES') { w = Math.hypot(...d) * 12; const n = Math.hypot(...d); d = d.map(v => v / n); }
        if (D[f].reduce((s, v, i) => s + v * d[i], 0) <= 0.03) continue; if (frei(welt, p, d, w)) { ok = true; break; } } }
    if (ok) r.push(b.i); }
  return [...new Set(r)];
}
/* Alle Schritte eines Wegs der Reihe nach: was ist nicht zu treffen, wie oft muss man drehen? */
export function zielen(l, s) {
  const welt = new Map([...l.zellen, ...l.nbZellen]), schaden = new Map(), blind = []; let kann = null, wechsel = 0;
  for (const a of s) { if (!a.p || 'SWUF'.includes(a.art)) continue; const v = sichtbar(l, welt, a.p); if (!v.length) blind.push(a.p.join('/'));
    else { const g = kann?.filter(q => v.includes(q)); if (kann && !g.length) { wechsel++; kann = v; } else kann = g ?? v; }
    const e = a.art === 'H' ? a.n * 30 : a.art === 'K' ? 180 : a.art === 'B' ? 600 : 0, c = a.p.join(), d = (schaden.get(c) ?? 0) + e; schaden.set(c, d); if (e && d >= BRUCH[welt.get(c)]) { welt.delete(c); if (a.art === 'K') { const q = a.p.map((x, i) => x + D[a.r][i]).join(); if (BRUCH[welt.get(q)] <= 60) welt.delete(q); } } }
  return {blind, wechsel};
}

function rechne(l) {
  const P = PROFIL[l.p]; l.zellen = fuellen(l.haus); l.nbBau = l.nb.flatMap(n => nachbarBauen(...n)); l.nbZellen = fuellen(l.nbBau);
  const wo = `Level ${l.nr} ${l.p}`, C = [...l.zellen.keys()].map(k => k.split(',').map(Number)), N = [...l.nbZellen.keys()].map(k => k.split(',').map(Number)), alle = [...C, ...N];
  const min = (A, i) => Math.min(...A.map(c => c[i])), max = (A, i) => Math.max(...A.map(c => c[i]));
  for (const c of C) if (c.some((v, i) => v < 0 || v >= P.kern[i])) throw Error(`${wo}: Haus ausserhalb des Kernrasters ${c}`);
  for (const k of l.nbZellen.keys()) if (l.zellen.has(k)) throw Error(`${wo}: Nachbar steckt im Haus ${k}`);
  l.kx = Math.max(0, -min(alle, 0)); l.kz = Math.max(0, -min(alle, 2)); if (l.p === 'SNES') l.kz = P.szene[2] - 1 - max(alle, 2);   // SNES: Platz vorn lassen
  if (min(alle, 2) + l.kz < 0 || max(alle, 0) + l.kx >= P.szene[0] || max(alle, 2) + l.kz >= P.szene[2] || max(alle, 1) >= P.szene[1]) throw Error(`${wo}: passt nicht in die Szene`);
  if (l.kx || l.kz) throw Error(`${wo}: Szene und Kern sind gleich, keine Zelle darf unter 0 liegen`);
  l.masse = [...l.zellen.values()].reduce((s, v) => s + GEWICHT[v], 0); l.kasten = [0, 1, 2].map(i => [min(C, i), max(C, i)]);
  const [hx, hy, hz] = l.kasten, H = hy[1] + 1, NB = a => l.nb.filter(a);
  /* Sandbett: seitlich bis 3 Bloecke ueber das Haus hinaus, aber nie bis an etwas, das heil bleiben soll */
  const breit = (a, s) => { const h = l.kasten[a]; let w = 3; for (const n of l.nb) { const luecke = s > 0 ? n[a][0] - h[1] - 1 : h[0] - n[a][1] - 1; if (luecke >= 0) w = Math.min(w, Math.max(1, luecke)); } return s > 0 ? h[1] + w : h[0] - w; };
  if (l.sandwort === 'vorn') l.sand = [[breit(0, -1), breit(0, 1), hz[0] - H - 1, hz[0] - 1]];
  if (l.sandwort === 'links') l.sand = [[hx[0] - H - 1, hx[0] - 1, breit(2, -1), breit(2, 1)]];
  if (l.sandwort === 'rechts') l.sand = [[hx[1] + 1, hx[1] + H + 1, breit(2, -1), breit(2, 1)]];
  if (l.sandwort === 'unten') l.sand = [[hx[0], hx[1], hz[0], hz[1]]];
  if (l.sandwort === 'ecke') l.sand = [[hx[0] - H - 1, hx[1], hz[0] - H - 1, hz[0] - 1], [hx[0] - H - 1, hx[0] - 1, hz[0], hz[1]]];   // faellt ueber Eck: vorn und links
  if (l.sandwort === 'seiten') { const li = Math.max(...NB(n => n[0][1] < hx[0]).map(n => n[0][1])) + 1, re = Math.min(...NB(n => n[0][0] > hx[1]).map(n => n[0][0])) - 1; l.sand = [[li, hx[0] - 1, hz[0], hz[1]], [hx[1] + 1, re, hz[0], hz[1]]]; }
  /* Kamera: Haus und rechter Nachbar im Bild, 4:3, Brennweite wie im Beweisprogramm der PS1 (320 Punkte) */
  const k = l.kam ?? {}, re = NB(n => n[0][0] > hx[1]).map(n => n[0][1]), rx = Math.max(hx[1], ...re) + 1;
  l.winkel = k.winkel ?? -400; l.neigung = k.neigung ?? 100; l.blick = [k.x ?? (hx[0] * 2 + rx + hx[1] + 1) / 4 , k.y ?? H * .45, k.z ?? (hz[0] + hz[1] + 1) / 2];
  const a = l.winkel * Math.PI / 2048, b = l.neigung * Math.PI / 2048, f = [-Math.sin(a) * Math.cos(b), -Math.sin(b), Math.cos(a) * Math.cos(b)], r = [Math.cos(a), 0, Math.sin(a)], u = [f[1] * r[2] - f[2] * r[1], f[2] * r[0] - f[0] * r[2], f[0] * r[1] - f[1] * r[0]].map(v => -v);
  const grenze = l.p === 'PS1' ? [17, 32] : [17, 44], ecken = []; for (const x of [hx[0], hx[1] + 1]) for (const y of [0, H]) for (const z of [hz[0], hz[1] + 1]) ecken.push([x, y, z]);
  for (l.abstand = k.abstand ?? grenze[0]; !k.abstand && l.abstand < grenze[1]; l.abstand++) if (ecken.every(e => { const d = e.map((v, i) => v - l.blick[i]), p = q => q[0] * d[0] + q[1] * d[1] + q[2] * d[2], t = l.abstand + p(f); return t > 1 && Math.abs(p(r) / t) < .44 && Math.abs(p(u) / t) < .31; })) break;
  const A = l.wege.find(w => w.name === 'A'), start = l.T.startx >= 0 ? [l.T.startx, l.T.starty, l.T.startz] : A.s.find(s => s.p).p; l.start = start; l.dreh = 0;
  if (l.p === 'SNES') { const v = sichtbar(l, new Map([...l.zellen, ...l.nbZellen]), start); l.dreh = v[0] ?? 0; }
  for (const w of l.wege) { w.kosten = kosten(w.s); w.loesung = 'ABC'.includes(w.name); if (w.s.length > 255) throw Error(wo + ' Weg zu lang'); }
}
/* Fehler in den Baulisten, die man ohne Spielen findet */
export function pruefe(l) {
  const f = [], T = l.T; for (const k of ['hammer', 'kanone', 'ladung', 'ziel', 'sparsam']) if (!(T[k] >= 0)) f.push('T ' + k + ' fehlt');
  for (const w of l.wege) if (w.loesung) {
    const n = [anzahl(w.s, 'H'), anzahl(w.s, 'K'), anzahl(w.s, 'L')]; if (n[0] > T.hammer || n[1] > T.kanone || n[2] > T.ladung) f.push(`${w.name} braucht ${n.join('/')}, Vorrat ${T.hammer}/${T.kanone}/${T.ladung}`);
    if (w.name !== 'C' && w.kosten > T.sparsam) f.push(`${w.name} kostet ${w.kosten}, sparsam bis ${T.sparsam}`);
    if (T.zuendungen && anzahl(w.s, 'Z') > T.zuendungen) f.push(`${w.name} zuendet zu oft`);
    const z = zielen(l, w.s); w.wechsel = z.wechsel; if (z.blind.length) f.push(`${w.name} zielt auf Verdecktes: ${z.blind.join(' ')}`);
    for (const a of w.s) if (a.art === 'L') for (const c of l.nbZellen.keys()) if (Math.hypot(...c.split(',').map((v, i) => v - a.p[i])) <= 2.5) { f.push(`${w.name} Ladung ${a.p.join('/')} zu nah am Nachbarn`); break; }
  }
  return f;
}
/* Nummer des Stabs zu einem SCHNEIDE-Schritt; bei allen anderen die Richtung */
export function stabNr(l, a) { if (a.art !== 'S') return a.r; const k = JSON.stringify([a.p, a.q]), i = l.stab.findIndex(s => JSON.stringify([s.slice(1, 4), s.slice(4)]) === k || JSON.stringify([s.slice(4), s.slice(1, 4)]) === k); if (i < 0) throw Error(`Kein Stab ${k}`); return i; }
