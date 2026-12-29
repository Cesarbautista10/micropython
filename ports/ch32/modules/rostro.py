# Caras con emociones para la pantalla ST7789. Este módulo va incluido en el
# firmware del CH32V203 (allí no hay RAM para compilarlo): el programa que se
# ejecuta es examples/caras.py.
#
#   emotion("feliz")   cambia de cara transformando la forma y el color
#   look(x, y)         mira hacia un lado (x: -30 a 30, y: -15 a 15)
#   blink()            parpadea
#   wink(1)            guiña un ojo (0: izquierdo, 1: derecho)
#   nod()  shake()     dice que sí / que no
#   tremble()          tiembla
#   snore()            "Z z z"
from st7789 import *
from array import array
from math import cos, pi, sqrt
import gc

gc.collect()
buf = bytearray(2400)

# 24 MHz. Con cables largos, si aparecen píxeles sueltos, usar ST7789()
lcd = ST7789(24_000_000)

CYAN_ = (56, 234, 240)
RED_ = (255, 84, 84)
BLUE_ = (100, 154, 255)

# Forma: medio ancho, borde superior por fuera y por dentro (hacia la nariz),
# curva superior, borde inferior, curva inferior, radio x e y de las esquinas.
# Las alturas se miden desde el centro de la pantalla: negativo es arriba.
CLOSED = (35, -4, -4, 0, 5, 0, 4, 4)
NO_MOUTH = (0, 45, 45, 0, 45, 0, 0, 0)
SMILE = (21, 31, 31, -15, 38, 12, 3, 3)
OH = (12, 43, 43, 0, 67, 0, 12, 12)

# Emoción: color, ojo izquierdo, ojo derecho, boca
FACES = {
    "normal": (CYAN_, (35, -45, -45, 0, 45, 0, 18, 18), None, NO_MOUTH),
    "feliz": (CYAN_, (39, 2, 2, 35, 22, -41, 5, 5), None, SMILE),
    "enojado": (RED_, (35, -45, -21, 0, 30, 13, 1, 1), None, NO_MOUTH),
    "triste": (BLUE_, (35, -20, -45, 0, 30, 13, 1, 1), None, NO_MOUTH),
    "sorprendido": (CYAN_, (34, -58, -58, 0, 38, 0, 34, 48), None, OH),
    "dormido": (CYAN_, CLOSED, None, NO_MOUTH),
    "aburrido": (CYAN_, (35, -4, -4, 0, 36, 0, 14, 14), None, NO_MOUTH),
    "duda": (CYAN_, (35, -45, -45, 0, 40, 0, 18, 18), (35, -8, -8, 0, 24, 0, 12, 12), NO_MOUTH),
}

M = 13  # puntos del borde superior; otros tantos en el inferior


class Part:
    # a: forma de partida, b: forma final, c: forma dibujada
    def __init__(self, cx):
        self.cx = cx
        self.a, self.b, self.c = [array("h", bytes(4 * M + 4 * M)) for _ in "abc"]
        self.ba, self.bb, self.bc = [array("h", bytes(8)) for _ in "abc"]
        self.old = None  # zona ocupada en la pantalla

    def shape(self, s, side):
        half, outer, inner, ct, bottom, cb, rx, ry = s
        b = self.b
        lo = 999
        hi = -999
        for i in range(M):
            u = -cos(pi * i / (M - 1))
            k = 1 - u * u
            e = abs(half * u) - half + rx
            d = ry * (1 - sqrt(max(0, 1 - (e / rx) ** 2))) if e > 0 else 0
            t = round(outer + (inner - outer) * (1 + side * u) / 2 - ct * k + d)
            v = round(bottom + cb * k - d)
            j = 4 * M - 2 - 2 * i
            b[2 * i] = b[j] = round(half * u)
            b[2 * i + 1] = t
            b[j + 1] = v
            lo = min(lo, t, v)
            hi = max(hi, t, v)
        for i, v in enumerate((-half, lo, half, hi)):
            self.bb[i] = v

    def draw(self, x, y, color):
        x += self.cx
        y += H // 2
        x0, y0, x1, y1 = self.bc
        new = (x + x0, y + y0, x + x1 + 1, y + y1 + 1) if x1 > x0 else None
        old = self.old
        self.old = new
        # Zona que cubre la forma anterior y la nueva
        if new and old:
            x0 = min(old[0], new[0])
            y0 = min(old[1], new[1])
            x1 = max(old[2], new[2])
            y1 = max(old[3], new[3])
        elif new or old:
            x0, y0, x1, y1 = new or old
        else:
            return
        w = x1 - x0
        rows = len(buf) // (2 * w)
        while y0 < y1:
            n = min(rows, y1 - y0)
            fb = framebuf.FrameBuffer(buf, w, n, framebuf.RGB565)
            fb.fill(BLACK)
            if new:
                fb.poly(x - x0, y - y0, self.c, color, True)
            lcd.blit(memoryview(buf)[: 2 * w * n], x0, y0, w, n)
            y0 += n


