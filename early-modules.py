"""Copy the storage and filesystem modules needed before the live root mounts."""
from pathlib import Path
from shutil import copy2
import sys

modules, destination = map(Path, sys.argv[1:3])
requested = sys.argv[3:]
dependency_file = modules / "modules.dep"
dependencies = {}
by_name = {}
for line in dependency_file.read_text().splitlines():
    path, _, deps = line.partition(":")
    dependencies[path] = deps.split()
    by_name[Path(path).name.split(".ko", 1)[0].replace("-", "_")] = path

needed = set()

def require(path):
    if path in needed:
        return
    needed.add(path)
    for dependency in dependencies.get(path, []):
        require(dependency)

for name in requested:
    if path := by_name.get(name):
        require(path)

for path in sorted(needed):
    target = destination / path
    target.parent.mkdir(parents=True, exist_ok=True)
    copy2(modules / path, target)
for name in ("modules.builtin", "modules.builtin.modinfo"):
    file = modules / name
    if file.exists():
        copy2(file, destination / name)
(destination / "modules.dep").write_text("".join(
    f"{path}: {' '.join(dependencies[path])}\n" for path in sorted(needed)
))
