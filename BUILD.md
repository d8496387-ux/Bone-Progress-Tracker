# Build Render for Android64

## Objetivo
- Geode SDK 6.1.0
- Android NDK configurado por la acción oficial de Geode
- Geometry Dash Android 2.2.1 / 2.2091
- Rama `render`

## Avisos que no deben omitirse

1. **Etiqueta de versión:** `mod.json.version` debe ser `vX.Y.Z` o llevar uno de estos sufijos: `-alpha.N`, `-beta.N`, `-prerelease.N`. Geode no reconoce `-test`; el empaquetador puede crear un ZIP aunque el loader rechace la etiqueta. El workflow valida ahora este formato.
2. **Versión objetivo de Geode:** en esta rama, `mod.json.geode` debe quedarse en `"6.1.0"`, sin `v`. Aunque `VersionInfo::parse` del loader admite un prefijo `v`, `GeodeFile.cmake` compara el valor acortado conservando ese prefijo, por lo que `"v6.1.0"` falla contra SDK `6.1.0`. Está confirmado por Actions run `50210263945` y el código CMake oficial.
3. **Versión CMake:** `CMakeLists.txt` guarda solo la base numérica `0.10.5`; debe coincidir con la base de `mod.json.version`.
4. **Logo:** valida firma, dimensiones, decodificación y CRC de cada chunk PNG. Un logo que parece correcto puede tener un CRC PLTE corrupto.
5. **Ajustes:** las 20 claves de `mod.json.settings` deben coincidir exactamente con el código; valida tipos, valores predeterminados, rangos y `one-of`. Mantén ASCII en nombres para evitar glifos ausentes en la fuente del juego.
6. **Integridad de binarios y recursos:** no copies Base64 manualmente. Valida todos los CRC del PNG, descomprime IDAT y compara el logo del paquete con el archivo fuente byte por byte. El PNG fuente actual es una reexportación optimizada de 32 colores del logo original; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`. Confirma ELF AArch64 y SONAME. El artefacto `50218606732` fue rechazado por CRC de PLTE/IDAT pese a que Actions mostrara success; ese es el motivo de los nuevos controles.

## Flujo de compilación y entrega

Render se compila en la rama `render`; `main` se mantiene por separado.

1. Lee `RENDER_CONTINUITY.md` y `RENDER_AUDIT_2026-12-18.md`.
2. Valida metadatos y formato de versión.
3. Ejecuta las pruebas host de RenderCore (`g++ -std=c++20`); CI debe detenerse si alguna falla.
4. Ejecuta el build Android64 completo.
5. Comprueba validación, pruebas host, compilación, verificación interna y subida del artefacto.
6. Descarga el artefacto de la ejecución ligada al commit exacto.
7. Valida ZIP, `mod.json`, PNG CRC/decodificación, igualdad byte a byte del logo empaquetado, ajustes, ELF64/AArch64, SONAME, tamaño y SHA-256.
8. Solo entonces entrega el `.geode`.
9. La prueba física en el teléfono es un estado separado; nunca la marques aprobada sin confirmación del usuario.


## RenderCore propio

Lee `RENDER_CORE_ROADMAP.md` antes de tocar el backend. En `v0.10.5-beta.1` se añade una traza de solo lectura para `m_batchNodes`: índice original, zOrder, grupo de padre, transiciones, padres únicos, vertexZ y truncamiento de secuencia. Es explícitamente el orden de iteración de esa lista, no el orden efectivo de visita de Cocos. Se mantiene la barrera Z y el renderizado nativo. Las pruebas host se ejecutan antes de compilar Android.
