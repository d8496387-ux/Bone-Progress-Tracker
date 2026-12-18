# Render

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.1-beta.3

- Corrige la etiqueta de versión a un formato aceptado por Geode.
- Repara el CRC del logo PNG; CI valida cada chunk y la descompresión de IDAT.
- Simplifica a ASCII los nombres de los ajustes que podían mostrar glifos ausentes.
- Conserva `mod.json.geode` como `6.1.0` sin prefijo para cumplir la comprobación CMake de esta compilación.
- El HUD obtiene la versión desde los metadatos del mod cargado, sin una versión escrita manualmente.

**Aviso:** `-test` no es una etiqueta válida para Geode. Consulta BUILD.md y RENDER_AUDIT_2026-12-18.md antes de compilar o publicar.
