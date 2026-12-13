# Avalanche Linux Ridge

Ridge is an x86-64 desktop assembled from signed Alpine packages. Avalanche supplies early boot, workspace handling, installation, A/B system boot management, and the Console and Backup applications. Linux, musl, OpenRC, KDE Plasma, and the bundled desktop applications come from their upstream projects through Alpine.

## Ridge 3.5 · Peak

Run `python3 download-ridge.py` from this checkout to download and verify the ISO. Then run `./run-qemu.sh`. The [release page](https://github.com/Bobdahacker-official/AvalancheLinux/releases/tag/ridge-desktop-v3.5.0) also provides both parts for manual download.

Open **Avalanche Desktop** for saved desks, per-app GPU selection, Gamescope, website profiles, phone control, file import, cloud copies, storage, pinned files and offline captions. Use **Meta + Shift + T** for automatic tiling. NVIDIA support uses Nouveau, NVIDIA firmware and Mesa NVK.

[Desktop guide](PEAK.md) · [Nine desktop app screenshots](gallery/peak/)

[![Ridge graphics profiles](gallery/peak/ridge-1.png)](gallery/peak/)

## App Bridge

Open **App Bridge** in Avalanche Start or from Dolphin. Choose a Windows, Android, Linux, DOS or experimental macOS application. Bridge selects compatible launch paths and lets you pin programs to Plasma. Windows guests use QEMU, and RemoteApp can connect to a configured Windows server.

[App Bridge screenshots](gallery/bridge/) · [Runtime guide and first-use downloads](APP-BRIDGE.md) · [Package inventory](package-versions.txt) · [Design references](RESEARCH.md#ridge-34-compatibility-research)

## Horizon desktop

[Browse the Ridge 3.3 Horizon desktop screenshots](gallery/)

[![Avalanche Horizon desktop](gallery/09-Horizon.png)](gallery/)

Open **Avalanche Start** from the dock or application menu. Type part of an app name or task and press Enter. Choose **Appearance** to switch between Horizon, Fjord and Dune or change window colors. Press **Meta + W** for the window overview, **Meta + E** for files, or **Alt + Space** for Plasma search.

| What you want to do | Where to start |
| --- | --- |
| Write, present or annotate a PDF | LibreOffice Writer, Calc, Impress, Draw and Okular |
| Draw, edit pictures or import photographs | Inkscape, KolourPaint, Gwenview and Kamera |
| Listen, watch or play | Elisa, Kasts, Celluloid and KPatience |
| Get online and organize accounts | Firefox ESR, Thunderbird and KeePassXC |
| Edit source files or work remotely | Kate, Konsole, OpenSSH and SSHFS |
| Pair a phone | Choose Phone Sharing on a trusted network and pair in KDE Connect |
| Connect a printer or scan documents | Plasma printer settings and Document Scanner with AirScan |
| Add software or review app access | Discover and the Flatpak permissions page in System Settings |

The live session opens Start on first login. The live account has no password for interactive unlocking, so idle locking and resume locking are disabled in live mode. The installer removes this override for installed accounts. Appearance choices persist on installed systems and persistent home volumes. File History automatically keeps local versions of visible files under Documents, Desktop and Pictures. Use its checkbox to pause capture. The store is limited to 1 GiB and 10,000 versions, with a 128 MiB cap per file. Use Avalanche Backups for a separate encrypted copy.

## Start

[Download the Ridge ISO and launcher](https://github.com/Bobdahacker-official/AvalancheLinux/releases/latest).

Boot the hybrid ISO from USB or run `sh run-qemu.sh avalanche-ridge-desktop-amd64.iso`. Use 4 GiB of RAM for the desktop and a blank disk of at least 24 GiB for installation. The ISO boots on BIOS and standard UEFI systems.

The Plasma Wayland desktop includes Firefox ESR, Thunderbird, LibreOffice Writer, Calc and Impress, Atril PDF Reader, Celluloid, and Dolphin. The applications menu also includes Bluetooth, printer setup, and sound controls. NetworkManager handles Ethernet, Wi-Fi and OpenVPN connections. PipeWire handles audio, and the system enables a stateful firewall at startup.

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
writable disk of at least 24 GiB. Enter an administrator name and password,
then choose a separate disk passphrase and type the device path to confirm partitioning. The installer creates a LUKS2 volume with Argon2id-protected keys and Btrfs subvolumes for the system slots and home. Both slots use space from the same pool. BIOS and UEFI boot files live on separate readable partitions. At boot, enter the disk passphrase before Plasma can start.

The early boot prompt uses the US keyboard layout. Choose 12–128 printable ASCII characters you can type on that layout. The default prompt is on the display. For a serial-only boot, append `avalanche.unlock-console=ttyS0` to the Linux command in GRUB. Use `--no-encryption` for a fresh Btrfs installation without a disk passphrase. To create and attach a test disk in QEMU:

```sh
qemu-img create -f qcow2 ridge.qcow2 32G
./run-qemu.sh avalanche-ridge-desktop-amd64.iso -drive file=ridge.qcow2,if=virtio,format=qcow2
qemu-system-x86_64 -machine q35 -m 4096 -smp 2 \
  -nic user,model=virtio-net-pci -device ich9-intel-hda -device hda-duplex \
  -drive file=ridge.qcow2,if=virtio,format=qcow2
```

### Install alongside another operating system

Boot the live image in UEFI mode. In advance, set aside an empty partition of at least 768 MiB for Ridge boot files and an empty partition of at least 24 GiB for the encrypted system. Retain the existing FAT EFI System Partition. Install Ridge prompts for all three devices when you choose alongside mode. The command form is:

```sh
sudo avalanche-install --disk /dev/nvme0n1 \
  --alongside /dev/nvme0n1p1 /dev/nvme0n1p6 /dev/nvme0n1p7
```

Review the actual partition paths with `lsblk` before confirming them. The installer formats the two empty partitions and adds `EFI/Avalanche` to the existing EFI partition. The existing default boot entry keeps its position. Select **Avalanche Linux** in the firmware boot menu. Partition resizing is a separate operation.

To move from an older installation, mount its home filesystem read-only and include `--import-home /mnt/old-home/alice` in the installer command. This copies Alice's data into the newly created account. The older filesystem is left available for recovery.

### Owner-managed Secure Boot

Start an encrypted Ridge installation in UEFI mode. Prepare an owner RSA signing key and certificate on a trusted system. Keep a recoverable copy of the key and your existing firmware trust material.

```sh
openssl req -new -x509 -newkey rsa:3072 -sha256 -days 3650 -nodes \
  -subj '/CN=Ridge Device Owner/' -keyout owner.key -out owner.pem
chmod 600 owner.key
openssl x509 -in owner.pem -outform DER -out owner.cer
sudo avalanche-secure-boot --disk /dev/nvme0n1 --key owner.key --cert owner.pem
```

Use the firmware's key management to add `owner.cer` to **db**, its trusted signature database. Preserve your other trusted keys and then enable Secure Boot. Choose **Avalanche Ridge Secure A** or the secured entry for the currently confirmed slot. The tool signs the kernel, initramfs, and command line together, and retains the private key on encrypted Ridge storage for later updates. It makes the confirmed signed entry the default and keeps other operating system entries available. Initial live media still boots with Secure Boot disabled.

Provisioning signs the currently confirmed slot. The first signed upgrade builds the other slot with the same key and schedules the trial through UEFI BootNext. Confirming moves the verified slot to the first position in BootOrder. An unconfirmed trial is consumed by firmware, so the subsequent boot follows the existing order. The EFI partition needs space for both signed images.

### Run Debian applications and update laptop firmware

Open **Debian Apps** in Plasma to create a Debian environment with rootless Podman and Distrobox. The first start downloads an upstream Debian image. Install packages with `sudo apt install PACKAGE` inside the environment. Run `distrobox-export --app APP` there to add its launcher to Plasma. The container has your user's access to your home directory, so install software you trust. Use Discover and Flatpak for apps that offer that distribution method.

Open Plasma's battery settings to choose from the power profiles your hardware exposes. Discover can show firmware offers for devices supported by fwupd. Use `fwupdmgr get-devices` to see the detected devices or `fwupdmgr get-updates` to check for updates. First boot after switching firmware trust may affect which UEFI capsule routes are available.

### Updates and recovery

Use **Stage updates** in Avalanche Console or run `sudo avalanche-update upgrade`. On Btrfs, Ridge creates a copy-on-write snapshot of the current root for the inactive slot and applies updates from the configured signed Alpine repositories there. Ext4 installations retain their existing copy-based update path. The next boot tries the candidate once. After logging in and checking the desktop, select **Confirm boot** or run `sudo avalanche-update confirm`. A restart before confirmation returns to the confirmed system. Both slots share `/home`. **Roll back** selects the other bootable slot for one trial.

Discover installs desktop applications. Select **Enable Flathub** in Console to add the Flathub remote for your account.

To pilot COSMIC, run `sudo avalanche-update upgrade --cosmic`, reboot, and select its session in SDDM. Switch sessions at sign-in. This requires access to the configured Alpine community repository.

### Recover encrypted files

Boot the live ISO and use `lsblk -o NAME,MODEL,SIZE,FSTYPE,UUID` to identify the partition with FSTYPE `crypto_LUKS`. Substitute its path below. The commands open the container and mount the shared home read-only.

```sh
sudo cryptsetup open --readonly /dev/nvme0n1p4 ridge-recovery
sudo mkdir -p /mnt/ridge-recovery
sudo mount -t btrfs -o ro,nologreplay,subvol=home /dev/mapper/ridge-recovery /mnt/ridge-recovery
# Copy the files you need to another storage device.
sudo umount /mnt/ridge-recovery
sudo cryptsetup close ridge-recovery
```

Keep the disk passphrase and a separate backup. Earlier ext4 installations keep their layout and need a backup and a fresh installation to adopt encryption.

Open **Avalanche Backups** from Console to initialize an encrypted restic repository on a mounted drive, back up your home directory, check repository integrity, or restore the newest snapshot into an empty folder. The terminal asks for the repository password. Keep it with your recovery credentials. To restore a specific snapshot, use:

```sh
avalanche-backup snapshots /media/backup/ridge
avalanche-backup restore /media/backup/ridge --snapshot SNAPSHOT_ID --destination /path/to/empty/folder
```

The installed desktop can mount removable drives and browse SMB shares and MTP phones from Dolphin. Use **Printers**, **Sound**, and **Network** in Console to open the matching settings.

- `absolute /path` lists a directory or reads up to ten lines with the caller’s permissions.
- `sudo shnow /usr/bin/program arguments` executes an absolute program path as root.

## Build

Use an amd64 Linux host with a static-capable C compiler, make, binutils, Bash, Python 3, curl, GNU tar and coreutils, util-linux user namespaces, xorriso, squashfs-tools, ISOLINUX, Syslinux BIOS modules, GRUB x86-64 EFI tools, mtools, and gzip.

```sh
./bootstrap.sh build/root
./assemble.sh build/root avalanche-ridge-desktop-amd64.iso
```

The bootstrap extracts only the signing keys from a checksum-pinned upstream key carrier. APK verifies the packages and populates the empty root. A separate Alpine SDK compiles the Qt 6 desktop with C++20 and links against whisper.cpp. The English model is verified against its SHA-256 digest. The assembler uses Avalanche's initramfs, the selected Linux storage modules, a SquashFS system image, and separate BIOS and UEFI boot entries. The [research notes](RESEARCH.md) document the design.

Run `python3 smoke.py avalanche-ridge-desktop-amd64.iso` to test the live desktop in QEMU. Add `--uefi --usb` to test the raw USB layout with OVMF.

Use `test-features.py` with a scratch disk image to exercise the installer or
the workspace boot entries under QEMU. Its `--help` lists the scenarios.
