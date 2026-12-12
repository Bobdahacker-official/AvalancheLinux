# Avalanche Linux Ridge

Ridge is an x86-64 live desktop assembled from signed Alpine packages. Avalanche supplies the build pipeline, early boot, live desktop session, workspace handling, and Avalanche Console. Linux, musl, OpenRC, Xfce, Firefox, and NetworkManager come from their upstream projects through Alpine.

## Start

[Download the Ridge ISO and launcher](https://github.com/Bobdahacker-official/AvalancheLinux/releases/latest).

Boot the hybrid ISO from USB or run `sh run-qemu.sh avalanche-ridge-install-amd64.iso`. The live desktop includes Firefox, Thunar, Mousepad, Ristretto, Xfce Terminal, and NetworkManager.

The default session keeps filesystem changes in RAM. Open **Avalanche Console**
from the applications menu for boot mode, firmware, Linux version, available
space, and network-interface state. Run `avalanche-console --text` for the same
report in a terminal.

### Persistent workspace

Open **Prepare Workspace** in Avalanche Console. Choose an existing unmounted
ext4 volume, then confirm its device path to set the `AVALANCHE_DATA` label.
This action changes the label and keeps the files on the volume. Select
**Persistent workspace** from the next boot menu. Ridge uses the volume for
`/home` and keeps system changes in RAM. Avalanche Console reports the selected
device or the reason temporary mode was used. Run `avalanche-workspace` to list
ext4 volumes, labels, and mount status in a terminal.

### Disk installation

Open **Install Ridge** in Avalanche Console or run
`sudo /usr/local/sbin/avalanche-install` from the live session. Choose a blank,
writable disk of at least 4 GiB. Enter an administrator name and password,
then type the device path to confirm partitioning. The installer creates
a GPT layout with BIOS and UEFI boot support. Boot from the disk to use the
installed account and retain system changes.

- `absolute /path` lists a directory or reads up to ten lines with the caller’s permissions.
- `sudo shnow /usr/bin/program arguments` executes an absolute program path as root.

## Build

Use an amd64 Linux host with Bash, Python 3, curl, GNU tar and coreutils, util-linux user namespaces, xorriso, squashfs-tools, ISOLINUX, Syslinux BIOS modules, GRUB x86-64 EFI tools, mtools, and gzip.

```sh
./bootstrap.sh build/root
./assemble.sh build/root avalanche-ridge-amd64.iso
```

The bootstrap extracts only the signing keys from a checksum-pinned upstream key carrier. APK verifies the packages and populates the empty root. The assembler uses Avalanche's initramfs, the selected Linux storage modules, a SquashFS system image, and separate BIOS and UEFI boot entries. The [research notes](RESEARCH.md) document the design.

Run `python3 smoke.py avalanche-ridge-amd64.iso` to test the live desktop in QEMU. Add `--uefi --usb` to test the raw USB layout with OVMF.

Use `test-features.py` with a scratch disk image to exercise the installer or
the workspace boot entries under QEMU. Its `--help` lists the scenarios.
