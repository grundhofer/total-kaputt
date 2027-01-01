#!/usr/bin/env node
// Prueft den Pruefstand selbst: zwei Attrappen muessen durchfallen, wo sie sollen, das Pruefmass muss alle Physikpruefungen bestehen.
import path from 'node:path'; import { fileURLToPath } from 'node:url'; import { sh } from './bau.mjs';
const HIER = path.dirname(fileURLToPath(import.meta.url));
const LEHRE = {
  'dummy, rechnet nichts': { args: ['dummy'], muss_fallen: ['bodenlast', 'last_waechst', 'pfeiler_faellt', 'pfeiler_rest', 'seite_links', 'seite_rechts', 'seite_vorn', 'kerbe_xp', 'kerbe_xm', 'kerbe_zp', 'kerbe_zm', 'spiegel', 'kragarm_ziegel', 'kragarm_glas', 'kragarm_last', 'saegen', 'sturz_faellt', 'sturz_rest', 'nachbar', 'frei', 'schweben', 'vorwarnung', 'stueckdaten', 'treffer', 'sprengung', 'klein_GB', 'klein_SNES', 'klein_N64', 'saeule_dauer', 'saeule_stoss', 'skelett_folge', 'grundlos', 'schief_nah', 'zwei_waende', 'ordnung', 'mitte'] },
  'dummy, laesst alles fallen': { args: ['dummy', '--extra=-DDUMMY_ALLES'], muss_fallen: ['bodenlast', 'last_waechst', 'stein_fehlt', 'innenwand', 'loch', 'pfeiler_rest', 'seite_links', 'seite_rechts', 'seite_vorn', 'kerbe_xp', 'kerbe_xm', 'kerbe_zp', 'kerbe_zm', 'kragarm_ziegel', 'kragarm_haelt', 'kragarm_last', 'saegen', 'sturz_rest', 'nachbar', 'vorwarnung', 'stueckdaten', 'treffer', 'sprengung', 'saeule_dauer', 'saeule_stoss', 'grundlos', 'schief_nah', 'mitte', 'haelt'] },
  'referenz, Gleitkomma': { args: ['referenz'], muss_fallen: ['regeln', 'budget', 'mips', 'ram_GB', 'ram_SNES', 'ram_PS1', 'ram_N64', 'zustand', 'dauer'] },      // dauer: 600 Ticks sind ein Spielwert, das Pruefmass bricht bei halbe_wand laenger
};
let schlecht = 0;
for (const [name, l] of Object.entries(LEHRE)) {
  const r = await sh(process.execPath, [path.join(HIER, 'pruefe.mjs'), path.join(HIER, l.args[0]), ...l.args.slice(1), '--json']); let b; try { b = JSON.parse(r.aus); } catch { console.log(`FEHLER ${name}: ${r.err.slice(0, 400)}`); schlecht++; continue; }
  const faellt = b.pruefungen.filter(p => p.ok !== true).map(p => p.id), zuviel = faellt.filter(i => !l.muss_fallen.includes(i)), zuwenig = l.muss_fallen.filter(i => !faellt.includes(i)); const ok = !zuviel.length && !zuwenig.length; if (!ok) schlecht++;
  console.log(`${ok ? 'ok    ' : 'FEHLER'} ${name}: ${faellt.length} von ${b.pruefungen.length} fallen durch, wie erwartet${ok ? '' : ' NICHT'}`); for (const i of zuviel) console.log(`         unerwartet durchgefallen: ${i} (${b.pruefungen.find(p => p.id === i).info})`); if (zuwenig.length) console.log('         haette durchfallen muessen: ' + zuwenig.join(' '));
}
{ const r = await sh(process.execPath, [path.join(HIER, 'pruefe.mjs'), path.join(HIER, 'rechenprobe'), '--json']); let ok = false, t = r.err.slice(0, 200); try { const b = JSON.parse(r.aus), g = i => b.pruefungen.find(p => p.id === i)?.ok === true; ok = ['ubsan', 'wasm', 'mips_gleich', 'mips_tick'].every(g) && b.formel_zu_mips > 0.8 && b.formel_zu_mips < 1.25; t = `Pruefsummen ueberall gleich: ${g('mips_gleich') && g('wasm')}, Kostenformel / Zaehlmodell ${b.formel_zu_mips.toFixed(2)}`; } catch { /* t bleibt */ } if (!ok) schlecht++; console.log(`${ok ? 'ok    ' : 'FEHLER'} rechenprobe: ${t}`); }
process.exit(schlecht ? 1 : 0);
