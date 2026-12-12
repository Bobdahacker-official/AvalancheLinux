# Avalanche Linux Ridge

Ridge is an x86-64 live desktop assembled from signed Alpine packages. Avalanche supplies the build pipeline, early boot, live desktop session, workspace handling, and Avalanche Console. Linux, musl, OpenRC, Xfce, Firefox, and NetworkManager come from their upstream projects through Alpine.

## Start

[Download the Ridge ISO and launcher](https://github.com/Bobdahacker-official/AvalancheLinux/releases/tag/ridge-v2.0.0).

Boot the hybrid ISO from USB or run `sh run-qemu.sh avalanche-ridge-amd64.iso`. The live desktop includes Firefox, Thunar, Mousepad, Ristretto, Xfce Terminal, and NetworkManager.

The default session keeps filesystem changes in RAM. **Persistent workspace** uses an existing ext4 volume labeled `AVALANCHE_DATA` for `/home`. It creates a `home` directory on that volume and retains user files and desktop settings there across boots. The system root stays RAM-backed in both modes. The boot code selects a workspace only when the boot option is enabled and exactly one matching volume is found.

Open **Avalanche Console** from the applications menu for boot mode, firmware, Linux version, available space, and network-interface state. Its terminal interface is `avalanche-console --text`.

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
