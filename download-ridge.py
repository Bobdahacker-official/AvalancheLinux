#!/usr/bin/env python3
"""Fetch Ridge 3.5.1 or join previously downloaded parts in this directory."""
import hashlib
from pathlib import Path
from urllib.request import urlopen

BASE = ("https://media.githubusercontent.com/media/Bobdahacker-official/"
        "AvalancheLinux/74c25cf0a60727e08e7066c53cbea99b0c2ae2c6/downloads/3.5.1/")
ISO = Path("avalanche-ridge-desktop-amd64.iso")
SHA256 = "b20cc1e763a31dab57bcbf22c9867c59ab023842cbaea15580e09e6ec33aa52c"
PARTS = (
    "bf22cbca0d0599b5c8fd1712f1dd24b20974aec589d621b714c6aa7fddd89839",
    "2479cceae4168044c3fa4e6d84b4c7db26b625986599761b945085541d37d5ae",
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
