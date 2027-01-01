"""Saves the prototype's four WebP pictures as the PNG files the game reads, without loss, and copies the fifth.

    python pictures.py <prototype folder> <output folder>

Needs Pillow.
"""
import shutil
import sys
from pathlib import Path

from PIL import Image

if len(sys.argv) != 3:
    sys.exit(__doc__)
src, out = map(Path, sys.argv[1:])
out.mkdir(parents=True, exist_ok=True)
for name in ("land", "town", "mask", "far"):
    picture = Image.open(src / f"{name}.webp").convert("RGB")
    target = out / f"372_{name}.png"
    picture.save(target, compress_level=9)
    if Image.open(target).tobytes() != picture.tobytes():
        sys.exit(f"{target} differs from the original")
    print(target.name, *picture.size)
shutil.copy(src / "zones.png", out / "372_zones.png")
