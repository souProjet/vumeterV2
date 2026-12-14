#!/usr/bin/env bash
# Voir upload_ota_esp32.sh : éviter -I $(hostname) sur PC multi-réseau.
# Optionnel : export OTA_HOST_IP=192.168.x.x pour lier une interface.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SKETCH="$ROOT/code"
BUILD="/tmp/vumeter-build"
FQBN='esp8266:esp8266:nodemcuv2:xtal=80,vt=flash,exception=disabled,stacksmash=disabled,ssl=all,mmu=3232,non32xfer=fast,eesz=4M2M,led=2,ip=lm2f,dbg=Disabled,lvl=None____,wipe=none,baud=115200'
ESPOTA="$HOME/.arduino15/packages/esp8266/hardware/esp8266/3.1.2/tools/espota.py"
HOST="${1:-vumeter.local}"
AUTH="${OTA_AUTH:-vumeter-ota}"
HOST_PORT="${OTA_HOST_PORT:-32320}"

arduino-cli compile --fqbn "$FQBN" --build-path "$BUILD" "$SKETCH"

ESPOTA_ARGS=(-i "$HOST" -P "$HOST_PORT" -a "$AUTH" -f "$BUILD/code.ino.bin")
if [[ -n "${OTA_HOST_IP:-}" ]]; then
  ESPOTA_ARGS+=(-I "$OTA_HOST_IP")
fi
if [[ -n "${OTA_DEBUG:-}" ]]; then
  ESPOTA_ARGS+=(-d -r)
fi

python3 "$ESPOTA" "${ESPOTA_ARGS[@]}"
