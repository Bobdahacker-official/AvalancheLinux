#!/usr/bin/env python3
"""Fetch Ridge 3.5.3 or join previously downloaded parts in this directory."""
import hashlib
from pathlib import Path
from urllib.request import urlopen

BASE = ("https://media.githubusercontent.com/media/Bobdahacker-official/"
        "AvalancheLinux/c2c8fdc2f14484aecb18afde9cc7a5b22e306ac7/downloads/3.5.3/")
ISO = Path("avalanche-ridge-desktop-amd64.iso")
SHA256 = "425a5337f4b6997175c020ae55b9eb9584cad8d2f2b90e11d6c3a70db39b0d06"
PARTS = (
    "35f685e8322b6c8a059c6b9a2bfa93cfb5353caa87651b1054510ea3434ebb51",
    "0630c3c7d6dcdf3c815477074a57dadd91eb4c5fcd454a780231618e22ca23a5",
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
