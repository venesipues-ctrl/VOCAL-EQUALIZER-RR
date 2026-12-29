# VOCAL-EQUALIZER-RR - Fase 1 (0.1.0)

## Compilar (GitHub Actions)
1. Crea el repositorio `VOCAL-EQUALIZER-RR` y sube TODO el contenido de esta carpeta, incluida `.github`.
2. Pestaña Actions > Build VST3. Espera el resultado.
3. Descarga el artefacto `VOCAL-EQUALIZER-RR-VST3`.

## Instalar
Copia la carpeta `VOCAL-EQUALIZER-RR.vst3` a `C:\Program Files\Common Files\VST3\` y reescanea plugins.

## Parámetros
| ID | Nombre | Rango | Inicial |
|---|---|---|---|
| inputGain | Input Gain | -12 a +12 dB | 0 |
| outputGain | Output Gain | -12 a +12 dB | 0 |
| bypass | Bypass (general; los dos botones) | On/Off | Off |
| channelMode | Channel Mode | Stereo, Mono (L+R)/2, Mono Left, Mono Right | Stereo |

## Pruebas en Waveform 14 y FL Studio
- [ ] Carga como efecto en el mixer
- [ ] Input y Output Gain cambian el nivel sin clics
- [ ] Ambos BYPASS se mueven juntos y devuelven la señal original
- [ ] Los 4 modos de canal (Mono (L+R)/2 puede cancelar material fuera de fase: usa Left o Right)
- [ ] Medidores coherentes con la señal (el LED rojo indica que se alcanzó 0 dBFS)
- [ ] Compact, pestañas, Expand EQ y redimensionado
- [ ] Guardar el proyecto y reabrirlo conserva valores y vista

## Estado
Implementado, pendiente de validar: parámetros, ganancia, bypass, modos de canal, medidores de pico,
estado, vista Compact/Expand y redimensionado.

No implementado: EQ, analizador, Zero Latency/Linear Phase (Fase 2); Vocal Filter (3);
Exciter y oversampling (4); De-Esser, lookahead y GR (5); presets, A/B y Vocal Auto (6).
Los controles de esas funciones no se muestran como operativos.
La compensación de latencia llegará con las Fases 2, 4 y 5: hoy la latencia es cero.
La interfaz es un armazón de la distribución aprobada, no el acabado final de la imagen.
