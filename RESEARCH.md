# Ridge build research

The research ran 50 targeted web searches across package bootstrap and trust, boot media, early userspace, filesystem layering, desktop startup, firmware, and networking.

| Design | Research and implementation |
| --- | --- |
| Assemble a fresh root | The package manifest follows Alpine's documented APK bootstrap mechanism. A pinned key carrier supplies package keys and is excluded from the image. [APK documentation](https://github.com/alpinelinux/apk-tools/blob/master/doc/apk.8.scd) · [Reference root builder](https://github.com/alpinelinux/alpine-make-rootfs) |
| Control early boot | The Avalanche initramfs loads Linux storage modules, finds its own media marker, mounts its system image, and switches to OpenRC. [Linux early userspace](https://docs.kernel.org/filesystems/ramfs-rootfs-initramfs.html) |
| Isolate system changes | SquashFS holds the read-only system. OverlayFS and tmpfs supply the writable session. The optional workspace mounts only the home directory. [SquashFS](https://docs.kernel.org/filesystems/squashfs.html) · [OverlayFS](https://docs.kernel.org/filesystems/overlayfs.html) |
| Build media from files | Each ISO is assembled from the kernel, early userspace, system image, and BIOS and UEFI boot entries. [GRUB manual](https://www.gnu.org/software/grub/manual/grub/grub.html) · [Alpine mkimage source](https://github.com/alpinelinux/aports/blob/master/scripts/mkimage.sh) |
| Desktop and device services | SDDM launches Plasma Wayland. OpenRC supervises the user session bus, PipeWire and WirePlumber. eudev, Linux drivers and firmware, NetworkManager, and wpa_supplicant handle devices. [Alpine KDE Plasma setup](https://wiki.alpinelinux.org/wiki/KDE_Plasma) · [PipeWire docs](https://docs.pipewire.org/) · [NetworkManager API](https://networkmanager.dev/docs/api/latest/) |
| Installed-system upgrades | APK verifies packages staged in the inactive root. Each root has matching kernel and initramfs files. GRUB consumes the trial selection before booting it, so the next boot returns to the confirmed slot unless the user confirms the trial. [APK documentation](https://github.com/alpinelinux/apk-tools/blob/master/doc/apk.8.scd) · [GRUB environment block](https://www.gnu.org/software/grub/manual/grub/html_node/Environment-block.html) |
| Separate the project from upstream | The project owns the image assembly, boot policy, session setup, diagnostics application, artwork, and test harness. The package manifest documents upstream components. [Buildroot customization patterns](https://buildroot.org/downloads/manual/manual.html) |

## Comparisons that informed the build

- Archiso, Void mklive, and Yocto expose their package selection and image contents as build inputs. Ridge keeps its package manifest, installed package inventory, and host tools separate from the boot code. [Archiso profiles](https://github.com/archlinux/archiso/blob/master/docs/README.profile.rst) · [Void mklive](https://github.com/void-linux/void-mklive/blob/master/mklive.sh) · [Yocto image customization](https://docs.yoctoproject.org/dev/dev-manual/customizing-images.html)
- Live systems can persist individual mount points. Ridge limits its persistent mode to an explicit home-volume selection, leaving the system image read-only and the writable root in RAM. [Debian Live persistence design](https://live-team.pages.debian.net/live-manual/html/live-manual/customizing-run-time-behaviours.en.html) · [Linux mount semantics](https://github.com/util-linux/util-linux/blob/master/sys-utils/mount.8.adoc)
- Removable UEFI media can start from the standard x86-64 EFI location. Ridge ships that path in the ISO and the embedded EFI filesystem. It checks the raw USB layout with writable OVMF variable storage and tests the desktop over an isolated QEMU guest-agent channel. [UEFI boot manager](https://uefi.org/specs/UEFI/2.10/03_Boot_Manager.html) · [OVMF documentation](https://qemu.googlesource.com/edk2/+/refs/tags/edk2-stable202411/OvmfPkg/README)

## Encrypted system and snapshot recovery

- A single LUKS2 container protects both roots and shared home. GRUB reads the kernel and initramfs from shared boot before the native unlock program obtains the passphrase from the console. [cryptsetup FAQ](https://gitlab.com/cryptsetup/cryptsetup/-/raw/main/FAQ.md) · [Linux dm-crypt](https://docs.kernel.org/admin-guide/device-mapper/dm-crypt.html)
- Separate top-level Btrfs subvolumes give each root its own bootable tree while home stays shared. Snapshot creation initially shares extents with the current root. Slot B only adds new filesystem data when it changes. [Btrfs subvolumes and snapshots](https://btrfs.readthedocs.io/en/stable/btrfs-subvolume.html)

## Desktop compatibility and boot trust

- Existing EFI installations receive a distinct loader path and a new entry at the end of BootOrder. Owner-signed unified kernel images put the initramfs and command line inside the signed image. UEFI BootNext selects the trial. [UEFI boot manager](https://uefi.org/specs/UEFI/2.10/03_Boot_Manager.html) · [Unified Kernel Image specification](https://uapi-group.org/specifications/specs/unified_kernel_image/)
- Distrobox uses rootless Podman with subordinate ID mappings for the desktop account. KDE can request hardware power profiles and discover firmware through their D-Bus services. [Podman rootless setup](https://github.com/containers/podman/blob/main/docs/tutorials/rootless_tutorial.md) · [Distrobox](https://distrobox.it/) · [fwupd](https://fwupd.org/)

## Ridge 3.3 desktop

[Ubuntu 26.04 LTS](https://documentation.ubuntu.com/release-notes/26.04/summary-for-lts-users/) highlights desktop application integration and permissions. Ridge pairs Discover with the Flatpak permissions module and supplies KDE and GTK desktop portals.

[Plasma 6.8](https://kde.org/announcements/plasma/6/6.8.0/) supplies Wayland, Spectacle and the workspace. Horizon uses the [Plasma scripting API](https://develop.kde.org/docs/plasma/scripting/api/) for separate status and application panels. The app browser uses the installed desktop entries, including their names, keywords and icons. [KolourPaint](https://apps.kde.org/kolourpaint/) handles quick edits alongside Inkscape for vector projects.

The file menu follows [Dolphin's service conventions](https://develop.kde.org/docs/apps/dolphin/service-menus/). The memory service selects a compressor advertised by [zram](https://docs.kernel.org/admin-guide/blockdev/zram.html) and enables [multi-generation LRU](https://docs.kernel.org/admin-guide/mm/multigen_lru.html) when exposed by the kernel.
