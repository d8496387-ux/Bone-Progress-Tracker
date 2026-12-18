# RenderCore — hoja de ruta del renderer propio

## Estado de referencia

La ruta de dibujo nativa de Geometry Dash continúa siendo la única que dibuja el nivel. RenderCore es código propio, independiente del renderer nativo, pero todavía calcula planes sombra y consulta capacidades del contexto; no sustituye llamadas GLES ni vuelve a enviar geometría.

## Fase 1 — planificación con estado (v0.10.2-beta.1; firma de cámara refinada en v0.10.4-beta.1)

- Conserva el orden original de `m_batchNodes`; solo considera lotes adyacentes.
- Compara Z con signo, mezcla, padre, shader, grid, transformación afín y vertex Z.
- Compara la cámara por los nueve valores eye, center y up, no por la dirección del objeto `CCCamera`; cada `CCNode` tiene su propio objeto cámara.
- Un estado de cámara desconocido/no finito, un grid activo o shader nulo impiden fusionar; el lote queda en su propio rango.
- Limita cada rango a seis texturas y abre otro rango sin reordenar cuando se supera el límite.
- Acumula quads con enteros de 64 bits.
- Añade pruebas host sin Geode/Cocos y las ejecuta antes del build Android en CI.
- El panel muestra `B` (lotes nativos), `CORE` (rangos candidatos) y `SAVE` (fusiones potenciales). `SAVE` no es FPS ni draw calls reales ahorradas.

### Resultado en dispositivo de v0.10.4-beta.1 (2026-12-18)

- La captura muestra `B:16 CORE:16 SAVE:0`, `CA:0` y `Z:16`; el resto de los contadores BLOQ está en cero.
- La firma eye/center/up de cámara ya no es el bloqueo observado en v0.10.3.
- El orden Z se mantiene como barrera porque Cocos lo define como orden de dibujo relativo entre hermanos y `setZOrder` reordena la lista de hijos del padre.
- Siguiente paso: caracterizar la secuencia por índice de lote, padre, zOrder y vertexZ; verificar orden real de visita y comparar salida antes de considerar cualquier agrupación. No relajar Z ni tocar el draw nativo a partir de esta sola captura.
- En esta captura Render informa 81.2 FPS / 90 Hz y frame 12.0 ms; no es un benchmark y no demuestra mejora de rendimiento.


## Fase 2 — inventario GLES por dispositivo (v0.10.3-beta.1, parcial implementada)

- Consulta el contexto GLES en el hilo de dibujo, después de que Geometry Dash haya renderizado el frame.
- Registra vendor, renderer, versión GLES/GLSL, máximo de textura, unidades de textura fragment/combined, atributos de vértice, varying vectors y precisión fragment highp.
- Detecta tokens exactos de extensiones para índices uint32, VAO y standard derivatives.
- Reintenta la consulta si el contexto aún no está disponible; deja la ruta nativa intacta.
- Muestra GPU, límites y extensiones en la gráfica, junto con el motivo principal por el que cada par de lotes no se fusionó.
- Consultas de solo lectura: no modifica bindings, shaders, buffers, blend state, viewport ni consume `glGetError`.
- Pruebas host cubren el parseo de tokens de extensión y los motivos de bloqueo del planner.

## Próximas fases — todavía no implementadas

3. **Captura de geometría:** estudiar el layout real de vértices/índices y estados de atlas de GD 2.2.1. No suponer el layout de otra versión de Cocos.
4. **Backend experimental aislado:** crear buffer temporal y shader multi-textura GLES 2.0, sin tocar el draw nativo por defecto. Conservar UV, color, índices, mezcla, Z y orden.
5. **Comparación y rollback:** detrás de una opción desactivada por defecto, comparar la salida experimental con la nativa. Desactivar el backend ante mismatch de estado, error GL, recurso perdido o discrepancia visual.
6. **Activación progresiva:** solo después de pruebas host, compilación ARM64 y validación física en el Xiaomi.

## Regla de seguridad del renderer

Nunca interceptar o saltar `CCSpriteBatchNode::draw` ni emitir un draw alternativo hasta que la captura de geometría, el inventario de estado, la comparación visual y el rollback estén completos y comprobados. La planificación sombra no autoriza por sí sola a fusionar llamadas reales.
