#!/bin/sh
set -eu
iso=${1:-avalanche-ridge-desktop-amd64.iso}
if [ "$#" -gt 0 ]; then shift; fi
[ -r "$iso" ] || { printf 'Cannot read ISO %s\n' "$iso" >&2; exit 1; }
if [ -n "${AVALANCHE_QEMU_AUDIO:-}" ]; then
    set -- -audiodev "${AVALANCHE_QEMU_AUDIO},id=ridge" -device hda-duplex,audiodev=ridge "$@"
else
    set -- -device hda-duplex "$@"
fi
if [ -r /dev/kvm ] && [ -w /dev/kvm ] && [ "${AVALANCHE_KVM:-auto}" != off ]; then
    set -- -accel kvm -cpu host "$@"
fi
exec qemu-system-x86_64 -machine q35 -vga "${AVALANCHE_QEMU_VGA:-std}" -m 4096 -smp 2 \
    -device ich9-intel-hda -nic user,model=virtio-net-pci -boot d -cdrom "$iso" "$@"
