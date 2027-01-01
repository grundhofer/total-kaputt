// node start.mjs: gewinnt man, wenn man das Startkreuz nicht bewegt? Jedes Werkzeug allein und gemischt, alle Vorraete, mit Bestwert je Level.
import fs from 'node:fs'; import {lies, ENTWURF, PROFIL} from './plan.mjs'; import {baue, spiele, alsZahlen} from './spiele.mjs'; import {sterne} from './wertung.mjs';
const D = {0: [-1, 0, 0], 1: [1, 0, 0], 2: [0, 0, -1], 3: [0, 0, 1]}, VOLL = {1: 2, 2: 2, 3: 8, 4: 1};
for (const p of ['PS1', 'N64']) { const b = baue(p), L = lies(fs.readFileSync(ENTWURF, 'utf8')).filter(l => l.p === p).sort((a, b) => a.nr - b.nr), o = [];
  for (const l of L) { const c = l.start, T = l.T, V = [], welt = l.zellen; if (!welt.has(c.join())) { o.push(`${l.nr} neben dem Haus`); continue; }
    for (const d of [0, 1, 3]) { const bohr = m => { const r = []; let q = c, n = 0; while (welt.has(q.join())) { const s = VOLL[welt.get(q.join())]; if (n + s > Math.min(T.hammer, m)) break; r.push({art: 'H', p: q, r: d, n: s}); n += s; q = q.map((v, i) => v + D[d][i]); } return r; }, K = {art: 'K', p: c, r: d, n: 1}, La = {art: 'L', p: c, r: 3, n: 1}, Z = {art: 'Z'};
      if (T.hammer) V.push(bohr(99)); if (T.kanone) V.push(Array(T.kanone).fill(K)); if (T.ladung) V.push([La, Z]); if (T.kanone && T.hammer) V.push([K, ...bohr(99).slice(1)]); if (T.ladung && T.hammer) V.push([La, Z, ...bohr(99)]), V.push([...bohr(99), La, Z].filter(x => x.art !== 'L' || true)); }
    const E = await spiele(b.exe, p, V.flatMap(s => [1, 2, 3, 4].map(i => ({level: l.nr, weg: alsZahlen(l, s), budget: PROFIL[p].budget[0], streu: 40, saat: i})))), st = E.map(e => sterne(l, e)); o.push(`${l.nr}: ${st.filter(x => x === 3).length}/${st.length} drei, ${st.filter(x => x).length} geschafft`); }
  console.log(p, o.join(' | ')); b.weg(); }
