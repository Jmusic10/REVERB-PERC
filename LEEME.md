# Reverb Perc. — By: Jezoar Martinez

## Compilar en tu PC (Windows 10/11)
1. Instala Visual Studio 2022 Community (carga "Desarrollo para el escritorio con C++"), CMake y Git.
2. En una terminal, dentro de esta carpeta:

       cmake -B build -A x64
       cmake --build build --config Release

   La primera vez descarga JUCE 8.0.4 (necesita internet).
3. Copia la carpeta `build\ReverbPerc_artefacts\Release\VST3\Reverb Perc.vst3`
   a `C:\Program Files\Common Files\VST3\`.

## Compilar sin instalar nada (GitHub Actions)
1. Crea un repositorio en GitHub y sube todo el contenido de esta carpeta, incluida `.github`.
2. Pestaña **Actions** > "Compilar VST3 Windows" > **Run workflow**.
3. Al terminar, descarga el artefacto `ReverbPerc-VST3-Windows`.

## En el DAW
- FL Studio: Options > Manage plugins > Find installed plugins.
- Ableton Live: Preferences > Plug-Ins > activa VST3 y pulsa Rescan.

## Uso
- Perillas: arrastrar; doble clic restablece.
- EQ: los 3 puntos grandes son Low, Mid y High; los 2 pequeños, Low Cut y High Cut.
- TYPE: carga el carácter y sus valores de decay, pre delay, size, damping, difusión y reflexiones.
- Difusión y reflexiones tempranas: clic en las barras rojas de abajo a la izquierda.
- Botón rojo de encendido: bypass.
- Presets propios (.rvperc): `%APPDATA%\JezoarMartinez\ReverbPerc\Presets`.
- MIDI: Program Change 0-20 = presets; CC 20-29 = Mix, Decay, Pre Delay, Size, Damping, Width,
  Level, High Cut, Rate, Depth (el DAW debe enviar MIDI al efecto).

## Proyecto
- `Source/Dsp.h` motor de reverb · `Source/Params.h` parámetros y presets
- `Source/PluginProcessor.*` DAW, estado, MIDI · `Source/PluginEditor.*` interfaz
- Prueba del motor: `g++ -std=c++17 -O2 Tests/dsp_test.cpp -o test && ./test`

El proyecto JUCE está definido en `CMakeLists.txt` (no usa Projucer).
JUCE tiene sus propias condiciones de licencia; revísalas antes de vender el plugin.
