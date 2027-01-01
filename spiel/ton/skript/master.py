"""Vorlagen: alle Geraeusche als WAV mit 44,1 kHz nach master/ (Fassung a). Fuer Pruefung und Weiterarbeit, nicht fuers Spiel."""
from satz import SATZ
from werkzeug import TON, wav
from klaenge import baue, SR
for n, *_ in SATZ: wav(f'{TON}/master/{n}.wav', baue(n), SR)
print(len(SATZ), 'Vorlagen')
