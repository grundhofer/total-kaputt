// node billig.mjs [--konsole PS1,N64] [--level 1,3] [--zufall 300] [--grenze 1] [--viele 2500] [--zeig 6] [--json datei] [--saat 1] [--wege 10 [--bis 6]] [--nurwege]
// Sucht je Level den BILLIGSTEN Weg zu drei Sternen, so wie ihn ein Spieler finden koennte, der den Lehrsatz nicht kennt:
//   1. jeder sichtbare Block einzeln mit jedem Werkzeug   2. Paare (Ladung, Kanone, Hammer gemischt)   3. die aussichtsreichsten Ansaetze
//   weiter ausgebaut, bis die Grenze fuer SPARSAM erreicht ist   4. planloses Spiel auf zufaellige sichtbare Bloecke.
// Gewinner laufen 12-mal nach (3 Budgets x 4 Zeitlagen). "sicher" = Anteil dieser Laeufe mit drei Sternen; als Weg zaehlt ab 6 von 12.
import fs from 'node:fs'; import {pathToFileURL} from 'node:url'; import {lies, ENTWURF, PROFIL, STOFF, sichtbar, zielen, kosten} from './plan.mjs'; import {baue, spiele, alsZahlen} from './spiele.mjs';
import {laeufe as reihe} from './pruefe.mjs'; import {sterne, draussen} from './wertung.mjs';
const N = {0: null, 1: 'Z', 2: 'H', 3: 'B', 4: 'G'}, SCHLAG = {1: 2, 2: 2, 3: 8, 4: 1}, D = [[-1, 0, 0], [1, 0, 0], [0, 0, -1], [0, 0, 1]], RN = ['x-', 'x+', 'z-', 'z+'];
export function wuerfel(saat) { let s = saat * 7919 + 17; return n => { s = (Math.imul(s, 1664525) + 1013904223) >>> 0; return (s >>> 12) % n; }; }
export const text = s => s.map(a => a.art === 'Z' ? 'ZUEND' : a.art === 'R' ? 'RUHE' : `${a.art} ${a.p.join('/')}${a.art === 'H' ? (a.n === 2 ? '' : ` ${a.n}x`) : a.art === 'K' ? ' ' + RN[a.r] : a.n > 1 ? ' ' + a.n : ''}`).join(', ');
/* was ein Spieler am heilen Haus treffen kann */
export function ziele(l) {
  const welt = new Map([...l.zellen, ...l.nbZellen]), r = [];
  for (const [k, s] of l.zellen) { const c = k.split(',').map(Number); if (sichtbar(l, welt, c).length) r.push({c, s, frei: [0, 1, 2, 3].filter(i => !welt.has(c.map((v, j) => v + D[i][j]).join()))}); }
  return r;
}
const H = z => ({art: 'H', p: z.c, r: z.frei.length ? z.frei[0] ^ 1 : 3, n: SCHLAG[z.s]}), K = (z, f) => ({art: 'K', p: z.c, r: f ^ 1, n: 1}), L = (z, st = 1) => ({art: 'L', p: z.c, r: 3, n: st});
/* Reihenfolge wie ein Spieler: erst schlagen und schiessen, dann laden, zuenden */
export const plan = a => { const v = a.filter(x => x.art !== 'L'), l = a.filter(x => x.art === 'L'); return l.length ? [...v, ...l, {art: 'Z'}] : v; };
const zahl = (a, x) => a.filter(q => q.art === x).reduce((n, q) => n + (x === 'H' ? q.n : 1), 0);
export async function suche(l, exe, o) {
  const p = l.p, W = wuerfel(+(o.saat ?? 1) * 100 + l.nr), T = l.T, G = T.sparsam, viele = +(o.viele ?? {SNES: 2500, PS1: 1500, N64: 900}[p]), breit = +(o.breit ?? {SNES: 14, PS1: 10, N64: 8}[p]), Z = ziele(l), hoch = l.kasten[1][1], unten = Z.filter(z => z.c[1] <= Math.max(3, hoch >> 1));
  const passt = a => zahl(a, 'H') <= T.hammer && zahl(a, 'K') <= T.kanone && zahl(a, 'L') <= T.ladung && kosten(a) <= G, lauf = (s, x = {}) => ({level: l.nr, weg: alsZahlen(l, s), budget: PROFIL[p].budget[0], ...x});
  const teil = (a, n) => { a = [...a]; for (let i = a.length - 1; i > 0; i--) { const j = W(i + 1); [a[i], a[j]] = [a[j], a[i]]; } return a.slice(0, n); };
  const atome = [...(T.hammer ? Z.filter(z => z.s !== 4).map(H) : []), ...(T.kanone ? Z.flatMap(z => z.frei.map(f => K(z, f))) : []), ...(T.ladung ? Z.map(z => L(z)) : [])], tief = atome.filter(a => a.p[1] <= Math.max(3, hoch >> 1));
  const gesehen = new Set(), alle = []; let laeufe = 0;
  async function probiere(M) {
    const neu = []; for (const a of M) { const k = a.map(x => x.art + x.p + (x.art === 'K' ? x.r : '') + x.n).sort().join('|'); if (gesehen.has(k) || !passt(a)) continue; gesehen.add(k); neu.push(a); }
    const E = await spiele(exe, p, neu.map(a => lauf(plan(a), {modell: 's'}))); laeufe += E.length;
    return neu.map((a, i) => { const e = E[i], w = {a, e, k: kosten(a), st: sterne(l, e)}; alle.push(w); return w; });
  }
  const R = await probiere(atome.map(a => [a])), gut = () => alle.filter(w => w.st === 3);
  const P = []; for (let i = 0; i < tief.length; i++) for (let j = i + 1; j < tief.length; j++) if (!(tief[i].art === 'H' && tief[j].art === 'H')) P.push([tief[i], tief[j]]);
  if (T.zuendungen || T.ladung > 1) { const LL = Z.filter(() => true); for (let i = 0; i < viele / 2; i++) { const a = LL[W(LL.length)], b = LL[W(LL.length)]; if (a !== b) P.push([L(a, 1 + W(2) * 2), L(b, 1 + W(4))]); } }
  R.push(...await probiere(teil(P.filter(passt), viele)));
  /* Ausbauen: was das Haus am staerksten belastet oder schon viel fallen laesst */
  const wert = w => w.st || w.e.nb ? -1 : Math.min(100, w.e.spitze) + w.e.gef * .5 - w.k; let front = R;
  for (let runde = 0; runde < 40; runde++) {
    const best = o.wege ? 999 : gut().reduce((m, w) => Math.min(m, w.k), 999); front = front.filter(w => wert(w) >= 0 && w.k < Math.min(G, best)); if (!front.length) break;
    front.sort((a, b) => wert(b) - wert(a)); const kopf = [...front.slice(0, breit), ...teil(front.slice(breit), breit >> 1)], M = [];
    for (const w of kopf) { const nah = []; for (const x of w.a) if (x.art === 'H') for (const d of [...D, [0, 1, 0], [0, -1, 0]]) { const c = x.p.map((v, i) => v + d[i]), s = l.zellen.get(c.join()); if (s && s !== 4) nah.push({art: 'H', p: c, r: 3, n: SCHLAG[s]}); }
      for (const a of [...nah, ...teil(tief, breit)]) if (!w.a.some(x => x.p.join() === a.p.join() && x.art === a.art)) M.push([...w.a, a]); }
    const neu = await probiere(M); if (!neu.length) break; front = [...neu, ...front.filter(w => !kopf.includes(w))].slice(0, 4000);
  }
  /* Nachlaufen, billigste zuerst */
  const F = gut().filter(w => !zielen(l, plan(w.a)).blind.length).sort((a, b) => a.k - b.k || (b.e.gef - a.e.gef)), B = PROFIL[p].budget[0], sicher = [];
  for (let i = 0; i < Math.min(F.length, 90); i += 30) {
    const T3 = F.slice(i, i + 30), r = T3.flatMap(w => [2 / 3, 1, 4 / 3].flatMap(f => [1, 2, 3, 4].map(s => lauf(plan(w.a), {budget: Math.round(B * f), streu: 30, saat: s * 31})))), E = await spiele(exe, p, r); laeufe += r.length;
    T3.forEach((w, j) => { const e = E.slice(j * 12, j * 12 + 12); w.sicher = e.filter(x => sterne(l, x) === 3).length; w.probe = e; if (w.sicher >= 6) sicher.push(w); }); if (sicher.length >= +(o.zeig ?? 6)) break;
  }
  /* --wege N: sichere Wege bis zur Grenze, der schnellste Sturz zuerst (Vorschlaege fuer A und B) */
  let vorschlag; if (o.wege) { const C = teil(F, 400), r = C.flatMap(w => [2 / 3, 1, 4 / 3].flatMap(f => [1, 2, 3, 4].map(s => lauf(plan(w.a), {budget: Math.round(B * f), streu: 30, saat: s * 31})))), E = await spiele(exe, p, r); laeufe += r.length;
    vorschlag = C.map((w, j) => { const e = E.slice(j * 12, j * 12 + 12); return {w, n: e.filter(x => sterne(l, x) === 3).length, t: q(e.map(x => (x.gross_t - x.letzt) / 30), .9), d: Math.max(...e.map(x => draussen(l, x)))}; }).filter(x => x.n === 12 && x.t <= +(o.bis ?? 6)).sort((a, b) => a.t - b.t).slice(0, +o.wege); }
  if (o.kurz) return {level: l.nr, konsole: p, grenze: G, laeufe, vorschlag, sicher, wackel: F.find(w => w.sicher > 0 && w.sicher < 6), start: await startprobe(l, exe, lauf)};
  /* Planloses Spiel */
  const n = +(o.zufall ?? 300), V = []; for (let i = 0; i < n; i++) { const rest = {H: T.hammer, K: T.kanone, L: T.ladung}, s = []; let zu = T.zuendungen || 99;
    for (let t = 0; t < 60; t++) { const w = ['H', 'K', 'L'].filter(q => rest[q] > 0 && (q !== 'L' || zu)); if (!w.length) break; const q = w[W(w.length)], menge = W(10) < 7 ? unten : Z, z = menge[W(menge.length)];
      if (q === 'H') { const m = Math.min(rest.H, SCHLAG[z.s]); s.push({...H(z), n: m}); rest.H -= m; } else if (q === 'K') { if (!z.frei.length) continue; s.push(K(z, z.frei[W(z.frei.length)])); rest.K--; }
      else { const m = 1 + W(rest.L); for (let j = 0; j < m; j++) s.push(L(j ? menge[W(menge.length)] : z, 1 + (W(3) ? 0 : W(4)))); s.push({art: 'Z'}); rest.L -= m; zu--; } }
    V.push(s); }
  const E = await spiele(exe, p, V.map((s, i) => lauf(s, {streu: 30, saat: i + 1, modell: 'n'}))); laeufe += n; const S = E.map(e => sterne(l, e)), drei = E.filter((e, i) => S[i] === 3);
  return {level: l.nr, konsole: p, grenze: G, laeufe, vorschlag, sicher, wackel: F.find(w => w.sicher > 0 && w.sicher < 6), start: await startprobe(l, exe, lauf), planlos: {n, drei: drei.length, gewonnen: E.filter(e => e.gef >= T.ziel && e.nb * 10 <= l.nbZellen.size).length, kosten: drei.map(e => e.kosten).sort((a, b) => a - b)}};
}
/* Startkreuz: gewinnt man, wenn man nur dort drueckt? jedes Werkzeug allein, ohne das Kreuz zu bewegen */
async function startprobe(l, exe, lauf) {
  const c = l.start, s = l.zellen.get(c.join()), T = l.T, V = []; if (!s) return ['liegt nicht auf dem Haus']; const z = {c, s, frei: [2]};
  if (T.ladung) V.push([L(z), {art: 'Z'}]); if (T.kanone) for (const f of [0, 1, 2, 3]) V.push([K(z, f)]);
  if (T.hammer) for (const d of [3, 1, 0]) { const r = []; let q = c; while (l.zellen.has(q.join()) && zahl([...r, {art: 'H', n: SCHLAG[l.zellen.get(q.join())]}], 'H') <= T.hammer) { r.push({art: 'H', p: q, r: d, n: SCHLAG[l.zellen.get(q.join())]}); q = q.map((v, i) => v + D[d][i]); } V.push(r); }
  const E = await spiele(exe, l.p, V.map(s => lauf(s))); return V.filter((v, i) => sterne(l, E[i]) === 3).map(v => text(v));
}
/* Die Wege aus der Liste: Kosten, Laeufe mit drei Sternen, Sekunden vom letzten Eingriff bis zum grossen Stueck (Mitte/90 %), Schutt draussen, Nachbar */
const q = (a, p) => { a = [...a].sort((x, y) => x - y); return a.length ? a[Math.min(a.length - 1, Math.floor(a.length * p))] : NaN; };
export async function wege(l, exe) {
  const R = [], W = []; for (const w of l.wege) { const r = reihe(l.p, l.nr, w.name, true).filter(x => !x.lupe && !x.druck); W.push([w, R.length, r.length]); R.push(...r); }
  const E = await spiele(exe, l.p, R); return W.map(([w, v, n]) => { const e = E.slice(v, v + n), t = e.filter(x => x.gef >= l.T.ziel).map(x => (x.gross_t - x.letzt) / 30); return {name: w.name, kosten: w.kosten, n, drei: e.filter(x => sterne(l, x) === 3).length, ziel: e.filter(x => x.gef >= l.T.ziel).length, zeit: [q(t, .5), q(t, .9)], draussen: [q(e.map(x => draussen(l, x)), .5), q(e.map(x => draussen(l, x)), .9)], nachbar: e.filter(x => x.nb).length, gef: q(e.map(x => x.gef), 0), heil: e[0].heil}; });
}
const wegeZeigen = async (l, exe) => (await wege(l, exe)).map(w => `  ${l.nr}${w.name} ${l.p} Kosten ${w.kosten}, drei Sterne ${w.drei}/${w.n}, Ziel ${w.ziel}, ab ${w.gef} %, Nachbar ${w.nachbar}, Sturz nach ${w.zeit.map(t => t.toFixed(1)).join('/')} s, draussen ${w.draussen.join('/')} %`).join('\n') + ` | Last heil ${(await spiele(exe, l.p, [{level: l.nr, weg: l.wege[0].name}]))[0].heil} %`;
if (import.meta.url === pathToFileURL(process.argv[1]).href) {
  const o = {}; for (let i = 2; i < process.argv.length; i++) { const k = process.argv[i].replace(/^--/, ''); o[k] = process.argv[i + 1] && !process.argv[i + 1].startsWith('--') ? process.argv[++i] : true; }
  const alle = lies(fs.readFileSync(ENTWURF, 'utf8')).sort((a, b) => a.nr - b.nr), J = [];
  for (const p of (o.konsole ?? 'PS1,N64').split(',')) { const b = baue(p, {tabellen: o.tabellen});
    for (const l of alle.filter(l => l.p === p && (!o.level || o.level.split(',').includes(String(l.nr))))) { if (o.nurwege) { console.log(await wegeZeigen(l, b.exe)); continue; } const r = await suche(l, b.exe, o), k = r.sicher[0]?.k, s = t => (t / 30).toFixed(1);
      console.log(await wegeZeigen(l, b.exe));
      console.log(`${l.nr} ${p}: billigster ${k ?? '-'} von ${r.grenze}${k && k * 3 < r.grenze * 2 ? '  ZU BILLIG' : ''}${r.planlos ? `; planlos drei Sterne ${r.planlos.drei}, geschafft ${r.planlos.gewonnen} von ${r.planlos.n}${r.planlos.drei ? ` (ab ${r.planlos.kosten[0]})` : ''}` : ''}; Start ${l.start.join('/')} ${r.start.length ? 'GEWINNT: ' + r.start.join(' | ') : 'gewinnt nicht'}; ${r.laeufe} Laeufe`);
      for (const w of [...r.sicher.slice(0, +(o.zeig ?? 6)), ...(r.wackel && (!k || r.wackel.k < k) ? [r.wackel] : [])]) console.log(`    ${w.k}  ${w.sicher}/12  ${text(plan(w.a))}   gef ${w.e.gef} draussen ${draussen(l, w.e)} % ${w.e.wohin?.slice(0, 40)}`);
      for (const x of r.vorschlag ?? []) console.log(`    Vorschlag ${x.w.k}  ${text(plan(x.w.a))}   Sturz ${x.t.toFixed(1)} s, draussen bis ${x.d} %`);
      J.push({...r, vorschlag: undefined, sicher: r.sicher.map(w => ({kosten: w.k, sicher: w.sicher, weg: text(plan(w.a)), gef: w.e.gef})), wackel: undefined}); }
    b.weg(); }
  if (o.json) fs.writeFileSync(o.json, JSON.stringify(J, null, 1));
}
