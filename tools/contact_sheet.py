"""Make a labeled contact sheet from PNGs: python contact_sheet.py OUT.jpg COLS THUMB_W img1 img2 ... (globs ok)."""
import sys, glob, os
from PIL import Image, ImageDraw, ImageFont

out, cols, tw = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
files = []
for pat in sys.argv[4:]:
    files += sorted(glob.glob(pat))
if not files:
    sys.exit("no images")
ims = [Image.open(f).convert("RGB") for f in files]
th = int(tw * ims[0].height / ims[0].width)
rows = (len(ims) + cols - 1) // cols
label_h = 26
sheet = Image.new("RGB", (cols * tw, rows * (th + label_h)), (18, 18, 20))
draw = ImageDraw.Draw(sheet)
try:
    font = ImageFont.truetype("segoeui.ttf", 16)
except Exception:
    font = ImageFont.load_default()
for i, (f, im) in enumerate(zip(files, ims)):
    x, y = (i % cols) * tw, (i // cols) * (th + label_h)
    sheet.paste(im.resize((tw, th), Image.LANCZOS), (x, y + label_h))
    draw.text((x + 8, y + 4), os.path.splitext(os.path.basename(f))[0], fill=(230, 230, 230), font=font)
sheet.save(out, quality=90)
print(out, sheet.size)
