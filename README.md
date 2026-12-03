# GORGE

![GORGE](docs/GORGE_familia.png)

Familia de sintetizadores **VST3 para Windows** con estética 8 bit, inspirados en teclados clásicos de KORG.
Cada plugin es un teclado completo: se toca desde un controlador MIDI, desde Ableton o directamente
con el mouse / el teclado de la compu sobre el teclado en pantalla.

| Plugin | Inspirado en | Carácter | Voces |
|---|---|---|---|
| **GORGE M1** | M1 | Workstation digital: piano house, órgano, pads, campanas | 16 |
| **GORGE MS-20** | MS-20 | Mono analógico sucio, filtro HP + LP con saturación | mono / 8 |
| **GORGE POLY-6** | Polysix | Poli analógico, ensemble, PWM, arpegiador | 6 |
| **GORGE 01W** | 01/W | Digital, FM / waveshaping, pianos eléctricos y campanas | 16 |

> Los sonidos se generan por síntesis (no usan samples de KORG). "KORG", "M1", "MS-20", "Polysix" y "01/W"
> son marcas de sus dueños y se mencionan solo como referencia.

## Instalar

1. Entrá a la pestaña **Actions** del repo → último build verde → bajá **GORGE-Windows-VST3**
   (o la sección **Releases** si se publicó una versión).
2. Descomprimí y copiá las carpetas `*.vst3` de `VST3/` a
   `C:\Program Files\Common Files\VST3\`
3. En Ableton Live: **Preferencias → Plug-ins → Usar carpeta de sistema VST3: ON → Volver a escanear**.
4. Los vas a encontrar en **Plug-ins → Galan → GORGE …**. Arrastralos a una pista MIDI.

En `Standalone/` también hay versiones `.exe` para tocarlos sin abrir Ableton.

## Qué tiene cada uno

- **Teclado en pantalla** de 4 octavas (clic = nota; más abajo en la tecla = más velocity).
- **Teclado de la compu**: `A W S E D F T G Y H U J K O L P ;` = notas, `Z` / `X` = octava.
  (Hacé clic en el plugin primero. Si Ableton se come las teclas, apagá su "Teclado MIDI de la computadora".)
- **Ruedas de PITCH y MOD** (también responden al pitch bend y CC1 de tu controlador).
- **OCT − / OCT +**, **HOLD** (sustain; con el arpegiador funciona como latch) y **PÁNICO** (corta todo).
- **Osciladores**: 2 osciladores (SAW / SQR / TRI / SINE / NOISE), sub-oscilador, ancho de pulso, FM con envolvente.
- **Filtro**: HP + LP con resonancia, envolvente, seguimiento de teclado, drive y pendiente 12/24 dB.
- **Dos envolventes ADSR**, **LFO** (pitch, filtro, PWM), modo **POLY / MONO / LEGATO** con glide.
- **Efectos**: chorus/ensemble, delay ping-pong y reverb.
- **Arpegiador** UP / DOWN / UP-DN / RAND / ORDEN, 1/4 a 1/32 (con tresillos), 1-4 octavas, gate y latch,
  sincronizado al tempo de Ableton.
- **8 presets** por modelo (flechas junto a la pantalla). Todos los parámetros se pueden automatizar
  y se guardan con el proyecto de Ableton.
- Se puede agrandar o achicar la ventana desde la esquina.

## Compilar

Cada push a `main` compila automáticamente en GitHub Actions (Windows, Visual Studio, x64).
Para publicar una versión: crear un tag `v1.0.0` y pushearlo.

A mano (Windows, con Visual Studio 2022 y CMake):

```
cmake -S . -B build -A x64
cmake --build build --config Release
```

## Estructura

```
Source/
  Model.cpp/.h          datos de cada modelo: nombre, color, voces y presets
  Parameters.cpp/.h     todos los parámetros
  PluginProcessor.*     MIDI, arpegiador, motor y efectos
  PluginEditor.*        interfaz
  DSP/                  motor de síntesis, arpegiador, efectos
  UI/                   fuente pixel y controles 8 bit
tests/RenderTest.cpp    test offline (renderiza presets y saca una captura de la UI)
```

Hecho con [JUCE 8](https://juce.com) (licencia AGPLv3 / comercial: si algún día se venden, revisar la licencia de JUCE).
