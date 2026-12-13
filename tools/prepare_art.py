#!/usr/bin/env python3
"""Turns the 16 painted concept illustrations into the game's art assets (assets/art/).

Usage (from the repository root):
    D:/tools/artvenv/Scripts/python.exe tools/prepare_art.py [source dir]

The source dir defaults to "../OOP Game Designs" next to the repository (01-hiep-si-thep.png ... 16-run-session.png,
2672x3568 PNG, see art-bible.md there). Rerunning overwrites every output, so the assets can always be rebuilt.

One-time setup, everything on drive D: (nothing is installed on C:):
    python -m venv D:/tools/artvenv
    set PIP_CACHE_DIR=D:/tools/pip-cache
    D:/tools/artvenv/Scripts/python.exe -m pip install "rembg[cpu]" pillow numpy
The background-removal model (birefnet-general-lite, ~220 MB) is downloaded on the first run into U2NET_HOME,
which this script points at D:/tools/u2net unless the variable is already set.

Outputs:
- assets/art/figures/*.png: battle figures cut out with a transparent background (rembg + BiRefNet), trimmed to
  the figure and fitted into 560x640 px. The game also builds a white silhouette of these for the hit flash.
  hero (01), enemy_slime_small (02), enemy_cultist (03), enemy_goblin_scout (04: only the front goblin of the
  pair, mirrored so it faces the hero), enemy_poison_mage (05), enemy_dark_knight (06), enemy_dark_lord and
  enemy_dark_lord_phase2 (07: left and right half of the diptych).
- assets/art/*.png: item/system pictures.
  card_back (08, cut out), relic_generic (09) and potion_generic (10) as round soft-edged medallions,
  menu_duel_left / menu_duel_right (11: the knight and the beast halves of the duel, soft edges),
  stage_medallion (15) and journal (16) as soft-vignette crops.
  12, 13 and 14 are not used by the game.
Every PNG is quantised to a 256-colour palette with alpha (dithered) and saved optimised; the script prints
the size of each file and the total.
"""
import os
import sys
from pathlib import Path

os.environ.setdefault("U2NET_HOME", "D:/tools/u2net")

import numpy as np  # noqa: E402
from PIL import Image, ImageChops, ImageDraw, ImageFilter  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets" / "art"
FIGURE_BOX = (560, 640)  # max width, max height of a battle figure
MASK_WORK_HEIGHT = 1784  # the segmentation runs at half the source height (the model works at 1024 anyway)

# Front goblin of 04-goblin-trinh-sat.png, in source pixels: everything left of the second goblin plus the
# front goblin's right fist and dagger, minus the second goblin's boot that shows between his legs.
GOBLIN_KEEP = [(300, 1450), (1450, 1450), (1450, 1540), (1396, 1670), (1412, 1850), (1432, 1960), (1436, 2100),
               (1488, 2210), (1548, 2300), (1612, 2314), (1680, 2354), (1700, 2450), (2036, 2254), (2076, 2274),
               (1724, 2582), (1700, 2634), (1604, 2642), (1580, 2850), (1710, 2970), (1710, 3250), (300, 3250)]
GOBLIN_DROP = [(1240, 2954), (1396, 2946), (1404, 3086), (1236, 3094)]

_session = None


def session():
    global _session
    if _session is None:
        from rembg import new_session
        _session = new_session("birefnet-general-lite")
    return _session


def model_mask(image):
    """Raw foreground mask (mode L) of an RGB image from the model, at the image's size."""
    from rembg import remove
    scale = MASK_WORK_HEIGHT / image.height
    small = image.resize((max(1, round(image.width * scale)), MASK_WORK_HEIGHT), Image.LANCZOS) if scale < 1 else image
    return remove(small, session=session(), only_mask=True).convert("L").resize(image.size, Image.LANCZOS)


