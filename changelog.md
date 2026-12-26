## v0.10.72-beta.1 — pausa segura y política de niveles grandes

- Durante la pausa, desactiva las rutas experimentales de captura/replay, libera snapshots de Draw Divide y desactiva la resolución reducida de escena para preservar la presentación nativa del menú.
- Al reanudar, rearma un dibujo completo y restablece el gate de Draw Divide y la resolución de escena.
- Conserva la política configurable de carga grande: partículas cada 2 frames desde 50.000 objetos, cada 3 desde 100.000 y cada 4 desde 150.000.
- No elimina objetos ni altera hitboxes, físicas, colisiones, triggers ni orden Z.
- Validación y compilación Android/Windows pendientes; corrección visual de pausa pendiente de prueba en juego real.

## v0.10.71-beta.1 — política adaptativa para niveles enormes

- Detecta la cantidad real de objetos cargados en PlayLayer.
- Desde 50.000 objetos, agrupa la simulación de partículas cada 2 fotogramas; desde 100.000, cada 3; desde 150.000, cada 4.
- La opción es configurable y está activada por defecto. No cambia gameplay, colisiones, físicas, triggers ni orden Z.
- Añade pruebas host para los umbrales y la desactivación manual. Pendiente de benchmarks A/B en dispositivos reales.

## v0.10.70-beta.1 — caché contextual de partículas fuera de pantalla

- Los sistemas demostrados completamente fuera de pantalla conservan el veredicto mientras la transformada mundial, el viewport, el modo de posición y la cantidad de partículas sigan idénticos.
- La caché se invalida al cambiar el contexto y realiza una auditoría completa cada 120 fotogramas.
- Los sistemas visibles o con resultados desconocidos mantienen la reevaluación conservadora cada 4 fotogramas.
- Jerarquías, cámaras, grids, almacenamiento o datos desconocidos vuelven a la ruta nativa.
- No modifica física, colisiones, triggers ni temporización del nivel.
- Añade tres pruebas host para identidad de contexto, movimiento/resize y caducidad de auditoría.

## v0.69-beta.1 — correcciones de estabilidad en Fase 3
## v0.68-beta.1 — optimizaciones runtime de Fase 3
## v0.67-beta.1 — Caché acotada entre sesiones de PlayLayer
## v0.65-beta.1 — resolución global desde 20 %
## v0.64-beta.1 — simulación de partículas fuera de pantalla
## v0.63-beta.1 — resolución global dinámica de escena
## v0.62-beta.1 — perfil 144 FPS
## v0.61-beta.1 — botón Render en pausa
## v0.60-beta.1 — prueba por batch de shader/blend y clipping
## v0.57-beta.1 — detector de superposición exacta (fase 1, diagnóstico)
## v0.56-beta.2 — hotfix de contención de crash Android
## v0.56-beta.1 — custom Move/Rotate scheduling (experimental)
## v0.55-beta.1 — frustum culling, trigger fast paths y HUD labels
## v0.54-beta.1 — VBO partial upload + screen-space quad culling (experimental)
## v0.53-beta.1 — compactación experimental del índice del atlas
## v0.52-beta.1 — clasificador rápido de quads degenerados
## v0.51-beta.1 — filtro conservador de geometría degenerada
## v0.50-beta.1 — filtrado conservador de quads colapsados
## v0.49-beta.1 — batch fast path sin despacho virtual para subárboles limpios
## v0.48-beta.1 — optimización de CPU, partículas y overdraw
## v0.47-beta.1 — optimización CPU de subárboles limpios