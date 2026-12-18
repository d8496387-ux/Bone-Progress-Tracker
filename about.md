# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.6-beta.1

- Reorganiza el perfilador móvil: FPS/frame time, métricas generales, bloqueos, resumen Z, secuencia dividida en dos filas y capacidades GLES.
- Amplía moderadamente el panel en vertical para dar espacio a las métricas.
- Mantiene la traza de solo lectura, hasta 16 entradas; los contadores globales cubren toda la colección.
- La secuencia representa el orden de iteración de `m_batchNodes`, no el orden real de visita de Cocos.
- No relaja el bloqueo Z, no reordena lotes y no reemplaza el dibujo nativo.

**Aviso:** RenderCore continúa como analizador en sombra; no afirma fusiones reales de draw calls ni mejoras de FPS.
