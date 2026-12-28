# /// script
# requires-python = ">=3.10"
# dependencies = ["pillow", "resvg-py"]
# ///
"""Draws the app icons and the tvOS Top Shelf images from one scene. The scene
shows a fighter from above, climbing to the upper right, with Mach lines
trailing from its nose.

The iOS icon is the whole scene in a square. The tvOS icon is the same scene
at 5:3, with the sky and the Mach lines as the back layer and the fighter as
the front layer. When the icon has focus, tvOS applies its parallax effect to
the two layers. The tvOS Top Shelf images are the scene on a wider canvas.

The script also writes the Contents.json files of both asset catalogs.

After changing this script, run `uv run ios/make-icon.py`."""
import io
import json
from pathlib import Path

import resvg_py
from PIL import Image

IOS_ASSETS = Path(__file__).parent / "Assets.xcassets"
TV_ASSETS = Path(__file__).parent / "AssetsTV.xcassets"

# The scene is 1024 units high in every image. Its width scales with the
# image's aspect ratio.
HEIGHT = 1024

DEFS = """
<defs>
  <radialGradient id="sky" cx="62%" cy="34%" r="85%">
    <stop offset="0" stop-color="#2b5fa8"/>
    <stop offset="0.55" stop-color="#12305f"/>
    <stop offset="1" stop-color="#050d22"/>
  </radialGradient>
  <linearGradient id="hull" x1="0" x2="1">
    <stop offset="0" stop-color="#aeb9c6"/>
    <stop offset="0.5" stop-color="#e9eef3"/>
    <stop offset="1" stop-color="#8d99a8"/>
  </linearGradient>
  <radialGradient id="burn" cx="50%" cy="0%" r="100%">
    <stop offset="0" stop-color="#fff3c2"/>
    <stop offset="0.35" stop-color="#ff9a2e"/>
    <stop offset="1" stop-color="#ff4a12" stop-opacity="0"/>
  </radialGradient>
</defs>"""

# The fighter points up, with its nose at (0, -330). `scene` rotates it toward
# the upper right.
FIGHTER = """
<ellipse cx="-42" cy="330" rx="34" ry="150" fill="url(#burn)"/>
<ellipse cx="42" cy="330" rx="34" ry="150" fill="url(#burn)"/>
<path fill="url(#hull)" d="M0 -330 L22 -262 L40 -180 L74 -150 L84 -70 L300 128
  L300 170 L172 214 L250 286 L250 322 L132 338 L108 300 L64 322 L32 292 L0 304
  L-32 292 L-64 322 L-108 300 L-132 338 L-250 322 L-250 286 L-172 214
  L-300 170 L-300 128 L-84 -70 L-74 -150 L-40 -180 L-22 -262 Z"/>
<path fill="#6f7b8a" d="M58 110 L136 232 L118 262 L52 196 Z
  M-58 110 L-136 232 L-118 262 L-52 196 Z"/>
<path fill="#7c8897" d="M40 -176 L74 -148 L80 -96 L52 -120 Z
  M-40 -176 L-74 -148 L-80 -96 L-52 -120 Z"/>
<path fill="none" stroke="#7c8897" stroke-width="5" d="M0 -120 L0 290"/>
<path fill="#f6a623" d="M0 -268 C22 -240 24 -190 0 -150 C-24 -190 -22 -240 0 -268 Z"/>
<path fill="#fff3c2" opacity="0.7" d="M-4 -256 C-14 -236 -14 -206 -6 -186 C-8 -210 -6 -236 -4 -256 Z"/>"""

# One entry per pair of Mach lines, in the fighter's coordinates:
# - `start`: the y-coordinate on the fighter's axis where both lines begin.
# - `y`: the y-coordinate where the lines reach their full width.
# - `outer`, `inner`: the x-coordinates of the right-hand line's edges at `y`.
# - `opacity`: the opacity of both lines.
MACH_LINES = [
    {"start": -372, "outer": 400, "inner": 372, "y": 380, "opacity": 0.9},
    {"start": -250, "outer": 330, "inner": 312, "y": 470, "opacity": 0.45},
    {"start": -120, "outer": 260, "inner": 248, "y": 560, "opacity": 0.25},
]


