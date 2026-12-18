# Render

Render es un mod experimental de rendimiento y diagnóstico para Geometry Dash Android.

## Funciones v0.8.0
- ULDM opcional basado en el LDM nativo: omite objetos High Detail, activa Extra LDM y desactiva partículas.
- Desactiva ShaderLayer reducido durante ULDM.
- Restaura el indicador LDM original del nivel al salir; no fuerza ULDM en Platformer.
- HUD con FPS, frecuencia nominal del Display y tiempos de fotograma.
- Pausa automática configurable por intervalo de fotograma crítico.
- Diagnóstico en el menú de pausa: FPS, Hz, frame-time, pico, partículas y estado de optimizaciones.
- Configuración de partículas cacheada para reducir lecturas repetidas en los hooks.

## Precisión
FPS representa fotogramas de Cocos por segundo en la ventana medida. DISPLAY Hz es la frecuencia nominal comunicada por Android para el modo de pantalla activo; no son el mismo valor. El contador no mide directamente el tiempo de GPU ni el tiempo real de presentación del panel.

La pausa automática actúa cuando el hilo principal vuelve al bucle de dibujo. No puede interrumpir un bloqueo que todavía no devuelva el control.

## Compatibilidad
Geometry Dash Android 2.2091, Geode 6.0.0 y Android64/ARM64.
