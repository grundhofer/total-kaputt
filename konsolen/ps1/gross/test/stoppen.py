"""Wohin geht die Zeit im teuersten Bild?   stoppen.py 8A 5B 8B:32 ...   (Messbau -DSTOPPEN, Prozent des Bildes)"""
import sys,json,subprocess,random
from drehbuch import Level, VARIABLEN
from pathlib import Path
SP=Path(__file__).resolve().parent.parent; VARIABLEN.update({"s_teil_max":"u32[28]"})
from concurrent.futures import ThreadPoolExecutor
M=subprocess.run(["make","-C",str(SP),"FASSUNG=stopp","ZUSATZ=-DSTOPPEN"],capture_output=True,text=True)
if M.returncode: sys.exit(M.stderr[-1500:])
N="haus koerper haufen truemmer splitter staub anzeige band wucht schatten sand boden S.bruecke S.effekte S.haufen S.flaechen S.hang S.klang S.zielen".split()
def f(x):
    nr,w,sa=x; l=Level(nr); l.hin(); l.spiele(w,zufall=random.Random(int(sa)) if sa else None)
    for i in range(30): l.warte(40); l.bild()
    a=SP/f"build/test/stopp{nr}{w}{sa}.json"; l.fertig(a); o=a.with_suffix("")
    subprocess.run([sys.executable,str(SP/"test/lauf.py"),str(SP/"build/stopp/bruchlast.elf"),str(a),"--aus",str(o),"--frist","500"],capture_output=True)
    W=list(json.loads((o/"ergebnis.json").read_text())["werte"].values())[-1]; v=W["verlauf"]; r=sorted([v[i:i+8] for i in range(0,4800,8)],key=lambda q:-q[0])[:6]; g=lambda t:round(t/11289.6,1)
    return f"L{nr}{w}{sa} max {g(W['max_cpu'])} bild {W['max_cpu_bild']} verpasst {W['verpasst']}: "+" ".join(f"{n} {g(t)}" for n,t in zip(N,W['s_teil_max']))+"\n    spitzen(cpu,kern,koerper,malen,spiel,wach,sparen) "+str([[round(q[i]*256/11289.6) for i in (0,2,3,4,5)]+[q[7]&255,q[7]>>8] for q in r])
with ThreadPoolExecutor(4) as p:
    for z in p.map(f,[(int(a[0]),a[1],a[3:]) for a in sys.argv[1:]]): print(z)
