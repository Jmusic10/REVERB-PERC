"""Genera Assets/ a partir de la imagen de referencia (solo hace falta si cambia el diseño)."""
import sys
from PIL import Image, ImageDraw
im = Image.open(sys.argv[1]).convert("RGB"); src = im.copy(); px = im.load()
# iconos del selector (antes de limpiar)
for i, cy in enumerate([390,443,497,550,602,654,707,759]):
    crop = src.crop((42, cy-23, 112, cy+23)).convert("RGBA"); p = crop.load()
    for y in range(crop.height):
        for x in range(crop.width):
            r,g,b,_ = p[x,y]
            if i == 0: p[x,y] = (255,255,255, max(0,min(255,int((g-30)*1.4))))
            else:      p[x,y] = (r,g,b, max(0,min(255,int((max(r,g,b)-45)*2.2))))
    crop.save(f"Assets/icon{i}.png")
def inpaint(x0,x1,y,):
    a, b = px[x0-1,y], px[x1+1,y]
    for x in range(x0, x1+1):
        t = (x-x0+1)/(x1-x0+2)
        px[x,y] = tuple(int(a[k]*(1-t)+b[k]*t) for k in range(3))
for cx,cy,r in [(x,362,61) for x in (427,608,789,969,1148,1332,1512)]+[(1200,681,53),(1357,681,53),(1554,664,57)]:
    for y in range(cy-r, cy+r+1):
        w = int((r*r-(y-cy)**2)**0.5); inpaint(cx-w, cx+w, y)
for cx,cy,w,h in [(x,475,122,44) for x in (427,608,789,969,1148,1332,1512)]+[(1201,754,108,40),(1358,754,108,40),(1555,741,124,42),(1401,81,326,48)]:
    for y in range(cy-h//2, cy+h//2+1): inpaint(cx-w//2, cx+w//2, y)
d = ImageDraw.Draw(im)
d.rectangle((23,362,297,787), fill=src.getpixel((260,470)))
d.rectangle((420,574,1073,747), fill=(14,14,16))
im.save("Assets/background.png")