parts = (Part(100), Part(220), Part(160))
mood = "normal"
px = py = 0
col = CYAN_


def target(left, right, mouth):
    parts[0].shape(left, 1)
    parts[1].shape(right or left, -1)
    parts[2].shape(mouth, 1)


def mix(a, b, c, k):
    for i in range(len(c)):
        c[i] = a[i] + ((b[i] - a[i]) * k >> 8)


def animate(x, y, ms, color=None, morph=True):
    # Lleva posición, forma y color hasta el objetivo en ms milisegundos.
    # Va por tiempo: si un fotograma tarda más, la duración no cambia.
    global px, py, col
    color = color or col
    sx = px
    sy = py
    c0 = col
    changed = [p for p in parts if morph and p.b != p.c]
    for p in changed:
        p.a, p.c = p.c, p.a
        p.ba, p.bc = p.bc, p.ba
    start = time.ticks_ms()
    k = 0
    while k < 256:
        k = min(256, time.ticks_diff(time.ticks_ms(), start) * 256 // ms + 8)
        e = k * k * (768 - 2 * k) >> 16  # arranca y frena suavemente
        px = sx + ((x - sx) * e >> 8)
        py = sy + ((y - sy) * e >> 8)
        col = [c0[i] + ((color[i] - c0[i]) * e >> 8) for i in (0, 1, 2)]
        c = rgb(*col)
        for p in changed:
            mix(p.a, p.b, p.c, e)
            mix(p.ba, p.bb, p.bc, e)
        for p in parts:
            p.draw(px, py, c)


def emotion(name, ms=350):
    global mood
    mood = name
    f = FACES[name]
    target(*f[1:])
    animate(0, 0, ms, f[0])


def look(x, y, ms=300):
    animate(x, y, ms, None, False)


def close(left, right, ms=90, hold=60):
    # Cierra los ojos indicados y los vuelve a abrir
    f = FACES[mood]
    target(CLOSED if left else f[1], CLOSED if right else f[2] or f[1], f[3])
    animate(px, py, ms)
    time.sleep_ms(hold)
    target(*f[1:])
    animate(px, py, ms + 40)


def blink():
    close(True, True)


def wink(side=1):
    close(side == 0, side == 1, 120, 250)


def nod():
    for y in (12, -8, 12, 0):
        look(0, y, 160)


def shake():
    for x in (-24, 24, -24, 0):
        look(x, 0, 180)


def tremble(n=6):
    for i in range(n):
        look(4 if i & 1 else -4, 0, 45)
    look(0, 0, 45)


def snore():
    for x, y, s in ((264, 44, 1), (272, 26, 2), (288, 2, 3)):
        look(0, 4 if s & 1 else 0, 500)
        lcd.text("Z", x, y, rgb(*col), BLACK, s)
    time.sleep_ms(500)
    lcd.fill_rect(264, 2, 48, 50, BLACK)
