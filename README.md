# Render TESTER — Geometry Dash Android

**Versión de prueba: v0.10.1-test.1**

## Botón de gráfica adaptativo
- Se instala después de crear los controles nativos de pausa.
- Analiza todos los nodos interactivos visibles y sus cajas táctiles transformadas a coordenadas de `m_mainLayer`.
- Busca un rectángulo libre, prioriza espacio inferior y añade margen para el toque.
- Reduce la escala del botón si no encuentra un área con tamaño completo.
- Añade el menú directamente en `m_mainLayer` para mantener la misma referencia espacial que los controles de Geometry Dash.

RenderCore permanece en modo sombra; el motor nativo dibuja el nivel.
