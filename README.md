# Render TESTER — Geometry Dash Android

**Versión de prueba: v0.8.1-test.1**

Corrección del watchdog de lag y del panel de información del menú de pausa.

## Cambios de esta versión
- El lag crítico se mide entre llamadas reales a `PlayLayer::postUpdate`, no desde el hook de dibujo de `CCDirector`.
- La pausa se solicita al final del ciclo de actualización de PlayLayer, evitando cambiar el estado de escena desde `drawScene`.
- El watchdog se arma al terminar la transición de entrada al nivel y conserva un margen inicial de 3 segundos.
- El panel de diagnóstico se añade en `PauseLayer::onEnter`, directamente sobre el menú de pausa.
- El diagnóstico muestra FPS, Hz, último/promedio/pico de frame-time, intervalo que activó la pausa, umbral, ULDM, partículas y ShaderLayer.
- ULDM se mantiene basado en LDM nativo, Extra LDM y partículas desactivadas; no usa el hook global de dibujo.

## Pausa automática
Umbral predeterminado: 750 ms. Configurable entre 400 y 1500 ms. No actúa durante los primeros 3 segundos del nivel ni durante 5 segundos después de reanudar manualmente.

El watchdog solo puede ejecutar la pausa cuando Geometry Dash vuelve a ejecutar su ciclo de actualización; ningún código del juego puede abrir un menú mientras el hilo principal está completamente bloqueado.

## Compatibilidad
Geometry Dash Android 2.2091 · Geode 6.0.0 · Android64 / ARM64.

Sigue siendo una versión tester. La compilación no garantiza el comportamiento en todos los dispositivos; debe validarse en el nivel donde ocurrió la caída a 1 FPS.


## v0.9.1-test.1
- Gráfica desde pausa; reducción reversible de glow por objeto.
