#!/bin/bash
# Zu zweit: Gewinnt eine Ladung im ersten Zug schon die Runde? Alle sinnvollen Stellen der drei Haeuser
cd "$(dirname "$0")/.." || exit 2; export ZUGLEICH=${ZUGLEICH:-4}
python3 test/klug.py zw 1 5/1/2 6/1/2 5/1/3 9/1/2 10/1/2 10/1/3 5/0/2 10/0/2 6/2/2 9/2/2
python3 test/klug.py zw 2 2/1/2 2/1/3 2/1/4 3/1/2 6/1/2 11/1/2 11/1/4 2/0/3 6/3/2 11/2/3
python3 test/klug.py zw 4 5/1/3 6/1/3 7/1/3 10/1/3 11/1/3 12/1/3 5/2/3 12/2/3
