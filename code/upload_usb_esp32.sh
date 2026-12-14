#!/usr/bin/env bash
# Compilation + upload USB vers ESP32 (partition huge_app : sketch ~1,4 Mo avec FastLED).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SKETCH="$ROOT/code"
PORT="${1:-/dev/ttyUSB0}"
FQBN='esp32:esp32:esp32:PartitionScheme=min_spiffs'

arduino-cli compile --fqbn "$FQBN" "$SKETCH"
arduino-cli upload -p "$PORT" --fqbn "$FQBN" "$SKETCH"
