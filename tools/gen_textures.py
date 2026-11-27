"""Writes Assets/ROOT_RCW/Data/Textures/RCW_DuckLogo_BCR.png (512x256): yellow rubber duck on the black flash drive
body colour. RGB is the colour (the material Color stays white), alpha is roughness. The duck faces +U (plug side).
Usage: python tools/gen_textures.py"""
import pathlib

from PIL import Image, ImageDraw

W, H = 512, 256
S = 4  # supersampling
OUT = pathlib.Path(__file__).resolve().parent.parent / "Assets/ROOT_RCW/Data/Textures"

BODY = (64, 65, 68)  # AER_Plastic_Dark colour x texture detail, sRGB
YELLOW = (242, 200, 30)
ORANGE = (240, 110, 20)
EYE = (10, 10, 10)


def s(v):
    return [int(x * S) for x in v]


img = Image.new("RGB", (W * S, H * S), BODY)
d = ImageDraw.Draw(img)
# body, tail, head, beak, wing line, eye
d.ellipse(s((120, 112, 340, 212)), fill=YELLOW)
d.polygon(s((128, 150, 96, 104, 160, 128)), fill=YELLOW)
d.ellipse(s((280, 52, 380, 152)), fill=YELLOW)
d.polygon(s((372, 96, 424, 108, 372, 124)), fill=ORANGE)
d.arc(s((170, 130, 290, 190)), 200, 330, fill=(205, 165, 20), width=6 * S)
d.ellipse(s((338, 84, 354, 100)), fill=EYE)
img = img.resize((W, H), Image.LANCZOS)

rough = Image.new("L", (W, H), 150)
rgba = img.convert("RGBA")
rgba.putalpha(rough)
OUT.mkdir(parents=True, exist_ok=True)
rgba.save(OUT / "RCW_DuckLogo_BCR.png")
print("wrote RCW_DuckLogo_BCR.png")
