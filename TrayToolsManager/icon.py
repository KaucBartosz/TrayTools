from pathlib import Path
import fitz
from PIL import Image

base = Path(__file__).with_name("TrayTools")
with fitz.open(base.with_suffix(".svg")) as svg:
    pix = svg[0].get_pixmap(matrix=fitz.Matrix(4,4), alpha=True)
    icon = Image.frombytes("RGBa", (pix.width,pix.height), pix.samples).convert("RGBA")
    icon = icon.resize((256,256), Image.Resampling.LANCZOS)
    icon.save(base.with_suffix(".png"))
    icon.save(base.with_suffix(".ico"), sizes=[(n,n) for n in (16,20,24,32,40,48,64,128,256)])
