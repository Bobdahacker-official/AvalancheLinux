"""Copy the Alpine ELF dependency closure for cryptsetup into early userspace."""
from pathlib import Path
import re
from shutil import copy2
import subprocess
import sys

tree, archive = map(Path, sys.argv[1:])
library_dirs = ("lib", "usr/lib")
candidates = ("sbin/cryptsetup", "usr/sbin/cryptsetup")
binary = next((tree / name for name in candidates if (tree / name).is_file()), None)
if binary is None:
    raise SystemExit("cryptsetup is missing from the system root")
copied = set()


def copy(source, destination):
    if destination in copied:
        return
    copied.add(destination)
    while source.is_symlink():
        target = Path(source.readlink())
        source = tree / target.relative_to("/") if target.is_absolute() else source.parent / target
    source = source.resolve(strict=True)
    if not source.is_relative_to(tree):
        raise ValueError(f"Library outside the system root: {source}")
    target = archive / destination
    target.unlink(missing_ok=True)
    copy2(source, target)
    elf = subprocess.run(("readelf", "-dW", source), check=True, stdout=subprocess.PIPE, text=True).stdout
    for name in re.findall(r"Shared library: \[([^/\]]+)\]", elf):
        library = next((tree / directory / name for directory in library_dirs
                        if (tree / directory / name).is_file()), None)
        if library is None:
            raise ValueError(f"Missing {name} required by {source.name}")
        copy(library, f"lib/{name}")


copy(binary, "sbin/cryptsetup")
