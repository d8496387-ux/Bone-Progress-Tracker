# Render — Geometry Dash Android

![Render cover](assets/render-cover.svg)

**Render** es un mod experimental de Geode para Geometry Dash 2.2091 en Android ARM64.

## v0.3.0 — optimizador de partículas

- Conserva el contador basado en fotogramas globales de `CCDirector`.
- Limita la cantidad de partículas por sistema (64 por defecto, ajustable de 8 a 512).
- Permite agrupar la simulación de partículas cada 1–4 fotogramas, acumulando el delta de tiempo.
- Añade un modo extremo que omite tanto la simulación como el dibujo de partículas.
- Omite el dibujo de sistemas de partículas vacíos.

## Ajustes

- **Limitar partículas:** recomendado activado.
- **Máximo de partículas por sistema:** comienza con 64; usa 32 o 16 si todavía hay caídas. Algunos efectos se verán menos densos.
- **Frecuencia de simulación:** 1 conserva la animación normal; 2 reduce el trabajo de simulación a costa de efectos menos fluidos. 3–4 son ajustes agresivos.
- **Modo FPS extremo:** desactiva por completo los efectos de partículas para reducir su coste de simulación y dibujo.

Los ajustes de partículas pueden cambiar la apariencia visual. No modifican físicas, colisiones, hitboxes, controles, progreso ni récords. Algunas señales visuales hechas con partículas pueden dejar de verse al activar el modo extremo.

## Prueba recomendada

Compara el mismo nivel, en el mismo tramo y con el teléfono a temperatura similar:
1. Ajustes normales.
2. Límite 64 y frecuencia 1.
3. Límite 32 y frecuencia 2.
4. Modo FPS extremo.

Anota FPS mínimos y habituales en cada prueba. El resultado depende del nivel y del dispositivo; no se garantiza una subida fija.

## Compatibilidad

- Geometry Dash Android: 2.2091
- Geode: 6.0.0
- Objetivo: Android64 / ARM64
