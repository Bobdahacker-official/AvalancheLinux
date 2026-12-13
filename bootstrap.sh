#!/bin/bash
set -euo pipefail
umask 022
here=$(cd -- "$(dirname -- "$0")" && pwd)
root=$(realpath -m "${1:?Usage: bootstrap.sh ROOT}")
[[ ! -e "$root" ]] || { printf 'Root must be a new directory\n' >&2; exit 1; }
branch=v3.25
mirror=${AVALANCHE_APK_MIRROR:-https://dl-cdn.alpinelinux.org/alpine}
seed=alpine-minirootfs-3.25.0-x86_64.tar.gz
seed_hash=2ca566adec81d9e0002c2a50366c3a139236bfc9b5763165fd02809613bab568
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$root/etc/apk/keys"
curl -fsSL "$mirror/$branch/releases/x86_64/$seed" -o "$work/$seed"
printf '%s  %s\n' "$seed_hash" "$work/$seed" | sha256sum -c -
tar -xzf "$work/$seed" -C "$root/etc/apk/keys" --strip-components=4 ./etc/apk/keys
printf '%s\n' "$mirror/$branch/main" "$mirror/$branch/community" > "$root/etc/apk/repositories"
curl -fsSL "$mirror/$branch/main/x86_64/APKINDEX.tar.gz" -o "$work/APKINDEX.tar.gz"
apk_name=$(tar -xOzf "$work/APKINDEX.tar.gz" APKINDEX | awk -F: '
    $1=="P" {name=$2}
    $1=="V" && name=="apk-tools-static" {print name "-" $2 ".apk"}
')
[[ $apk_name =~ ^apk-tools-static-[A-Za-z0-9._+-]+\.apk$ ]]
curl -fsSL "$mirror/$branch/main/x86_64/$apk_name" -o "$work/$apk_name"
tar --ignore-zeros --warning=no-unknown-keyword -xzf "$work/$apk_name" -C "$work" sbin/apk.static
apk=$work/sbin/apk.static
"$apk" --keys-dir "$root/etc/apk/keys" verify "$work/$apk_name"
mapfile -t packages < "$here/packages.txt"
status=0
unshare -Ur "$apk" --root "$root" --initdb --no-scripts add "${packages[@]}" \
    > "$work/apk.log" 2>&1 || status=$?
cat "$work/apk.log"
if (( status != 0 )); then
    # Single-UID user namespaces cannot restore these package groups.
    # The live account service restores them on the guest filesystem.
    allowed=$(grep -E 'failed to preserve (usr/sbin/unix_chkpwd|usr/lib/utempter/utempter|usr/bin/wall|etc/cups/(cups-files|cupsd|snmp)\.conf(\.default)?|etc/cups/cups-browsed\.conf): owner$' "$work/apk.log" | cut -d: -f2 | sort -u | wc -l || true)
    [[ "$allowed" -eq "$status" ]] && ! grep -q '^ERROR:' "$work/apk.log" || exit "$status"
fi
for name in "${packages[@]}"; do
    grep -Fxq "P:$name" "$root/lib/apk/db/installed"
done
"$here/prepare-root.sh" "$root"
"$here/build-desktop.sh" "$root" "$apk"
