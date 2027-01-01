// Baut einen Kernordner nativ, geprueft (UBSan), als wasm und fuer MIPS I. Wird von pruefe.mjs und werkzeuge/ benutzt.
import fs from 'node:fs'; import path from 'node:path'; import { execFile, execFileSync } from 'node:child_process'; import { promisify } from 'node:util'; import { fileURLToPath } from 'node:url';
import { SZENEN, KLEINE } from './szenen.mjs'; import { lese } from '../../werkzeuge/haus.mjs';
const lauf = promisify(execFile);
export const HIER = path.dirname(fileURLToPath(import.meta.url)), WURZEL = path.join(HIER, '..', '..');
const LLVM = process.env.LLVM ?? '/opt/homebrew/opt/llvm/bin', CLANG = path.join(LLVM, 'clang');
export const PROFILE = { GB: 0, SNES: 1, PS1: 2, N64: 3 };
export const RASTER = { GB: [8, 8, 8], SNES: [10, 8, 10], PS1: [16, 12, 12], N64: [24, 16, 24] };
const MIPS = ['--target=mipsel-none-elf', '-march=mips1', '-msoft-float', '-mno-abicalls', '-fno-pic', '-G0', '-ffreestanding', '-mno-check-zero-division', '-nostdlib', '-fno-vectorize', '-fno-slp-vectorize'];

export async function sh(cmd, args, opt = {}) { try { const r = await lauf(cmd, args, { maxBuffer: 1 << 30, ...opt }); return { ok: true, aus: r.stdout, err: r.stderr }; } catch (e) { return { ok: false, aus: e.stdout ?? '', err: (e.stderr || e.message) + (e.signal ? ` (${e.signal})` : '') }; } }
export const szenenFuer = p => p === 'PS1' ? SZENEN : SZENEN.filter(s => KLEINE.includes(s.id));
export function name(ordner) { return path.relative(WURZEL, path.resolve(ordner)).replaceAll(path.sep, '_').replaceAll('..', '') || 'kern'; }
export function quellen(ordner) { return fs.readdirSync(ordner).filter(f => f.endsWith('.c')).sort().map(f => path.resolve(ordner, f)); }

/* Haeuser des Spiels und die Pruefhaeuser aus kern/test/haeuser */
const PRUEFHAUS = path.join(HIER, 'haeuser'), pruefhaeuser = () => fs.readdirSync(PRUEFHAUS).filter(f => f.endsWith('.txt')).sort().map(f => lese(path.join(PRUEFHAUS, f)));
export function hausdaten() { return { ...JSON.parse(fs.readFileSync(path.join(WURZEL, 'haeuser/erzeugt/haeuser.json'), 'utf8')), ...Object.fromEntries(pruefhaeuser().map(h => [h.id, h])) }; }

