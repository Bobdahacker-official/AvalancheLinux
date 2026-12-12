"""Manage owner-signed UKIs and one-shot UEFI boot selections."""
from contextlib import contextmanager
import json
import os
from pathlib import Path
import re
import shutil
import tempfile

from avalanche_slots import BOOT, SLOTS, capture, fsync_dir, mounted, root_arguments, run, slot_dir, uuid

ESP = BOOT / "efi"
CONFIG = BOOT / "avalanche/secure.json"
KEYDIR = Path("/etc/avalanche/secure-boot")
KEY = KEYDIR / "owner.key"
CERT = KEYDIR / "owner.pem"
LOADER = {slot: rf"\EFI\Avalanche\ridge-{slot}.efi" for slot in SLOTS}


def variables():
    output = capture("efibootmgr", "--verbose")
    fields = dict(re.findall(r"^(BootOrder|BootNext):\s*([0-9a-fA-F,]+)$", output, re.M))
    order = fields.get("BootOrder", "").upper().split(",")
    if not all(re.fullmatch(r"[0-9A-F]{4}", entry) for entry in order):
        raise RuntimeError("The firmware did not return a valid boot order")
    entries = dict((number.upper(), description) for number, description in
                   re.findall(r"^Boot([a-fA-F0-9]{4})\*?\s+(.+)$", output, re.M))
    return order, fields.get("BootNext", "").upper(), entries


def get_config():
    if not CONFIG.exists():
        return None
    data = json.loads(CONFIG.read_text())
    if (set(data) != set(SLOTS) or len(set(data.values())) != len(SLOTS) or
            not all(isinstance(entry, str) and re.fullmatch(r"[0-9A-F]{4}", entry)
                    for entry in data.values())):
        raise ValueError("Invalid Ridge UEFI slot configuration")
    return data


def validate_entries(config, entries):
    for slot, entry in config.items():
        if LOADER[slot].casefold() not in entries.get(entry, "").casefold():
            raise RuntimeError(f"UEFI entry {entry} no longer points to Ridge slot {slot.upper()}")


def state(config):
    order, one_shot, entries = variables()
    validate_entries(config, entries)
    slots = {entry: slot for slot, entry in config.items()}
    confirmed = next((slots[entry] for entry in order if entry in slots), None)
    return {"confirmed": confirmed, "pending": slots.get(one_shot, "")}


def clear_trial(config):
    _, one_shot, entries = variables()
    validate_entries(config, entries)
    if one_shot in config.values():
        run("efibootmgr", "--delete-bootnext")
    elif one_shot:
        raise RuntimeError("Another operating system already has a one-time UEFI boot scheduled")


def confirm(config, slot):
    clear_trial(config)
    order, _, entries = variables()
    validate_entries(config, entries)
    order = [config[slot], *(entry for entry in order if entry not in config.values())]
    run("efibootmgr", "--bootorder", ",".join(order))


def trial(config, slot):
    clear_trial(config)
    run("efibootmgr", "--bootnext", config[slot])


def signed_image(slot):
    return ESP / "EFI/Avalanche" / f"ridge-{slot}.efi"


@contextmanager
def system_esp(layout):
    if ESP.is_mount():
        source = capture("findmnt", "-n", "-o", "SOURCE", "--mountpoint", str(ESP))
        if uuid(source) != layout["esp"]:
            raise RuntimeError("A different EFI partition is mounted at /boot/efi")
        yield
    else:
        ESP.mkdir(exist_ok=True)
        with mounted(ESP, "-t", "vfat", "-o", "umask=0077", capture("blkid", "-U", layout["esp"])):
            yield


def write_uki(layout, slot):
    artifacts = slot_dir(BOOT, slot)
    path = signed_image(slot)
    path.parent.mkdir(parents=True, exist_ok=True)
    args = "rdinit=/init console=ttyS0,115200 console=tty0 " + root_arguments(layout, slot)
    with tempfile.TemporaryDirectory(prefix="ridge-uki-", dir="/run") as tmp:
        built = Path(tmp) / "ridge.efi"
        run("ukify", "--linux", str(artifacts / "vmlinuz-lts"), "--initrd",
            str(artifacts / "initramfs.gz"), "--cmdline", args,
            "--secureboot-private-key", str(KEY), "--secureboot-certificate", str(CERT),
            "--signtool", "sbsign", "--output", str(built), "build")
        run("sbverify", "--cert", str(CERT), str(built))
        with tempfile.NamedTemporaryFile(dir=path.parent, prefix=".ridge-", delete=False) as target:
            pending = Path(target.name)
            try:
                with built.open("rb") as source:
                    shutil.copyfileobj(source, target)
                target.flush()
                os.fsync(target.fileno())
                pending.replace(path)
                fsync_dir(path.parent)
            finally:
                pending.unlink(missing_ok=True)


def register(slot, disk, part):
    _, _, before = variables()
    run("efibootmgr", "--create-only", "--disk", disk, "--part", part,
        "--label", f"Avalanche Ridge Secure {slot.upper()}", "--loader", LOADER[slot])
    _, _, after = variables()
    added = set(after) - set(before)
    if len(added) != 1:
        raise RuntimeError("Could not identify the new Secure Boot entry")
    return added.pop()


def store(config):
    with tempfile.NamedTemporaryFile(dir=CONFIG.parent, mode="w", delete=False) as target:
        pending = Path(target.name)
        try:
            json.dump(config, target, sort_keys=True)
            target.write("\n")
            target.flush()
            os.fsync(target.fileno())
            pending.replace(CONFIG)
            fsync_dir(CONFIG.parent)
        finally:
            pending.unlink(missing_ok=True)
