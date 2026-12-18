# Render TESTER — Geometry Dash Android

**Versión de prueba actual: `v0.10.1-test.3`**

**Compatibilidad:** Geode 6.1.0 · Geometry Dash Android 2.2.1 (2.2091) · Android ARM64 (`arm64-v8a`).

La versión que aparece en el HUD se obtiene directamente de los metadatos del mod cargado por Geode; no está escrita manualmente en el código.

## Botón de gráfica adaptativo

- Se instala después de crear los controles nativos de pausa.
- Analiza los nodos interactivos visibles y sus cajas táctiles transformadas a coordenadas de `m_mainLayer`.
- Busca un rectángulo libre, prioriza espacio inferior y añade margen para el toque.
- Reduce la escala del botón si no encuentra un área con tamaño completo.
- Añade el menú directamente en `m_mainLayer` para mantener la misma referencia espacial que los controles de Geometry Dash.

RenderCore permanece en modo sombra; el motor nativo dibuja el nivel.
