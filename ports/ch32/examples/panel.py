# Valor animado, barra y gráfica, como basic/ejemplos/panel.bas. Ctrl-C para salir.
from st7789 import *
import math

lcd = ST7789()
lcd.fill_rect(0, 0, W, 26, rgb(24, 76, 120))
lcd.text("MicroPython", 72, 5, WHITE, rgb(24, 76, 120), 2)
lcd.text("Temperatura", 10, 34, GRAY)

DARK = rgb(50, 54, 80)
n = 0
last = None
while True:
    t = 25 + 15 * math.sin(time.ticks_ms() / 2000)  # aquí iría el sensor
    lcd.text("%4.1f C" % t, 10, 54, RED if t > 35 else CYAN, BLACK, 4)

    w = int(t * 300 / 40)
    lcd.fill_rect(10, 100, w, 10, GREEN)
    lcd.fill_rect(10 + w, 100, 300 - w, 10, DARK)

    x = 10 + 5 * n
    y = 166 - int(t)
    lcd.fill_rect(x, 124, 5, 44, BLACK)
    if n:
        lcd.line(x - 5, last, x, y, YELLOW)
    last = y
    n = (n + 1) % 60
    time.sleep_ms(60)
