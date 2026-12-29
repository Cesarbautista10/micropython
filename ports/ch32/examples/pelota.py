# Pelota que rebota, como basic/ejemplos/pelota.bas. Ctrl-C para salir.
from st7789 import *

lcd = ST7789()
lcd.rect(0, 0, W, H, GRAY)

# La pelota lleva un margen negro de 3 píxeles que borra la posición anterior,
# así que no parpadea.
R = 8
D = 2 * R + 1 + 6
ball = bytearray(D * D * 2)
framebuf.FrameBuffer(ball, D, D, framebuf.RGB565).ellipse(D // 2, D // 2, R, R, ORANGE, True)

x, y, dx, dy = 40, 40, 3, 2
while True:
    if not 1 <= x + dx <= W - 1 - D:
        dx = -dx
    if not 1 <= y + dy <= H - 1 - D:
        dy = -dy
    x += dx
    y += dy
    lcd.blit(ball, x, y, D, D)
    time.sleep_ms(15)
