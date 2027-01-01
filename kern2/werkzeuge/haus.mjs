#!/usr/bin/env node
// Uebersetzt haeuser/*.txt nach haeuser/erzeugt/haeuser.{c,h} und haeuser.json.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
const WURZEL = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const STOFF = { '.': 0, Z: 1, H: 2, B: 3, G: 4 }, GEWICHT = [0, 16, 4, 20, 2];
export function lese(datei) {
  const h = { id: path.basename(datei, '.txt') }; let lage = -1; const lagen = [];
  fs.readFileSync(datei, 'utf8').split('\n').forEach((roh, n) => {
    const z = roh.trim(); if (!z || z[0] === '#') return;
    const fehler = t => { throw new Error(`${datei}:${n + 1}: ${t}`); };
    let m;
    if ((m = z.match(/^(name|text): (.*)$/))) h[m[1]] = m[2];
    else if ((m = z.match(/^raster: (\d+) (\d+) (\d+)$/))) [h.nx, h.ny, h.nz] = m.slice(1).map(Number);
    else if ((m = z.match(/^lage (\d+)$/))) { lage = +m[1]; if (lagen[lage]) fehler('Lage doppelt'); if (lage >= h.ny) fehler('Lage zu hoch'); lagen[lage] = []; }
    else {
      if (lage < 0) fehler('Zeile ausserhalb einer Lage');
      if (z.length !== h.nx) fehler(`Zeile hat ${z.length} statt ${h.nx} Zeichen`);
      lagen[lage].push([...z].map(c => STOFF[c] ?? fehler(`unbekanntes Zeichen ${c}`)));
    }
  });
  h.stoff = [];
  for (let y = 0; y < h.ny; y++) {
    const l = lagen[y] ?? Array.from({ length: h.nz }, () => Array(h.nx).fill(0));
    if (l.length !== h.nz) throw new Error(`${datei}: Lage ${y} hat ${l.length} statt ${h.nz} Zeilen`);
    h.stoff.push(...l.flat());
  }
  // zusammenhaengende Bauwerke (Flaechenkontakt), in der Reihenfolge des kleinsten Index
  const N = h.stoff.length, L = h.nx * h.nz; h.bauwerk = Array(N).fill(-1); let k = 0;
  for (let s = 0; s < N; s++) if (h.stoff[s] && h.bauwerk[s] < 0) {
    const st = [s]; h.bauwerk[s] = k; let boden = false;
    while (st.length) { const i = st.pop(), x = i % h.nx, z = Math.floor(i / h.nx) % h.nz, y = Math.floor(i / L); if (!y) boden = true;
      for (const [d, ok] of [[-1, x > 0], [1, x < h.nx - 1], [-h.nx, z > 0], [h.nx, z < h.nz - 1], [-L, y > 0], [L, y < h.ny - 1]])
        if (ok && h.stoff[i + d] && h.bauwerk[i + d] < 0) { h.bauwerk[i + d] = k; st.push(i + d); } }
    if (!boden) throw new Error(`${datei}: Bauwerk ${k} beruehrt den Boden nicht`);
    k++;
  }
  h.bauwerke = k; h.bloecke = h.stoff.filter(Boolean).length; h.masse = h.stoff.reduce((a, s) => a + GEWICHT[s], 0);
  return h;
}
export function alle() { const o = path.join(WURZEL, 'haeuser'); return fs.readdirSync(o).filter(f => f.endsWith('.txt')).sort().map(f => lese(path.join(o, f))); }
if (process.argv[1] === fileURLToPath(import.meta.url)) {
  /* nur bei Aenderung und in einem Zug schreiben: mehrere Pruefstaende laufen gleichzeitig */
  const schreibe = (f, t) => { if (fs.existsSync(f) && fs.readFileSync(f, 'utf8') === t) return; fs.writeFileSync(f + '.' + process.pid, t); fs.renameSync(f + '.' + process.pid, f); };
  const hs = alle(), aus = path.join(WURZEL, 'haeuser', 'erzeugt'); fs.mkdirSync(aus, { recursive: true });
  const kopf = '/* Erzeugt von werkzeuge/haus.mjs aus haeuser/*.txt. Nicht von Hand aendern. */\n';
  schreibe(path.join(aus, 'haeuser.h'), kopf + '#ifndef HAEUSER_H\n#define HAEUSER_H\n#include "statik.h"\n' +
    hs.map((h, i) => `#define HAUS_${h.id.toUpperCase()} ${i}`).join('\n') + `\n#define HAEUSER ${hs.length}\nextern const StHaus HAUS[HAEUSER];\n#endif\n`);
  let c = kopf + '#include "haeuser.h"\n';
  for (const h of hs) { c += `/* ${h.name}: ${h.bloecke} Bloecke */\nstatic const u8 D_${h.id}[${h.stoff.length}] = {\n`; for (let i = 0; i < h.stoff.length; i += h.nx) c += h.stoff.slice(i, i + h.nx).join(',') + ',\n'; c += '};\n'; }
  c += 'const StHaus HAUS[HAEUSER] = {\n' + hs.map(h => `  {${h.nx}, ${h.ny}, ${h.nz}, 0, 0, D_${h.id}}`).join(',\n') + '\n};\n';
  schreibe(path.join(aus, 'haeuser.c'), c);
  schreibe(path.join(aus, 'haeuser.json'), JSON.stringify(Object.fromEntries(hs.map(h => [h.id, h]))));
  for (const h of hs) console.log(h.id.padEnd(12), `${h.nx}x${h.ny}x${h.nz}`, String(h.bloecke).padStart(4), 'Bloecke,', (h.masse / 16).toFixed(1).padStart(6), 'Blockgewichte,', h.bauwerke, 'Bauwerk(e)');
}
