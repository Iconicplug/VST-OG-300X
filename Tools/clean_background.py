"""Genera Assets/background.png: elimina perillas, palancas, LEDs encendidos y textos dinámicos."""
import cv2, numpy as np
img = cv2.imread('Tools/original_design.jpg')
mask = np.zeros(img.shape[:2], np.uint8)
knobs = [(128,248,43),(128,377,38),(128,504,38),(403,377,42),(403,504,37),(403,631,37),
         (674,248,43),(674,377,38),(674,504,37),(674,631,37),(786,631,26),
         (948,248,43),(948,377,38),(1112,248,43),(1112,377,38),(1112,504,37),(1112,631,37)]
for x,y,r in knobs: cv2.circle(mask,(x,y),r,255,-1)
for x,y in [(128,630),(403,246),(514,631),(786,504),(948,505),(948,630),(1222,377),(1222,504)]:
    cv2.rectangle(mask,(x-12,y-28),(x+12,y+28),255,-1)
for x,y in [(220,227),(271,227),(514,567),(948,442),(948,567),(1222,298),(1014,743)]:
    cv2.circle(mask,(x,y),12,255,-1)
for x in (843,1171): cv2.rectangle(mask,(x-18,732),(x+18,754),255,-1)
out = cv2.inpaint(img, mask, 6, cv2.INPAINT_TELEA)
grain = np.random.default_rng(3).normal(0,3.0,img.shape[:2])[...,None]
out = np.where(mask[...,None]>0, np.clip(out+grain,0,255), out).astype(np.uint8)
# textos/medidores dinámicos: se rellenan con el color del propio panel
def flat(x0,y0,x1,y1,sx,sy):
    out[y0:y1,x0:x1] = np.median(img[sy-2:sy+3,sx-2:sx+3].reshape(-1,3),axis=0)
flat(420,36,732,68, 720,40)       # nombre del preset
flat(1027,32,1126,70, 1134,51)    # medidores
flat(1212,34,1285,69, 1214,36)    # texto MIDI/AUDIO TRACKING
cv2.imwrite('Assets/background.png', out)
