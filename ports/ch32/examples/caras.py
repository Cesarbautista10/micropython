# Caras con emociones. Ctrl-C para salir.
# El dibujo está en modules/rostro.py, que va incluido en el firmware.
#
#   emotion("feliz")   cambia de cara: normal, feliz, enojado, triste,
#                      sorprendido, dormido, aburrido, duda
#   look(x, y)         mira hacia un lado (x: -30 a 30, y: -15 a 15)
#   blink()            parpadea
#   wink(1)            guiña un ojo (0: izquierdo, 1: derecho)
#   nod()  shake()     dice que sí / que no
#   tremble()          tiembla
#   snore()            "Z z z"
from rostro import *
import random

# Una cara propia: color, ojo izquierdo, ojo derecho (None: igual), boca.
# Cada forma: medio ancho, borde superior por fuera y por dentro, curva
# superior, borde inferior, curva inferior, radio x e y de las esquinas.
FACES["travieso"] = ((190, 110, 255), (35, -30, -8, 0, 30, 0, 12, 12), None, SMILE)

ACTIONS = (
    ("feliz", nod),
    ("sorprendido", blink),
    ("duda", shake),
    ("enojado", tremble),
    ("triste", blink),
    ("travieso", wink),
    ("aburrido", blink),
    ("dormido", snore),
)


def idle():
    emotion("normal")
    for _ in range(2):
        look(random.randint(-30, 30), random.randint(-15, 15))
        time.sleep_ms(random.randint(400, 1200))
        blink()


while True:
    for name, action in ACTIONS:
        idle()
        emotion(name)
        time.sleep_ms(600)
        action()
        time.sleep_ms(900)
