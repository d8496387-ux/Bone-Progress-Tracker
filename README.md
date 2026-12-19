# Render TESTER — Geometry Dash Android

**Versión candidata actual: `v0.10.17-beta.1`**

**Compatibilidad objetivo:** Geode 6.1.0 · Geometry Dash Android 2.2.1 (2.2091) · Android ARM64 (`arm64-v8a`).

> **AVISOS OBLIGATORIOS:** Geode no admite `-test` como etiqueta de versión; usa `-alpha.N`, `-beta.N` o `-prerelease.N`. Para esta compilación, `mod.json.geode` debe ser `6.1.0` sin `v`: el parser del loader y la comprobación CMake no aplican exactamente la misma regla.
>
> Antes de distribuir un paquete, valida el PNG completo (CRC de todos los chunks y descompresión IDAT), los 25 ajustes contra el código, el manifiesto interno, ELF ARM64 y SONAME. El logo actual es una reexportación visualmente conservada del original en paleta optimizada de 32 colores (128×128). CI comprueba ahora estos puntos. Un ZIP correcto no sustituye la prueba en el teléfono. El artefacto de CI `50218606732` fue rechazado porque su logo empaquetado no pasó CRC, aunque la compilación aparecía exitosa. **No copies recursos binarios mediante una cadena Base64 escrita manualmente:** usa bytes verificados y compara el hash/bytes después de subirlos.

La versión del HUD se obtiene de los metadatos del mod cargado por Geode; no está escrita manualmente.

## Botón de gráfica adaptativo

- Se instala después de crear los controles nativos de pausa.
- Analiza nodos interactivos visibles y cajas táctiles transformadas a coordenadas de `m_mainLayer`.
- Busca un rectángulo libre, prioriza espacio inferior y añade margen táctil.
- Reduce la escala si no encuentra un área con tamaño completo.
- Añade el menú directamente en `m_mainLayer`.

RenderCore compara el estado de cámara y ofrece una traza de solo lectura. Draw Divide usa el delta real del director, protege los botones de gameplay y excluye por completo el menú de pausa. Se eliminó el hook global de CCMenuItem tras un SIGILL; la CI impide reintroducirlo. v0.10.17 activa Draw Divide y añade objetivos configurables: Auto agresivo 60/45/30, Hz nativo, fijo 60, 45 o 30. En Auto baja un escalón tras dos muestras de 0.5 s bajo el 85% del objetivo; mantiene ese escalón hasta salir del nivel para evitar oscilaciones. En ciclos omitidos sigue ejecutando el scheduler y procesa transiciones; pausa, input y cambios de escena siguen forzando dibujo nativo. Draw Divide reduce visitas completas, pero no aumenta la potencia de GPU ni acelera el parseo/cargado de niveles. RenderCore sigue siendo diagnóstico sombra.

## Reglas de mantenimiento

- Lee primero [RENDER_CONTINUITY.md](RENDER_CONTINUITY.md) y [RENDER_AUDIT_2026-12-18.md](RENDER_AUDIT_2026-12-18.md).
- No hardcodees la versión en el HUD.
- No presentes artefactos manuales como si procedieran de GitHub Actions.
- El changelog/about mostrado por Geode puede proceder de su índice; confirma la versión local con la fila **Version** y el manifiesto interno.
- Mantén una sola copia de `damian.render` para evitar IDs duplicados.
