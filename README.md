# TIT CLIP

**Download all TIT Audio plugins / Descarga todos los plugins de TIT Audio: <https://tit-audio.github.io/>**

Free and open source clipper (VST3, AU on macOS, VST3 on Linux) with two modes. Clipping has no attack or release: it is a fixed curve applied sample by sample, so oversampling (up to 16x) is what keeps aliasing down.
Clipper gratuito y de código abierto con dos modos. El recorte no tiene ataque ni liberación: es una curva fija aplicada muestra a muestra, así que el sobremuestreo (hasta 16x) es lo que reduce el aliasing.

## Modes / Modos

| Mode / Modo | What it does / Qué hace |
|---|---|
| **ANALOG** | Smooth clipping curve with a slight difference between the positive and negative half-waves. Unity gain, no colour, below 60 % of the threshold; the output never goes above the threshold. Raise IN to drive the signal into the curve. / Curva suave con una ligera diferencia entre semiondas positiva y negativa. Ganancia 1 y sin color por debajo del 60 % del umbral; la salida no pasa del umbral. Sube IN para empujar la señal contra la curva. |
| **DIGITAL** | **Hard**, **Normal** (reshapes the whole range) and **Pro** (SATURATOR raises the level and squeezes the top range, so signal is louder for the same peak). Optional CEILING after the output gain. / **Hard**, **Normal** (remodela todo el rango) y **Pro** (SATURATOR sube el nivel y comprime la parte alta, así suena más fuerte con el mismo pico). CEILING opcional tras la ganancia de salida. |

Controls shared by both modes: IN (general input, −20…+20 dB, before everything; it works as the drive; Autogain listens before it), AUTOGAIN (matches the output level to the input level; it listens before Drive/Input and the Output knob stays on top, as in TIT COMP), THRESHOLD/CLIP LEVEL (−32…0 dB), OUTPUT (±12 dB), OVERSAMPLING (Off, 2x, 4x, 8x, 16x; the plugin reports its latency to the host). A graph shows the transfer curve with the current settings.
Controles comunes: IN (entrada general, hace de drive), THRESHOLD/CLIP LEVEL, OUTPUT, OVERSAMPLING (el plugin informa de su latencia al host). Una gráfica muestra la curva de transferencia con los ajustes actuales.

## Honest limits / Límites

- Both curves were measured from the outside (level ramps through an offline render, one curve per setting) and are close, not identical, to the processors that inspired them. The Classic and Pro shapes are fitted formulas that follow the measured points; Saturator values in between were interpolated.
- Las dos curvas se han medido desde fuera (rampas de nivel con render offline, una curva por ajuste) y quedan cerca, no idénticas, de los procesadores que las inspiran. Las formas Classic y Pro son fórmulas ajustadas a los puntos medidos; los valores intermedios de Saturator están interpolados.
- Not measured: how the original ceiling behaves exactly (here it is a plain clamp after the output gain) and the behaviour of the output knob in the analog mode (assumed to be a gain after the curve).
- The window is resizable (the background is never stretched or moved). Presets: Preset button, top right (save, load, delete, choose the one the plugin starts with, and "Colours" to change the colour of the IN/OUT bars, the GR bar and the curve line (white by default); the colours are remembered).
- Tested offline (curves against the measurements, gains, ceiling). Only tested on Windows by the author, if at all; macOS and Linux builds are made by GitHub Actions and are untested.

## Build

CMake + JUCE 8 (downloaded automatically). Every push to `main` builds all systems and updates the Release.

License: AGPLv3.
