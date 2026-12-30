#!/bin/sh
# Compila e carica via USB; mostra solo errori e dimensioni. La porta si trova da sola, o si dice con PORTA=COM5. Uso: sh strumenti/carica.sh [solo]   (solo = compila soltanto)
cd "$(dirname "$0")/.." || exit 1
PIO=$(command -v pio || ls ~/.platformio/penv/Scripts/pio.exe ~/.platformio/penv/bin/pio 2>/dev/null | head -1)
[ "$1" = solo ] || set -- -t upload ${PORTA:+--upload-port "$PORTA"}
[ "$1" = solo ] && shift
"$PIO" run "$@" 2>&1 | grep -E "error|undefined|SUCCESS|FAILED|RAM:|Flash:|could not open" | head -40
