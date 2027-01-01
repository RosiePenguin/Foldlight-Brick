from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
output = root / "docs"
output.mkdir(exist_ok=True)
cover = Image.new("RGB", (1452, 1092), "#171426")
stages = (root / "levels/index.txt").read_text(encoding="utf-8").splitlines()
for index, name in enumerate(("05-ember-cross.txt", "02-prism.txt", "07-jade-gates.txt", "20-foldlight-omega.txt")):
    stage = stages.index(name) + 1
    with Image.open(root / f"preview-{stage}.bmp") as frame:
        image = frame.convert("RGB")
        if len(image.getcolors(1 << 24)) < 32:
            raise ValueError(f"Check the rendered pixels of stage {stage}")
        image.thumbnail((720, 540), Image.Resampling.LANCZOS)
        cover.paste(image, ((index%2)*732, (index//2)*552))
cover.save(output / "chapters.png", optimize=True)