def mach_lines():
    """Returns the Mach lines as SVG. Each line widens from a point on the
    fighter's axis to its full width at `y`, then continues at that width past
    the edge of the widest image."""
    paths = []
    for line in MACH_LINES:
        reach = 6
        dx, dy = line["outer"] * reach, (line["y"] - line["start"]) * reach
        width = line["outer"] - line["inner"]
        for side in (1, -1):
            points = [
                (0, line["start"]),
                (side * line["outer"], line["y"]),
                (side * dx, line["start"] + dy),
                (side * (dx - width), line["start"] + dy),
                (side * line["inner"], line["y"]),
            ]
            d = "M" + " L".join(f"{x} {y}" for x, y in points) + " Z"
            paths.append(f'<path fill="#fff" opacity="{line["opacity"]}" d="{d}"/>')
    return "".join(paths)


def scene(width, height, sky=True, fighter=True):
    """Returns the scene as a PIL image of `width` by `height` pixels. Without
    `sky`, the image is transparent around the fighter."""
    units = HEIGHT * width / height
    placed = f'<g transform="translate({units / 2 + 8} 520) rotate(45) scale(1.12)">'
    svg = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {units} {HEIGHT}">{DEFS}'
    if sky:
        svg += f'<rect width="{units}" height="{HEIGHT}" fill="url(#sky)"/>{placed}{mach_lines()}</g>'
    if fighter:
        svg += f"{placed}{FIGHTER}</g>"
    svg += "</svg>"

    png = resvg_py.svg_to_bytes(svg_string=svg, width=width, height=height)
    img = Image.open(io.BytesIO(bytes(png)))
    # App Store validation rejects an icon that has an alpha channel, so
    # `scene` converts the opaque images to RGB.
    return img.convert("RGB") if sky else img


def write_json(path, content):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps({**content, "info": {"author": "xcode", "version": 1}}, indent=2) + "\n")


def write_images(folder, name, sizes, **layers):
    """Writes one image per scale into the image set `folder`, then writes the
    image set's Contents.json. `sizes` maps each scale to a width and height
    in pixels."""
    images = []
    for scale, (width, height) in sizes.items():
        filename = f"{name}@{scale}.png"
        folder.mkdir(parents=True, exist_ok=True)
        scene(width, height, **layers).save(folder / filename)
        images.append({"filename": filename, "idiom": "tv", "scale": scale})
    write_json(folder / "Contents.json", {"images": images})


def write_tv_icon(folder, sizes):
    """Writes a two-layer tvOS icon into the image stack `folder`."""
    layers = {"Front": {"sky": False}, "Back": {"fighter": False}}
    write_json(folder / "Contents.json", {"layers": [{"filename": f"{layer}.imagestacklayer"} for layer in layers]})
    for layer, parts in layers.items():
        write_json(folder / f"{layer}.imagestacklayer/Contents.json", {})
        write_images(folder / f"{layer}.imagestacklayer/Content.imageset", "content", sizes, **parts)


def main():
    write_json(IOS_ASSETS / "Contents.json", {})
    icon = IOS_ASSETS / "AppIcon.appiconset"
    write_json(
        icon / "Contents.json",
        {"images": [{"filename": "icon.png", "idiom": "universal", "platform": "ios", "size": "1024x1024"}]},
    )
    scene(1024, 1024).save(icon / "icon.png")

    write_json(TV_ASSETS / "Contents.json", {})
    brand = TV_ASSETS / "App Icon & Top Shelf Image.brandassets"
    assets = {
        "App Icon - App Store.imagestack": ("primary-app-icon", "1280x768"),
        "App Icon.imagestack": ("primary-app-icon", "400x240"),
        "Top Shelf Image Wide.imageset": ("top-shelf-image-wide", "2320x720"),
        "Top Shelf Image.imageset": ("top-shelf-image", "1920x720"),
    }
    write_json(
        brand / "Contents.json",
        {
            "assets": [
                {"filename": filename, "idiom": "tv", "role": role, "size": size}
                for filename, (role, size) in assets.items()
            ]
        },
    )
    write_tv_icon(brand / "App Icon - App Store.imagestack", {"1x": (1280, 768)})
    write_tv_icon(brand / "App Icon.imagestack", {"1x": (400, 240), "2x": (800, 480)})
    write_images(
        brand / "Top Shelf Image Wide.imageset", "top-shelf-image-wide", {"1x": (2320, 720), "2x": (4640, 1440)}
    )
    write_images(brand / "Top Shelf Image.imageset", "top-shelf-image", {"1x": (1920, 720), "2x": (3840, 1440)})


if __name__ == "__main__":
    main()
