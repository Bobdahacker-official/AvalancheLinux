#!/usr/bin/env python3
"""Run headless QEMU integration tests over its private guest-agent socket."""
import argparse
import base64
import json
import os
from pathlib import Path
import shutil
import shlex
import socket
import subprocess
import tempfile
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("iso", type=lambda x: str(Path(x).resolve()))
parser.add_argument("--uefi", action="store_true")
parser.add_argument("--usb", action="store_true")
parser.add_argument("--probe")
parser.add_argument("--timeout", type=int, default=360)
parser.add_argument("--workspace-image", type=Path)
parser.add_argument("--kernel", type=Path)
parser.add_argument("--initrd", type=Path)
parser.add_argument("--workspace-check", choices=("write", "read"))
parser.add_argument("--gui", action="store_true")
args = parser.parse_args()

checks = """
set -e
. /etc/os-release
test "$ID" = avalanche
test "$(cat /run/avalanche/mode)" = temporary
uname -r
for i in $(seq 1 90); do
    pgrep -x plasmashell >/dev/null && break
    sleep 1
done
pgrep -x kwin_wayland
pgrep -x plasmashell
nmcli -t -f STATE general | grep connected
ip -4 route show default | grep default
test "$(stat -c '%u:%g:%a' /usr/local/sbin/shnow)" = 0:0:700
su -s /bin/sh avalanche -c '/usr/local/bin/absolute /etc/passwd' | grep '^root:'
if su -s /bin/sh avalanche -c '/usr/local/sbin/shnow /bin/true'; then exit 1; fi
test "$(/usr/local/sbin/shnow /bin/echo 'one argument')" = 'one argument'
apk info -e firefox-esr dolphin konsole networkmanager linux-lts restic libreoffice-writer discover-backend-flatpak
avalanche-console --text | grep -E 'Session|Firmware|Linux'

"""
if args.probe:
    checks += 'test "$(curl -fsS --max-time 15 ' + shlex.quote(args.probe) + ')" = ridge-network-ok\n'
if not args.workspace_image:
    checks += """
test -S /run/user/1000/bus
test -S /run/user/1000/pipewire-0
test -S /run/user/1000/pulse/native
su -s /bin/sh avalanche -c 'XDG_RUNTIME_DIR=/run/user/1000 pactl info' | grep PipeWire
"""
if args.workspace_image:
    if not (args.kernel and args.initrd and args.workspace_check):
        parser.error("--workspace-image requires --kernel, --initrd, and --workspace-check")
    checks = """
set -eu
test "$(cat /run/avalanche/mode)" = workspace
test -d /home/avalanche
grep -F ' /home ' /proc/mounts | grep ext4
su -s /bin/sh avalanche -c 'test -w "$HOME"'
"""
    marker = "/home/avalanche/.ridge-integration-marker"
    if args.workspace_check == "write":
        checks += f"printf 'workspace-verified\\n' > {marker}\nchown avalanche:avalanche {marker}\nsync\n"
    else:
        checks += f"test \"$(cat {marker})\" = workspace-verified\n"
if args.gui:
    checks += """
wayland=$(find /run/user/1000 -maxdepth 1 -type s -name 'wayland-*' | head -1)
test -n "$wayland"
su -s /bin/sh avalanche -c "XDG_RUNTIME_DIR=/run/user/1000 WAYLAND_DISPLAY=${wayland##*/} DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/1000/bus GDK_BACKEND=wayland exec /usr/local/bin/avalanche-console" >/tmp/ridge-console.log 2>&1 &
desktop_app=$!
sleep 5
kill -0 "$desktop_app" || { cat /tmp/ridge-console.log; exit 1; }
kill "$desktop_app"
"""
checks += "printf 'RIDGE_OK\\n'\n"

with tempfile.TemporaryDirectory(prefix="ridge-test-") as tmp:
    folder = Path(tmp)
    agent = folder / "agent"
    serial = folder / "serial"
    command = [
        "qemu-system-x86_64", "-machine", "q35", "-vga", "std", "-m", "4096", "-smp", "2",
        "-display", "none", "-serial", f"file:{serial}", "-monitor", "none",
        "-no-reboot", "-nic", "user,model=virtio-net-pci", "-device", "virtio-serial-pci",
        "-chardev", f"socket,path={agent},server=on,wait=off,id=agent",
        "-device", "virtserialport,chardev=agent,name=org.qemu.guest_agent.0",
    ]
    if args.usb:
        command += ["-device", "qemu-xhci",
                    "-drive", f"if=none,id=usb,readonly=on,format=raw,file={args.iso.replace(',', ',,')}",
                    "-device", "usb-storage,drive=usb,bootindex=1"]
    else:
        command += ["-boot", "d", "-cdrom", args.iso]
    if args.workspace_image:
        image = str(args.workspace_image.resolve()).replace(",", ",,")
        command += ["-drive", f"if=virtio,format=raw,file={image}",
                    "-kernel", str(args.kernel.resolve()), "-initrd", str(args.initrd.resolve()),
                    "-append", "rdinit=/init console=tty0 console=ttyS0,115200 avalanche.workspace"]
    if args.uefi:
        code = Path(os.environ.get("OVMF_CODE", "/usr/share/OVMF/OVMF_CODE_4M.fd"))
        variables = Path(os.environ.get("OVMF_VARS", str(code.with_name("OVMF_VARS_4M.fd"))))
        writable = folder / "vars.fd"
        shutil.copyfile(variables, writable)
        command += ["-drive", f"if=pflash,unit=0,readonly=on,format=raw,file={code}",
                    "-drive", f"if=pflash,unit=1,format=raw,file={writable}"]

    def rpc(stream, command, **kwargs):
        stream.write((json.dumps({"execute": command, "arguments": kwargs}) + "\n").encode())
        stream.flush()
        result = json.loads(stream.readline())
        if "error" in result:
            raise RuntimeError(result["error"])
        return result["return"]

    vm = subprocess.Popen(command)
    try:
        deadline = time.monotonic() + args.timeout
        while time.monotonic() < deadline and vm.poll() is None:
            peer = socket.socket(socket.AF_UNIX)
            peer.settimeout(4)
            try:
                peer.connect(str(agent))
                stream = peer.makefile("rwb")
                rpc(stream, "guest-ping")
            except (OSError, ValueError):
                peer.close()
                if "stream" in locals():
                    stream.close()
                time.sleep(1)
            else:
                break
        else:
            raise RuntimeError("Guest agent did not start")
        with peer, stream:
            peer.settimeout(25)
            pid = rpc(stream, "guest-exec", path="/bin/sh", arg=["-c", checks], **{"capture-output": True})["pid"]
            while time.monotonic() < deadline:
                result = rpc(stream, "guest-exec-status", pid=pid)
                if result["exited"]:
                    output = base64.b64decode(result.get("out-data", "")).decode()
                    print(output, flush=True)
                    if result.get("exitcode") or "RIDGE_OK" not in output:
                        print(base64.b64decode(result.get("err-data", "")).decode(), flush=True)
                        raise RuntimeError("Guest checks failed")
                    break
                time.sleep(1)
            else:
                raise RuntimeError("Desktop checks timed out")
    except Exception:
        if serial.exists():
            print(serial.read_text(errors="replace")[-9000:], flush=True)
        raise
    finally:
        if vm.poll() is None:
            vm.terminate()
        vm.wait(timeout=15)
