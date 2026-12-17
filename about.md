# Render

Render es un mod experimental de rendimiento para Geometry Dash Android.

## Funciones de v0.2.0

- HUD con una estimación de actualizaciones por segundo.
- Omisión del dibujo de sistemas de partículas vacíos.
- Límite configurable de partículas por sistema, con 128 como valor inicial.
- Icono cuadrado para Geode mediante el archivo raíz `logo.png`.

## Ajustes

El contador se puede ocultar desde los ajustes de Render. El límite de partículas puede desactivarse o cambiarse entre 16 y 512. Reducir el límite puede hacer que ciertos efectos tengan menos partículas. Vuelve a entrar al nivel para aplicar el nuevo límite a los sistemas que se creen al cargarlo.

## Precisión y compatibilidad

El contador muestra una estimación de llamadas de actualización por segundo; no mide directamente el tiempo de GPU ni la presentación real de cada fotograma. No se garantiza una mejora fija.

Requiere Geometry Dash Android 2.2091, Geode 6.0.0 y Android ARM64.

Render no modifica física, controles, colisiones, hitboxes, progreso, récords ni partidas guardadas.
