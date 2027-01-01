#!/usr/bin/env python3
"""Nimmt einen Einsturz stumm und ohne Fenster als mp4 auf, nur mit Tasten gespielt, Bild und Ton aus demselben Lauf.   mp4.py LEVEL WEG ZIEL.mp4 [--vor S] [--lang S]
Beginnt --vor Sekunden vor dem Zuenden (oder letzten Handgriff). 320 x 240 Punkte, 4-fach mit harten Kanten. Braucht ffmpeg."""
import argparse, subprocess, sys, wave
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; HZ = 59.82
p = argparse.ArgumentParser(); p.add_argument("level", type=int); p.add_argument("weg"); p.add_argument("ziel", type=Path); p.add_argument("--vor", type=float, default=4); p.add_argument("--lang", type=float, default=36); p.add_argument("--elf", type=Path, default=SP / "build/bruchlast.elf"); a = p.parse_args()
l = Level(a.level); l.hin(); l.spiele(a.weg); ab = int(l.vb - a.vor * HZ) // 2 * 2; bis = ab + int(a.lang * HZ) // 2 * 2; l.warte((bis - l.vb) // 2 + 4); l.bild(); l.bilder += range(ab, bis, 2)
j = SP / "build/test" / f"mp4_{a.level}{a.weg}.json"; j.parent.mkdir(parents=True, exist_ok=True); l.fertig(j); o = j.with_suffix("")
subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(a.elf), str(j), "--aus", str(o), "--ton", "--frist", "1500"], check=True, stdout=subprocess.DEVNULL)
b = [o / f"bild_{v:05d}.png" for v in range(ab, bis, 2)]; fehlt = [x.name for x in b if not x.exists()]; assert not fehlt, fehlt[:5]
w = wave.open(str(o / "ton.wav")); ton = w.getnframes() / w.getframerate() - (l.vb + 4 - ab) / HZ      # der Ton zaehlt vom Ende her, wie in lauf.py
(o / "liste.txt").write_text("ffconcat version 1.0\n" + "".join(f"file {x.name}\nduration {2 / HZ:.6f}\n" for x in b)); a.ziel.parent.mkdir(parents=True, exist_ok=True)
subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-i", str(o / "liste.txt"), "-ss", f"{max(0, ton):.4f}", "-i", str(o / "ton.wav"), "-t", f"{(bis - ab) / HZ:.3f}", "-vf", "scale=1280:960:flags=neighbor,format=yuv420p", "-r", f"{HZ / 2:.4f}", "-c:v", "libx264", "-crf", "20", "-preset", "slow", "-c:a", "aac", "-b:a", "160k", "-movflags", "+faststart", str(a.ziel)], check=True)
for x in b: x.unlink()
(o / "ton.wav").unlink(); print(a.ziel, f"{(bis - ab) / HZ:.1f} s")
