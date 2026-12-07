# HYDRO

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Platform: ESP32](https://img.shields.io/badge/platform-ESP32-green.svg)](#hardware)
[![Framework: Arduino](https://img.shields.io/badge/framework-Arduino-teal.svg)](https://www.arduino.cc/)

**Español** · [English](README.en.md)

![Vista previa de las expresiones de HYDRO](docs/preview.png)

*Vista previa de los estados de expresión, generada con la misma geometría de
ojos que usa el sketch.*

HYDRO es un pequeño compañero animado inspirado en EMO para el ESP32 y una
pantalla OLED SSD1306 de 128x64. Su cara es deliberadamente minimalista: dos
ojos grandes sin pupilas, con burbujas de agua subiendo por los bordes de la
pantalla. Parpadea, guiña un ojo, mira alrededor, cambia de expresión, emite
pequeños sonidos con un buzzer pasivo, muestra ojos de corazón cuando lo
acarician y se echa una siesta después de un rato sin atención.

El SSD1306 es monocromo, así que los ojos se dibujan en blanco en lugar del cian
de EMO.

> Inspirado por EMO de Living.AI. Este es un proyecto independiente de hobby,
> no está afiliado a Living.AI.

## Características

- Cinco estados de ánimo —**Chill**, **Happy**, **Curious**, **Sleepy** y
  **Excited**— mezclados con interpolación suave campo a campo.
- Parpadeos, guiños, dobles parpadeos, cambios de mirada, inclinación, balanceo
  y destellos.
- Ojos de corazón, corazones flotantes y un escalofrío alegre al acariciarlo.
- Secuencia de arranque animada y no bloqueante: los ojos se abren desde una
  línea, parpadean y muestran el logo.
- Melodías no bloqueantes en un buzzer pasivo, con el estado de silencio
  guardado en flash.
- Sueño en dos fases: ojos adormilados, luego cerrados y `z`s flotantes, con la
  pantalla atenuada a los 20 segundos.
- Burbujas de agua subiendo por ambos bordes de la pantalla.
- Entrada de botón con antirrebote para pulsación corta y larga.
- Consola serie para probar cada comportamiento sin tocar el hardware.
- Sin esperas bloqueantes en la animación, el audio ni la entrada.

## Hardware

| Pieza           | Pin del ESP32 | Notas                                       |
| --------------- | ------------- | ------------------------------------------- |
| OLED SDA        | GPIO 21       | Datos I2C                                   |
| OLED SCL        | GPIO 22       | Reloj I2C                                   |
| OLED VCC / GND  | 3V3 / GND     | Alimenta la pantalla a 3.3 V                |
| Buzzer +        | GPIO 25       | Buzzer pasivo; la otra pata a GND           |
| Botón           | GPIO 0        | A GND; se activa la resistencia pull-up     |

Usa un buzzer **pasivo** (el sketch lo excita con una onda cuadrada). Todas las
tierras deben ser comunes. GPIO 0 también es el pin de configuración del modo de
arranque del ESP32, así que evita mantener pulsado el botón mientras reinicias o
flasheas la placa.

## Puesta en marcha

Probado con el core de ESP32 para Arduino **3.3.12**, Adafruit GFX Library
**2.0.0** y Adafruit SSD1306 **2.5.18**.

### Arduino IDE

1. Instala el [paquete de placas ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
   en el Arduino IDE.
2. Instala estas librerías desde el **Administrador de librerías**:
   - Adafruit GFX Library
   - Adafruit SSD1306
3. Clona o descarga este repositorio. El sketch vive en la carpeta `HYDRO/`, que
   ya tiene el nombre correcto para `HYDRO.ino`, así que el ZIP de GitHub
   funciona tal cual (aunque se llame `HYDRO-main` o similar).
4. Abre `HYDRO/HYDRO.ino`, selecciona tu placa ESP32 (por ejemplo **ESP32 Dev
   Module**) y el puerto, y pulsa **Upload**.

> Arduino exige que la carpeta que contiene un sketch tenga el mismo nombre que
> el archivo `.ino`. GitHub añade el sufijo `-main` a los ZIP descargados, por
> eso el sketch está dentro de su propia carpeta `HYDRO/`. Así el nombre siempre
> coincide y no hay que renombrar nada.

La dirección de la pantalla se detecta al arrancar (0x3C y luego 0x3D). El
sketch usa la librería `Preferences` del core de ESP32 para recordar el estado
de silencio entre reinicios.

### Arduino CLI

Ejecuta estos comandos desde la raíz del repositorio:

```bash
arduino-cli core install esp32:esp32 \
  --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "Adafruit GFX Library" "Adafruit SSD1306"

# Compila y sube la carpeta del sketch HYDRO/ (cambia COM3 por tu puerto).
arduino-cli compile --fqbn esp32:esp32:esp32 --upload -p COM3 HYDRO
```

En Windows, añade la ubicación de Arduino CLI al `PATH` o llama al ejecutable
con su ruta completa.

### Después de flashear

Abre el **Monitor Serie a 115200 baudios**. Deberías ver:

```
HYDRO ready. Type ? for commands.
```

Escribe `?` para ver el estado actual o usa cualquiera de los comandos de abajo.

## Controles

- **Pulsación corta**: acariciar a HYDRO (lo despierta si está dormido).
- **Mantener unos 0.9 s**: silenciar o activar el sonido del buzzer.

### Comandos serie

Abre el Monitor Serie a **115200 baudios** y envía un solo carácter:

| Tecla | Acción                  |
| ----- | ----------------------- |
| `p`   | Acariciar               |
| `b`   | Parpadear               |
| `w`   | Guiñar un ojo           |
| `m`   | Cambiar de estado       |
| `s`   | Dormir / despertar      |
| `v`   | Silenciar / activar     |
| `?`   | Mostrar estado          |

## Comportamiento

- Dos ojos grandes, redondeados y sin pupilas que se transforman suavemente
  entre expresiones.
- **Chill**: cápsulas neutras con pequeños cambios de mirada.
- **Happy**: arcos gruesos y cerrados, como una sonrisa.
- **Curious**: un ojo pequeño y algo entornado y otro grande, con inclinación.
- **Sleepy**: ojos medio cerrados, mirada hacia abajo y una `z` flotante.
- **Excited**: ojos más grandes, balanceo rápido y destellos.
- **Acariciado**: ojos de corazón, corazones flotantes y un escalofrío alegre.
- **Dormido**: ojos cerrados y relajados, `z`s flotantes lentas y pantalla
  atenuada.
- Guiños, dobles parpadeos y sacudidas rápidas de mirada ocasionales.
- Las burbujas de agua suben por ambos bordes y se ralentizan mientras duerme.
- Cuatro minutos sin interacción hacen que HYDRO se duerma.
- Un pequeño icono de silencio permanece visible cuando el sonido está apagado.

## Cómo funciona

La cara es un pequeño sistema de animación, no un conjunto de dibujos fijos.
Cada expresión es un `EyeStyle` (ancho, alto, radio de esquina, párpados
superior e inferior, inclinación, curvatura de ojo cerrado, desplazamientos).
Cambiar de estado solo cambia el estilo objetivo; `Face::update()` interpola
todos los campos, así que las transiciones son suaves incluso entre formas muy
distintas. Los parpadeos y guiños se superponen como cierre extra de los
párpados, por eso funcionan en todos los estados.

La capa de comportamiento es una máquina de estados (`Boot` → `Awake` →
`Dozing` → `Asleep`). Las marcas de tiempo de interacción, los temporizadores de
estado y la reproducción de melodías se controlan con `millis()` y
comparaciones seguras frente al desbordamiento, así que nada bloquea el bucle de
render.

## Estructura del repositorio

| Ruta                            | Responsabilidad                                      |
| ------------------------------- | ---------------------------------------------------- |
| `HYDRO/HYDRO.ino`               | `setup()` / `loop()`, pantalla y cableado I2C        |
| `HYDRO/Config.h`                | Pines, tiempos, geometría de ojos, opciones          |
| `HYDRO/Animation.h`             | Easing, suavizado, parpadeo y números aleatorios     |
| `HYDRO/Melody.*`                | Notas y reproductor no bloqueante del buzzer         |
| `HYDRO/Button.*`                | Entrada con antirrebote para pulsación corta/larga   |
| `HYDRO/Face.*`                  | Presets de expresión, transformación y dibujo        |
| `HYDRO/Companion.*`             | Máquina de estados, sonido, persistencia y serie     |
| `docs/preview.png`              | Vista previa usada en este README                    |
| `.github/workflows/compile.yml` | Compilación automática en cada push                  |
| `README.en.md`                  | Documentación en inglés                              |

## Personalización

- **Pines, tiempos, geometría**: edita `HYDRO/Config.h`. El tamaño de los ojos,
  la separación y el radio de las esquinas están ahí, junto con los FPS y el
  tiempo de sueño.
- **Expresiones**: edita `Face::styleFor()` en `HYDRO/Face.cpp`. Los números son
  píxeles y fracciones; por ejemplo, `topLid = 0.5` cierra la mitad superior de
  un ojo y `bend` controla la curva de un ojo cerrado.
- **Melodías**: edita los arrays de `Note` en `HYDRO/Melody.cpp`. Las notas están
  nombradas al principio del archivo (`C5`, `E6`, ...), y una frecuencia de `0`
  es un silencio.
- **Burbujas**: ajusta `kBubbles` al principio de `HYDRO/Face.cpp`.
- **Comandos serie**: pon `cfg::kEnableSerialCommands` a `false` para una
  compilación de producción más pequeña.

## Solución de problemas

- **Pantalla en blanco**: revisa SDA/SCL, la alimentación a 3.3 V y la dirección
  (0x3C o 0x3D). HYDRO pita una vez por segundo si no encuentra el panel.
- **No hay sonido**: el buzzer debe ser pasivo, no activo. Mantén pulsado el
  botón para comprobar que HYDRO no está silenciado; el ajuste se recuerda.
- **El botón no hace nada**: GPIO 0 es el pin de arranque. No mantengas el botón
  pulsado mientras reinicias o subes el sketch.
- **La subida falla con "Failed to connect"**: mantén pulsado el botón de GPIO 0
  cuando empiece la subida, o baja la velocidad a 115200 baudios. Si tu placa
  tiene un botón **BOOT** dedicado, mantenlo pulsado, pulsa **EN**, suelta
  **EN** y luego suelta **BOOT**.
- **"Sketch file is not in a folder named HYDRO" o "missing main file"**: abre
  `HYDRO/HYDRO.ino` desde dentro del repositorio. No abras el `.ino` directamente
  desde un ZIP ni lo muevas fuera de su carpeta `HYDRO/`.
- **El Arduino IDE se queja del nombre de la carpeta**: asegúrate de abrir
  `HYDRO/HYDRO.ino`, no una copia del `.ino` suelto.

## Contribuir

Las issues y pull requests son bienvenidas. Mantén el sketch compilando con
`--warnings all`, respeta el estilo de 2 espacios y menciona en qué placa lo
probaste. El workflow de GitHub Actions compila el proyecto en cada push.

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all HYDRO
```

## Licencia

Publicado bajo la licencia MIT. Consulta [LICENSE](LICENSE).

## Agradecimientos

- [EMO](https://living.ai/) de Living.AI por la inspiración de la cara
  minimalista.
- Adafruit por las librerías GFX y SSD1306.
