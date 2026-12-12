#!/usr/bin/env python3
"""Exercise the firmware workspace menus or the blank-disk installer in QEMU."""
import argparse
import base64
from contextlib import contextmanager
import json
import os
from pathlib import Path
import secrets
import shutil
import socket
import subprocess
import tempfile
import threading
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("iso", type=lambda value: str(Path(value).resolve()))
parser.add_argument("disk", type=lambda value: Path(value).resolve())
parser.add_argument("scenario", choices=("workspace-write", "workspace-read", "install"))
parser.add_argument("--uefi", action="store_true")
args = parser.parse_args()

def connect(path, deadline):
    while time.monotonic() < deadline:
        conn = socket.socket(socket.AF_UNIX)
        conn.settimeout(4)
        try:
            conn.connect(str(path))
            return conn
        except OSError:
            conn.close()
            time.sleep(.25)
    raise TimeoutError(f"Cannot connect to {path.name}")


def rpc(stream, command, request=None):
    item = {"execute": command}
    if request is not None:
        item["arguments"] = request
    stream.write((json.dumps(item) + "\n").encode())
    stream.flush()
    response = json.loads(stream.readline())
    if "error" in response:
        raise RuntimeError(response["error"])
    return response["return"]


def select_workspace(conn, output):
    cumulative = b""
    selected = False
    with output.open("wb") as log:
        while True:
            try:
                incoming = conn.recv(16384)
            except socket.timeout:
                continue
            except OSError:
                break
            if not incoming:
                break
            log.write(incoming)
            log.flush()
            cumulative = (cumulative + incoming)[-24000:]
            target = b"persistent workspace" if args.uefi else b"boot:"
            if not selected and target in cumulative.lower():
                conn.sendall(b"\x1b[B\r" if args.uefi else b"workspace\r")
                selected = True


@contextmanager
def boot(folder, *, installed=False, workspace=False, uefi=None):
    uefi = args.uefi if uefi is None else uefi
    agent = folder / "agent"
    serial_log = folder / "serial"
    console = folder / "tty"
    cmd = [
        "qemu-system-x86_64", "-machine", "q35", "-vga", "std", "-m", "3072", "-smp", "2",
        "-display", "none", "-monitor", "none", "-no-reboot", "-nic", "user,model=virtio-net-pci",
        "-device", "virtio-serial-pci",
        "-chardev", f"socket,path={agent},server=on,wait=off,id=ga",
        "-device", "virtserialport,chardev=ga,name=org.qemu.guest_agent.0",
        "-drive", f"if=virtio,format=raw,file={str(args.disk).replace(',', ',,')}",
    ]
    if not installed:
        cmd += ["-cdrom", args.iso, "-boot", "d"]
    if uefi:
        code = Path(os.environ.get("OVMF_CODE", "/usr/share/OVMF/OVMF_CODE_4M.fd"))
        variables = Path(os.environ.get("OVMF_VARS", str(code.with_name("OVMF_VARS_4M.fd"))))
        values = folder / "vars.fd"
        shutil.copyfile(variables, values)
        cmd += ["-drive", f"if=pflash,unit=0,readonly=on,format=raw,file={code}",
                "-drive", f"if=pflash,unit=1,format=raw,file={values}"]
    if workspace:
        cmd += ["-serial", f"unix:{console},server=on,wait=on"]
    else:
        cmd += ["-serial", f"file:{serial_log}"]
    vm = subprocess.Popen(cmd)
    connection = None
    try:
        deadline = time.monotonic() + 180
        if workspace:
            connection = connect(console, deadline)
            threading.Thread(target=select_workspace, args=(connection, serial_log), daemon=True).start()
        while time.monotonic() < deadline and vm.poll() is None:
            peer = connect(agent, deadline)
            stream = peer.makefile("rwb")
            try:
                token = secrets.randbits(53)
                request = {"execute": "guest-sync-delimited", "arguments": {"id": token}}
                stream.write(b"\xff" + json.dumps(request).encode() + b"\n")
                stream.flush()
                while line := stream.readline():
                    if b"\xff" in line and json.loads(line.rsplit(b"\xff", 1)[1]).get("return") == token:
                        break
                else:
                    raise ConnectionError("Guest agent closed before synchronization")
            except (OSError, ValueError):
                stream.close()
                peer.close()
                time.sleep(1)
                continue
            break
        else:
            raise RuntimeError("Guest agent did not start")
        with peer, stream:
            peer.settimeout(90)
            yield stream
            if not workspace:
                stream.write(b'{"execute":"guest-shutdown","arguments":{"mode":"powerdown"}}\n')
                stream.flush()
                vm.wait(timeout=55)
    except Exception:
        if serial_log.exists():
            print(serial_log.read_text(errors="replace")[-6000:], flush=True)
        raise
    finally:
        if connection:
            connection.close()
        if vm.poll() is None:
            vm.terminate()
        vm.wait(timeout=15)


