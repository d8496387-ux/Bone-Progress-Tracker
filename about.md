# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 / Geode 6.0.0.

## v0.9.0-test.1
- Añade botón GRAFICA en gameplay, independiente del menú de pausa.
- Guarda 48 muestras (24 segundos) de FPS, frame-time, cantidad de objetos cargados y actividad de partículas.
- Mide el coste de updateVisibility, processMoveActions y processRotationActions.
- Añade gráficas de FPS y tiempo por fotograma con indicadores por color.
- El gobernador de estabilidad puede desactivar temporalmente partículas tras un frame crítico y recuperarlas después de 4 segundos estables.
- Conserva el renderizado nativo de Geometry Dash; no sustituye el renderer ni altera físicas o colisiones.

## Notas
El número de objetos representa los objetos cargados en el nivel, no los objetos visibles en pantalla. La medición de CPU indica el tiempo empleado dentro de los métodos instrumentados; no separa el tiempo de GPU.

## Compatibilidad
Android64, Geometry Dash 2.2091, Geode 6.0.0.
