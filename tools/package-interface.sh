#!/bin/bash
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
binary=$(realpath "${1:?Pass the compiled ridge-desktop binary}")
out=$(realpath -m "${2:-avalanche-interface-3.5.2.tar.gz}")
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
cd "$temp"
folder=avalanche-interface-3.5.2
mkdir -p "$folder"/{bin,applications}
cd "$folder"
install -m755 "$binary" bin/ridge-desktop
install -m755 "$src"/overlay/usr/local/bin/avalanche-{backup,bridge,console,history} bin/
install -m644 "$src"/overlay/usr/local/libexec/ridge_ui.py bin/
install -m644 "$src"/overlay/usr/share/color-schemes/Horizon.colors .
install -m644 "$src"/overlay/usr/share/applications/{avalanche-{backup,bridge,console,history},ridge-{desktop,captions,graphics,phone,shelf,transfer,web}}.desktop applications/
install -m755 "$src"/tools/install-interface.py .
sha256sum bin/* applications/* Horizon.colors install-interface.py >SHA256SUMS
cd ..
tar -czf "$out" "$folder"
