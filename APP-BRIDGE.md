# Avalanche App Bridge

Open **Avalanche Start → App Bridge** or right-click a local file in Dolphin and choose **Open in App Bridge**. You can also drop a file on the Bridge window. The chooser displays the application path and available runtimes before starting anything. A regular desktop account owns the profiles, containers and shortcuts.

## Which route should I choose?

| Input | Action | First use |
| --- | --- | --- |
| Windows EXE | Wine 11.21 or GE-Proton | Wine is included. Some applications need additional vendor components. |
| Windows MSI | Windows Installer in Wine or GE-Proton | Choose a profile, then locate the installed EXE under **Find a program in a Wine profile**. |
| Windows game | GE-Proton, Steam, Faugus or Bottles | UMU 1.4.4 is included. The GE route installs the Faugus Flatpak environment, then UMU obtains GE-Proton and the Steam runtime. |
| Android APK | Waydroid 1.6.3 | The initial setup uses sudo to download vanilla Android images and start the OpenRC container. Use a Wayland session. |
| DEB or RPM | APT inside Debian or DNF inside Fedora | Distrobox creates the user environment. The installer exports packaged desktop entries to Plasma. |
| AppImage | Debian environment | Extract-and-run compatible images are copied into a private app directory. |
| Flatpak bundle or reference | Flatpak user installation | The bridge adds Flathub when missing. Dependencies may need a network connection. |
| DOS MZ executable or COM | DOSBox Staging | Included on the ISO. Open **Games → DOSBox** for a DOS session. |
| macOS app bundle or Mach-O file | Darling preview | Choose **Open bundle** for an .app. An Ubuntu 24.04 container installs the checksum-pinned upstream Darling packages. |
| Apple disk image | 7-Zip | Extracts supported images to a new folder in Downloads. Select the extracted app separately. |
| Windows installation ISO | QEMU with UEFI and TPM 2.0 | Supply Windows installation media and a license. The virtual machine uses 4 GiB RAM, two CPUs and a sparse 96 GiB disk. |
| Published Windows application | FreeRDP RemoteApp | Supply an RDP server and a published application alias. Leave the alias empty to request the full desktop. |

## Reopen an installed app

For a portable Windows program, select **Pin to the applications menu**. For an installer, finish installation first. Select **Windows → Find a program in a Wine profile**, open the installed EXE and pin that file. Existing profile paths are recognized. Use the same profile name for dependencies that belong together. **Pinned → Unpin** removes the shortcut and keeps application data.

Opening a recognized Windows installer also offers a matching installed Linux app, such as Okular for PDF reading or Kate for text editing. These suggestions are based on the filename. The format detector separately reads the file header.

## Windows virtual machine

Select an installation ISO on the first run. Complete Windows setup, then use **Windows → Windows VM** to boot the installed disk. Hardware virtualization is selected when the user can access KVM. Software emulation is slower. The VM uses NAT and forwards its RDP port only to 127.0.0.1 on the host, port 3390.

To use **RemoteApp**, the Windows system must already provide Remote Desktop Services and publish the requested application. The bridge does not provision that service, discover remote applications or store a password. A standard Windows desktop installation does not automatically publish RemoteApps. A separately managed Windows server can also be used.

## Profiles and limits

- Use a persistent installation with sufficient disk space. A temporary live session holds changes in memory. Workspace mode persists the home directory, but system-wide Android images need an installation.
- Profiles live in `~/.local/share/avalanche-bridge`. Wine profiles separate settings and dependencies. Distrobox shares the home directory and Faugus has home access. Only run trusted software.
- Android uses x86-compatible images. Apps restricted to ARM or requiring Google Play services may not run. No ARM translator or Google apps are bundled.
- Darling is an opt-in preview. It relies on nested namespaces and mounts, which a rootless container may restrict. GUI framework coverage is limited. Disk image extraction does not establish app compatibility.
- An RDP connection, a successful install and a working application are different milestones. No application compatibility rating is inferred from a file extension.
