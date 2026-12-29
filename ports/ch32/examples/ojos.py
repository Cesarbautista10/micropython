# Ojos animados que miran a los lados y parpadean. Ctrl-C para salir.
#
# Para que sea fluido no se borra la pantalla: cada ojo se compone en la RAM,
# por franjas, y solo se envía la zona que ocupaba antes más la que ocupa ahora.
from st7789 import *
import gc
import random

# 24 MHz. Con cables largos, si aparecen píxeles sueltos, usar ST7789()
lcd = ST7789(24_000_000)

BG = BLACK
EYE = rgb(50, 230, 240)

EYE_W = 64
EYE_H = 88
GAP = 120
R = 18
FRAME = 20  # ms por fotograma

CX = W // 2
CY = H // 2

gc.collect()
buf = bytearray(1200)
px = py = 0  # posición y altura dibujadas
ph = EYE_H


def face(dx, dy, h=EYE_H):
    global px, py, ph
    # Zona que cubre el ojo anterior y el nuevo
    x0 = min(px, dx)
    w = EYE_W + abs(dx - px)
    y = dy - h // 2
    old = py - ph // 2
    y0 = min(y, old)
    y1 = max(y + h, old + ph)

    r = min(R, (h - 1) // 2)
    x = dx - x0
    xr = x + EYE_W - 1 - r
    left = CX - GAP // 2 - EYE_W // 2 + x0
    rows = len(buf) // (2 * w)
    while y0 < y1:
        n = min(rows, y1 - y0)
        fb = framebuf.FrameBuffer(buf, w, n, framebuf.RGB565)
        t = y - y0
        b = t + h - 1 - r
        fb.fill(BG)
        fb.rect(x + r, t, EYE_W - 2 * r, h, EYE, True)
        fb.rect(x, t + r, EYE_W, h - 2 * r, EYE, True)
        if t + r >= 0:
            fb.ellipse(x + r, t + r, r, r, EYE, True)
            fb.ellipse(xr, t + r, r, r, EYE, True)
        if b < n:
            fb.ellipse(x + r, b, r, r, EYE, True)
            fb.ellipse(xr, b, r, r, EYE, True)
        # Los dos ojos son iguales: la misma franja sirve para ambos
        part = memoryview(buf)[: w * n * 2]
        lcd.blit(part, left, CY + y0, w, n)
        lcd.blit(part, left + GAP, CY + y0, w, n)
        y0 += n
    px = dx
    py = dy
    ph = h


def frame(x, y, h=EYE_H):
    # Dibuja y espera lo que falte, para que el ritmo sea constante
    t = time.ticks_ms()
    face(x, y, h)
    time.sleep_ms(max(0, FRAME - time.ticks_diff(time.ticks_ms(), t)))


def look(tx, ty, steps=16):
    # Arranca y frena suavemente
    x = px
    y = py
    for i in range(1, steps + 1):
        k = i * i * (3 * steps - 2 * i)
        d = steps**3
        frame(x + (tx - x) * k // d, y + (ty - y) * k // d)


def blink():
    for h in (76, 58, 38, 20, 6):
        frame(px, py, h)
    time.sleep_ms(60)
    for h in (20, 38, 58, 76, EYE_H):
        frame(px, py, h)


face(0, 0)
while True:
    look(random.randint(-30, 30), random.randint(-15, 15))
    time.sleep_ms(random.randint(700, 2500))
    blink()
