#!/bin/bash
set -euo pipefail
root=${1:?image root}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
url=https://github.com/Open-Wine-Components/umu-launcher/releases/download/1.4.4/umu-launcher-1.4.4-zipapp.tar
curl -fsSL --retry 3 "$url" -o "$tmp/umu.tar"
echo "eb590691841f7fad3fc3ad8fd5db4ccb87849fe7948e62b28ece7a4ee48cc851  $tmp/umu.tar" | sha256sum -c -
tar -xf "$tmp/umu.tar" -C "$tmp" umu/umu-run
install -Dm755 "$tmp/umu/umu-run" "$root/usr/local/libexec/umu-run"
