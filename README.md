# Render TESTER — Geometry Dash Android

**Versión experimental: v0.10.0-alpha.1**

## RenderCore GLES 2.0
- Primer planificador de lotes propio en modo sombra.
- Agrupa lotes consecutivos con igual Z y blend.
- Mantiene hasta seis atlas por rango candidato.
- Muestra lotes, quads, texturas y draw ranges estimados en la gráfica.
- El renderer nativo de Geometry Dash sigue activo; esta alpha no reemplaza el dibujo.

## Compatibilidad
Geometry Dash Android 2.2091 · Geode 6.0.0 · Android64 / ARM64.

La fase sombra valida el orden y la reducción potencial de llamadas. El reemplazo visual solo se activará tras validar el backend GLES 2.0 y el fallback nativo.