def execute(stream, script, timeout=180):
    started = rpc(stream, "guest-exec", {
        "path": "/bin/sh", "arg": ["-ec", script], "capture-output": True})
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        result = rpc(stream, "guest-exec-status", {"pid": started["pid"]})
        if result["exited"]:
            for field in ("out-data", "err-data"):
                print(base64.b64decode(result.get(field, "")).decode(errors="replace"), end="", flush=True)
            if result.get("exitcode"):
                raise RuntimeError(f"Guest command failed with status {result['exitcode']}")
            return
        time.sleep(1)
    raise TimeoutError("Guest command timed out")


if args.scenario == "install":
    if args.disk.exists():
        parser.error("Use a new disk image path for the installer test")
    with args.disk.open("xb") as file:
        file.truncate(32 * 1024**3)
    password = secrets.token_hex(12)
    with tempfile.TemporaryDirectory(prefix="ridge-install-") as directory:
        with boot(Path(directory)) as stream:
            execute(stream, "printf '%s\\n' " + " ".join([password, password, "/dev/vda"])
                    + " | /usr/local/sbin/avalanche-install --disk /dev/vda --user ridger --no-encryption",
                    timeout=650)
    for uefi in (False, True):
        with tempfile.TemporaryDirectory(prefix="ridge-installed-") as directory:
            with boot(Path(directory), installed=True, uefi=uefi) as stream:
                execute(stream, """
test "$(cat /run/avalanche/mode)" = installed
test "$(cat /run/avalanche/slot)" = a
avalanche-update status | grep "confirmed A"
test -e /etc/sudoers.d/80-avalanche-admin
test ! -e /etc/sudoers.d/80-avalanche-live
id ridger
test -d /home/ridger
test "$(stat -c '%u' /home/ridger)" = 1000
grep -F ' / ' /proc/mounts | grep -E 'btrfs.*subvol=/system-a'
grep -F ' /home ' /proc/mounts | grep -E 'btrfs.*subvol=/home'
avalanche-console --text
""")
                print("Installed disk boot passed (" + ("UEFI" if uefi else "BIOS") + ")")
else:
    script = """
test "$(cat /run/avalanche/mode)" = workspace
grep -F 'Persistent home active' /run/avalanche/workspace-status
grep -F ' /home ' /proc/mounts | grep ext4
"""
    marker = "/home/avalanche/.ridge-menu-test"
    if args.scenario == "workspace-write":
        script += f"printf '%s\\n' menu-verified > {marker}\nchown avalanche:avalanche {marker}\nsync\n"
    else:
        script += f'test "$(cat {marker})" = menu-verified\n'
    with tempfile.TemporaryDirectory(prefix="ridge-menu-") as directory:
        with boot(Path(directory), workspace=True) as stream:
            execute(stream, script)
    print(f"Actual firmware workspace menu passed ({'UEFI' if args.uefi else 'BIOS'})")
