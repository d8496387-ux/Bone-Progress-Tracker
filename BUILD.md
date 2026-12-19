# Build Render — Android ARM64 + Windows x64

## Versión y plataformas actuales

- Mod ID: `damian.render`
- Versión fuente prevista: `v0.10.23-beta.1`
- Geode SDK: `6.1.0`
- Geometry Dash: `2.2091` para Android y Windows
- Rama: `render`
- Salida esperada: un único `damian.render.geode` con `damian.render.android64.so` y `damian.render.dll`

## Instrucciones obligatorias

1. Lee `RENDER_CONTINUITY.md` y `RENDER_AUDIT_2026-12-18.md` antes de editar metadatos, código, empaquetado o instalación.
2. `mod.json.version` debe seguir la gramática aceptada por Geode: `vX.Y.Z` o sufijos `-alpha.N`, `-beta.N`, `-prerelease.N`. No uses `-test`.
3. Mantén `mod.json.geode` exactamente en `6.1.0`, sin prefijo `v`, para este SDK.
4. La versión base de `CMakeLists.txt` debe coincidir con la parte numérica de `mod.json.version`.
5. Las 26 claves actuales de `mod.json.settings` deben coincidir con el código; valida tipos, valores predeterminados, rangos y listas `one-of`.
6. El primer encabezado de versión de `about.md` y `changelog.md` debe coincidir con `mod.json.version`. El HUD debe leer `Mod::get()->getVersion().toVString()` y no una versión fija.
7. Valida el logo PNG: firma, dimensiones 128×128, CRC de todos los chunks, IDAT descomprimible e igualdad byte a byte con el archivo empaquetado.
8. Mantén JNI/POSIX y GLES2 aislados en Android; Windows usa Win32 y enlaza `user32`. El sondeo GLES2 devuelve un stub seguro y el panel indica "solo en Android" en PC.
9. Draw Divide permanece suspendido: el gate debe devolver siempre false y el código debe conservar todos los frames en `CCDirector::drawScene()`. No se permite actualizar el scheduler manualmente ni omitir frames, aunque el ajuste guardado esté activado.
10. `DisplaySyncPlanner.hpp` debe seguir siendo código puro: puede calcular objetivos/alineación, pero no llamar al Director, scheduler, renderer ni APIs que cambien los Hz físicos. Los cambios de perfil manual y FPS personalizados deben pasar por `createQuickPopup`.

## Flujo de GitHub Actions

1. Validar manifiesto, versión, encabezados actuales, paridad de ajustes y guardas por plataforma.
2. Verificar el PNG y ejecutar las pruebas host C++20 con warnings como errores.
3. Compilar Android ARM64 y Windows x64 en runners separados.
4. Combinar ambas bibliotecas en un único paquete Geode.
5. Verificar que el paquete incluya `damian.render.android64.so` y `damian.render.dll`, además de metadatos correctos en ambas plataformas.

## Auditoría antes de entregar

- Descargar solo el artefacto asociado al commit exacto que se va a entregar.
- Comprobar ZIP exterior e interior, `mod.json`, versión, ID, Geode 6.1.0 y GD 2.2091 Android/Windows.
- Confirmar ELF64 AArch64 y SONAME del SO Android, y presencia de la DLL Windows.
- Validar CRC/IDAT del logo, igualdad con la fuente, tamaño del `.geode` y SHA-256.
- Entregar el `.geode` interno, no el ZIP exterior de Actions.

La compilación no equivale a una prueba física en teléfono o PC. No marques rendimiento ni compatibilidad real como probados sin confirmación del usuario.

## RenderCore

Lee `RENDER_CORE_ROADMAP.md` antes de modificar el backend. RenderCore sigue siendo un analizador sombra; sus candidatos y ahorros teóricos no son fusiones reales de draw calls.
