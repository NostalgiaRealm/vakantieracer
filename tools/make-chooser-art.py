# SPDX-License-Identifier: GPL-3.0-or-later
"""The pictures of the language screen (source/ui/chooser.js) and the icons, from the game's own menu pictures.

  uv run --no-project --with pillow --with numpy --with scipy python tools/make-chooser-art.py
"""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage

ROOT = Path(__file__).resolve().parent.parent
MENU = ROOT / 'work/files'
OUT = ROOT / 'source/assets/chooser'
OUT.mkdir(parents=True, exist_ok=True)


def read(edition, name):
    return Image.open(MENU / edition / 'menu' / f'{name}.bmp').convert('RGB')


def cut(picture, behind, whole=0):
    """What stands in front of a known background, with its shadow as see-through black."""
    c, b = (np.asarray(i, dtype=float) for i in (picture, behind))
    ratio = ((c + 1) / (b + 1))[..., :2] # the blue of the yellow is almost 0
    difference = np.abs(c - b).max(axis=2)
    even = ratio.max(axis=2) - ratio.min(axis=2)
    solid = (difference > 26) & ((even > 0.16) | (ratio.max(axis=2) < 0.35) | (ratio.min(axis=2) > 1.06) | (np.abs(c - b)[..., 2] > 26))
    solid = ndimage.binary_opening(ndimage.binary_closing(solid, iterations=2), iterations=1)
    # The orange jacket is as the yellow behind it in places: closed further, down to this line only.
    solid[:whole] |= ndimage.binary_closing(solid, iterations=9)[:whole]
    solid = ndimage.binary_fill_holes(solid)
    labels, count = ndimage.label(solid)
    solid = labels == 1 + np.argmax(ndimage.sum(solid, labels, range(1, count + 1)))
    near = ndimage.gaussian_filter(ndimage.binary_dilation(solid, iterations=9).astype(float), 3)
    shadow = np.clip(1 - ratio.mean(axis=2), 0, 0.75) * (difference > 6) * near
    edge = ndimage.gaussian_filter(solid.astype(float), 0.6)
    alpha = np.where(solid, np.maximum(edge, 0.6), shadow)
    rgb = np.where(solid[..., None], c, 0)
    return Image.fromarray(np.dstack([rgb, alpha * 255]).astype('uint8'), 'RGBA')


def save(image, name, scale=2):
    if scale != 1:
        # so that the black of the shadow does not get into the edges
        image = image.convert('RGBa').resize((image.width * scale, image.height * scale), Image.LANCZOS).convert('RGBA')
    image = image.crop(image.getbbox())
    image.save(OUT / f'{name}.webp', quality=88, method=6)
    print(name, image.size, (OUT / f'{name}.webp').stat().st_size)


def wheel(edition):
    """The logo of the show: the round wheel at the top left of the main screen, and its letters that stick out."""
    picture = read(edition, 'mainscre').crop(WHEEL)
    size = picture.size
    big = Image.new('L', (size[0] * 4, size[1] * 4), 0)
    draw = ImageDraw.Draw(big)
    x, y = (CENTRE[0] - WHEEL[0]) * 4, (CENTRE[1] - WHEEL[1]) * 4
    draw.ellipse((x - RADIUS * 4, y - RADIUS * 4, x + RADIUS * 4, y + RADIUS * 4), fill=255)
    mask = np.asarray(big.resize(size, Image.LANCZOS))
    if edition != 'nl': # letters that stick out
        other = np.abs(np.asarray(picture, dtype=int) - np.asarray(read('nl', 'mainscre').crop(WHEEL), dtype=int)).max(axis=2) > 40
        out = ndimage.gaussian_filter(ndimage.binary_closing(other, iterations=1).astype(float), 0.5) * 255
        mask = np.maximum(mask, out.astype('uint8'))
    picture.putalpha(Image.fromarray(mask))
    return picture


def title(text):
    """In the letters of the menu's own font, as on its cards."""
    font = ImageFont.truetype(ROOT / 'build/menu/forms/nl/37818cc75fbaff29', 88)
    image = Image.new('RGBA', (900, 150), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    draw.text((26, 16), text, font=font, fill=(90, 30, 10, 255), stroke_width=5, stroke_fill=(90, 30, 10, 255))
    draw.text((20, 10), text, font=font, fill=(255, 222, 0, 255), stroke_width=4, stroke_fill=(122, 42, 20, 255))
    return image


CENTRE, RADIUS = (92, 93), 76
WHEEL = (CENTRE[0] - 90, CENTRE[1] - 80, CENTRE[0] + 90, CENTRE[1] + 80)

if __name__ == '__main__':
    for edition in ('nl', 'en', 'de'):
        save(wheel(edition), f'{edition}-wheel')
    screen = read('nl', 'characte')
    for edition, car in {'nl': 'car_joh', 'en': 'car_oud', 'de': 'car_hip'}.items():
        x, y = 412, 116 # where the screen shows it
        picture = read('nl', car)
        save(cut(picture, screen.crop((x, y, x + picture.width, y + picture.height))), f'{edition}-car')
    place = (600, 98, 800, 560)
    save(cut(read('nl', 'mainscre').crop(place), read('nl', 'host').crop(place), 250), 'host')
    for edition, text in {'nl': 'Vakantie Racer', 'en': 'Holiday Racer', 'de': 'Urlaubs Raser'}.items():
        save(title(text), f'{edition}-title', 1)
