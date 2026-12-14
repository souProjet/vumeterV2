#!/usr/bin/env bash
set -euo pipefail
SKETCH="$(cd "$(dirname "$0")" && pwd)"
BUILD="/tmp/vumeter-line-esp32"
FQBN='esp32:esp32:esp32:PartitionScheme=min_spiffs'
ESPOTA="$HOME/.arduino15/packages/esp32/hardware/esp32/3.3.10/tools/espota.py"
HOST="${1:-vumeter-line.local}"
AUTH="${OTA_AUTH:-vumeter-ota}"
HOST_PORT="${OTA_HOST_PORT:-32320}"

arduino-cli compile --fqbn "$FQBN" --build-path "$BUILD" "$SKETCH"

ESPOTA_ARGS=(-i "$HOST" -p 3232 -P "$HOST_PORT" -a "$AUTH" -f "$BUILD/code_esp32_ws2815.ino.bin")
if [[ -n "${OTA_HOST_IP:-}" ]]; then
  ESPOTA_ARGS+=(-I "$OTA_HOST_IP")
fi
python3 "$ESPOTA" "${ESPOTA_ARGS[@]}"
