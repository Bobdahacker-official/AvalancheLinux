#!/bin/bash
set -euo pipefail
umask 022
here=$(cd -- "$(dirname -- "$0")" && pwd)
tree=$(realpath "${1:?Usage: assemble.sh ROOT OUTPUT.iso}")
out=$(realpath -m "${2:?Usage: assemble.sh ROOT OUTPUT.iso}")
bootfiles=${SYSLINUX_BOOTFILES:-/usr/lib/ISOLINUX}
syslinux=${SYSLINUX_MODULES:-/usr/lib/syslinux/modules/bios}
grub_modules=${GRUB_EFI_MODULES:-/usr/lib/grub/x86_64-efi}
scratch=$(mktemp -d "$(dirname "$out")/.avalanche-build.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
iso=$scratch/iso
early=$scratch/early
mkdir -p "$iso"/{boot,isolinux} "$early"/{bin,sbin,lib,proc,sys,dev,run}
cp "$tree/boot/vmlinuz-lts" "$iso/boot/vmlinuz"
versions=("$tree"/lib/modules/*)
[[ ${#versions[@]} -eq 1 ]]
module_target=$early/lib/modules/${versions[0]##*/}
mkdir -p "$module_target"
python3 "$here/early-modules.py" "${versions[0]}" "$module_target" \
    loop isofs squashfs overlay sr_mod sd_mod ahci ata_piix virtio_pci virtio_blk virtio_scsi \
    usb_storage uas xhci_pci ehci_pci nvme mmc_block sdhci_pci ext4
cp "$tree/bin/busybox" "$early/bin/"
cp -a "$tree/lib/ld-musl-x86_64.so.1" "$tree/lib/libc.musl-x86_64.so.1" "$early/lib/"
for app in sh mount umount modprobe sleep mkdir grep seq switch_root reboot blkid; do
    ln -s busybox "$early/bin/$app"
done
install -m 0755 "$here/init" "$early/init"
python3 "$here/archive.py" "$early" | gzip -1 > "$iso/boot/initramfs.gz"
mksquashfs "$tree" "$iso/system.squashfs" -all-root -noappend -comp zstd \
    -Xcompression-level 6 -processors "${BUILD_JOBS:-2}" -no-progress -e boot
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
    -o "$scratch/avalanche.iso" "$iso"
mv "$scratch/avalanche.iso" "$out"
