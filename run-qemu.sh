#!/bin/sh
set -eu
iso=${1:-avalanche-ridge-install-amd64.iso}
if [ "$#" -gt 0 ]; then shift; fi
[ -r "$iso" ] || { printf 'Cannot read ISO %s\n' "$iso" >&2; exit 1; }
exec qemu-system-x86_64 -machine q35 -vga std -m 3072 -smp 2 \
    -nic user,model=virtio-net-pci -boot d -cdrom "$iso" "$@"
