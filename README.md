# LaMusicaEsDeRuzVocal

Plugin VST3 gratuito que reproduce el sonido de la cadena vocal de Ruz, en un solo plugin con interfaz analogica en negro y plateado (placa de metal cepillado, tornillos, perillas con anillo de puntos, botones cuadrados con LED y medidor VU de aguja).

## Qué incluye (en el orden de la cadena)
1. **Compresor Push** (carácter del CLA Guitars)
2. **Corte de medios (CLEAN)**: opcional, apagado por defecto
3. **Cuerpo y brillo** (curva del OTT)
4. **Compresor 4:1** (VC 76) con recorte suave de picos (Maximizer)
5. **Espacio**: eco de 300 ms, reverb larga y ancha, shimmer de octava arriba
6. **Graves**: control de graves bajo 92 Hz (C6) y refuerzo (Bass Punch)
7. **Limpieza**: pasa-altos 75 Hz y pasa-bajos 15 kHz (24 dB/oct)
8. **Multibanda**: 5 bandas
9. **Salida**: volumen, techo y limitador

Cada etapa se activa o se ajusta por separado. Programas incluidos: *Mi cadena*, *Mi cadena (salida -1.6 dB)*, *Sin espacio*, *Medios cortados (CLEAN)*, *Solo limpieza*.
El Auto-Tune no va incluido: ponlo antes del plugin. La entrada puede ser mono o estéreo y la salida es estéreo. Latencia: ~1.5 ms (se informa al DAW).

## Cómo compilarlo
**Opción A (sin instalar nada): GitHub Actions**
1. Sube esta carpeta a un repositorio de GitHub.
2. En la pestaña *Actions*, abre la ejecución "Compilar VST3 (Windows)" y descarga el archivo `LaMusicaEsDeRuzVocal-VST3-Windows`.

**Opción B: en tu PC con Windows** (Visual Studio 2022 con "Desarrollo para el escritorio con C++" y CMake)
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
El resultado queda en `build/LaMusicaEsDeRuzVocal_artefacts/Release/VST3/`.

## Instalar
Copia la carpeta `LaMusicaEsDeRuzVocal.vst3` a `C:\Program Files\Common Files\VST3` y vuelve a escanear plugins en tu DAW.

## Probar el motor sin DAW
`Tools/test_chain.cpp` procesa un WAV con la cadena:
```
g++ -O2 -std=c++17 -o test_chain Tools/test_chain.cpp
./test_chain entrada.wav salida.wav
```

## Licencia
AGPL-3.0 (ver `LICENSE`). JUCE se usa bajo AGPL-3.0; el código debe publicarse abierto.
Más detalles de las mediciones en `docs/MEDICIONES.md`.
