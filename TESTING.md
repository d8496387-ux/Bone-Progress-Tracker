# Render v0.10.2-beta.1 — instalación y pruebas

> **Antes de instalar:** utiliza solo el artefacto de la última ejecución Actions completa y exitosa. El manifiesto interno debe indicar ID `damian.render`, versión `v0.10.2-beta.1`, `geode: 6.1.0` sin prefijo `v` y GD `2.2091`.

1. Mantén una sola copia de `damian.render`.
2. Instala el archivo `.geode` generado por la última ejecución Actions y reinicia Geometry Dash.
3. Confirma `v0.10.2-beta.1` en la fila **Version** y en el HUD.
4. Abre un nivel con muchos objetos y la gráfica de rendimiento.
5. Revisa `B / CORE / SAVE`: `B` son los lotes nativos observados; `CORE` son rangos adyacentes con firma de estado compatible; `SAVE` es la diferencia teórica. No es FPS ni draw calls reales ahorradas.
6. Comprueba que el nivel se ve igual que antes. RenderCore aún no emite draws alternativos.
7. Prueba con un nivel normal, uno con muchos efectos y uno Platformer. Comprueba también pausa, checkpoints, completar, salir y volver a entrar.
8. Envía capturas de la fila Version, HUD y gráfica, junto con cualquier error de Geode.

**Límite:** los tests host validan la lógica del planner; no reemplazan la prueba de GLES ni del aspecto visual en el Xiaomi. El backend sigue en modo sombra.
