#!/usr/bin/env node
// Bilderbogen auch fuer Szenen mit Pruefhaeusern: node kern/test/bilder.mjs <kernordner> <zielordner> szene ... [--bilder=12] [--extra=-DX] ...
// werkzeuge/bild.mjs kennt nur haeuser/. Deshalb entsteht im Temp-Ordner eine Kopie des Pruefstands, in der die Pruefhaeuser danebenliegen.
import fs from 'node:fs'; import path from 'node:path'; import os from 'node:os'; import { spawnSync } from 'node:child_process'; import { HIER, WURZEL, name } from './bau.mjs';
const [kern, ziel, ...rest] = process.argv.slice(2); if (!ziel) { console.error('Aufruf: node kern/test/bilder.mjs <kernordner> <zielordner> szene ...'); process.exit(2); }
const st = path.join(fs.realpathSync(os.tmpdir()), 'bruchlast_bild' + process.pid), kopie = (von, nach, f) => fs.cpSync(von, path.join(st, nach), { recursive: true, filter: f });
kopie(path.join(WURZEL, 'kern/include'), 'kern/include'); kopie(HIER, 'kern/test', p => p !== path.join(HIER, 'bau')); kopie(path.join(WURZEL, 'werkzeuge'), 'werkzeuge'); kopie(path.join(WURZEL, 'haeuser'), 'haeuser'); kopie(path.join(HIER, 'haeuser'), 'haeuser'); kopie(path.resolve(kern), name(kern));
const r = spawnSync(process.execPath, [path.join(st, 'werkzeuge/bild.mjs'), path.join(st, name(kern)), ...rest, '--ziel=' + path.resolve(ziel)], { stdio: 'inherit' });
fs.rmSync(st, { recursive: true, force: true }); process.exit(r.status ?? 1);
