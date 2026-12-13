#!/usr/bin/env python3
"""Fetch Ridge 3.5 or join previously downloaded parts in this directory."""
import hashlib
from pathlib import Path
from urllib.request import urlopen

BASE = ("https://media.githubusercontent.com/media/Bobdahacker-official/"
        "AvalancheLinux/63e832a93c82836440f5a44edd95ec34f84b303c/downloads/3.5/")
ISO = Path("avalanche-ridge-desktop-amd64.iso")
SHA256 = "6e0a3bdae962e56d1f9d7e5b2835d34c9b7a04d13843b71494763271a614b9f5"
PARTS = (
    "8fbacfbc9c3849c8c48c4e8c56681901b5585379b57264fd3facc578b1af31d8",
    "9e48c3e9db1fea0e41cac3635c1a1234e95ebbe1ca2ea4ecbab0e0ee15c5bbc6",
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
