#!/bin/sh
set -eu
cd "$(dirname "$0")"
. /etc/os-release
case "$ID:$VERSION_ID" in
    avalanche:3.5|avalanche:3.5.1) ;;
    *) echo "This desktop update requires Avalanche Ridge 3.5 or 3.5.1." >&2; exit 1 ;;
esac
[ "$(uname -m)" = x86_64 ] && [ -x ./ridge-desktop ] || exit 1
bin="$HOME/.local/bin"
apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
mkdir -p "$bin" "$apps"
stage=$(mktemp "$bin/.ridge-desktop.XXXXXX")
entry=$(mktemp "$apps/.ridge-desktop.XXXXXX")
trap 'rm -f "$stage" "$entry"' EXIT
cp ./ridge-desktop "$stage"
chmod 755 "$stage"
cat >"$entry" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Avalanche Desktop
Icon=preferences-desktop
Exec=/bin/sh -c "exec \\"\\$HOME/.local/bin/ridge-desktop-horizon\\""
Categories=Utility;
DESKTOP
chmod 644 "$entry"
mv -f "$stage" "$bin/ridge-desktop-horizon"
mv -f "$entry" "$apps/ridge-desktop.desktop"
printf '%s\n' 'Reopen Avalanche Desktop from Start.'
