"""Boot state and kernel artifacts for Ridge's two installed systems."""
from contextlib import contextmanager
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

BOOT = Path("/boot")
KERNEL = ("vmlinuz-lts", "intel-ucode.img", "amd-ucode.img")
SLOTS = ("a", "b")
ENV = "grub/grubenv"


def run(*argv, **kwargs):
    return subprocess.run(argv, check=True, **kwargs)


def capture(*argv):
    return run(*argv, text=True, stdout=subprocess.PIPE).stdout.strip()


def fsync_dir(path):
    fd = os.open(path, os.O_RDONLY | os.O_DIRECTORY)
    try:
        os.fsync(fd)
    finally:
        os.close(fd)


def uuid(device):
    value = capture("blkid", "-s", "UUID", "-o", "value", device)
    if not re.fullmatch(r"[A-Fa-f0-9-]+", value):
        raise RuntimeError(f"Missing UUID for {device}")
    return value


def fstab(layout, slot):
    if "system" in layout:
        system = layout["system"]
        filesystems = (f"UUID={system} / btrfs subvol=system-{slot},compress=zstd:1 0 0\n"
                       f"UUID={system} /home btrfs subvol=home,compress=zstd:1,nosuid,nodev 0 0\n")
    else:
        filesystems = (f"UUID={layout[slot]} / ext4 defaults 0 1\n"
                       f"UUID={layout['home']} /home ext4 defaults,nosuid,nodev 0 2\n")
    return (
        filesystems
        + f"UUID={layout['boot']} /boot ext4 defaults,nosuid,nodev 0 2\n"
        f"UUID={layout['esp']} /boot/efi vfat noauto,umask=0077 0 0\n"
        "tmpfs /tmp tmpfs mode=1777,nosuid,nodev 0 0\n"
    )


def root_arguments(layout, slot):
    storage = f"avalanche.root={layout['system'] if 'system' in layout else layout[slot]}"
    if "system" in layout:
        storage += f" avalanche.subvolume=system-{slot}"
    if "luks" in layout:
        storage += f" avalanche.luks={layout['luks']}"
    return f"{storage} avalanche.slot={slot}"


def slot_dir(boot, slot):
    return boot / "avalanche" / slot


def grub_menu(layout):
    return (
        "insmod loadenv\n"
        "load_env confirmed pending\n"
        "set default=ridge-a\n"
        "if [ \"$confirmed\" = b ]; then set default=ridge-b; fi\n"
        "set timeout=5\n"
        "set trial=\n"
        "if [ \"$pending\" = a ]; then set trial=a; fi\n"
        "if [ \"$pending\" = b ]; then set trial=b; fi\n"
        "if [ -n \"$trial\" ]; then\n"
        "    set pending=\n"
        "    if save_env pending; then\n"
        "        if [ -f /avalanche/$trial/vmlinuz-lts ]; then set default=ridge-$trial; fi\n"
        "    fi\n"
        "fi\n"
        + "".join(
            f"if [ -f /avalanche/{slot}/vmlinuz-lts ]; then\n"
            f"    menuentry 'Avalanche Linux Ridge ({slot.upper()})' --id ridge-{slot} {{\n"
            f"        search --no-floppy --fs-uuid --set=root {layout['boot']}\n"
            f"        linux /avalanche/{slot}/vmlinuz-lts rdinit=/init "
            f"console=ttyS0,115200 console=tty0 {root_arguments(layout, slot)}\n"
            f"        initrd /avalanche/{slot}/initramfs.gz\n"
            "    }\n"
            "fi\n"
            for slot in SLOTS
        )
    )


def build_boot(root, kernel_source, boot, slot):
    packages = capture("chroot", str(root), "apk", "info", "-L", "linux-lts")
    versions = set(re.findall(r"(?:^|/)lib/modules/([A-Za-z0-9._+-]+)/", packages, re.M))
    if len(versions) != 1:
        raise RuntimeError("Could not identify Linux package modules")
    version = versions.pop()
    if not (root / "lib/modules" / version / "modules.dep").is_file():
        raise RuntimeError(f"Linux {version} is missing its module dependency index")
    parent = boot / "avalanche"
    parent.mkdir(mode=0o755, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=parent) as tmp:
        directory = Path(tmp) / "artifacts"
        directory.mkdir(mode=0o755)
        for name in KERNEL:
            shutil.copyfile(kernel_source / name, directory / name)
        maker = root / "usr/local/libexec/avalanche-boot/make-initramfs.sh"
        with (directory / "initramfs.gz").open("wb", buffering=0) as archive:
            for name in KERNEL[1:]:
                with (directory / name).open("rb") as microcode:
                    shutil.copyfileobj(microcode, archive)
            run(str(maker), str(root), version, stdout=archive)
        os.sync()
        directory.rename(slot_dir(boot, slot))
        fsync_dir(parent)


def write_env(boot, **values):
    path = boot / ENV
    with tempfile.TemporaryDirectory(dir=path.parent) as temporary:
        replacement = Path(temporary) / "grubenv"
        if path.exists():
            shutil.copyfile(path, replacement)
        else:
            run("grub-editenv", str(replacement), "create")
        run("grub-editenv", str(replacement), "set", *(f"{k}={v}" for k, v in values.items()))
        with replacement.open("rb") as file:
            os.fsync(file.fileno())
        replacement.replace(path)
        fsync_dir(path.parent)


def read_env(boot=BOOT):
    return dict(line.split("=", 1) for line in capture("grub-editenv", str(boot / ENV), "list").splitlines())


@contextmanager
def mounted(target, *arguments):
    run("mount", *arguments, str(target))
    try:
        yield
    finally:
        run("umount", str(target))
