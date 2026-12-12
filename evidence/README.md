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

## QEMU evidence

- [Original screenshot gallery](screenshots/README.md)
- [Exact guest commands and their output](logs/gallery-command-output.log)
- [Gallery guest serial console](logs/gallery-guest-serial.log)
- [Verified capture counts and groups](logs/gallery-verification.json)
- [Final UEFI live smoke output](logs/final-uefi-live-smoke.log)

The UEFI live smoke run reached Xfce, brought up networking and printing, and timed out waiting for the audio session. The separate BIOS gallery run shows PipeWire and the emulated ALSA sink. The first gallery frame records the PolicyKit dialog observed during startup.

## Daily desktop workflows

- [6 browser, file, and app captures](screenshots/DAILY.md)
- [Exact guest workflow command output](logs/daily-workflow-output.log)
- [HTTP requests recorded by the QEMU host](logs/daily-workflow-http.log)
