"""Kontaktbogen: python werkzeug/blatt.py ordner ziel.png [spalten] [skala]"""
import sys, glob, os, re
from PIL import Image, ImageDraw
d, ziel = sys.argv[1], sys.argv[2]
sp = int(sys.argv[3]) if len(sys.argv) > 3 else 4
sk = float(sys.argv[4]) if len(sys.argv) > 4 else 1
fs = sorted(glob.glob(os.path.join(d, '*.bmp')), key=lambda f: int(re.sub(r'\D', '', os.path.basename(f)) or 0))
w, h = int(320 * sk), int(200 * sk)
bl = Image.new('RGB', (sp * (w + 4), ((len(fs) + sp - 1) // sp) * (h + 16)), (40, 40, 40))
dr = ImageDraw.Draw(bl)
for i, f in enumerate(fs):
    im = Image.open(f).convert('RGB').resize((w, h), Image.NEAREST)
    x, y = (i % sp) * (w + 4), (i // sp) * (h + 16)
    bl.paste(im, (x, y + 14)); dr.text((x + 2, y + 1), os.path.basename(f), fill=(255, 255, 0))
bl.save(ziel)
