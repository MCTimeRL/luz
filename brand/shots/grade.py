"""HDR screenshots (washed out in SDR) to SDR: deeper blacks, darker mid tones, colour back.
Usage: python grade.py <folder of HDR png>. Writes the graded ingame-*.jpg beside this script."""
import sys
import numpy as np
from pathlib import Path
from PIL import Image

def grade(im, black=0.055, gamma=1.36, sat=1.26):
    a = np.asarray(im).astype(np.float32) / 255.0
    a = np.clip((a - black) / (1 - black), 0, 1) ** gamma
    l = (0.2126 * a[..., 0] + 0.7152 * a[..., 1] + 0.0722 * a[..., 2])[..., None]
    a = np.clip(l + (a - l) * sat, 0, 1)
    a = np.clip((a - 0.5) * 1.05 + 0.5, 0, 1)
    return Image.fromarray((a * 255 + 0.5).astype(np.uint8))

here = Path(__file__).resolve().parent
for src in sorted(Path(sys.argv[1]).glob('ingame-*.png')):
    grade(Image.open(src).convert('RGB')).save(here / (src.stem + '.jpg'), quality=92)
    print(src.name)