def keep_main_parts(mask, share=0.02):
    """Drops specks: only connected parts with at least `share` of the largest part's area survive."""
    small = mask.resize((mask.width // 4, mask.height // 4), Image.BILINEAR)
    solid = np.asarray(small) > 40
    height, width = solid.shape
    labels = np.zeros(solid.shape, np.int32)
    sizes = [0]
    for y, x in zip(*np.nonzero(solid)):
        if labels[y, x]:
            continue
        label = len(sizes)
        labels[y, x] = label
        stack = [(y, x)]
        count = 0
        while stack:
            cy, cx = stack.pop()
            count += 1
            for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
                if 0 <= ny < height and 0 <= nx < width and solid[ny, nx] and not labels[ny, nx]:
                    labels[ny, nx] = label
                    stack.append((ny, nx))
        sizes.append(count)
    sizes = np.array(sizes)
    keep = sizes >= share * sizes.max()
    keep[0] = False
    region = Image.fromarray((keep[labels] * 255).astype(np.uint8), "L").filter(ImageFilter.MaxFilter(5))
    return ImageChops.multiply(mask, region.resize(mask.size, Image.BILINEAR))


def subject_mask(image, upper=None):
    """Soft foreground mask (mode L) of an RGB image, at the image's size.

    `upper` = height of an extra pass over the top of the picture only: the model misses thin raised parts (the
    boss's sword arm) on the whole figure but finds them when they fill more of the frame. The two masks are
    merged by maximum, the extra one faded out over its last 300 rows.
    """
    mask = model_mask(image)
    if upper is not None:
        top = np.asarray(model_mask(image.crop((0, 0, image.width, upper))), dtype=np.float32)
        fade = np.clip((upper - 1 - np.arange(upper, dtype=np.float32)) / 300.0, 0.0, 1.0)[:, np.newaxis]
        merged = np.asarray(mask, dtype=np.float32).copy()
        merged[:upper] = np.maximum(merged[:upper], top * fade)
        mask = Image.fromarray(merged.astype(np.uint8), "L")
    # Drop the faint haze the model leaves on the vignette, keep the soft edge of the figure itself.
    values = np.asarray(mask, dtype=np.float32) / 255.0
    values = np.clip((values - 0.08) / 0.84, 0.0, 1.0)
    return keep_main_parts(Image.fromarray((values * 255.0 + 0.5).astype(np.uint8), "L"))


def resize_rgba(image, size):
    """Resize with premultiplied alpha, so transparent pixels do not bleed dark fringes into the edge."""
    return image.convert("RGBa").resize(size, Image.LANCZOS).convert("RGBA")


def fit(image, box):
    scale = min(box[0] / image.width, box[1] / image.height, 1.0)
    return resize_rgba(image, (max(1, round(image.width * scale)), max(1, round(image.height * scale))))


def cutout(image, keep=None, drop=None, upper=None, soft_right=0):
    """Figure cut out of its background, trimmed to its bounding box (+ a small margin).

    `soft_right` fades the mask out over that many pixels at the right border, where a crop of the diptych cuts
    the figure's cape with a straight line.
    """
    mask = subject_mask(image, upper)
    if soft_right > 0:
        ramp = np.clip((image.width - 1 - np.arange(image.width, dtype=np.float32)) / soft_right, 0.0, 1.0)
        mask = Image.fromarray((np.asarray(mask, dtype=np.float32) * ramp[np.newaxis, :]).astype(np.uint8), "L")
    if keep is not None:
        region = Image.new("L", image.size, 0)
        draw = ImageDraw.Draw(region)
        draw.polygon(keep, fill=255)
        if drop is not None:
            draw.polygon(drop, fill=0)
        region = region.filter(ImageFilter.GaussianBlur(2))
        mask = ImageChops.multiply(mask, region)
    rgba = image.convert("RGBA")
    rgba.putalpha(mask)
    left, top, right, bottom = mask.point(lambda v: 255 if v > 12 else 0).getbbox()
    pad = 12
    return rgba.crop((max(0, left - pad), max(0, top - pad), min(image.width, right + pad), min(image.height, bottom + pad)))


def soft_mask(size, shape, feather):
    """Alpha mask: 'round' = disc, 'rect' = rounded rectangle; `feather` = fraction of the short side that fades."""
    w, h = size
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    nx = (xx + 0.5) / w * 2.0 - 1.0
    ny = (yy + 0.5) / h * 2.0 - 1.0
    if shape == "round":
        dist = np.sqrt(nx * nx + ny * ny)  # 1 at the inscribed circle
        edge = 1.0 - dist
    else:
        # Signed distance to a rounded rectangle (normalised units), positive inside.
        corner = 0.35
        qx = np.abs(nx) - (1.0 - corner)
        qy = np.abs(ny) - (1.0 - corner)
        outside = np.sqrt(np.maximum(qx, 0) ** 2 + np.maximum(qy, 0) ** 2) + np.minimum(np.maximum(qx, qy), 0)
        edge = corner - outside
    t = np.clip(edge / feather, 0.0, 1.0)
    t = t * t * (3.0 - 2.0 * t)  # smoothstep
    return Image.fromarray((t * 255.0 + 0.5).astype(np.uint8), "L")


def vignette_crop(image, box, size, shape, feather, side_fade=None):
    """Crop (fractions of the source), resize, then fade the edges to transparent."""
    w, h = image.size
    crop = image.crop((round(box[0] * w), round(box[1] * h), round(box[2] * w), round(box[3] * h))).convert("RGBA")
    crop = crop.resize(size, Image.LANCZOS)
    mask = soft_mask(size, shape, feather)
    if side_fade is not None:
        # Extra linear fade towards one side ('left'/'right'), over `width` of the picture.
        direction, width = side_fade
        ramp = np.clip(np.linspace(0.0, 1.0, size[0]) / width, 0.0, 1.0)
        if direction == "right":
            ramp = ramp[::-1]
        ramp = ramp * ramp * (3.0 - 2.0 * ramp)
        values = np.asarray(mask, dtype=np.float32) * ramp[np.newaxis, :]
        mask = Image.fromarray(values.astype(np.uint8), "L")
    crop.putalpha(mask)
    return crop


def save(image, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    # 256 colours + alpha with Floyd-Steinberg dithering: roughly a third of the true-colour size, no banding
    # visible at game scale.
    image.quantize(colors=256, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.FLOYDSTEINBERG).save(
        path, optimize=True)
    return path.stat().st_size


def main():
    source = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT.parent / "OOP Game Designs"
    if not (source / "01-hiep-si-thep.png").exists():
        sys.exit(f"concept art not found in {source}")

    def load(name):
        return Image.open(source / name).convert("RGB")

    outputs = {}
    figures = OUT / "figures"
    for name, file in [("hero", "01-hiep-si-thep.png"), ("enemy_slime_small", "02-slime-nho.png"),
                       ("enemy_cultist", "03-cultist.png"), ("enemy_poison_mage", "05-phap-su-doc-duoc.png"),
                       ("enemy_dark_knight", "06-hiep-si-hac-am.png")]:
        outputs[figures / f"{name}.png"] = fit(cutout(load(file)), FIGURE_BOX)
    goblin = cutout(load("04-goblin-trinh-sat.png"), GOBLIN_KEEP, GOBLIN_DROP)
    outputs[figures / "enemy_goblin_scout.png"] = fit(goblin.transpose(Image.Transpose.FLIP_LEFT_RIGHT), FIGURE_BOX)
    lord = load("07-chua-te-hac-am.png")
    # The diptych's black divider runs over x = 1335..1357.
    outputs[figures / "enemy_dark_lord.png"] = fit(cutout(lord.crop((0, 0, 1335, lord.height)), soft_right=90), FIGURE_BOX)
    phase2 = cutout(lord.crop((1357, 0, lord.width, lord.height)), upper=1900, soft_right=90)
    outputs[figures / "enemy_dark_lord_phase2.png"] = fit(phase2, FIGURE_BOX)

    outputs[OUT / "card_back.png"] = fit(cutout(load("08-the-bai.png")), (384, 384))
    outputs[OUT / "relic_generic.png"] = vignette_crop(load("09-di-vat.png"), (0.12, 0.136, 0.88, 0.705), (320, 320),
                                                       "round", 0.16)
    outputs[OUT / "potion_generic.png"] = vignette_crop(load("10-binh-thuoc.png"), (0.06, 0.14, 0.94, 0.80), (320, 320),
                                                        "round", 0.16)
    duel = load("11-combatant.png")
    outputs[OUT / "menu_duel_left.png"] = vignette_crop(duel, (0.0, 0.17, 0.5, 0.86), (440, 822), "rect", 0.34,
                                                        ("right", 0.40))
    outputs[OUT / "menu_duel_right.png"] = vignette_crop(duel, (0.5, 0.17, 1.0, 0.86), (440, 822), "rect", 0.34,
                                                         ("left", 0.40))
    outputs[OUT / "stage_medallion.png"] = vignette_crop(load("15-stage-node.png"), (0.12, 0.04, 0.96, 0.96), (300, 438),
                                                         "rect", 0.22)
    outputs[OUT / "journal.png"] = vignette_crop(load("16-run-session.png"), (0.0, 0.16, 1.0, 0.93), (400, 410),
                                                 "rect", 0.22)

    total = 0
    for path, image in outputs.items():
        size = save(image, path)
        total += size
        print(f"{path.relative_to(ROOT).as_posix():48s} {image.width:4d}x{image.height:<4d} {size / 1024:7.1f} KB")
    print(f"total {total / 1024 / 1024:.2f} MB")


if __name__ == "__main__":
    main()
