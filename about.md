# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.2-beta.1

- Avanza el renderer propio con planificación sombra consciente del shader, cámara, padre, grid, transformación afín, vertex Z, Z-order con signo y mezcla.
- Conserva el orden original; no reordena lotes y no ejecuta llamadas GLES alternativas.
- Añade pruebas host del planner y las ejecuta antes del build Android.
- Muestra rangos candidatos y fusiones teóricas en la gráfica.

**Aviso:** RenderCore todavía no sustituye el renderizado nativo. Consulta `RENDER_CORE_ROADMAP.md` antes de modificar el backend.
