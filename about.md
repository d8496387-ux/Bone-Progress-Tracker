# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.4-beta.1

- Corrige la firma de cámara de RenderCore: compara los nueve valores de eye, center y up, no la dirección del objeto CCCamera.
- Mantiene la barrera si los vectores difieren o no se pueden leer.
- Añade pruebas host para cámaras equivalentes, distintas y desconocidas.
- Conserva el inventario GLES de solo lectura y el diagnóstico de bloqueos.

**Aviso:** RenderCore sigue en modo sombra. Geometry Dash conserva el renderizado nativo; no se fusionan llamadas reales ni se sustituye el renderer. Consulta `RENDER_CORE_ROADMAP.md`.
