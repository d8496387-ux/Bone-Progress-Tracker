# Render

Render es un mod experimental de rendimiento para Geometry Dash Android.

## Funciones de v0.5.0

- Contador de FPS aproximados y detección de los Hz activos de la pantalla.
- Resolución interna reducida para la textura de ShaderLayer, con respaldo y fail-safe.
- Límite configurable de partículas y simulación agrupada.
- Optimización adaptativa opcional: reduce temporalmente la frecuencia de simulación de partículas cuando los FPS sostenidos quedan por debajo de los Hz de pantalla; la restaura al recuperarse.
- Registro en el log cuando cambia la detección de Hz o se activa/restaura la adaptación.

## Ajustes

**Render interno reducido** y **Optimización adaptativa de partículas** empiezan apagados. La optimización adaptativa no fuerza 120 FPS: usa la frecuencia activa detectada como objetivo. Si el teléfono es de 90 Hz, el objetivo será 90 Hz. Si soporta 120 Hz, Render puede mostrar y optimizar hacia ese objetivo, siempre que el hardware consiga mantenerlo.

La simulación adaptativa puede hacer menos fluidos algunos efectos de partículas mientras está activa. El intervalo manual de partículas se conserva como mínimo; la adaptación no lo reduce por debajo de lo configurado.

## Precisión y compatibilidad

El contador estima llamadas de actualización por segundo del motor; no mide directamente el tiempo de GPU ni todos los cuadros presentados por el panel. Si la lectura JNI de la pantalla no está disponible en una versión del lanzador, se muestra `Hz:--` y la función adaptativa permanece inactiva.

Requiere Geometry Dash Android 2.2091, Geode 6.0.0 y Android ARM64.

Render no modifica física, controles, colisiones, hitboxes, input, temporización del nivel, progreso, récords ni partidas guardadas.
