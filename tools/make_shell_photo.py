#!/usr/bin/env python3
"""make_shell_photo.py PHOTO OUT_GFX_SHELL_DIR - the console background (conback.bmp) and the
menu / pause menu background (splash.bmp) from one photo (data/media/menu_photo.webp).
1920x1080: the photo whole at full height in the middle, the sides filled with a blurred,
widened copy of it; darkened so the console text and the menu items stay readable (the
console more: its text runs over the whole picture)."""
import sys, os
from PIL import Image, ImageFilter, ImageEnhance
src, out = sys.argv[1], sys.argv[2]
W, H = 1920, 1080
p = Image.open(src).convert('RGB')
fg = p.resize((round(p.width * H / p.height), H), Image.LANCZOS)
bg = p.resize((W, round(p.height * W / p.width)), Image.LANCZOS)
bg = bg.crop((0, (bg.height - H) // 2, W, (bg.height - H) // 2 + H)).filter(ImageFilter.GaussianBlur(28))
bg = ImageEnhance.Brightness(bg).enhance(0.45)
canvas = bg.copy()
# soft edges where the photo meets the blur
mask = Image.new('L', fg.size, 255)
edge = 60
for x in range(edge):
    v = int(255 * x / edge)
    for xx in (x, fg.width - 1 - x):
        mask.paste(v, (xx, 0, xx + 1, H))
canvas.paste(fg, ((W - fg.width) // 2, 0), mask)
for name, k in (('splash.bmp', 0.72), ('conback.bmp', 0.5)):
    ImageEnhance.Brightness(canvas).enhance(k).save(os.path.join(out, name))
    print(os.path.join(out, name))
