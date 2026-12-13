#!/bin/bash
set -euo pipefail
umask 022
here=$(cd -- "$(dirname -- "$0")" && pwd)
tree=$(realpath "${1:?Usage: assemble.sh ROOT OUTPUT.iso}")
out=$(realpath -m "${2:?Usage: assemble.sh ROOT OUTPUT.iso}")
bootfiles=${SYSLINUX_BOOTFILES:-/usr/lib/ISOLINUX}
syslinux=${SYSLINUX_MODULES:-/usr/lib/syslinux/modules/bios}
grub_modules=${GRUB_EFI_MODULES:-/usr/lib/grub/x86_64-efi}
scratch=$(mktemp -d "${AVALANCHE_BUILD_TMPDIR:-$(dirname "$out")}/.avalanche-build.XXXXXXXX")
partial=$(mktemp "$(dirname "$out")/.avalanche-iso.XXXXXXXX")
trap 'rm -rf "$scratch"; rm -f "$partial"' EXIT
iso=$scratch/iso
mkdir -p "$iso"/{boot,isolinux}
cp "$tree/boot/"{vmlinuz-lts,intel-ucode.img,amd-ucode.img} "$iso/boot/"
versions=("$tree"/lib/modules/*)
[[ ${#versions[@]} -eq 1 ]]
cat "$iso/boot/intel-ucode.img" "$iso/boot/amd-ucode.img" > "$iso/boot/initramfs.gz"
"$here/make-initramfs.sh" "$tree" "${versions[0]##*/}" >> "$iso/boot/initramfs.gz"
mksquashfs "$tree" "$iso/system.squashfs" -all-root -noappend -comp zstd \
    -b 1M -Xcompression-level 15 -processors "${BUILD_JOBS:-2}" -no-progress -e boot
printf 'Avalanche Linux Ridge\n' > "$iso/avalanche.id"
cp "$bootfiles/isolinux.bin" "$syslinux/ldlinux.c32" "$iso/isolinux/"
cp "$here/isolinux.cfg" "$iso/isolinux/isolinux.cfg"
grub-mkstandalone -O x86_64-efi -d "$grub_modules" \
    --modules="normal linux iso9660 fat part_gpt part_msdos search search_fs_file" \
    --locales="" --fonts="" -o "$scratch/bootx64.efi" "boot/grub/grub.cfg=$here/grub.cfg"
truncate -s 12M "$iso/efi.img"
mformat -i "$iso/efi.img" ::
mmd -i "$iso/efi.img" ::EFI ::EFI/BOOT
mcopy -i "$iso/efi.img" "$scratch/bootx64.efi" ::EFI/BOOT/BOOTX64.EFI
install -D -m 0644 "$scratch/bootx64.efi" "$iso/EFI/BOOT/BOOTX64.EFI"
xorriso -as mkisofs -V AVALANCHE_RIDGE -isohybrid-mbr "$bootfiles/isohdpfx.bin" \
    -b isolinux/isolinux.bin -c isolinux/boot.cat -no-emul-boot -boot-load-size 4 -boot-info-table \
    -eltorito-alt-boot -e efi.img -no-emul-boot -isohybrid-gpt-basdat \
    -o "$partial" "$iso"
chmod 0644 "$partial"
mv "$partial" "$out"
