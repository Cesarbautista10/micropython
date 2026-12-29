# MicroPython para CH32V203 (RISC-V)

Port para el **CH32V203F8U6** de WCH: 96 MHz, 20 KB de RAM, 224 KB de flash.

## Compilar

Hace falta [xPack riscv-none-elf-gcc](https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases) en el `PATH` o en `~/.local/opt/xpack-riscv-none-elf-gcc-15.2.0-1/`, y el SDK de WCH. Por defecto el SDK se busca en `../ch32v20x`, junto a la carpeta de `micropython`.

```sh
make -C ../../mpy-cross       # solo la primera vez
make                          # build-CH32V203F8/firmware.bin y firmware.hex
make deploy                   # graba con wlink y un WCH-Link en modo RV
make monitor PORT=/dev/ttyUSB0
```

Otro SDK u otro compilador: `make CH32_SDK=/ruta/EVT/EXAM/SRC CROSS_COMPILE=/ruta/riscv-none-elf-`.

## REPL

USART1 a 115200 8N1: **PA9** (TX) al RX del adaptador, **PA10** (RX) a su TX, y GND común.
Con `mpremote` se copian archivos y se ejecutan programas:

```sh
mpremote connect /dev/ttyUSB0 cp main.py :main.py
mpremote connect /dev/ttyUSB0 run prueba.py
```

`boot.py` y `main.py` se ejecutan al arrancar.

## Periféricos

| Clase | Pines |
|---|---|
| `Pin` | PA0 a PA10, PB0, PB1, PB10, PB11, PB14, PB15 |
| `PWM` | TIM2: PA0 a PA3. TIM3: PA6, PA7, PB0, PB1. TIM1: PA8, PB14, PB15 |
| `ADC` | PA0 a PA7, PB0, PB1, `ADC.CORE_TEMP`, `ADC.CORE_VREF` |
| `UART(2)` | TX = PA2, RX = PA3 (no tolera 5 V) |
| `SPI(1)` | SCK = PA5, MISO = PA6, MOSI = PA7 |
| `SoftI2C`, `SoftSPI` | Cualquiera |
| `Timer`, `WDT` | - |

```python
from machine import Pin, PWM, ADC, SoftI2C, Timer

led = Pin('PA0', Pin.OUT)
Timer(period=500, callback=lambda t: led.toggle())

servo = PWM('PA8', freq=50, duty_ns=1_500_000)
print(ADC('PA1').read_uv())

boton = Pin('PB10', Pin.IN, Pin.PULL_UP)
boton.irq(lambda p: print('pulsado'), Pin.IRQ_FALLING)

i2c = SoftI2C(scl='PB14', sda='PB15')
```

También incluye `neopixel`, `dht`, `framebuf`, `json`, `struct`, `select` y otros: `help('modules')`.

- Los canales PWM de un mismo timer comparten la frecuencia.
- `PAn` y `PBn` comparten línea de interrupción: solo uno de los dos puede usar `irq()`.
- El chip no tiene pull-up en salidas: `SoftI2C` y `OPEN_DRAIN` necesitan resistencias externas.
- PA11 a PA14 no se pueden usar porque comparten pines con SWDIO y SWCLK.

## Pantalla ST7789

El firmware incluye un driver para la TFT de 1.9" (320x170), [st7789.py](modules/st7789.py), y unas caras animadas, [rostro.py](modules/rostro.py). En [examples/](examples/) hay cuatro ejemplos: `pelota.py`, `panel.py`, `ojos.py` y `caras.py`.
Conexión: SCL = PA5, SDA = PA7, CS = PA4, DC = PB0, RES = PB1, BLK y VCC a 3.3 V.

Basta con abrir uno de los ejemplos y ejecutarlo. Para que arranque solo, guardarlo en el chip como `main.py`.

No ejecutar ni copiar al chip los archivos de [modules/](modules/). No hay RAM para compilarlos (`MemoryError`), y una copia en el chip tiene prioridad sobre la del firmware. Tras modificarlos, repetir `make` y `make deploy`.

### En otras placas (ESP32, STM32, RP2040...)

`st7789.py`, `rostro.py` y los ejemplos son Python puro. En una placa con más RAM no hace falta tocar su firmware: copiar `modules/st7789.py` y `modules/rostro.py` al dispositivo, y ajustar allí los pines al principio de `st7789.py`. En el ESP32 los pines son números, por ejemplo `_CS = const(5)`. Si SCL y SDA no están en los pines por defecto del SPI, añadir `sck=Pin(...), mosi=Pin(...)` a la llamada a `SPI`.

## Límites

- Quedan unos 11 KB de RAM para los programas. Un módulo grande puede dar `MemoryError` al importarlo; precompilarlo con `mpy-cross` (`.mpy`) reduce mucho el consumo.
- Los enteros llegan a 64 bits; más allá dan `OverflowError`.
- No están `re`, `collections.deque`, `frozenset`, `asyncio`, `async/await`, `hashlib`, `complex` ni la fecha y hora (`time.time()`).
- Sin `machine.I2C` por hardware, USB, `deepsleep` ni cambio de frecuencia.
- Mientras se borra la flash (unos 16 ms por cada 256 bytes) no se atienden interrupciones, y se puede perder lo que llegue por serie. Ese código se ejecuta desde la RAM ([ch32_flash.c](ch32_flash.c)): la parte lenta de la flash no se puede leer durante un borrado o una escritura.

## Memoria

| Zona | Dirección | Tamaño |
|---|---|---|
| Firmware, parte rápida | `0x08000000` | 64 KB sin ciclos de espera |
| Firmware, parte lenta | `0x08010000` | 136 KB |
| Archivos (LittleFS) | `0x08032000` | 24 KB |

[ch32v20x.ld](ch32v20x.ld) coloca primero las interrupciones, el núcleo del intérprete, el dibujo con `framebuf` y los módulos `st7789` y `rostro`, para que queden en la parte rápida. El compilador de Python y LittleFS van en la lenta, donde cada instrucción cuesta unos 30 ciclos. Medido en la placa, `caras.py` pasa de 5 a 46 fotogramas por segundo solo por este reparto.

La zona del firmware está llena. Para añadir módulos, desactivar otros en [mpconfigport.h](mpconfigport.h) (`framebuf` ocupa 6 KB) o quitar espacio a los archivos en [memory.ld](boards/CH32V203F8/memory.ld).

## Otra placa

Copiar `boards/CH32V203F8/`, ajustar los pines y la memoria, y compilar con `make BOARD=NOMBRE`.
Solo se admite la serie `CH32V20x_D6` (CH32V203x6/x8). El CH32V203RB y el CH32V208 usan otra tabla de interrupciones.
