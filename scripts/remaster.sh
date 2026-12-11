#!/bin/bash
set -euo pipefail
umask 022
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
base=$(realpath "${1:?Usage: scripts/remaster.sh base.iso output.iso}")
destination=$(realpath -m "${2:?Usage: scripts/remaster.sh base.iso output.iso}")
[[ "$base" != "$destination" && ! -e "$destination" ]]
scratch=$(mktemp -d)
output=
trap 'rm -rf -- "$scratch"; if [[ -n "$output" ]]; then rm -f -- "$output"; fi' EXIT
overlay=$scratch/tree
mkdir -p "$overlay"/{usr/local/bin,usr/local/sbin,etc/calamares/modules}
src=$root/config/includes.chroot
install -m 0755 "$src/usr/local/bin/"{absolute,avalanche-desktop} "$overlay/usr/local/bin/"
install -m 0700 "$src/usr/local/sbin/shnow" "$overlay/usr/local/sbin/"
install -D -m 0755 "$src/usr/local/libexec/avalanche-live-user" "$overlay/usr/local/libexec/avalanche-live-user"
install -D -m 0644 "$src/etc/systemd/system/avalanche-live-user.service" "$overlay/etc/systemd/system/avalanche-live-user.service"
mkdir -p "$overlay/etc/systemd/system/lightdm.service.requires"
cp -a "$src/etc/systemd/system/lightdm.service.requires/avalanche-live-user.service" "$overlay/etc/systemd/system/lightdm.service.requires/"
cat > "$overlay/etc/calamares/modules/unpackfs.conf" <<'CALAMARES'
unpack:
  - source: /run/live/medium/live/filesystem.squashfs
    sourcefs: squashfs
    destination: ""
  - source: /run/live/medium/live/zz-avalanche.squashfs
    sourcefs: squashfs
    destination: ""
CALAMARES
mksquashfs "$overlay" "$scratch/zz-avalanche.squashfs" \
    -comp xz -noappend -all-root -no-progress -processors 2
printf '%s\n' filesystem.squashfs zz-avalanche.squashfs > "$scratch/filesystem.module"
xorriso -osirrox on -indev "$base" -extract /sha256sum.txt "$scratch/sha256sum.txt"
chmod u+w "$scratch/sha256sum.txt"
overlay_sum=$(sha256sum "$scratch/zz-avalanche.squashfs")
modules_sum=$(sha256sum "$scratch/filesystem.module")
printf '%s  ./live/zz-avalanche.squashfs\n%s  ./live/filesystem.module\n' \
    "${overlay_sum%% *}" "${modules_sum%% *}" >> "$scratch/sha256sum.txt"
mkdir -p "$(dirname "$destination")"
output=$(mktemp "$(dirname "$destination")/.avalanche-iso.XXXXXXXX")
xorriso -indev "$base" -outdev "$output" \
    -volid AVALANCHE_XFCE -boot_image any replay \
    -map "$scratch/zz-avalanche.squashfs" /live/zz-avalanche.squashfs \
    -map "$scratch/filesystem.module" /live/filesystem.module \
    -map "$scratch/sha256sum.txt" /sha256sum.txt
mv -T -- "$output" "$destination"
output=
