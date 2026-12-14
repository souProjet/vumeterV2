#!/usr/bin/env bash
set -euo pipefail
SKETCH="$(cd "$(dirname "$0")" && pwd)"
PORT="${1:-/dev/ttyUSB0}"
FQBN='esp32:esp32:esp32:PartitionScheme=min_spiffs'

arduino-cli compile --fqbn "$FQBN" --build-path /tmp/vumeter-line-esp32 "$SKETCH"
arduino-cli upload -p "$PORT" --fqbn "$FQBN" --input-dir /tmp/vumeter-line-esp32
