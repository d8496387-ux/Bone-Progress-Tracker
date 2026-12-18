# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 / Geode 6.0.0.

## v0.8.1
- Watchdog de lag crítico basado en tiempo entre actualizaciones de PlayLayer.
- Pausa solicitada después del ciclo de actualización, no dentro del dibujo.
- Panel de diagnóstico en PauseLayer al entrar al menú.
- Diagnóstico: FPS, Hz, frame-times, intervalo crítico, umbral, ULDM, partículas y ShaderLayer.
- Conserva el ULDM nativo de v0.8.0.

## Limitación
El watchdog actúa cuando Geometry Dash vuelve a ejecutar código. No puede interrumpir un bloqueo completo del hilo principal.

## Compatibilidad
Android64, Geometry Dash 2.2091, Geode 6.0.0.
