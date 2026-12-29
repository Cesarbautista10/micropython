# Pantalla TFT ST7789 de 1.9" (320x170). Python puro: sirve en cualquier placa
# con MicroPython cambiando los pines de abajo (en el ESP32 son números).
#   CH32V203: SCL=PA5  SDA=PA7  CS=PA4  DC=PB0  RES=PB1  BLK=3.3V
#
# Una imagen completa ocupa 108 KB y no cabe en la RAM: se dibuja directamente
# en la pantalla, por zonas.
from machine import Pin, SPI
from micropython import const
import framebuf
import time

_SPI = const(1)  # SCL y SDA van a los pines SCK y MOSI de este SPI
_CS = const("PA4")
_DC = const("PB0")
_RES = const("PB1")

W = 320
H = 170
_Y0 = 35  # el panel usa 170 de las 240 filas de la memoria


def rgb(r, g, b):
    # RGB565 con los bytes ya en el orden que espera la pantalla, para que
    # sirva también en un FrameBuffer
    c = (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3
    return (c & 0xFF) << 8 | c >> 8


BLACK = 0
WHITE = rgb(255, 255, 255)
RED = rgb(255, 0, 0)
GREEN = rgb(0, 255, 0)
BLUE = rgb(0, 0, 255)
YELLOW = rgb(255, 255, 0)
CYAN = rgb(0, 255, 255)
ORANGE = rgb(255, 160, 0)
GRAY = rgb(128, 128, 128)


class ST7789:
    def __init__(self, baudrate=12_000_000):
        self.cs = Pin(_CS, Pin.OUT, value=1)
        self.dc = Pin(_DC, Pin.OUT, value=1)
        res = Pin(_RES, Pin.OUT, value=0)
        self.spi = SPI(_SPI, baudrate, polarity=1, phase=1)
        time.sleep_ms(20)
        res(1)
        time.sleep_ms(120)
        self.cmd(0x11)  # salir de reposo
        time.sleep_ms(120)
        self.cmd(0x3A, b"\x55")  # RGB565
        self.cmd(0x36, b"\x60")  # horizontal
        self.cmd(0x21)
        self.fill(BLACK)
        self.cmd(0x29)  # encender

    def cmd(self, c, data=None):
        self.cs(0)
        self.dc(0)
        self.spi.write(bytes((c,)))
        self.dc(1)
        if data:
            self.spi.write(data)
        self.cs(1)

    def window(self, x, y, w, h):
        # Después hay que enviar w*h píxeles y poner cs a 1
        x1 = x + w - 1
        y += _Y0
        y1 = y + h - 1
        self.cmd(0x2A, bytes((x >> 8, x & 255, x1 >> 8, x1 & 255)))
        self.cmd(0x2B, bytes((y >> 8, y & 255, y1 >> 8, y1 & 255)))
        self.cs(0)
        self.dc(0)
        self.spi.write(b"\x2c")
        self.dc(1)

    def blit(self, buf, x, y, w, h):
        # buf: píxeles RGB565; tiene que caber entero en la pantalla
        self.window(x, y, w, h)
        self.spi.write(buf)
        self.cs(1)

    def fill_rect(self, x, y, w, h, color):
        # Lo que se sale de la pantalla se recorta
        if x < 0:
            w += x
            x = 0
        if y < 0:
            h += y
            y = 0
        w = min(w, W - x)
        h = min(h, H - y)
        if w <= 0 or h <= 0:
            return
        n = w * h
        block = bytes((color & 255, color >> 8)) * min(n, 128)
        self.window(x, y, w, h)
        for _ in range(n // 128):
            self.spi.write(block)
        if n % 128:
            self.spi.write(memoryview(block)[: n % 128 * 2])
        self.cs(1)

    def fill(self, color):
        self.fill_rect(0, 0, W, H, color)

    def rect(self, x, y, w, h, color):
        self.fill_rect(x, y, w, 1, color)
        self.fill_rect(x, y + h - 1, w, 1, color)
        self.fill_rect(x, y, 1, h, color)
        self.fill_rect(x + w - 1, y, 1, h, color)

    def line(self, x0, y0, x1, y1, color):
        dx = abs(x1 - x0)
        dy = -abs(y1 - y0)
        sx = 1 if x0 < x1 else -1
        sy = 1 if y0 < y1 else -1
        e = dx + dy
        while True:
            self.fill_rect(x0, y0, 1, 1, color)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * e
            if e2 >= dy:
                e += dy
                x0 += sx
            if e2 <= dx:
                e += dx
                y0 += sy

    def text(self, s, x, y, color=WHITE, bg=BLACK, scale=1):
        # Letra de 8x8 ampliada scale veces. Solo ASCII: sin tildes ni eñes.
        size = 8 * scale
        glyph = bytearray(8)
        fb = framebuf.FrameBuffer(glyph, 8, 8, framebuf.MONO_HLSB)
        on = bytes((color & 255, color >> 8)) * scale
        off = bytes((bg & 255, bg >> 8)) * scale
        for ch in s:
            if x < 0 or y < 0 or x + size > W or y + size > H:
                break
            fb.fill(0)
            fb.text(ch, 0, 0)
            self.window(x, y, size, size)
            for bits in glyph:
                row = b"".join([on if bits & m else off for m in (128, 64, 32, 16, 8, 4, 2, 1)])
                for _ in range(scale):
                    self.spi.write(row)
            self.cs(1)
            x += size
