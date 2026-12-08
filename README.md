# Akuaverb

Plugin de reverb (VST3, AU en macOS y Standalone) hecho con JUCE 8.

## Sonido

Reverb de red de retardos realimentados (FDN) de 8 líneas con matriz de Hadamard:

pre-delay → difusión (4 allpass por canal) → FDN con modulación y damping → low cut → ancho M/S → mix (equal-power)

## Parámetros

| Control   | Rango            | Qué hace                                              |
|-----------|------------------|-------------------------------------------------------|
| Pre-delay | 0–200 ms         | Tiempo antes de que empiece la reverb                 |
| Size      | 50–200 %         | Escala el largo de las líneas (tamaño de la sala)     |
| Decay     | 0.2–20 s         | RT60 en graves/medios                                 |
| Damping   | 1–20 kHz         | Agudos en la cola: más bajo = cola más oscura         |
| Low Cut   | 20–1000 Hz       | Pasa-altos sobre la señal húmeda                      |
| Mod       | 0–100 %          | Modulación de las líneas (cola más suave y viva)      |
| Diffusion | 0–100 %          | Densidad del ataque de la reverb                      |
| Width     | 0–100 %          | Ancho estéreo de la señal húmeda                      |
| Mix       | 0–100 %          | Seco/húmedo                                           |

## Compilar

Requiere CMake 3.22+, un compilador C++17 y conexión a internet (descarga JUCE 8.0.4 la primera vez).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Akuaverb_VST3
```

- Windows: Visual Studio 2022. El VST3 queda en `build/Akuaverb_artefacts/Release/VST3/`; cópialo a `C:\Program Files\Common Files\VST3\`.
- macOS: Xcode. También hay target `Akuaverb_AU`. Copia a `~/Library/Audio/Plug-Ins/VST3/` o `.../Components/`.
- Linux: instala antes las dependencias de JUCE (`libasound2-dev libfreetype-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libgl1-mesa-dev`, etc.).
- El target `Akuaverb_Standalone` sirve para probarlo sin DAW.

## Probar solo el motor DSP (sin JUCE)

```bash
g++ -std=c++17 -O2 -o dsp_test test/dsp_test.cpp && ./dsp_test
```

Comprueba RT60 vs. el control Decay, estabilidad con decay de 20 s, ausencia de NaN, mix 0 % transparente y varias frecuencias de muestreo.

## Estructura

- `Source/AkuaverbDSP.h`: motor de reverb, sin dependencias.
- `Source/PluginProcessor.*`: parámetros (APVTS), mono/estéreo, estado.
- `Source/PluginEditor.*`: interfaz con 9 perillas.
