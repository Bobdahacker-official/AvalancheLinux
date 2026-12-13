#!/bin/bash
# Compile for Alpine's musl ABI in a throwaway SDK, independent of host libc.
set -euo pipefail
umask 022
here=$(cd "$(dirname "$0")" && pwd)
root=$(realpath "${1:?Target root}")
apk=$(realpath "${2:?Static apk from bootstrap}")
sdk=$(mktemp -d)
trap 'rm -rf "$sdk"' EXIT
mkdir -p "$sdk/etc/apk" "$sdk/dev" "$sdk/tmp" "$sdk/src"
cp -a "$root/etc/apk/"{keys,repositories} "$sdk/etc/apk/"
touch "$sdk/dev/null"
status=0
unshare -Ur "$apk" --root "$sdk" --initdb --no-cache --no-scripts add \
    alpine-baselayout busybox g++ musl-dev pkgconf qt6-qtbase-dev whisper.cpp-dev libggml-dev >"$sdk/apk.log" 2>&1 || status=$?
if ((status)); then
    cat "$sdk/apk.log"
    [[ $status == 1 ]] && grep -q "failed to preserve usr/sbin/unix_chkpwd: owner" "$sdk/apk.log" && ! grep -q "^ERROR" "$sdk/apk.log" || exit "$status"
fi
cp "$here"/native/desktop/{*.h,main.cpp,build} "$sdk/src/"
unshare -Ur chroot "$sdk" /bin/busybox --install -s
unshare -Ur chroot "$sdk" /src/build
install -Dm755 "$sdk/src/ridge-desktop" "$root/usr/local/bin/ridge-desktop"
model=ggml-tiny.en.bin
curl -fsSL --retry 3 "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/$model" -o "$sdk/$model"
echo "921e4cf8686fdd993dcd081a5da5b6c365bfde1162e72b08d75ac75289920b1f  $sdk/$model" | sha256sum -c -
install -Dm644 "$sdk/$model" "$root/usr/share/avalanche/$model"
