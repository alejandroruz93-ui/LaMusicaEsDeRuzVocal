# Mediciones de la cadena de Ruz

Todas las etapas se ajustaron con audios reales exportados (48 kHz, Auto-Tune activo en todos, igual en la referencia y en la versión procesada).
La tabla compara la salida del plugin (Tools/test_chain.cpp) con tus exportaciones después de cada etapa.

| Etapa | Qué modela | Diferencia de espectro (1/3 de octava) | Otros |
|---|---|---|---|
| CLA Guitars | compresión *Push*: umbral -27.5 dB, 3.4:1, ataque 23 ms, release 91 ms, compensación +10.4 dB | ≤ 0.5 dB | error de envolvente 0.7 dB |
| OTT | low shelf 95 Hz +4.6 dB, high shelf 2.26 kHz +4.6 dB, +1.35 dB | ≤ 0.5 dB | error de envolvente 1.0 dB |
| Guitar Rig: VC 76 + Maximizer | 3.7:1, ataque 5 ms, release 43 ms, +6.4 dB; Maximizer rápido y recorte suave a +4 dBFS | ≤ 0.8 dB | picos +4.14 dBFS (tuyo +4.15) |
| Espacio (Replika Shimmer) | eco 300 ms con repeticiones, reverb larga y ancha, octava arriba sutil, mezcla -11.5 dB | aproximado | la modulación del original cambia en cada render |
| C6 | compresor de graves bajo 92 Hz | ≤ 0.8 dB | nivel medio ±0.3 dB |
| Pro EQ³ | pasa-altos 75 Hz y pasa-bajos 15.17 kHz, 24 dB/oct | ≤ 0.9 dB | |
| Multiband Dynamics | 5 bandas (80/320/1200/4000 Hz) | ≤ 1.0 dB | nivel medio ±0.2 dB |
| Salida (L4 + ONE) | Bass Punch +2.4 dB, volumen neto -1.6 dB | ≤ 0.8 dB (salvo 60 Hz) | nivel medio 0.2 dB |

Notas
- El tono del CLA es prácticamente plano; su carácter viene de la compresión.
- El CLEAN (modo de amplificador limpio) se ajustó como EQ opcional: low shelf 220 Hz -3.4 dB, campana 410 Hz -2 dB, high shelf 3.8 kHz +2.6 dB.
- El Auto-Tune, el Fairknight 6700 y el StandardCLIP 2 no forman parte del plugin.
- Los valores de la reverb (decaimiento, repeticiones, shimmer) son estimaciones: el original modula y no se puede igualar muestra a muestra.
