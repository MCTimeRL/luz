"""The renderer's backgrounds: brand\\shots\\*.jpg (graded in-game screenshots) at 2560x1440 in build\\brand\\bg.
The street shot loses its bottom third, where the game's subtitles are."""
from pathlib import Path
from PIL import Image

repo = Path(__file__).resolve().parents[2]
out = repo / 'build/brand/bg'
out.mkdir(parents=True, exist_ok=True)
for src in sorted((repo / 'brand/shots').glob('ingame-*.jpg')):
    im = Image.open(src).convert('RGB')
    if src.stem == 'ingame-1-street':
        im = im.crop((0, 0, round(im.width * 0.8535), round(im.height * 0.8535)))
    im.resize((2560, 1440), Image.LANCZOS).save(out / f'{src.stem}-1440.png')
    print(src.stem)
