# Avalanche Linux Ridge

Ridge is an x86-64 desktop assembled from signed Alpine packages. Avalanche supplies early boot, workspace handling, installation, kernel boot management, and the Console and Backup applications. Linux, musl, OpenRC, Xfce, and the bundled desktop applications come from their upstream projects through Alpine.

## Start

[Download the Ridge ISO and launcher](https://github.com/Bobdahacker-official/AvalancheLinux/releases/latest).

Boot the hybrid ISO from USB or run `sh run-qemu.sh avalanche-ridge-desktop-amd64.iso`. Use 4 GiB of RAM for the desktop and a blank disk of at least 12 GiB for installation. The ISO boots on BIOS and standard UEFI systems.

The Xfce desktop includes Firefox ESR, Thunderbird, LibreOffice Writer, Calc and Impress, Atril PDF Reader, Celluloid, and Thunar. The applications menu also includes Bluetooth, printer setup, and sound controls. NetworkManager handles Ethernet, Wi-Fi and OpenVPN connections. PipeWire handles audio, and the system enables a stateful firewall at startup.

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
writable disk of at least 12 GiB. Enter an administrator name and password,
then type the device path to confirm partitioning. The installer creates
a GPT layout with BIOS and UEFI boot support. Boot from the disk to use the
installed account and retain system changes. To create and attach a test disk in QEMU:

```sh
qemu-img create -f qcow2 ridge.qcow2 24G
./run-qemu.sh avalanche-ridge-desktop-amd64.iso -drive file=ridge.qcow2,if=virtio,format=qcow2
qemu-system-x86_64 -machine q35 -m 4096 -smp 2 \
  -nic user,model=virtio-net-pci -device ich9-intel-hda -device hda-duplex \
  -drive file=ridge.qcow2,if=virtio,format=qcow2
```

### Updates and recovery

From the installed desktop, open **Avalanche Console** and choose **Check updates** or **Install updates**. Both use the signed repositories configured on the system. The equivalent commands are `sudo avalanche-update check` and `sudo avalanche-update upgrade`. After a kernel update, reboot to use the new kernel. Choose **Previous Linux kernel** in GRUB to boot the retained kernel and its modules if needed. This boot entry runs the same installed userspace and home directory. The original ISO remains available for offline file recovery.

Open **Avalanche Backups** from Console to initialize an encrypted restic repository on a mounted drive, back up your home directory, check repository integrity, or restore the newest snapshot into an empty folder. The terminal asks for the repository password. Keep it with your recovery credentials. To restore a specific snapshot, use:

```sh
avalanche-backup snapshots /media/backup/ridge
avalanche-backup restore /media/backup/ridge --snapshot SNAPSHOT_ID --destination /path/to/empty/folder
```

The installed desktop can mount removable drives and browse SMB shares and MTP phones from Thunar. Use **Printers**, **Sound**, and **Network** in Console to open the matching settings.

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
