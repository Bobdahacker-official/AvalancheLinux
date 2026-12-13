#!/usr/bin/env python3
"""Fetch Ridge 3.4 or join previously downloaded parts in this directory."""
import hashlib
from pathlib import Path
from urllib.request import urlopen

BASE = ("https://media.githubusercontent.com/media/Bobdahacker-official/"
        "AvalancheLinux/ef4d88882501b902fd975966e8d2fdc777a12746/downloads/3.4/")
ISO = Path("avalanche-ridge-desktop-amd64.iso")
SHA256 = "29f5f8d371eeac7de02a039c36a9e73c3b495a2348c0abab962376e3fdb1c899"
PARTS = (
    "c3fe15d4cb7664e654dea9f11845df338313152bd57f010182d166a08d9817a1",
    "2525cf7b3366a87807d4fedfd4e6ddc7f6157d6d1908e49dcaa2b8955fe05f14",
)


def assemble():
    total = hashlib.sha256()
    with ISO.open("xb") as out:
        try:
            for i, expected in enumerate(PARTS):
                name = f"{ISO}.part{i}"
                local = Path(name)
                digest = hashlib.sha256()
                print("Reading" if local.exists() else "Downloading", name, flush=True)
                with (local.open("rb") if local.exists() else urlopen(BASE + name, timeout=120)) as src:
                    for block in iter(lambda: src.read(1024 * 1024), b""):
                        out.write(block)
                        digest.update(block)
                        total.update(block)
                if digest.hexdigest() != expected:
                    raise SystemExit(f"Checksum mismatch for {name}")
            if total.hexdigest() != SHA256:
                raise SystemExit("ISO checksum mismatch")
            out.flush()
        except BaseException:
            out.close()
            ISO.unlink()
            raise
    print("Verified", ISO, SHA256)


if __name__ == "__main__":
    try:
        assemble()
    except FileExistsError:
        raise SystemExit(f"Move the existing {ISO} first.")
    except OSError as error:
        raise SystemExit(str(error))
