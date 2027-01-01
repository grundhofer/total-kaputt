// node pruefe.mjs [--konsole PS1,N64] [--level 1,7] [--kern ordner] [--koerper ordner] [--tabellen ordner] [--json datei] [--md datei] [--streng] [--kurz] [--alle] [--def LV_STOSS=8,...]
// Spielt alle Loesungen, Fallen und Proben. Loesungen auch mit verschobenen Eingaben (bis 1 s) und anderem Rechenbudget (2/3 und 4/3).
// Ende mit Fehler 1, wenn eine Loesung in einem einzigen Lauf ihr Ziel verfehlt oder den Nachbarn trifft.
import fs from 'node:fs'; import path from 'node:path'; import {pathToFileURL} from 'node:url'; import {lies, ENTWURF, PROFIL, kosten} from './plan.mjs'; import {baue, spiele} from './spiele.mjs';
export const LOESUNG = w => 'ABC'.includes(w);
/* Laeufe fuer einen Weg. voll: 6 Budgets x 8 Zeitlagen, dazu Zeitlupe und Druckwelle; sonst nur die zwei Grundbudgets */
export function laeufe(p, nr, weg, voll, grob = false) {
  const B = PROFIL[p].budget, R = []; if (!voll) return B.map(budget => ({level: nr, weg, budget}));
  for (const b of B) for (const f of [2 / 3, 1, 4 / 3]) { const budget = Math.round(b * f); R.push({level: nr, weg, budget}, {level: nr, weg, budget, streu: -30}); for (let saat = 1; saat <= 6; saat++) R.push({level: nr, weg, budget, streu: 30, saat}); }
  for (const budget of B) { R.push({level: nr, weg, budget, lupe: 1}, {level: nr, weg, budget, druck: 1}); if (grob) R.push({level: nr, weg, budget, modell: 'g'}, {level: nr, weg, budget, modell: 'g', streu: 30}); }
  return R;
}
export const spanne = a => { const u = Math.min(...a), o = Math.max(...a); return u === o ? `${u}` : `${u}–${o}`; };
export function werte(l, E) {
  const nb = E.map(e => e.nb + Math.round(e.treff)), schlecht = E.filter((e, i) => e.gef < l.T.ziel || nb[i] || !e.ruht || !e.blieb).length;
  return {laeufe: E.length, schlecht, unten: Math.min(...E.map(e => e.gef)), oben: Math.max(...E.map(e => e.gef)), kern: Math.min(...E.map(e => e.kern)), nachbar: nb.filter(Boolean).length, nbMax: Math.max(...nb), beruehrt: E.filter(e => e.beruehrt).length, zeit: [Math.min(...E.map(e => e.gross_t)), Math.max(...E.map(e => e.gross_t))], kosten: E[0].kosten, heil: Math.max(...E.map(e => e.heil)), blieb: E.every(e => e.blieb), ruht: E.every(e => e.ruht)};
}
if (import.meta.url === pathToFileURL(process.argv[1]).href) {
  const o = {}; for (let i = 2; i < process.argv.length; i++) { const k = process.argv[i].replace(/^--/, ''); o[k] = process.argv[i + 1] && !process.argv[i + 1].startsWith('--') ? process.argv[++i] : true; }
  const alle = lies(fs.readFileSync(ENTWURF, 'utf8')).sort((a, b) => a.nr - b.nr), T = []; let mist = 0, n = 0;
  for (const p of (o.konsole ?? 'PS1,N64').split(',')) {
    const b = baue(p, {kern: o.kern, koerper: o.koerper, tabellen: o.tabellen, streng: o.streng, def: o.def?.split(',').map(d => '-D' + d)}), L = alle.filter(l => l.p === p && (!o.level || o.level.split(',').includes(String(l.nr)))), R = [], W = [];
    for (const l of L) for (const w of l.wege) { const r = laeufe(p, l.nr, w.name, o.alle || (!o.kurz && LOESUNG(w.name))); W.push({l, w, von: R.length, r}); R.push(...r); }
    const E = await spiele(b.exe, p, R); b.weg(); n += R.length;
    for (const {l, w, von, r} of W) { const e = E.slice(von, von + r.length), q = werte(l, e); T.push({level: l.nr, konsole: p, name: l.name, weg: w.name, ziel: l.T.ziel, sparsam: l.T.sparsam, bloecke: l.zellen.size, ...q}); if (LOESUNG(w.name) && (q.schlecht || (w.name !== 'C' && q.kosten > l.T.sparsam))) { mist++; const i = e.findIndex(x => x.gef < l.T.ziel || x.nb || x.treff || !x.ruht || !x.blieb); if (i >= 0) T.at(-1).beispiel = {...r[i], gef: e[i].gef, nb: e[i].nb, treff: e[i].treff}; } }
  }
  const z = T.sort((a, b) => a.level - b.level).map(t => `| ${t.level} | ${t.konsole} | ${t.weg} | ${t.ziel} % | ${t.unten === t.oben ? t.unten : t.unten + '–' + t.oben} % | ${LOESUNG(t.weg) ? `${t.laeufe - t.schlecht} von ${t.laeufe}` : '–'} | ${t.nachbar} von ${t.laeufe}${t.nbMax ? ` (bis ${t.nbMax})` : ''} | ${t.kosten} / ${t.sparsam} |${t.beispiel ? ' <- ' + JSON.stringify(t.beispiel) : ''}`);
  const md = ['| Level | Konsole | Weg | Ziel | gefallen | bestanden | Nachbar getroffen | Kosten / Grenze |', '|---|---|---|---|---|---|---|---|', ...z].join('\n'); console.log(md); if (o.md) fs.writeFileSync(o.md, md + '\n'); if (o.json) fs.writeFileSync(o.json, JSON.stringify(T, null, 1));
  console.log(`\n${n} Laeufe, ${mist} Loesungen nicht sicher`); process.exit(mist ? 1 : 0);
}
