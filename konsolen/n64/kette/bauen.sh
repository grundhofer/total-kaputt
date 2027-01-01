#!/bin/sh
# Baut eine ROM im Container. Aufruf: bauen.sh [Ordner mit Makefile] [make-Ziele ...]
# Ohne Angabe: die Probe-ROM. Der Ordner muss im Projekt liegen.
set -eu
hier=$(cd "$(dirname "$0")" && pwd)
projekt=$(cd "$hier/../../.." && pwd)
ordner=$(cd "${1:-$hier/probe}" && pwd)
[ $# -gt 0 ] && shift
case "$ordner/" in "$projekt"/*) ;; *) echo "Ordner liegt nicht im Projekt: $ordner" >&2; exit 2;; esac
docker image inspect bruchlast-n64:1 >/dev/null 2>&1 || { echo "Abbild bruchlast-n64:1 fehlt, erst einrichten.sh starten" >&2; exit 2; }
exec docker run --rm --network none -u "$(id -u):$(id -g)" -v "$projekt:/arbeit" \
  -w "/arbeit${ordner#"$projekt"}" bruchlast-n64:1 make -j8 "$@"
