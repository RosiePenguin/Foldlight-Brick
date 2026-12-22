from pathlib import Path
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parents[1]
output = root / "docs"
output.mkdir(exist_ok=True)
cover = Image.new("RGB", (1452, 1092), "#171426")
stages = (root / "levels/index.txt").read_text(encoding="utf-8").splitlines()
for index, name in enumerate(("01-ember.txt", "02-prism.txt", "03-jade.txt", "04-fold.txt")):
    stage = stages.index(name) + 1
    with Image.open(root / f"preview-{stage}.bmp") as frame:
        image = frame.convert("RGB")
        if len(image.getcolors(1 << 24)) < 32:
            raise ValueError(f"Check the rendered pixels of stage {stage}")
        image.thumbnail((720, 540), Image.Resampling.LANCZOS)
        cover.paste(image, ((index%2)*732, (index//2)*552))
cover.save(output / "chapters.png", optimize=True)

icon = Image.new("RGBA", (512, 512))
draw = ImageDraw.Draw(icon)
draw.rounded_rectangle((10,10,502,502),radius=100,fill="#1a1b39")
draw.polygon([(86,199),(256,108),(426,199),(256,292)], fill="#ffdf85")
draw.polygon([(86,217),(248,306),(248,463),(86,370)], fill="#e87539")
draw.polygon([(264,306),(426,217),(426,370),(264,463)], fill="#b64d42")
draw.line([(121,266),(211,404)], fill="#1a1b39",width=23)
draw.line([(121,354),(211,316)], fill="#1a1b39",width=23)
draw.polygon([(256,29),(309,93),(256,164),(203,93)], fill="#54f8ce",outline="#1a1b39",width=11)
icon.resize((128,128),Image.Resampling.LANCZOS).save(root / "platform/brick/icon.png")
