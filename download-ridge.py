#!/usr/bin/env python3
"""Fetch Ridge 3.5.2 or join previously downloaded parts in this directory."""
import hashlib
from pathlib import Path
from urllib.request import urlopen

BASE = ("https://media.githubusercontent.com/media/Bobdahacker-official/"
        "AvalancheLinux/fa4d60ca4fa14203227f9ee642baba75e63923c1/downloads/3.5.2/")
ISO = Path("avalanche-ridge-desktop-amd64.iso")
SHA256 = "007228ca4e77153495c37a9fdcde36559656a76a2c5cb4b719c400acb7c0bd9e"
PARTS = (
    "a5b556ac3abeb09a4461e4251af6c423e5632fa2f9fd099198403e522a2988df",
    "5b60aabc5245a46571fd318988b78f325eef6209a44f58f909ab5277cf53ad5b",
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
