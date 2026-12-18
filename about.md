# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.3-beta.1

- Añade diagnóstico del bloqueo principal que impide fusionar cada par de lotes adyacentes; los contadores se muestran en la gráfica.
- Consulta el contexto GLES activo en el hilo de dibujo: GPU, versión, límites de texturas/atributos, precisión highp y extensiones relevantes.
- Las consultas GLES son de solo lectura. No cambian el estado gráfico ni emiten dibujos.
- Añade pruebas host para los motivos de bloqueo del planner y la coincidencia exacta de extensiones GLES.

**Aviso:** RenderCore sigue en modo sombra. Geometry Dash conserva el renderizado nativo; aún no existe un backend de geometría/GLES alternativo. Consulta `RENDER_CORE_ROADMAP.md` antes de modificar el backend.