function szenenC(p, liste, bauten) {
  const hs = { ...hausdaten(), ...bauten }, neu = [...pruefhaeuser(), ...Object.values(bauten)], namen = Object.keys(hs); let c = '/* erzeugt aus szenen.mjs */\n#include "szenen.h"\n#include "haeuser.h"\n';
  const L = liste ?? szenenFuer(p), [nx, ny, nz] = RASTER[p];
  for (const h of neu) c += `static const u8 D_${h.id}[] = {${h.stoff.join(',')}};\nstatic const StHaus P_${h.id} = {${h.nx}, ${h.ny}, ${h.nz}, 0, 0, D_${h.id}};\n`;
  c += `const StHaus *const SZ_HAUS[] = {${namen.map(n => neu.some(h => h.id === n) ? '&P_' + n : `&HAUS[HAUS_${n.toUpperCase()}]`).join(', ')}};\n`;
  L.forEach((s, i) => { const h = hs[s.haus]; if (h.nx > nx || h.ny > ny || h.nz > nz) throw new Error(`${s.id} passt nicht in ${p}`);
    if (s.a.length) c += `static const Aktion A${i}[] = {${s.a.map(([t, a, k, w, z]) => `{${t}, A_${a}, {${k}}, ${w}, ${z}}`).join(', ')}};\n`; });
  return c + `const u16 SZENEN = ${L.length};\nconst Szene SZENE[] = {\n${L.map((s, i) => `  {${namen.indexOf(s.haus)}, ${s.ticks}, ST_BUDGET, ${s.a.length}, ${s.a.length ? 'A' + i : '0'}}`).join(',\n')}\n};\n`;
}
/* vorn: Suchordner fuer Kopfdateien vor allen anderen. arten: Teilmenge von nativ, ubsan, wasm, mips; szenen, bauten, zusatz: eigene Liste statt szenen.mjs, eigener Bauordner */
export async function baue(ordner, { profil = 'PS1', arten = ['nativ'], extra = [], szenen = null, bauten = {}, zusatz = '', vorn = [] } = {}) {
  const nam = name(ordner) + zusatz + (extra.some(e => e.startsWith('-D')) ? '_' + extra.filter(e => e.startsWith('-D')).join('').replace(/\W/g, '') : ''), z = path.join(HIER, 'bau', nam, profil); fs.mkdirSync(z, { recursive: true });
  const q = quellen(ordner); if (!q.length) throw new Error(`keine .c-Dateien in ${ordner}`);
  const szc = path.join(z, 'szenen_daten.c'); fs.writeFileSync(szc, szenenC(profil, szenen, bauten));
  const inc = [...vorn.map(i => '-I' + i), '-I' + path.resolve(ordner), '-I' + path.join(WURZEL, 'kern/include'), '-I' + path.join(WURZEL, 'kern/src'), '-I' + path.join(WURZEL, 'haeuser/erzeugt'), '-I' + HIER, '-I' + path.resolve(ordner)];
  const gem = ['-std=c99', '-O2', '-ffp-contract=off', `-DST_PROFIL=${PROFILE[profil]}`, ...extra, ...inc], treiber = [path.join(HIER, 'szenen.c'), szc, path.join(WURZEL, 'haeuser/erzeugt/haeuser.c')], pr = path.join(HIER, 'pruefling.c');
  const e = { ordner: z, name: nam };
  await Promise.all(arten.map(async a => {
    const t = path.join(z, a + (a === 'wasm' ? '.wasm' : a === 'mips' ? '.elf' : ''));
    let r;
    if (a === 'nativ') { r = await sh(CLANG, [...gem, '-DST_ZAEHLEN', '-DSZ_MELDEN', '-Wno-format', ...q, ...treiber, pr, '-o', t]); e.warnungen = (await sh(CLANG, [...gem, '-Wall', '-Wextra', '-Wpedantic', '-fsyntax-only', ...q])).err; }
    if (a === 'ubsan') r = await sh(CLANG, [...gem, '-O1', '-g', '-fsanitize=undefined', '-fno-sanitize-recover=all', '-DST_ZAEHLEN', '-DSZ_MELDEN', '-Wno-format', ...q, ...treiber, pr, '-o', t]);
    if (a === 'wasm') r = await sh(CLANG, [...gem, '--target=wasm32', '-ffreestanding', '-nostdlib', '-DSZ_FREI', '-Wl,--no-entry,--export=sz_start,--export=sz_schritt,--export=sz_hash,--export=sz_anzahl,-z,stack-size=65536', ...q, ...treiber, '-o', t], { env: { ...process.env, PATH: '/opt/homebrew/bin:' + process.env.PATH } });
    if (a === 'mips') {
      // erst der Kern allein: fehlende Namen und Speicher sagen, was er wirklich braucht
      const o = path.join(z, 'kern.o'), os = []; r = { ok: true, err: '' };
      for (const [i, d] of q.entries()) { const oi = path.join(z, `k${i}.o`); r = await sh(CLANG, [...gem, ...MIPS, '-c', d, '-o', oi]); if (!r.ok) break; os.push(oi); }
      if (r.ok) r = await sh('/opt/homebrew/bin/ld.lld', ['-r', '-m', 'elf32ltsmip', ...os, '-o', o]);
      if (r.ok) {
        e.fehlend = (await sh(path.join(LLVM, 'llvm-nm'), ['-u', o])).aus.split('\n').map(s => s.trim().split(/\s+/).pop()).filter(s => s && s !== '_gp_disp');
        const g = (await sh(path.join(LLVM, 'llvm-size'), [o])).aus.split('\n')[1].trim().split(/\s+/).map(Number); e.groesse = { code: g[0], daten: g[1], bss: g[2] };
        const to = []; for (const [i, d] of treiber.entries()) { const oi = path.join(z, `t${i}.o`); r = await sh(CLANG, [...gem, ...MIPS, '-DSZ_FREI', '-c', d, '-o', oi]); if (!r.ok) break; to.push(oi); }
        if (r.ok && e.fehlend.every(s => /^mem(cpy|set)$/.test(s))) r = await sh('/opt/homebrew/bin/ld.lld', ['-m', 'elf32ltsmip', '-T', path.join(HIER, 'mips/karte.ld'), '-e', 'sz_start', o, ...to, '-o', t]);
        else if (r.ok) r = { ok: false, err: 'Kern braucht fremde Funktionen: ' + e.fehlend.join(' ') };
      }
    }
    e[a] = r.ok ? t : null; if (!r.ok) e[a + '_fehler'] = r.err;
  }));
  return e;
}
export function zaehlmodell() { const t = path.join(HIER, 'bau', 'r3000'), q = path.join(HIER, 'mips/r3000.c'); fs.mkdirSync(path.dirname(t), { recursive: true });
  if (!fs.existsSync(t) || fs.statSync(t).mtimeMs < fs.statSync(q).mtimeMs) { const tmp = t + '.' + process.pid; execFileSync(CLANG, ['-O2', '-w', q, '-o', tmp]); fs.renameSync(tmp, t); } return t; }
export async function haeuser() { const r = await sh(process.execPath, [path.join(WURZEL, 'werkzeuge/haus.mjs')]); if (!r.ok) throw new Error(r.err); }
/* Aufzeichnung lesen */
export function lies(text) { const z = text.trim().split('\n').map(s => JSON.parse(s)); return { kopf: z[0], ticks: z.slice(1, -1), ende: z.at(-1) }; }
export async function parallel(liste, n, f) { const o = Array(liste.length); let i = 0; await Promise.all(Array.from({ length: Math.min(n, liste.length) }, async () => { while (i < liste.length) { const k = i++; o[k] = await f(liste[k], k); } })); return o; }
