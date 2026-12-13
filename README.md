# Avalanche Linux Ridge 3.5.2

Ridge is an x86-64 desktop Linux distribution built from signed Alpine Linux packages. It combines the Linux kernel, musl libc, OpenRC and KDE Plasma with an Avalanche boot flow, searchable launcher, live-session workspace, guided installer, A/B update mechanism, backup tools and application compatibility hub.

The system image contains 1,379 packages. It boots from BIOS or UEFI media and can run in QEMU or install to a PC. The desktop session is Plasma Wayland. Core system updates use Alpine packages through a signed update process. Desktop application packages are available through Discover and Flatpak.

[![App Bridge showing Windows tools](gallery/bridge/Windows.png)](gallery/bridge/)

**Already running Ridge 3.5?** [Install the interface update](PEAK.md#update-an-existing-ridge-desktop) to keep your existing installation. Browse [Desktop settings](gallery/peak/), [App Bridge](gallery/bridge/) and [System tools](gallery/tools/).

## Get started

- [Download the Ridge 3.5.2 release](https://github.com/Bobdahacker-official/AvalancheLinux/releases/tag/ridge-desktop-v3.5.2)
- [Download and verify the ISO](download-ridge.py)
- [Run Ridge in QEMU](run-qemu.sh)
- [Browse desktop screenshots](gallery/)
- [Browse App Bridge screenshots](gallery/bridge/)
- [Browse the complete package inventory](package-versions.txt)
- [Read the compatibility research](RESEARCH.md#ridge-34-compatibility-research)
- [Read the App Bridge guide](APP-BRIDGE.md)

Ridge’s ISO is larger than GitHub’s 2 GiB per-file limit. The release contains two ISO parts and a downloader. In a checkout, run:

```sh
python3 download-ridge.py
./run-qemu.sh
```

The downloader streams the two parts into a single ISO and checks the individual part digests and final SHA-256. For a manual QEMU setup, provide at least 4 GiB of RAM, two CPUs, a display adapter and a user-mode network interface. To add audio and USB devices, pass additional QEMU options to the launcher.

```sh
./run-qemu.sh avalanche-ridge-desktop-amd64.iso -device qemu-xhci
```

The hybrid ISO supports BIOS and standard UEFI boot. The default session runs from memory. Save work to another disk or prepare a persistent workspace before rebooting.

## Avalanche Desktop

Open **Avalanche Desktop** from Start. Press **Ctrl + F** and search for a setting or action, such as “Steam”, “camera” or “pin files”. Press **Enter** to move to the matching navigation list. Press **Esc** in the search box to clear the filter.

[![Graphics profiles and game settings](gallery/peak/ridge-1.png)](gallery/peak/)

The [System console](gallery/tools/console.png) keeps maintenance shortcuts beside the live system report. [Backups](gallery/tools/backup.png) describes each selected operation. [File History](gallery/tools/history.png) puts search above saved versions and keeps restore controls beside the selection.

| Page | What you can do |
| --- | --- |
| [Desks](gallery/peak/ridge-0.png) | Save a window layout and restore it on the current desktop. **Meta + Shift + T** toggles automatic tiling. **Meta + Shift + F** floats the active window. |
| [Graphics](gallery/peak/ridge-1.png) | Choose a GPU per application, save a Plasma shortcut or launch a game through Gamescope with a frame-rate limit. Ridge includes Nouveau, NVIDIA firmware and Mesa NVK. |
| [Web apps](gallery/peak/ridge-2.png) | Give each site a launcher and an isolated Firefox profile. Removing a launcher keeps the profile. |
| [Phone](gallery/peak/ridge-3.png) | Pair through KDE Connect, control Android over USB, open a phone app in its own window or preview a camera. |
| [Import](gallery/peak/ridge-4.png) | Review personal folders from a mounted Windows or Linux account before copying. Existing files are skipped. |
| [Cloud](gallery/peak/ridge-5.png) | Open Google Drive in Dolphin or copy a folder to and from an rclone remote. |
| [Storage](gallery/peak/ridge-6.png) | Review older downloads, move selected files to Trash or enable cleanup at login. |
| [Shelf](gallery/peak/ridge-7.png) | Pin local files from Dolphin and double-click a pin to find the original. |
| [Captions](gallery/peak/ridge-8.png) | Transcribe English desktop audio locally with Whisper. Close the caption window to stop. |

[Desktop guide](PEAK.md) · [All nine screenshots](gallery/peak/)

## Plasma desktop and Avalanche Start

The Horizon color scheme uses charcoal surfaces, light text and soft violet focus indicators in Plasma and applications that follow KDE colors. Avalanche Start retains its original artwork and layout. Open **Avalanche Start** from the application menu or dock. Start includes a search field, app categories, a personalized Essentials page and Appearance controls.

Type an app name or a task, then press Enter to open the first matching result. Browse Essentials, Work, Create, Play, Devices, Appearance or All apps. Search also finds installed apps by description and keywords.

| Shortcut | Action |
| --- | --- |
| Meta + W | Plasma window overview |
| Meta + E | Open Files |
| Alt + Space | Plasma search |
| Enter in Start | Open the first search result |
| Esc in Start | Clear the search, then close Start |

Appearance lets you choose the Horizon, Fjord or Dune wallpaper. Select the Horizon, Breeze Light or Breeze Dark color scheme. On installed systems these choices remain with the user profile.

The desktop uses a floating application dock, Plasma panel, notification area, virtual desktop pager, digital clock and show-desktop control. Dolphin manages files and removable storage. Konsole provides a terminal. System Settings manages hardware and Plasma preferences. Discover installs Flatpak applications and shows supported device firmware updates.

### Included applications

Ridge includes a ready-to-use desktop set.

| Task | Applications |
| --- | --- |
| Web and email | Firefox ESR, Thunderbird |
| Office and documents | LibreOffice Writer, Calc, Impress and Draw; Okular; Atril |
| Files, archives and images | Dolphin, Ark, Gwenview, KolourPaint, Inkscape |
| Audio and video | Elisa, Kasts, Celluloid |
| Development and terminal | Kate, Konsole, OpenSSH |
| Passwords and games | KeePassXC, KPatience |
| Devices | KDE Connect, Kamera, Document Scanner |
| Applications and firmware | Discover, Flatpak, fwupd |

Availability in the menu depends on the installed desktop entries. Start omits hidden system components and applications that the image does not contain.

### File access and history

Dolphin can browse removable disks, MTP phones, SMB shares and supported network locations through KDE I/O. Connect phones with KDE Connect for trusted-network file sharing and device actions. SSHFS is available for remote filesystems.

File History keeps local versions of visible files under Documents, Desktop and Pictures. Use the history control to pause capture. Storage is limited to 1 GiB, 10,000 versions and 128 MiB per file. File History is a local version store, not a separate backup.

## App Bridge and Windows compatibility

Open **App Bridge** from Start or right-click a file in Dolphin and choose **Open in App Bridge**. Drag a file onto its window or select it with the file chooser. Bridge inspects file headers, offers available runtimes and can create Plasma launchers for pinned programs.

| Application or file | Ridge route |
| --- | --- |
| Windows EXE or MSI | Wine 11.21, GE-Proton or a saved Wine profile |
| Windows games | UMU 1.4.4, GE-Proton through Faugus, Bottles or Steam |
| Windows installation media | QEMU with UEFI firmware, TPM 2.0, NAT networking and a virtual disk |
| Windows RemoteApp | FreeRDP to a configured Remote Desktop server |
| Android APK | Waydroid with downloadable vanilla Android images |
| Debian packages | Debian Distrobox with APT and desktop-export support |
| Fedora RPM packages | Fedora Distrobox with DNF and desktop-export support |
| AppImage | Extraction and execution in the Debian environment |
| Flatpak bundles and references | Per-user Flatpak installation |
| DOS applications and games | DOSBox Staging |
| macOS app bundles and Mach-O files | Optional Darling environment in Ubuntu |
| Apple disk images | 7-Zip extraction |

Wine and DOSBox are included. UMU is included, while GE-Proton and its runtime download when selected. Waydroid downloads Android images on first setup. Linux package environments download their upstream container images as needed. Darling is an optional preview.

Bridge stores user-owned profiles and shortcuts. Wine profiles separate application settings and dependencies. Pin a portable executable from its launch chooser. For an installer, complete installation, browse to its installed executable in the Wine profile, and pin that executable. Removing a launcher keeps its application data.

For a QEMU Windows guest, choose the ISO and complete normal Windows installation. The virtual machine has 4 GiB RAM, two CPUs, a sparse 96 GiB disk, UEFI and TPM. Hardware virtualization uses KVM when available and allowed. The virtual network uses NAT. The optional RDP forwarding listens on the host’s loopback port 3390.

FreeRDP RemoteApp connects to a server that already has Remote Desktop Services enabled and an application published. An empty application alias requests the full desktop. A Windows license and installation media are supplied by the user.

Android apps run inside Waydroid. Use an x86-compatible APK or a universal package. Waydroid needs a Wayland session and administrator access for initial image setup. Apps that require ARM translation or Google Play services need those separately.

Debian and Fedora packages install inside their respective containers instead of changing Ridge’s host package database. Export their desktop entries to add them to Plasma. Flatpak installs run in the user’s Flatpak installation. The app’s upstream permissions still govern its access.

Darling runs as an opt-in container preview. Its nested namespaces, mount behavior, GUI frameworks and application coverage depend on the app and environment. DMG support extracts supported image contents so an app can be chosen separately.

See [APP-BRIDGE.md](APP-BRIDGE.md) for first-use steps, Windows profiles, virtual machines, RemoteApp setup and per-route details.

## Start, network and devices

NetworkManager handles Ethernet, Wi-Fi, VPN profiles and mobile broadband integrations. Configure networks from the panel applet or **System Settings → Network**. A stateful nftables firewall starts with the system. KDE Connect traffic is accepted only for interfaces in the trusted `home` firewall zone. KDE Connect discovery is permitted only on a network you explicitly mark as trusted through Phone Sharing.

PipeWire and WirePlumber handle sound. Plasma Sound Settings selects speakers, microphones and Bluetooth audio. Bluetooth, power profiles and UPower support are included. The system starts printing services and provides printer setup and scanning applications. Discover can display firmware offers supported by fwupd.

The image includes Intel, AMD and common Wi-Fi firmware packages, Mesa drivers, Intel and AMD microcode, and Nouveau/NVK components for open NVIDIA graphics support. Additional device firmware is listed in [package-versions.txt](package-versions.txt). Open Console for a live report of the kernel, boot mode, memory, free space, network interfaces and service status.

## First login and live-session choices

The live session opens Avalanche Start on first login. The live account has no password for interactive unlocking, so idle and resume locking are disabled in the live session. Installation removes the live-session lock override and creates a password-protected administrator account.

By default, system changes in the live session are stored in RAM and disappear at shutdown. Choose one of these options when you need to keep changes:

- **Persistent workspace** keeps the home directory on a labeled ext4 volume while the operating system remains live.
- **Disk installation** installs a writable system and home to a Btrfs volume.

### Persistent workspace

Open **Prepare Workspace** in Avalanche Console. Choose an existing, unmounted ext4 volume and confirm its device path to set its label to `AVALANCHE_DATA`. The volume’s files stay on the disk. Select **Persistent workspace** in the next boot menu. Ridge mounts the volume as `/home`; system changes remain in RAM.

Console reports the selected workspace or why temporary mode was used. In a terminal, run `avalanche-workspace` to list ext4 volumes, labels and mount states.

### Install to a blank disk

Open **Install Ridge** in Console or run `sudo /usr/local/sbin/avalanche-install`. Choose a writable, unused disk of at least 24 GiB. Confirm the target device, provide an administrator username and password, and choose a separate disk passphrase.

The default layout creates a GPT partition table, a 256 MiB EFI System Partition, a 768 MiB boot partition and a Btrfs system partition. The system partition is encrypted with LUKS2 and Argon2id by default. Btrfs contains system slots and a shared home subvolume. BIOS and UEFI boot files are stored on the separate boot partition. Enter the passphrase at startup before the desktop loads.

The early passphrase prompt uses the US keyboard layout. Choose a passphrase of 12–128 printable ASCII characters that you can type on that layout. It appears on the display during entry. For a serial-only boot, add `avalanche.unlock-console=ttyS0` to the Linux command in GRUB.

For an unencrypted Btrfs installation on a blank disk, add `--no-encryption`. The confirmation prompt still asks you to verify the target before formatting.

### Install alongside an existing system

Boot the live image in UEFI mode. Prepare three devices on the same disk:

1. An existing FAT EFI System Partition with at least 16 MiB of free space.
2. An unused boot partition of at least 768 MiB.
3. An unused system partition of at least 24 GiB.

The EFI partition is retained. The boot and system partitions are formatted. Review device paths with `lsblk` before confirming.

```sh
sudo avalanche-install --disk /dev/nvme0n1 \
  --alongside /dev/nvme0n1p1 /dev/nvme0n1p6 /dev/nvme0n1p7
```

Ridge installs its loader under `EFI/Avalanche` and keeps the existing firmware boot entry order. Choose **Avalanche Linux** in the firmware boot menu. Partition resizing is a separate operation.

To import a previous home directory, mount the source filesystem read-only and specify its mounted path with `--import-home`. For example, `--import-home /mnt/old-home/alice` copies the old user’s files into the newly created account. The source filesystem is not deleted.

## Secure Boot

Secure Boot is owner-managed. Start with an encrypted installation in UEFI mode. Prepare an RSA key and certificate on a trusted computer. Keep a recoverable copy of the private key and existing firmware trust settings.

```sh
openssl req -new -x509 -newkey rsa:3072 -sha256 -days 3650 -nodes \
  -subj '/CN=Ridge Device Owner/' -keyout owner.key -out owner.pem
chmod 600 owner.key
openssl x509 -in owner.pem -outform DER -out owner.cer
sudo avalanche-secure-boot --disk /dev/nvme0n1 --key owner.key --cert owner.pem
```

Add `owner.cer` to the firmware’s **db** trust database while preserving other keys, then enable Secure Boot. Choose the **Avalanche Ridge Secure A** entry or the secured entry for the confirmed slot.

The tool signs the kernel, initramfs and command line. The private key is retained on encrypted Ridge storage so future system slots can be signed. Signed updates use UEFI BootNext for a one-time trial. Confirming an update moves the selected slot to the front of the firmware BootOrder. The EFI partition needs room for both signed images.

The initial live ISO boots with Secure Boot disabled. This setup is for users managing their own firmware trust keys.

## Updates and recovery

On an installed Btrfs system, use **Stage updates** in Console or run:

```sh
sudo avalanche-update check
sudo avalanche-update upgrade
sudo reboot
sudo avalanche-update status
sudo avalanche-update confirm
```

Ridge snapshots the active system into the inactive slot and applies signed Alpine repository updates there. The next boot tries that slot once. After checking the desktop, confirm it. If the new slot fails to boot or is not confirmed, the next boot returns to the confirmed system. Console also offers **Roll back** to select the other bootable slot for one boot.

Ext4 installations keep their existing copy-based system update path. Both installed slots share `/home`. Keep enough space on the boot partition for the system images and firmware files.

Discover installs desktop applications separately from the system update mechanism. Select **Enable Flathub** in Console to add the Flathub remote to the current user installation. Then use Discover to browse Flatpak apps and their permissions.

### Recover files from an encrypted installation

Boot the live ISO. Use `lsblk -o NAME,MODEL,SIZE,FSTYPE,UUID` to identify the `crypto_LUKS` partition. Open it read-only and mount the shared home subvolume:

```sh
sudo cryptsetup open --readonly /dev/nvme0n1p4 ridge-recovery
sudo mkdir -p /mnt/ridge-recovery
sudo mount -t btrfs -o ro,nologreplay,subvol=home \
  /dev/mapper/ridge-recovery /mnt/ridge-recovery
# Copy needed files to another storage device.
sudo umount /mnt/ridge-recovery
sudo cryptsetup close ridge-recovery
```

Earlier ext4 installations retain their existing disk layout. To adopt the encrypted Btrfs layout, back up the home directory and install Ridge afresh.

## Backups

Open **Avalanche Backups** from Console. Choose a mounted backup folder, then initialize an encrypted Restic repository, back up the home directory, list snapshots, verify the repository, or restore the newest snapshot to an empty directory. The terminal prompts for the repository password.

Keep the repository password with your recovery information. A backup on the same physical disk does not protect against disk failure. Use a separate drive or remote destination supported by Restic.

```sh
avalanche-backup init /media/backup/ridge
avalanche-backup backup /media/backup/ridge
avalanche-backup snapshots /media/backup/ridge
avalanche-backup check /media/backup/ridge
avalanche-backup restore /media/backup/ridge \
  --snapshot latest --destination /path/to/empty/folder
```

The graphical backup action opens a terminal for the repository password and progress. The command-line actions are `init`, `backup`, `snapshots`, `check` and `restore`. Restore requires an existing, empty destination directory. Use a mounted backup folder outside your home directory.

## Shell and administration

The live account uses Alpine’s ash shell. All accounts can use `absolute /path` to list a directory or read the first ten lines of a file. The root-only `shnow` command takes an absolute executable path followed by its arguments.

## Build Ridge from source

Build on an amd64 Linux host with a C compiler, make, binutils, Bash, Python 3, curl, GNU tar, coreutils, user namespaces, xorriso, squashfs-tools, ISOLINUX, Syslinux BIOS modules, GRUB x86-64 EFI tools, mtools and gzip.

```sh
./bootstrap.sh build/root
./assemble.sh build/root avalanche-ridge-desktop-amd64.iso
```

The bootstrap extracts Alpine signing keys from a checksum-pinned upstream archive. APK verifies the packages before populating the new root. The assembler builds the initramfs, SquashFS root image and BIOS and UEFI boot structures.

- `packages.txt` lists selected packages.
- `package-versions.txt` records the package versions used for the release.
- `RESEARCH.md` contains references and design notes.
- `smoke.py` exercises the desktop in QEMU.
- `test-features.py` runs installer and workspace scenarios on scratch disk images.

The QEMU launcher is `run-qemu.sh`. Example disk creation:

```sh
qemu-img create -f qcow2 ridge.qcow2 32G
./run-qemu.sh avalanche-ridge-desktop-amd64.iso \
  -drive file=ridge.qcow2,if=virtio,format=qcow2
```

## Project links

- [Ridge 3.5.2 release](https://github.com/Bobdahacker-official/AvalancheLinux/releases/tag/ridge-desktop-v3.5.2)
- [Source repository](https://github.com/Bobdahacker-official/AvalancheLinux)
- [App Bridge guide](APP-BRIDGE.md)
- [Horizon screenshots](gallery/)
- [App Bridge screenshots](gallery/bridge/)
- [Compatibility research](RESEARCH.md)
- [Package inventory](package-versions.txt)
- [Ridge 3.5.2 release build log](https://github.com/Bobdahacker-official/AvalancheLinux/blob/ridge-plasma-media/verification/ridge-3.5.2/assemble.log)
