# Render

## v0.10.11-beta.1

- Excluye los intervalos muestreados en la pantalla de pausa al elegir FPS mínimo y máximo.
- La gráfica de historial sigue mostrando el FPS real del juego y de sus menús; solo las tarjetas EXTREMOS filtran la pausa.
- Cada muestra guarda si se tomó durante gameplay o pausa; la etiqueta indica `SOLO JUEGO` y muestra el número de puntos válidos.
- Añade dos pruebas host para confirmar que los extremos ignoran la pausa y que una ventana sin muestras de gameplay no inventa resultados.

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.10-beta.1

- Reorganiza el resumen FPS/frame/objetos/pico en una fila y separa los contadores B/CORE/SAVE/Q/TEX/GLOW del coste V/M/R y partículas.
- Mantiene los diez contadores BLOQ, el resumen de orden Z, las 16 entradas A/B y las capacidades GLES.
- Amplía el panel al 92% del ancho y 94% del alto disponible; desplaza las dos gráficas para dejar una zona de diagnóstico independiente.
- No modifica la captura de muestras, el planner, la barrera Z ni el dibujo nativo.

**Aviso:** RenderCore continúa como analizador en sombra; no afirma fusiones reales de draw calls ni mejoras de FPS.


## v0.10.10-beta.1

- Añade el botón EXTREMOS al perfilador en vivo.
- Abre dos tarjetas comparativas: FPS mínimo y FPS máximo de las últimas 48 muestras (hasta 24 segundos).
- Cada punto conserva FPS, objetos cargados, porcentaje nativo del nivel y tiempo por frame en el mismo instante.
- Los valores ausentes se muestran como N/D. El panel no modifica el juego ni el renderer.
