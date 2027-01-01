#!/usr/bin/env python3
"""Film aus mehreren Szenen, nur mit Tasten gespielt, Bild und Ton je aus demselben Lauf.   trailer.py ZIEL.mp4 ABLAUF.json:AB:BIS ... (AB und BIS in VBlanks, mehrere Stuecke aus einem Ablauf gehen)
ABLAUF.json schreiben die Tests nach build/test (siege.py, schaden.py, zuzweit.py, innen.py).   --probe ORDNER: nur je Sekunde ein Bild, zum Aussuchen. Braucht ffmpeg."""
import json, subprocess, sys, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; SP = H.parent; HZ = 59.82; T = SP / "build/test"; probe = sys.argv[1] == "--probe"; ziel = Path(sys.argv[2 if probe else 1]).resolve(); S = {}
for i, a in enumerate(sys.argv[3 if probe else 2:]): n, ab, bis = a.split(":"); S.setdefault(n, []).append((i, int(ab) // 2 * 2, int(bis) // 2 * 2))
def szene(x):
    n, st = x; d = json.loads(Path(n).read_text()); schritt = 60 if probe else 2; ende = max(b for _, _, b in st) + 4; b = sorted({v for _, ab, bis in st for v in range(ab, bis, schritt)}); name = "tr_" + Path(n).stem
    d |= dict(variablen={"haengt": "u32"}, funktionen=[], dauer=ende, bilder=b, lesen=[ende], pruefen=[], eingaben=[e for e in d["eingaben"] if e[0] < ende - 8]); j = T / f"{name}.json"; j.write_text(json.dumps(d)); o = T / name; subprocess.run(["rm", "-rf", str(o)])
    subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(j), "--aus", str(o), "--frist", "1500"] + ([] if probe else ["--ton"]), stdout=subprocess.DEVNULL); fehlt = [v for v in b if not (o / f"bild_{v:05d}.png").exists()]; assert not fehlt, (n, fehlt[:5])
    if probe: subprocess.run([sys.executable, str(H / "blatt.py"), str(ziel / f"{name}.png"), "8"] + [str(o / f"bild_{v:05d}.png") for v in b]); return []
    w = wave.open(str(o / "ton.wav")); ton = w.getnframes() / w.getframerate(); aus = []
    for i, ab, bis in st:
        (o / f"l{i}.txt").write_text("ffconcat version 1.0\n" + "".join(f"file bild_{v:05d}.png\nduration {2 / HZ:.6f}\n" for v in range(ab, bis, 2))); z = T / f"tr_{i}.mp4"; lang = (bis - ab) / HZ      # der Ton zaehlt vom Ende her, wie in lauf.py
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-i", str(o / f"l{i}.txt"), "-ss", f"{max(0, ton - (ende - ab) / HZ):.4f}", "-i", str(o / "ton.wav"), "-t", f"{lang:.3f}", "-vf", "scale=1280:960:flags=neighbor,format=yuv420p", "-af", f"afade=t=in:d=0.1,afade=t=out:st={lang - .3:.2f}:d=0.3", "-r", f"{HZ / 2:.4f}", "-c:v", "libx264", "-crf", "20", "-preset", "slow", "-c:a", "aac", "-b:a", "160k", "-ar", "44100", str(z)], check=True); aus.append((i, z))
    subprocess.run(["rm", "-rf", str(o)]); return aus
with ThreadPoolExecutor(2) as p: alle = sorted(z for t in p.map(szene, S.items()) for z in t)
if not probe:
    (T / "tr.txt").write_text("".join(f"file '{z}'\n" for _, z in alle)); ziel.parent.mkdir(parents=True, exist_ok=True); subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", str(T / "tr.txt"), "-c", "copy", "-movflags", "+faststart", str(ziel)], check=True)
    [z.unlink() for _, z in alle]; print(ziel, subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration,size", "-of", "csv=p=0", str(ziel)], capture_output=True, text=True).stdout.strip())
