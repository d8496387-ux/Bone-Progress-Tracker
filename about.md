# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.9-beta.1

- Reorganiza el resumen FPS/frame/objetos/pico en una fila y separa los contadores B/CORE/SAVE/Q/TEX/GLOW del coste V/M/R y partículas.
- Mantiene los diez contadores BLOQ, el resumen de orden Z, las 16 entradas A/B y las capacidades GLES.
- Amplía el panel al 92% del ancho y 94% del alto disponible; desplaza las dos gráficas para dejar una zona de diagnóstico independiente.
- No modifica la captura de muestras, el planner, la barrera Z ni el dibujo nativo.

**Aviso:** RenderCore continúa como analizador en sombra; no afirma fusiones reales de draw calls ni mejoras de FPS.
