"""Capture fixed-time comparisons from the packaged game. Requires Pillow."""
import argparse
from pathlib import Path
import subprocess

from PIL import Image, ImageChops, ImageDraw

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("game", type=Path, nargs="?", default=root / "dist/Windows/Foldlight/Foldlight.exe")
parser.add_argument("--es", action="store_true")
parser.add_argument("--all-levels", action="store_true")
args = parser.parse_args()
game = args.game.resolve()
out = root / "exports" / ("gles" if args.es else "b")
out.mkdir(parents=True, exist_ok=True)
images = {}


def capture(name, stage, *options):
    command = [str(game), "--stage", str(stage), "--capture", *options]
    if args.es:
        command.append("--es")
    result = subprocess.run(command, cwd=root, check=True, stdout=subprocess.PIPE, timeout=30)
    if b"Saved " not in result.stdout:
        raise RuntimeError(f"Capture failed for {name}")
    image = Image.open(root / f"preview-{stage}.bmp").convert("RGB")
    if image.convert("L").getextrema()[1] < 128:
        raise RuntimeError(f"Blank frame for {name}")
    image.save(out / f"{name}.png")
    images[name] = image
    return result.stdout


def compare(first, second):
    diff = ImageChops.difference(images[first], images[second]).convert("L")
    width, height = diff.size
    histogram = diff.crop((0, height//6, width, height*5//6)).histogram()
    changed = sum(histogram[5:])
    if changed < 100:
        raise RuntimeError(f"No visible change between {first} and {second}")
    print(f"{first} / {second}: {changed} changed pixels in scene")


def sheet(name, items):
    panel = Image.new("RGB", (1440, 580*((len(items)+1)//2)), "#0b1020")
    draw = ImageDraw.Draw(panel)
    for index, (key, title) in enumerate(items):
        left, top = (index % 2)*720, (index//2)*580
        draw.text((left+20, top+10), title, fill="#81e9df", font_size=18)
        panel.paste(images[key].resize((720, 540), Image.Resampling.LANCZOS), (left, top+40))
    panel.save(out / f"{name}.png")


stages = (root / "levels/index.txt").read_text(encoding="utf-8").splitlines()
prism_stage = stages.index("02-prism.txt") + 1
omega_stage = stages.index("20-foldlight-omega.txt") + 1
capture("plain", prism_stage, "--moves", "UUDDRU", "--no-shadows", "--no-bloom")
capture("shadow", prism_stage, "--moves", "UUDDRU", "--no-bloom")
capture("after", prism_stage, "--moves", "UUDDRU")
capture("omega", omega_stage)
capture("turn", omega_stage, "--moves", "F")
capture("studio", 1, "--studio")
capture("glaze", 1, "--studio", "--material", "1")
capture("alloy", 1, "--studio", "--material", "2")
capture("normal", 1, "--studio", "--normals")
capture("wire", 1, "--studio", "--wire")
for pair in [("plain", "shadow"), ("shadow", "after"), ("omega", "turn"),
             ("studio", "glaze"), ("glaze", "alloy"), ("studio", "normal"), ("normal", "wire")]:
    compare(*pair)
sheet("lighting", [("plain", "01   Direct lighting"), ("shadow", "02   Shadow map + PCF"),
                   ("after", "03   Shadows + bloom"), ("turn", "04   Rotated island")])
sheet("model", [("studio", "01   Oak"), ("alloy", "02   Alloy"), ("normal", "03   World normals"),
                ("wire", "04   Triangle edges")])
if args.all_levels:
    for stage in range(1, len(stages)+1):
        capture(f"stage-{stage:02}", stage)
    print(f"{len(stages)} stage captures passed")
