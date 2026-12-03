"""Puts each design's screens on one board: Home large, the other screens below."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

here = Path(__file__).parent
img = here / "images"
designs = [
    ("a-spotlight", "A  ·  SPOTLIGHT", "v2's game page becomes Home: Play front and centre, cards and other TRG projects below"),
    ("b-rail", "B  ·  COMMAND RAIL", "A left rail with every section one press away; setup steps live in the rail"),
    ("c-cinema", "C  ·  CINEMATIC", "Logo, one big Play and a dock; settings and projects slide over the art"),
]
W, pad = 1920, 40
bold = ImageFont.truetype("C:/Windows/Fonts/bahnschrift.ttf", 54)
reg = ImageFont.truetype("C:/Windows/Fonts/segoeui.ttf", 30)
lab = ImageFont.truetype("C:/Windows/Fonts/segoeuib.ttf", 24)
for key, title, sub in designs:
    shots = [p for p in sorted(img.glob(f"{key}-*.png"))]
    order = ["home", "install", "shaders", "settings", "projects"]
    shots.sort(key=lambda p: order.index(p.stem.split("-")[-1]))
    rest = shots[1:]
    tw = (W - pad * (len(rest) + 1)) // len(rest)
    th = tw * 1080 // 1920
    head = 150
    hw = W - 2 * pad
    hh = hw * 1080 // 1920
    H = head + hh + pad + 44 + th + pad
    board = Image.new("RGB", (W, H), (9, 12, 18))
    d = ImageDraw.Draw(board)
    d.text((pad, 34), title, font=bold, fill=(255, 255, 255))
    d.text((pad, 98), sub, font=reg, fill=(160, 172, 188))
    board.paste(Image.open(shots[0]).convert("RGB").resize((hw, hh), Image.LANCZOS), (pad, head))
    y = head + hh + pad
    for i, p in enumerate(rest):
        x = pad + i * (tw + pad)
        d.text((x, y), p.stem.split("-")[-1].upper(), font=lab, fill=(63, 209, 122))
        board.paste(Image.open(p).convert("RGB").resize((tw, th), Image.LANCZOS), (x, y + 44))
    out = here / f"board-{key}.png"
    board.save(out)
    print(out.name, board.size)
