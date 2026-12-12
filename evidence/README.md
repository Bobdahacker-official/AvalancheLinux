# Ridge Desktop build and command output

The ISO was assembled using signed Alpine package inputs and the Avalanche boot, installer, desktop, and recovery code at commit `138969bad373c6ff3fb360d6f9cd728d022df27a`.

## Build commands

```sh
./bootstrap.sh /dev/shm/avalanche-ridge-desktop-release
AVALANCHE_BUILD_TMPDIR=/dev/shm BUILD_JOBS=4 \
  ./assemble.sh /dev/shm/avalanche-ridge-desktop-release ../ridge-desktop-release.iso
sha256sum ../ridge-desktop-release.iso
```

- [Signed package bootstrap output](logs/release-bootstrap.log)
- [SquashFS, BIOS and UEFI ISO assembly output](logs/release-assemble.log)
- [Installer command output](logs/final-install.log)
- [Installed BIOS and UEFI boot output after the initramfs fix](logs/repaired-install.log)
- [Encrypted backup, restore and LibreOffice PDF export output](logs/backup-proof.log)
- [PipeWire and ALSA device output](logs/audio-repair.log)
- [Release image SHA-256](logs/DESKTOP-SHA256SUMS)
