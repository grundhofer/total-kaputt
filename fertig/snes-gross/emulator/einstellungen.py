"""Schreibt die Einstellungen fuer Mesen: einstellungen.py ZIEL.json   Nur wenn die Datei fehlt, spaetere eigene Aenderungen bleiben also.
Tasten als Nummern aus Mesen (Core/Shared/KeyDefinitions.h). Die Lage zaehlt, deshalb nur Tasten, die auf deutscher und englischer Tastatur gleich beschriftet sind."""
import json, os, sys
T = {'Space': 18, 'Enter': 6, 'Left': 23, 'Up': 24, 'Right': 25, 'Down': 26, 'A': 44, 'E': 48, 'Q': 60, 'R': 61, 'S': 62, 'W': 66}
tastatur = dict(B='Space', A='A', Y='W', X='S', L='Q', R='E', Select='R', Start='Enter', Up='Up', Down='Down', Left='Left', Right='Right')
PAD = 0x1000      # erstes Pad: A B X Y L1 R1 Start Select hoch runter links rechts, danach die Sticks. Belegt nach Lage: SNES-B ist der untere Knopf
pad = dict(B=0, A=1, Y=2, X=3, L=4, R=5, Start=6, Select=7, Up=8, Down=9, Left=10, Right=11)
stick = dict(Right=16, Left=17, Up=18, Down=19)
schrift = {'FontFamily': 'Microsoft Sans Serif', 'FontSize': 12}
E = {'ConfigUpgrade': 5,
  'Video': {'VideoFilter': 'None', 'AspectRatio': 'NoStretching', 'UseBilinearInterpolation': False, 'FullscreenForceIntegerScale': True},
  'Audio': {'EnableAudio': True, 'MasterVolume': 100, 'ReduceSoundInBackground': False, 'MuteSoundInBackground': False},
  'Snes': {'RamPowerOnState': 'Random', 'Port1': {'Type': 'SnesController', 'TurboSpeed': 2,
    'Mapping1': {k: T[v] for k, v in tastatur.items()}, 'Mapping2': {k: PAD + v for k, v in pad.items()}, 'Mapping3': {k: PAD + v for k, v in stick.items()}},
    'Port2': {'Type': 'SnesController', 'TurboSpeed': 2, 'Mapping1': {k: PAD + 0x100 + v for k, v in pad.items()}, 'Mapping2': {k: PAD + 0x100 + v for k, v in stick.items()}}},
  'Preferences': {'AutomaticallyCheckForUpdates': False, 'SingleInstance': False, 'PauseWhenInBackground': False, 'MesenFont': schrift, 'MesenMenuFont': schrift},
  'MainWindow': {'WindowSize': {'Width': 768, 'Height': 700}, 'WindowLocation': {'X': 120, 'Y': 80}}}
if __name__ == '__main__' and not os.path.exists(sys.argv[1]): json.dump(E, open(sys.argv[1], 'w'), indent=1)
