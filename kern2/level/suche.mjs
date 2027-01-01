// node suche.mjs <level> <SNES|PS1|N64> [--kern ordner] [--koerper ordner] [--zufall N] [--lupe] "H 6/0/3-6, L 7/1/3 2, ZUEND" ["naechster Weg" ...]
// Probiert Wege aus, ohne sie in die Liste zu schreiben: Treffer von allen Laeufen, Spanne gefallen, Nachbar, Kosten, Verdecktes.
// Ohne Weg: alle Loesungen aus der Liste mit N Zufallslaeufen.   node suche.mjs alle PS1 --zufall 1000
import fs from 'node:fs'; import {lies, ENTWURF, PROFIL, schritte, kosten, zielen} from './plan.mjs'; import {baue, spiele, alsZahlen} from './spiele.mjs'; import {laeufe, werte, LOESUNG} from './pruefe.mjs';
const [, , nr, p, ...rest] = process.argv, o = {}, K = []; for (let i = 0; i < rest.length; i++) { const m = rest[i].match(/^--(\w+)$/); if (!m) K.push(rest[i]); else o[m[1]] = m[1] === 'lupe' ? 1 : rest[++i]; }
const L = lies(fs.readFileSync(ENTWURF, 'utf8')).filter(l => l.p === p && (nr === 'alle' || l.nr === +nr)).sort((a, b) => a.nr - b.nr), N = +(o.zufall ?? 100), B = PROFIL[p].budget, R = [], W = [];
const zufall = (level, weg) => Array.from({length: N}, (_, i) => ({level, weg, budget: Math.round(B[i & 1] * [2 / 3, 1, 4 / 3][i % 3]), streu: 30, saat: 1000 + i, lupe: o.lupe}));
for (const l of L) for (const [name, s] of K.length ? K.map(k => [k, schritte(k)]) : l.wege.filter(w => LOESUNG(w.name)).map(w => [l.nr + w.name, w.s])) { const w = alsZahlen(l, s), r = K.length ? [...laeufe(p, l.nr, w, true), ...zufall(l.nr, w)] : zufall(l.nr, w); W.push([l, name, s, R.length, r.length]); R.push(...r); }
const b = baue(p, o), E = await spiele(b.exe, p, R); b.weg();
for (const [l, name, s, v, n] of W) { const q = werte(l, E.slice(v, v + n)), z = zielen(l, s); console.log(name.padEnd(K.length ? 60 : 4), `${q.laeufe - q.schlecht} von ${q.laeufe}, gefallen ${q.unten}-${q.oben} %, Nachbar ${q.nachbar}, Kosten ${kosten(s)}, drehen ${z.wechsel}${z.blind.length ? ', verdeckt ' + z.blind.join(' ') : ''}`); }
