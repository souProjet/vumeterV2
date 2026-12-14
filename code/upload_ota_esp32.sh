#!/usr/bin/env bash
# Compilation + envoi OTA vers ESP32 (ArduinoOTA, port 3232).
#
# Usage: ./upload_ota_esp32.sh [hôte_ou_IP]   ex. vumeter.local ou 192.168.1.42
# Mot de passe : OTA_AUTH ou valeur par défaut ci-dessous (= OTA_PASSWORD du firmware si inchangé)
#
# Ne PAS forcer -I avec la 1re IP de hostname -I : sur PC multi-interfaces (Docker, VM…)
# espota se lie alors au mauvais interface → auth OK puis "No response from device".
# Par défaut on n’envoie pas -I (espota écoute sur 0.0.0.0).
# Pour lier une interface précise : export OTA_HOST_IP=192.168.1.x
# Debug espota : OTA_DEBUG=1 ./upload_ota_esp32.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SKETCH="$ROOT/code"
BUILD="/tmp/vumeter-build-esp32"
FQBN='esp32:esp32:esp32:PartitionScheme=min_spiffs'
ESPOTA="$HOME/.arduino15/packages/esp32/hardware/esp32/3.3.10/tools/espota.py"
HOST="${1:-vumeter.local}"
AUTH="${OTA_AUTH:-vumeter-ota}"
HOST_PORT="${OTA_HOST_PORT:-32320}"

arduino-cli compile --fqbn "$FQBN" --build-path "$BUILD" "$SKETCH"

ESPOTA_ARGS=(-i "$HOST" -p 3232 -P "$HOST_PORT" -a "$AUTH" -f "$BUILD/code.ino.bin")
if [[ -n "${OTA_HOST_IP:-}" ]]; then
  ESPOTA_ARGS+=(-I "$OTA_HOST_IP")
fi
if [[ -n "${OTA_DEBUG:-}" ]]; then
  ESPOTA_ARGS+=(-d -r)
fi

python3 "$ESPOTA" "${ESPOTA_ARGS[@]}"
