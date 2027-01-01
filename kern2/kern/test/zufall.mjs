#!/usr/bin/env node
// Zufallsprobe: zufaellige Bauten und Eingriffe, nativ mit ASan und UBSan und noch einmal als wasm.
//   node kern/test/zufall.mjs <kernordner> [--profil=PS1] [--von=0] [--anzahl=2000]     Regeln und gleiche Pruefsumme
//   node kern/test/zufall.mjs <kernordner> --takte [--gcc] [--anzahl=400]                Takte im Zaehlmodell R3000 (PS1, N64)
// Ende 0 = keine Regel verletzt. Mit --takte zaehlt die Grenze +10 % fuer st_tick und 560.000 fuer alles je Tick.
import fs from 'node:fs'; import path from 'node:path'; import os from 'node:os'; import { execFile } from 'node:child_process'; import { Worker, isMainThread, parentPort, workerData } from 'node:worker_threads'; import { fileURLToPath } from 'node:url';
import { haeuser, name, parallel, PROFILE, quellen, sh, WURZEL, zaehlmodell } from './bau.mjs';
const HIER = path.dirname(fileURLToPath(import.meta.url));
if (!isMainThread) { const m = await WebAssembly.compile(fs.readFileSync(workerData)); parentPort.on('message', async l => { const o = []; for (const n of l) { try { const w = (await WebAssembly.instantiate(m, {})).exports; w.sz_start(n); while (w.sz_schritt()) {} o.push([n, (w.sz_hash() >>> 0).toString(16).padStart(8, '0')]); } catch (e) { o.push([n, e.message]); } } parentPort.postMessage(o); }); }
else {
  const arg = process.argv.slice(2), ordner = arg.find(a => !a.startsWith('--')), wahl = (k, s) => arg.find(a => a.startsWith(`--${k}=`))?.split('=')[1] ?? s, takte = arg.includes('--takte'), gcc = arg.includes('--gcc'), P = wahl('profil', 'PS1'), von = +wahl('von', takte ? 1000 : 0), anz = +wahl('anzahl', takte ? 400 : 2000);
  if (!ordner || !(P in PROFILE)) { console.error('Aufruf: node kern/test/zufall.mjs <kernordner> [--profil=GB|SNES|PS1|N64] [--von=n] [--anzahl=n] [--takte [--gcc]]'); process.exit(2); }
  /* Startzahlen, an denen die drei Entwuerfe Fehler zeigten */
  const FEST = { PS1: [0, 53, 79, 131, 148, 228, 267, 422, 503, 853, 1062, 1103, 1166, 1206, 1246, 1285, 1296, 1343, 8278], N64: [0, 6, 94, 251, 317, 374, 446, 710, 790], SNES: [8, 158, 1229, 1332], GB: [144, 436, 605, 717, 2646] };
  const nrn = [...new Set([...(FEST[P] ?? []), ...Array.from({ length: anz }, (_, i) => von + i)])], ziel = path.join(HIER, 'bau', name(ordner) + '_zufall', P); fs.mkdirSync(ziel, { recursive: true }); await haeuser();
  const LLVM = process.env.LLVM ?? '/opt/homebrew/opt/llvm/bin', CLANG = path.join(LLVM, 'clang'), extra = arg.filter(a => a.startsWith('--extra=')).map(a => a.slice(8)), inc = ['-I' + path.join(WURZEL, 'kern/include'), '-I' + path.join(WURZEL, 'haeuser/erzeugt'), '-I' + path.resolve(ordner)], q = [...quellen(ordner), path.join(HIER, 'zufall.c'), path.join(WURZEL, 'haeuser/erzeugt/haeuser.c')], gem = ['-std=c99', '-w', `-DST_PROFIL=${PROFILE[P]}`, ...extra, ...inc];
  const muss = r => { if (!r.ok) { console.error(r.err.slice(0, 2000)); process.exit(1); } return r; }, N = +(process.env.KERNE ?? 4);
  const ART = ['Pruefhaus', 'Haus', 'Haus', 'Platten', 'Tuerme', 'Rauschen', 'Klotz', 'Unsinn']; let schlecht = 0;
  if (takte) {
    const M = gcc ? ['-march=r3000', '-mfp32', '-msoft-float', '-mno-abicalls', '-fno-pic', '-G0', '-ffreestanding', '-mno-check-zero-division', '-nostdlib', '-fno-tree-loop-distribute-patterns'] : ['--target=mipsel-none-elf', '-march=mips1', '-msoft-float', '-mno-abicalls', '-fno-pic', '-G0', '-ffreestanding', '-mno-check-zero-division', '-nostdlib', '-fno-vectorize', '-fno-slp-vectorize'], G = path.join(WURZEL, '../ketten/ps1/gcc/bin/mipsel-none-elf-'), os_ = [];
    for (const [i, d] of q.entries()) { const o = path.join(ziel, `m${i}.o`); muss(await sh(gcc ? G + 'gcc' : CLANG, [...gem, wahl('opt', '-O2'), '-DSZ_FREI', ...M, '-c', d, '-o', o])); os_.push(o); }
    const elf = path.join(ziel, 'takte.elf'); muss(await sh(gcc ? G + 'ld' : '/opt/homebrew/bin/ld.lld', [...(gcc ? [] : ['-m', 'elf32ltsmip']), '-T', path.join(HIER, 'mips/karte.ld'), '-e', 'sz_start', ...os_, '-o', elf]));
    const z = zaehlmodell(), T = { PS1: 428800, N64: 1024000 }[P] ?? 0, l = await parallel(nrn, N, async n => { const r = await sh(z, [elf, String(n)], { timeout: 900000 }); try { return { nr: n, ...JSON.parse(r.aus) }; } catch { return { nr: n, fehler: r.err.slice(0, 200) }; } }), g = l.filter(m => m.f), k = (n, m) => m.f[n]?.max ?? 0;
    console.log(`${g.length} Laeufe im Zaehlmodell R3000, Profil ${P}, ${gcc ? 'GCC' : 'clang'}; ${l.length - g.length} Fehler`); if (l.length > g.length) { schlecht++; console.log(l.filter(m => m.fehler).slice(0, 4).map(m => `  ${m.nr}: ${m.fehler}`).join('\n')); }
    for (const [n, f, gr] of [['st_tick', m => k('st_tick', m), T * 1.1], ['alles je Tick', m => m.alles_max, P === 'PS1' ? 560000 : T * 1.3]]) { const s = g.slice().sort((a, b) => f(b) - f(a)), v = g.filter(m => f(m) > gr), h = v.filter(m => [0, 1, 2, 7].includes(m.nr & 7)); if (T && v.length) schlecht++;
      console.log(`${n.padEnd(14)} Mitte ${f(s[s.length >> 1])}, 99 % ${f(s[Math.floor(s.length / 100)])}, hoechstens ${f(s[0])} (Startzahl ${s[0].nr}, ${ART[s[0].nr & 7]})${T ? `; ueber ${Math.round(gr)}: ${v.length}, davon Haeuser ${h.length}  ${v.slice(0, 10).map(m => m.nr).join(' ')}` : ''}`); }
    const mi = g.map(m => m.f.st_tick.mittel ?? 0); console.log(`st_tick im Mittel ueber alle Laeufe ${Math.round(mi.reduce((a, b) => a + b, 0) / mi.length)}, Stapel hoechstens ${Math.max(...g.map(m => m.stapel ?? 0))} Byte`);
    for (const n of ['st_stueck', 'st_stueck_block', 'st_aenderung', 'st_sprengung', 'st_treffer', 'st_entfernen', 'st_laden']) { const m = g.reduce((a, b) => k(n, b) > k(n, a) ? b : a); console.log(`  ${n.padEnd(16)} hoechstens ${k(n, m)} (Startzahl ${m.nr})`); }
    process.exit(schlecht ? 1 : 0);
  }
  const exe = path.join(ziel, 'geprueft'), wasm = path.join(ziel, 'zufall.wasm');
  await Promise.all([sh(CLANG, [...gem, '-O1', '-g', '-DST_ZAEHLEN', '-fsanitize=undefined,address,integer-divide-by-zero', '-fno-sanitize-recover=all', ...q, '-o', exe]).then(muss),
    sh(CLANG, [...gem, '-O2', '--target=wasm32', '-ffreestanding', '-nostdlib', '-DSZ_FREI', '-Wl,--no-entry,--export=sz_start,--export=sz_schritt,--export=sz_hash,-z,stack-size=65536', ...q, '-o', wasm], { env: { ...process.env, PATH: '/opt/homebrew/bin:' + process.env.PATH } }).then(muss)]);
  const B = 40, teile = Array.from({ length: Math.ceil(nrn.length / B) }, (_, i) => nrn.slice(i * B, i * B + B)), z = [];
  /* nativ: laufende Startzahlen in einem Aufruf; nach einem Absturz geht es mit der naechsten weiter */
  await parallel(teile, N, async t => { for (let i = 0; i < t.length;) { let j = i + 1; while (j < t.length && t[j] === t[j - 1] + 1) j++;
    const r = await new Promise(f => execFile(exe, [String(t[i]), String(j - i)], { maxBuffer: 1 << 28 }, (e, aus, err) => f({ aus, err, code: e ? e.code ?? 1 : 0 }))), l = r.aus.split('\n').filter(s => s.endsWith('}')).map(s => JSON.parse(s)); z.push(...l); i += l.length;
    if (r.code && r.code !== 7 && i < j) { z.push({ nr: t[i], absturz: r.err.split('\n').filter(s => /error|ERROR/.test(s)).slice(0, 2).join(' | ') || 'Code ' + r.code }); i++; } } });
  const wh = new Map(), schlange = teile.slice(); await Promise.all(Array.from({ length: Math.min(N, teile.length) }, () => new Promise((f, x) => { const w = new Worker(fileURLToPath(import.meta.url), { workerData: wasm }), los = () => { const t = schlange.shift(); if (t) w.postMessage(t); else { w.terminate(); f(); } }; w.on('message', o => { for (const [n, h] of o) wh.set(n, h); los(); }); w.on('error', x); los(); })));
  fs.writeFileSync(path.join(ziel, 'zufall.jsonl'), z.map(q => JSON.stringify(q)).join('\n') + '\n'); z.sort((a, b) => a.nr - b.nr); const g = z.filter(q => q.hash);
  console.log(`${z.length} Laeufe, Profil ${P}, nativ mit ASan und UBSan, dazu ${wh.size} als wasm`); if (z.length !== nrn.length) { schlecht++; console.log(`FEHLER ${nrn.length - z.length} Laeufe fehlen`); }
  const A = (hart, text, f) => { const l = z.filter(f); if (hart && l.length) schlecht++; console.log(`${!l.length ? 'ok    ' : hart ? 'FEHLER' : 'Hinweis'} ${text}: ${l.length}${l.length ? ` (${ART.map((a, i) => [a, l.filter(q => (q.nr & 7) === i).length]).filter(q => q[1]).map(q => q.join(' ')).join(', ')}) z. B. ${l.slice(0, 6).map(q => q.nr).join(' ')}` : ''}`); if (l[0]?.absturz) console.log('       ' + l[0].absturz); };
  A(1, 'Absturz oder undefiniertes Verhalten', q => q.absturz); A(1, 'Endlosschleife', q => q.haengt); A(1, 'zweiter Lauf anders', q => q.gleich === 0); A(1, 'wasm mit anderer Pruefsumme', q => q.hash && wh.get(q.nr) !== q.hash);
  A(1, 'Laden kommt nicht zur Ruhe', q => q.hash && !q.ladruht); A(1, 'keine Ruhe bis Tick 6000', q => q.hash && !q.ruht);
  A(1, 'Bloecke verschwinden, entstehen oder aendern den Stoff', q => q.f_block || q.f_zahl); A(1, 'Aenderungsliste unvollstaendig', q => q.f_neu); A(1, 'Masse oder Schwerpunkt falsch', q => q.f_masse || q.f_ort); A(1, 'Bruchstueck haengt nicht zusammen', q => q.f_zshg); A(1, 'ungueltiges Ereignis', q => q.f_ereignis);
  A(P === 'PS1' || P === 'N64', 'schwebt laenger als 20 Ticks', q => q.sv > 20 || q.sf > 20); A(0, 'ruht, obwohl ein Block ueber 135 von 128 zeigt', q => q.ruht && q.mxl > 135); A(0, 'mehr als 12 Stuecke in einem Tick', q => q.stk_tick > 12);
  A(0, 'Bodenlast in Ruhe mehr als 5 % neben dem Gewicht (ohne Auflast)', q => q.ruht && !q.al && Math.abs(q.boden - q.gew) > 0.05 * q.gew + 2);
  console.log(`schwebt hoechstens ${Math.max(...g.map(q => q.sv))} Ticks beruehrungslos, ${Math.max(...g.map(q => q.sf))} ohne Fugen`); process.exit(schlecht ? 1 : 0);
}
