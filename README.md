# Render — Geometry Dash Android

![Render cover](assets/render-cover.svg)

**Render** es un mod experimental de Geode para Geometry Dash 2.2091 en Android ARM64.

## v0.2.0

- Contador visible de actualizaciones por segundo, refrescado dos veces por segundo.
- Omite el dibujo de sistemas de partículas que no tienen partículas activas.
- Límite configurable para los grupos de partículas (128 por sistema por defecto).
- Icono cuadrado `logo.png` para la interfaz de Geode.

## Ajustes

- **Mostrar contador de FPS:** activa o desactiva el HUD.
- **Limitar partículas:** reduce el tamaño máximo de cada grupo de partículas.
- **Máximo de partículas por sistema:** ajustable entre 16 y 512.

El límite de partículas puede hacer que algunos efectos visuales se vean menos densos. Para aplicar un nuevo límite de forma consistente, vuelve a entrar al nivel después de cambiar el ajuste.

## Cómo interpretar el contador

El HUD estima las llamadas de actualización del nivel por segundo. No es un medidor directo de la GPU ni del refresco físico de la pantalla. No garantiza un aumento fijo de FPS; los resultados dependen del nivel, del dispositivo y del límite de FPS del juego.

## Compatibilidad

- Geometry Dash Android: 2.2091
- Geode: 6.0.0
- Objetivo: Android64 / ARM64

## Alcance

Render no modifica física, colisiones, controles, hitboxes, progreso, finalización de niveles, récords ni datos guardados. Tampoco cambia la frecuencia de pantalla, los controles térmicos ni las frecuencias de CPU/GPU.
