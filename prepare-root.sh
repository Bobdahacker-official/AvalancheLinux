#!/bin/bash
set -euo pipefail
umask 022
here=$(cd -- "$(dirname -- "$0")" && pwd)
tree=$(realpath "${1:?Usage: prepare-root.sh ROOT}")
as_root() { unshare -Ur chroot "$tree" "$@"; }
as_root /bin/busybox --install -s
mkdir -p "$tree/tmp" "$tree/dev"
chmod 1777 "$tree/tmp"
find "$tree" -type f ! -readable -exec chmod u+r {} +
# Maintainer scripts run in the build chroot. This temporary file stands
# in for /dev/null while device creation is unavailable to the builder.
if [[ ! -e "$tree/dev/null" ]]; then : > "$tree/dev/null"; fi
trap 'rm -f "$tree/dev/null"; rm -rf "$tree/tmp/avalanche-apk-scripts"' EXIT
mkdir -p "$tree/tmp/avalanche-apk-scripts"
tar -xzf "$tree/lib/apk/db/scripts.tar.gz" -C "$tree/tmp/avalanche-apk-scripts"
shopt -s nullglob
for file in "$tree"/tmp/avalanche-apk-scripts/*.pre-install; do
    as_root /bin/sh "/tmp/avalanche-apk-scripts/${file##*/}"
done
as_root /usr/bin/glib-compile-schemas /usr/share/glib-2.0/schemas
as_root /usr/bin/update-mime-database /usr/share/mime
as_root /usr/bin/gdk-pixbuf-query-loaders --update-cache
as_root /usr/bin/fc-cache -f
as_root /usr/sbin/update-ca-certificates
cp -a --remove-destination "$here/overlay/." "$tree/"
install -d "$tree/usr/local/libexec/avalanche-boot"
make -C "$here/native" DESTDIR="$tree" install
install -m 0755 "$here/make-initramfs.sh" "$tree/usr/local/libexec/avalanche-boot/"
install -m 0644 "$here/init" "$here/archive.py" "$here/early-modules.py" "$here/early-libraries.py" "$tree/usr/local/libexec/avalanche-boot/"
while IFS= read -r -d '' relative; do
    chmod 0755 "$tree/$relative"
done < <(find "$here/overlay" -type d -printf '%P\0')
while IFS= read -r -d '' relative; do
    if [[ -x "$here/overlay/$relative" ]]; then
        chmod 0755 "$tree/$relative"
    else
        chmod 0644 "$tree/$relative"
    fi
done < <(find "$here/overlay" -type f -printf '%P\0')
mkdir -p "$tree/usr/share/backgrounds/avalanche"
python3 "$here/artwork.py" "$tree/usr/share/backgrounds/avalanche/ridge.png"
"$here/desktop-defaults.sh" "$tree"
"$here/install-umu.sh" "$tree"
as_root /usr/bin/update-desktop-database /usr/share/applications
chmod 4755 "$tree/usr/bin/fusermount3"
grep -q "^scanner:" "$tree/etc/group" || as_root /usr/sbin/addgroup -S scanner
chmod 0700 "$tree/usr/local/sbin/shnow"
chmod 0440 "$tree/etc/sudoers.d/80-avalanche-live"
mkdir -p "$tree"/{dev,proc,sys,run,home,tmp,etc/local.d}
printf 'avalanche\n' > "$tree/etc/hostname"
printf '127.0.0.1 localhost\n127.0.1.1 avalanche\n::1 localhost\n' > "$tree/etc/hosts"
printf 'tmpfs /tmp tmpfs mode=1777,nosuid,nodev 0 0\n' > "$tree/etc/fstab"
printf 'virtio_console\ntun\nfuse\n' > "$tree/etc/modules"
# The boot process generates a fresh machine ID for each live session.
rm -f "$tree/etc/machine-id" "$tree/var/lib/dbus/machine-id"
cat > "$tree/etc/local.d/qemu-agent.start" <<'AGENT'
#!/bin/sh
if [ -c /dev/virtio-ports/org.qemu.guest_agent.0 ]; then
    rc-service qemu-guest-agent start
fi
AGENT
chmod 0755 "$tree/etc/local.d/qemu-agent.start"
for spec in 'sysinit devfs dmesg udev udev-trigger udev-settle' \
            'boot modules avalanche-memory hostname localmount bootmisc sysctl nftables' \
            'default dbus elogind avalanche-session networkmanager chronyd bluetooth avahi-daemon cupsd fwupd sddm local'; do
    read -ra services <<< "$spec"
    level=${services[0]}
    mkdir -p "$tree/etc/runlevels/$level"
    for service in "${services[@]:1}"; do
        test -f "$tree/etc/init.d/$service"
        ln -sfn "/etc/init.d/$service" "$tree/etc/runlevels/$level/$service"
    done
done
# SDDM opens PAM before assigning the graphical session type.
for level in default gui; do
    mkdir -p "$tree/etc/user/runlevels/$level"
    for svc in dbus pipewire wireplumber pipewire-pulse; do
        test -x "$tree/etc/user/init.d/$svc"
        ln -sf "/etc/user/init.d/$svc" "$tree/etc/user/runlevels/$level/$svc"
    done
done
test -f "$tree/usr/share/wayland-sessions/plasma.desktop"
# Keep a serial console available during unattended hardware testing.
sed -i 's/^#ttyS0::/ttyS0::/' "$tree/etc/inittab"
