# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.5-beta.1

- Añade una traza de solo lectura de los lotes visibles/utilizables iterados desde `PlayLayer::m_batchNodes`.
- Muestra índice de origen, zOrder, grupo del padre, cambios adyacentes de Z/padre, cantidad de valores distintos, vertexZ no cero o inválido y si la secuencia Z es no decreciente.
- Muestra hasta 16 entradas; marca el resto como truncado.
- La traza describe el orden de iteración de `m_batchNodes`, no el orden real de visita de Cocos ni el orden de draw calls.
- Mantiene intacta la barrera Z y la ruta de dibujo nativa.

**Aviso:** RenderCore sigue en modo sombra. No fusiona llamadas GLES reales ni sustituye el renderer nativo. Consulta `RENDER_CORE_ROADMAP.md`.
