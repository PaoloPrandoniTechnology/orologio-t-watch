#!/bin/sh
# Carica via Wi-Fi il programma già compilato. L'orologio dev'essere in casa, a schermo acceso e col Wi-Fi su «Sempre». Uso: sh strumenti/senzafili.sh indirizzo
[ -n "$1" ] || { echo "Manca l'indirizzo dell'orologio: lo trovi nell'app «Fuori casa»"; exit 1; }
cd "$(dirname "$0")/.." || exit 1
PY=$(ls ~/.platformio/penv/Scripts/python.exe ~/.platformio/penv/bin/python 2>/dev/null | head -1)
"$PY" ~/.platformio/packages/framework-arduinoespressif32/tools/espota.py -i "$1" -p 3232 \
  -a "$(sed -n 's/#define OTA_CHIAVE "\(.*\)"/\1/p' src/segreti.h)" -f .pio/build/orologio/firmware.bin
