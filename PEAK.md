# Ridge 3.5.2 · Peak

Choose **Avalanche Desktop** in Start. Each section controls one part of your desktop. Launch **Live Captions**, **File Shelf** or **GPU and Game Profiles** directly from Plasma search.

## Update an existing Ridge desktop

[Download the interface update](https://raw.githubusercontent.com/Bobdahacker-official/AvalancheLinux/407c083d341dafd9bd0c8449c826039be169db31/downloads/3.5.2/avalanche-interface-3.5.2.tar.gz) for Ridge 3.5 or 3.5.1. Close the Avalanche apps and run these commands in your download folder as your regular user.

```sh
tar -xzf avalanche-interface-3.5.2.tar.gz
cd avalanche-interface-3.5.2
sha256sum -c SHA256SUMS && python3 install-interface.py
```

Reopen the apps from Start. Sign out and back in to refresh Plasma colors. The update installs user launchers for Desktop, Captions, App Bridge, Console, File History and Backups. It leaves the system copies and Start in place. Run `python3 install-interface.py --restore` from the same folder to restore the previous launchers and palette.

The [3.5.2 ISO](https://github.com/Bobdahacker-official/AvalancheLinux/releases/tag/ridge-desktop-v3.5.2) includes the changes system-wide. To rebuild the smaller archive from a compiled desktop binary, run `tools/package-interface.sh /path/to/ridge-desktop` from the repository root.

## NVIDIA and hybrid laptops

Ridge ships Linux 7.3.8 with Nouveau, the NVIDIA firmware package, Mesa 26.3.1 including the NVK Vulkan driver, and the Vulkan loader. Device discovery loads the kernel driver through udev. Intel, AMD, Virtio and software Vulkan drivers remain available. The driver is open source. The firmware includes NVIDIA binary microcode.

1. Open **Graphics**. The list shows PCI render devices with their vendor, device ID, kernel driver and bus address.
2. Select a GPU or **System default**. Choose the executable under **Select executable**. Enter arguments separately.
3. Choose **Save to Plasma and launch**. Name the shortcut. The saved profile sets Mesa's `DRI_PRIME` for that process. Reusing the same launcher name replaces its settings.

The [Mesa NVK hardware table](https://docs.mesa3d.org/drivers/nvk.html) covers Kepler through Ada and consumer Blackwell. On Turing and newer, Mesa uses Zink over NVK for OpenGL. A normal QEMU guest sees its virtual graphics adapter. Physical NVIDIA devices appear when booting on the PC or assigning a GPU to the guest. CUDA and NVIDIA's proprietary driver are separate products.

For games, enable **Fullscreen through Gamescope** and choose a rate in frames per second. **Steam Big Picture** installs the user Flatpak from Flathub on first use and opens the controller interface. Exit Steam to return to Plasma.

## Desks

Save a layout with the applications open on the current virtual desktop. Restore matches window desktop IDs, reuses existing windows and requests one launch per missing application ID. It scales positions to the usable area of each display and falls back to the active screen when a display is absent. Leave Avalanche Desktop open while the applications start. The placement window lasts 30 seconds. Applications control their own documents and tabs.

| Shortcut | Action |
| --- | --- |
| Meta + Shift + T | Toggle automatic tiling on the current desktop and display |
| Meta + Shift + F | Float the active window or return it to tiling |

Turn tiling off before restoring a custom layout. **Forget layout** removes the saved placement data.

## Web apps and captions

**Web apps** creates a Plasma entry for an HTTPS site with a separate Firefox ESR profile. Removing the entry keeps its cookies and site data under `~/.local/share/avalanche/web`.

**Live Captions** captures the default audio output via PipeWire's PulseAudio interface. The bundled Whisper tiny.en model transcribes four-second chunks in memory on the CPU. Close the caption window to stop. It works offline and does not create transcript files.

## Phone

Use **Pair phone** for KDE Connect. For USB control, enable Android USB debugging, connect one device and approve the computer on the phone. Choose **USB control** or open a separate Android display with an app package such as `com.android.settings`. Use **Phone camera** for the scrcpy camera feed on Android 12 and later. To use the phone in a video conference, select Webcam in the phone's USB settings on phones supporting USB video class, then select that camera in the meeting application.

## Moving files

- **Import** copies selected folders from a mounted Windows or Linux profile. It skips existing files and symlinks. Download cloud placeholders on the source PC before copying.
- **Cloud** opens KDE Online Accounts and Google Drive in Dolphin. Configure an rclone remote to copy a folder in either direction. Each copy is initiated manually. Changed destination files may be overwritten. Other destination files stay in place.
- **Storage** lists ordinary files in Downloads by minimum age and size. Automatic cleanup is off by default. If enabled, each login moves eligible files older than 90 days to Trash. Subfolders, hidden files, links and common unfinished download suffixes are skipped.
- **Shelf** keeps references to files. Double-click a pin to reveal it in Dolphin. Right-click local files in Dolphin to pin them, extract English text from images, make a PDF, combine PDFs or rotate a PDF. Choose a new filename for converted files.

[Desktop gallery](gallery/peak/) · [App Bridge](APP-BRIDGE.md) · [Package versions](package-versions.txt)
