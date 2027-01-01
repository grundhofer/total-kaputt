// node erzeuge.mjs [zielordner]: Baulisten aus LISTEN.md -> level_ps1.c, level_n64.c
import fs from 'node:fs'; import path from 'node:path'; import {lies, pruefe, stabNr, ENTWURF, HIER, PROFIL} from './plan.mjs';
const ziel = process.argv[2] ?? HIER, L = lies(fs.readFileSync(ENTWURF, 'utf8')), ART = {B: 'LV_BRENNER', S: 'LV_SCHNITT', W: 'LV_SEIL', U: 'LV_STUETZE', F: 'LV_FORT', H: 'LV_HAMMER', K: 'LV_KANONE', L: 'LV_LADUNG', Z: 'LV_ZUENDEN', R: 'LV_RUHE'};
let fehler = 0; fs.mkdirSync(ziel, {recursive: true});
for (const p of Object.keys(PROFIL)) {
  const M = L.filter(l => l.p === p).sort((a, b) => a.nr - b.nr); let o = `/* Erzeugt von erzeuge.mjs aus kern2/level/LISTEN.md. Nicht von Hand aendern. */\n#include "level.h"\n#if ST_PROFIL == ST_PROFIL_${p}\n`, t = '', rom = 0;
  if (!process.env.LV_ENTWURF && (M.length !== 17 || M.some((l, i) => l.nr !== i + 1))) { console.error(`${p}: ${M.length} statt 17 Level`); fehler++; }
  for (const [i, l] of M.entries()) { const wenn = `#if LV_ANZAHL >= ${i + 1}\n`;      /* wer weniger Level will, setzt -DLV_ANZAHL=8 */
    for (const f of pruefe(l)) { console.error(`Level ${l.nr} ${p}: ${f}`); fehler++; }
    const n = l.nr, dx = [l.kx, l.kx, 0, 0, l.kz, l.kz], kast = q => `{${q.w ? 'LV_WAND | ' : ''}${q.s}, ${q.k.map((v, i) => v + dx[i]).join(', ')}}`, zeile = a => a.join(', ').replace(/(.{100,160}?[}],) /g, '$1\n  ');
    o += `\n${wenn}/* ---- Level ${n}: ${l.name} ---- */\nstatic const LvKasten haus${n}[] = {\n  ${zeile(l.haus.map(kast))}};\nstatic const LvKasten nachbar${n}[] = {\n  ${zeile(l.nbBau.map(kast))}};\n`;
    o += `static const LvSand sand${n}[] = {${l.sand.map(s => `{${s.map((v, i) => v + (i < 2 ? l.kx : l.kz)).join(', ')}}`).join(', ')}};\n#ifndef LV_OHNE_WEGE\n`;
    if (l.stab.length) o = o.replace(/#ifndef LV_OHNE_WEGE\n$/, '') + `static const LvStab stab${n}[] = {\n  ${zeile(l.stab.map(s => `{${s.map((v, i) => v + [0, l.kx, 0, l.kz, l.kx, 0, l.kz][i]).join(', ')}}`))}};\n#ifndef LV_OHNE_WEGE\n`;
    if (l.rette.length) o = o.replace(/#ifndef LV_OHNE_WEGE\n$/, '') + `static const LvKasten rette${n}[] = {${l.rette.map(kast).join(', ')}};\n#ifndef LV_OHNE_WEGE\n`;
    for (const w of l.wege) o += `static const LvSchritt w${n}${w.name}[] = {${zeile(w.s.map(a => a.p ? `{${ART[a.art]}, ${a.p[0] + l.kx}, ${a.p[1]}, ${a.p[2] + l.kz}, ${stabNr(l, a)}, ${a.n}}` : `{${ART[a.art]}, 0, 0, 0, 0, 0}`))}};\n`;
    o += `static const LvWeg weg${n}[] = {${l.wege.map(w => `{'${w.name}', ${w.s.length}, w${n}${w.name}}`).join(', ')}};\n#endif\n#endif\n`;
    const T = l.T; rom += 7 * (l.haus.length + l.nbBau.length) + 4 * l.sand.length; l.wegbytes = l.wege.reduce((s, w) => s + 6 * w.s.length, 0);
    t += wenn + `  {${l.haus.length}, ${l.nbBau.length}, ${l.sand.length}, WEGE(${n}, ${l.wege.length}), haus${n}, nachbar${n}, sand${n}, WEG(${n}), ${l.kx}, ${l.kz}, ${T.hammer}, ${T.kanone}, ${T.ladung}, ${T.zuendungen ?? 0}, ${l.radius}, ${l.feuer}, ${T.ziel}, ${T.sparsam}, ` +
      `${l.start[0] + l.kx}, ${l.start[1]}, ${l.start[2] + l.kz}, ${l.winkel}, ${l.neigung}, ${l.abstand}, ${[(l.blick[0] + l.kx) * 2, l.blick[1] * 2, (l.blick[2] + l.kz) * 2].map(Math.round).join(', ')}, ${l.dreh}, ${l.zellen.size}, ${l.masse}, ${l.nbZellen.size}, ${l.stab.length ? 'stab' + n : 0}, ${l.stab.length}, ${l.rette.length ? 'rette' + n : 0}, ${l.rette.length}},\n#endif\n`;
  }
  o += `\n#ifndef LV_OHNE_WEGE\n#define WEGE(nr, n) n\n#define WEG(nr) weg##nr\n#else\n#define WEGE(nr, n) 0\n#define WEG(nr) 0\n#endif\nconst LvLevel LV[LV_ANZAHL] = {\n${t}};\n#endif\n`;
  const d = path.join(ziel, `level_${p.toLowerCase()}.c`); if (!fs.existsSync(d) || fs.readFileSync(d, 'utf8') !== o) fs.writeFileSync(d, o);
  console.log(`${path.basename(d)}: Bauteile ${rom} Byte, Wege ${M.reduce((s, l) => s + l.wegbytes, 0)} Byte`);
}
process.exit(fehler ? 1 : 0);
