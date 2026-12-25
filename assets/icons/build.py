"""Build a portable RGBA icon atlas from the vendored SVG sources."""
from pathlib import Path
import io
import sys
import cairosvg
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parent
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
names = ["wifi", "bluetooth", "notification", "sound", "general", "appearance", "display", "privacy"]
tiles = {"wifi": (39, 126, 239), "general": (133, 137, 144), "appearance": (60, 62, 68), "display": (42, 134, 224), "privacy": (45, 126, 217)}
size = 96
atlas = Image.new("RGBA", (size * len(names), size))
for i, name in enumerate(names):
    source = (root / (name + ".svg")).read_bytes()
    if name in tiles:
        # Only the tile background is composed here. The symbol is the original
        # Bootstrap SVG, rasterized in white without redrawing its geometry.
        large = Image.new("RGBA", (size * 2, size * 2))
        ImageDraw.Draw(large).rounded_rectangle((12, 12, 179, 179), radius=40, fill=tiles[name] + (255,))
        icon = large.resize((size, size), Image.Resampling.LANCZOS)
        glyph = Image.open(io.BytesIO(cairosvg.svg2png(bytestring=source.replace(b"currentColor", b"#ffffff"), output_width=52, output_height=52))).convert("RGBA")
        icon.alpha_composite(glyph, (22, 22))
    else:
        icon = Image.open(io.BytesIO(cairosvg.svg2png(bytestring=source, output_width=size, output_height=size))).convert("RGBA")
    assert icon.getbbox(), name
    atlas.alpha_composite(icon, (i * size, 0))
    icon.save(out / (name + ".png"))
atlas.save(out / "atlas.png")
(out / "atlas.rgba").write_bytes(atlas.tobytes())
assert (out / "atlas.rgba").stat().st_size == 96 * 768 * 4
