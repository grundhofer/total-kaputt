#!/usr/bin/env python3
"""Sucht verzerrte Flaechen und verschwindenden Schutt waehrend eines Einsturzes.   verzerrt.py 8A 8B:32 7A ... [--dauer BILDER] [--schritt N] [--elf E]
8B:32 = Level 8, Weg B, zufaellige Pausen mit Saat 32. Jede Flaeche ist ein Quadrat von 1 Block; eine Kante ueber 2,2 Bloecke heisst, dass eine Ecke auf den Platz eines anderen
Stuecks zeigt (Fund des Pruefers, 31.12.2026). Dazu n_eckennot (Vorrat leer) und n_schutt_weg (liegendes Stueck ohne Versinken ersetzt). Rueckgabe 0 = nichts gefunden."""
import argparse, json, random, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; ABL = SP / "build/test"
p = argparse.ArgumentParser(); p.add_argument("laeufe", nargs="+"); p.add_argument("--dauer", type=int, default=780); p.add_argument("--schritt", type=int, default=20); p.add_argument("--elf", type=Path, default=SP / "build/bruchlast.elf"); a = p.parse_args(); ABL.mkdir(parents=True, exist_ok=True)
NM = {z.split()[2]: int(z.split()[0], 16) for z in subprocess.run([SP.parents[2] / "ketten/ps1/gcc/bin/mipsel-none-elf-nm", a.elf], capture_output=True, text=True).stdout.splitlines() if len(z.split()) == 3}
def lauf(was):
    w, _, saat = was.partition(":"); nr, weg = int(w[0]), w[1]; l = Level(nr); l.hin(); l.spiele(weg, zufall=random.Random(int(saat)) if saat else None); t0 = l.vb; l.warte(a.dauer); name = f"vz{nr}{weg}{saat}_{a.elf.stem}"; j = ABL / f"{name}.json"; l.fertig(j); d = json.loads(j.read_text())
    d.update(lesen=list(range(t0, l.vb, 2 * a.schritt)), bilder=[], pruefen=[], variablen={k: "u32" for k in ("bild_nr", "gefallen", "n_koerper", "n_frei", "n_eckennot", "n_schutt_weg", "n_truemmer", "max_cpu", "max_gpu", "verpasst", "zustand", "erg_sterne", "nachbar_weg", "max_frei") if k in NM} | {"fl": "u32[24000]", "ecke_k": "s16[19200]", "koerper": "u32[544]"}); j.write_text(json.dumps(d)); o = ABL / name
    subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(a.elf), str(j), "--aus", str(o), "--frist", "1500"], capture_output=True); W = json.loads((o / "ergebnis.json").read_text())["werte"]; aus = []; voll = 0
    for v in map(str, d["lesen"]):
        if v not in W: continue
        x = W[v]; k, f, e = x["koerper"], x["fl"], x["ecke_k"]; schlecht = 0
        for i in range(1, 17):
            q = k[i * 32:i * 32 + 32]
            if not q[30] & 255: continue
            b = (q[6] - NM["ecke_k"]) // 8; voll = max(voll, b + (q[8] >> 16)); n = 0
            for r in range(6):
                z = q[r]
                while z and n < 4000:
                    y = (z - NM["fl"]) // 4; ec = [(f[y] & 0xffff) >> 2, f[y] >> 18, (f[y + 1] & 0xffff) >> 2, f[y + 1] >> 18]; pt = [e[(b + m) * 4:(b + m) * 4 + 3] for m in ec]; n += 1; z = f[y + 3]
                    schlecht += any(len(pt[g]) < 3 or len(pt[h]) < 3 or max(abs(pt[g][c] - pt[h][c]) for c in range(3)) > 141 for g in range(4) for h in range(g))
        if schlecht: aus.append(((int(v) - t0) // 2, schlecht))
    x = list(W.values())[-1]; shutil.rmtree(o); j.unlink(); gut = len(W) > 5 and not aus and not x.get("n_eckennot", 0)
    return gut, f"{was}: {'gut   ' if gut else 'FEHLER'} {len(W)} Stichproben, verzerrt in {len(aus)} {aus[:3]}, Ecken bis {voll}/4800, Not {x.get('n_eckennot')}, Schutt weg {x.get('n_schutt_weg')}, Truemmer {x['n_truemmer']}, gefallen {x['gefallen']}, Sterne {x['erg_sterne']}, Nachbar -{x['nachbar_weg']}, CPU {x['max_cpu'] / 11289.6:.0f}, GPU {x['max_gpu'] / 11289.6:.0f}, verpasst {x['verpasst']}, Liste {x['max_frei']}"
with ThreadPoolExecutor(4) as pool:
    s = 0
    for g, z in pool.map(lauf, a.laeufe): print(z, flush=True); s |= not g
sys.exit(s)
