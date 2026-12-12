#!/bin/bash
set -euo pipefail
umask 022
here=$(cd -- "$(dirname -- "$0")" && pwd)
tree=$(realpath "${1:?Usage: make-initramfs.sh ROOT KERNEL-RELEASE}")
version=${2:?Missing kernel release}
[[ $version =~ ^[a-zA-Z0-9._+-]+$ ]]
modules=$tree/lib/modules/$version
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
mkdir -p "$scratch"/{bin,sbin,lib/modules/"$version",proc,sys,dev,run}
drivers=(loop isofs squashfs overlay sr_mod sd_mod ahci ata_piix virtio_pci virtio_blk
         virtio_scsi usb_storage uas xhci_pci ehci_pci nvme vmd mmc_block sdhci_pci
         sdhci_acpi megaraid_sas mpt3sas vmw_pvscsi hv_storvsc xen_blkfront ext4
         btrfs dm_mod dm_crypt xts aesni_intel usbhid hid_generic hid_apple
         virtio_input atkbd i8042 i2c_hid_acpi i2c_designware_platform)
python3 "$here/early-modules.py" "$modules" "$scratch/lib/modules/$version" "${drivers[@]}"
cp "$tree/bin/busybox" "$scratch/bin/"
cp -a "$tree/lib/ld-musl-x86_64.so.1" "$tree/lib/libc.musl-x86_64.so.1" "$scratch/lib/"
for app in sh mount umount modprobe sleep mkdir grep seq switch_root reboot blkid; do
    ln -s busybox "$scratch/bin/$app"
done
python3 "$here/early-libraries.py" "$tree" "$scratch"
install -m 0755 "$tree/usr/local/libexec/avalanche-boot/avalanche-unlock" "$scratch/sbin/"
install -m 0755 "$here/init" "$scratch/init"
python3 "$here/archive.py" "$scratch" | gzip -1
