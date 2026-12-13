#!/usr/bin/python3
"""Install the Ridge 3.5.2 interface in one Plasma account."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile

SOURCE = Path(__file__).resolve().parent
DATA = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share").absolute()
BASE = DATA / "avalanche/interface-3.5.2"
STATE = BASE / "launchers.json"


def atomic(path, data, mode=0o644):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as temp:
        temp.write(data)
        os.fchmod(temp.fileno(), mode)
    os.replace(temp.name, path)


def launcher(entry):
    lines = entry.read_text().splitlines()
    for i, line in enumerate(lines):
        if not line.startswith("Exec="):
            continue
        command, _, arguments = line[5:].partition(" ")
        binary = BASE / "bin" / Path(command).name
        if not binary.is_file():
            raise FileNotFoundError(binary)
        # Escape the desktop-entry string and its quoted Exec argument separately.
        value = str(binary).replace("%", "%%")
        for char in ('\\', '"', '$', '`'):
            value = value.replace(char, '\\' + char)
        value = value.replace('\\', '\\\\')
        lines[i] = ('Exec="' + value + '" ' + arguments).rstrip()
    return ("\n".join(lines) + "\n").encode()


def restore():
    if not STATE.is_file():
        raise SystemExit("No per-user interface update is installed.")
    records = json.loads(STATE.read_text())
    for name, record in records.items():
        dest = DATA / name
        if dest.exists() and hashlib.sha256(dest.read_bytes()).hexdigest() != record["digest"]:
            raise SystemExit(f"Edited since installation. Keep or move {dest} before restoring.")
    for name, record in records.items():
        dest = DATA / name
        if record["original"] is None:
            dest.unlink(missing_ok=True)
        else:
            atomic(dest, bytes.fromhex(record["original"]), record["mode"])
    STATE.unlink()


def install():
    if STATE.exists():
        raise SystemExit("Already installed. Use --restore to return to the previous launchers.")
    if any(c in str(DATA) for c in "\r\n"):
        raise SystemExit("The application directory must be a single line.")
    for src in (SOURCE / "bin").iterdir():
        atomic(BASE / "bin" / src.name, src.read_bytes(), 0o644 if src.suffix == ".py" else 0o755)
    helper = BASE / "libexec/ridge-history"
    helper.parent.mkdir(parents=True, exist_ok=True)
    if not helper.is_symlink():
        helper.symlink_to("/usr/local/libexec/ridge-history")
    outputs = {"applications/" + f.name: launcher(f) for f in (SOURCE / "applications").glob("*.desktop")}
    outputs["color-schemes/Horizon.colors"] = (SOURCE / "Horizon.colors").read_bytes()
    records = {}
    for name, data in outputs.items():
        dest = DATA / name
        if dest.is_symlink():
            raise SystemExit(f"Preserving symbolic link at {dest}")
        records[name] = {"original": dest.read_bytes().hex() if dest.exists() else None,
                         "mode": dest.stat().st_mode & 0o777 if dest.exists() else 0o644,
                         "digest": hashlib.sha256(data).hexdigest()}
    atomic(STATE, json.dumps(records).encode(), 0o600)
    try:
        for name, data in outputs.items():
            atomic(DATA / name, data)
    except OSError:
        for name in list(records):
            dest = DATA / name
            if not dest.exists() or dest.read_bytes() != outputs[name]:
                del records[name]
        atomic(STATE, json.dumps(records).encode(), 0o600)
        restore()
        raise


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--restore", action="store_true")
    opts = parser.parse_args()
    release = platform.freedesktop_os_release()
    if release.get("ID") != "avalanche" or release.get("VERSION_ID") not in ("3.5", "3.5.1", "3.5.2"):
        parser.error("Run this on Avalanche Linux Ridge 3.5.x")
    if os.geteuid() == 0 or platform.machine() != "x86_64":
        parser.error("Use your regular x86-64 Plasma account")
    restore() if opts.restore else install()
    if shutil.which("kbuildsycoca6"):
        subprocess.run(["kbuildsycoca6", "--noincremental"], check=False)
    print("Reopen your apps. Sign out and back in to reload Plasma colors.")
