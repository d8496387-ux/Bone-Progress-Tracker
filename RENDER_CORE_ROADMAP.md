## v0.10.63-beta.1 — resolución global dinámica

- Añadido render target independiente para la escena completa de gameplay (Android/Windows), con escala 20–100 %.
- Máxima potencia lo activa automáticamente; fuera de ese modo es opt-in.
- Controlador de escala adaptativa con histéresis, cooldown y recuperación lenta.
- Reutilización de objetivo activo/reserva, validación GL y fallback a dibujo nativo.
- Próximas validaciones obligatorias: Adreno/Mali, Windows WGL, ShaderLayer anidado, cámara, pausa/reanudar, rotación, cambio de viewport y suspensión/reanudación.
- Ajustar umbrales solo con mediciones A/B repetibles; no prometer una ganancia fija de FPS.

## v0.10.62-beta.1 — perfil 144 FPS y comparación DavMod

- Nuevo perfil Draw Divide fijo 144 FPS, limitado a refresco físico y con confirmación manual existente.
- Comparación documentada: Render ya contiene Draw Divide, escalado de ShaderLayer, perfil adaptativo, culling de partículas, ULDM y optimización de glow. Bismuth duplicate removal/aggressive decoration thinning queda bloqueado hasta disponer de pruebas de equivalencia visual y seguridad de triggers/grupos.
- No activar extrapolación de frames: no se encontró evidencia suficiente de que DavMod realice extrapolación del render; el archivo describe Draw Divide como replay de captura.

## v0.10.60-beta.1 — prueba de estado por batch (fase 4)

- Captura read-only después del draw nativo en un solo frame por ventana de informe de 0,5 s (CAPTURA oculta de gameplay); no consulta todos los batches en todos los frames.
- Shader/blend: programa GL activo y programa de nodo deben coincidir con el programa cacheado PositionTextureColor; exige escritura RGBA completa. Con blending activo solo acepta ADD y factores RGB/alpha ONE o SRC_ALPHA como source y ZERO o ONE_MINUS_SRC_ALPHA como destination. La regla usa la prueba de alpha fuente 1 de fases anteriores.
- Clipping: solo certifica estado sin clipping si la cadena de hasta 64 padres se inspeccionó sin grid y GL stencil/scissor/depth, sample alpha-to-coverage, sample coverage, alpha test y color logic op están desactivados. Grid, cadena excesiva, clip activo o estado desconocido bloquean.
- Estabilidad: snapshot no propietario enlazado al contexto, IDs de batch/atlas/textura, nombre GL, buffers/arrays del atlas, quad count y serial del Director. Una segunda llamada del mismo batch en el mismo frame invalida ambas.
- stableForFrame significa evidencia obtenida del draw nativo dentro del frame capturado; no se conserva para frames posteriores. Ningún quad ni llamada se omite.
- Suite host: 11 casos nuevos; 183 totales. CI y compilaciones pendientes; las consultas se limitan al frame de informe cada 0,5 s; A/B visual en Android/Windows pendiente.

### Límites y próxima puerta — no habilitar culling todavía

- El shader se identifica por el objeto/programa stock cacheado; una modificación externa del programa GL compartido necesita una prueba aparte.
- Se captura el estado observado al final del draw; no se analizan todos los mecanismos de discard posibles y esto no autoriza reutilizar la evidencia después.
- Un futuro descarte requiere volver a validar identidad/estado inmediatamente antes del draw en ese mismo frame, equivalencia visual y A/B físico. No reactivar atlas hooks ni rutas suspendidas.

---

## v0.10.59-beta.1 — asociación de textura y prueba del sampler (fase 3)

- `CCTexture2D::initWithImage` registra la máscara solo cuando `CCImage` tiene alpha, 8 bits por componente, salida `RGBA8888`, datos presentes, dimensiones iguales a la textura y `maxS/maxT == 1`.
- No usa `CCImage::getDataLen()`: Cocos devuelve ancho × alto (píxeles), no bytes. La longitud RGBA se calcula como width × height × 4 con overflow validado después de verificar el formato.
- `TextureOpacityRegistry` mantiene 16 entradas LRU no propietarias, identificadas por dirección + `CCObject::m_uID` + nombre GL + dimensiones + formato. No retiene texturas ni engancha destructores.
- Invalida en `initWithData`, `initWithPVRFile`, `initWithETCFile` y `releaseGLTexture`; entradas ausentes o expulsadas fallan abierto.
- Consulta el sampler GL durante CAPTURA: nearest/linear, clamp-to-edge, sin mipmaps, sampler objects no enlazados y anisotropía ≤ 1. Restaura el binding anterior.
- El bounding box UV es conservador y solo permite marcar `textureAlphaKnownOpaque`. `shaderBlendKnownOpaque`, `clipStateKnownEquivalent` y `stableForFrame` permanecen false. `safeHiddenQuads=0`; el dibujo sigue siendo nativo.
- 16 pruebas nuevas; 172 casos host. CI Android ARM64 + Windows x64 pasó para Geode 5 y Geode 6.

### Siguiente puerta — todavía sin culling

1. Probar shader y blend reales por batch, incluidos premultiplicado, tint/opacity y modos especiales.
2. Demostrar equivalencia de stencil/grid/clipping y que ningún draw posterior cambia la cobertura.
3. Demostrar estabilidad por frame para atlas dinámicos, recargas y cambios UV externos.
4. Solo entonces diseñar una omisión opt-in separada con A/B visual y FPS en hardware. No reactivar hooks de atlas suspendidos.

---

## v0.10.58-beta.1 — prueba conservadora de opacidad, fase 2

- TextureOpacityProof recibe imagen RGBA8, tamaño, stride y longitud explícitos; cada bloque 8×8 exige alpha 255 en todos sus píxeles.
- Usa suma prefija de bloques no opacos para consultas UV O(1); amplía la región por un texel para cubrir filtrado.
- Exige mipmaps desactivados, clamp-to-edge y huella de filtro limitada a un texel. Cualquier desconocido falla cerrado.
- Límites: dimensiones máximas 16.384 y 65.536 celdas. Rechaza cuadrículas más grandes.
- 11 pruebas host nuevas; 156 totales. No se captura ni conserva CCImage en runtime y el helper no se llama desde main.cpp; alpha runtime sigue desconocido y safeHiddenQuads=0.
- Distribución de esta rama: solo Android ARM64 + Windows x64; Geode 5/GD 2.2081 y Geode 6/GD 2.2091. No declarar soporte iOS sin su binario.

### Siguiente puerta

1. Auditar el ciclo de vida real de CCTexture2D/CCImage 2.2091 en Geode 6.1.0 sin reintroducir hooks de CCTextureAtlas.
2. Identificar las rutas PNG/RGB/RGBA/PVR/ETC, formato, tamaño, mipmaps, wrap y filtro; formatos no capturados fallan abierto.
3. Definir asociación con CCTexture2D sin retener CCImage ni sobrevivir al destructor; evitar mapa global de punteros sin invalidación.
4. Después, capturar UV y probar shader/blend/clip; no ocultar hasta validar cobertura, orden Z y estabilidad por frame.

---

## v0.10.57-beta.1 — detector de superposición exacta, fase 1 (solo diagnóstico)

- Captura vértices reales de los quads de atlas limpios después del draw nativo y solo durante una captura explícita del perfilador.
- Presupuesto máximo: 8.192 quads por muestra. Cuando hay más, rota el intervalo entre capturas; el reporte indica quads disponibles, examinados y pendientes.
- Agrupa únicamente polígonos convexos, planares, no degenerados y bit-exactamente iguales. Canonicaliza rotaciones cíclicas y sentidos de vértices; no usa tolerancias ni ID del objeto.
- Batch y atlas forman parte de la clave. El índice nativo del atlas define el orden interno; no extrapola orden entre batches.
- El grupo informa cuántos quads anteriores tienen otro posterior con la misma geometría. Esto no demuestra oclusión efectiva si el fragmento superior es transparente.
- Los flags de alpha de textura, shader/blend, clipping y estabilidad permanecen desconocidos en runtime. Por tanto `safeHiddenQuads` queda en cero y no existe ruta de culling.
- Nueve pruebas host cubren igualdad geométrica, límites batch/atlas, comparación exacta, geometría inválida, NaN, prueba completa, alpha translúcido y orden ambiguo.
- El análisis no cambia visibilidad, GameObjects, colisiones, triggers, física, Z-order ni llamadas de dibujo. La ruta nativa sigue siendo la única que dibuja.
- Siguiente puerta: demostrar opacidad efectiva de región UV y equivalencia de shader/blend/clipping; revalidar estabilidad en cada frame. Solo luego diseñar una omisión de quad separada y opt-in.

---

# RenderCore — hoja de ruta del renderer propio

## v0.10.56-beta.1 — scheduler Move/Rotate propio

- Se incorpora un paso Move propio para GD 2.2091: transforma offsets dinámicos con rotación y escalas locales; recorre nodos y aplica static/optimized groups en orden. El registro por objeto permanece en la primitiva `moveObjects`.
- Se incorpora un scheduler Rotate propio limitado a frames sin Move/Follow/Transform y sin lock-object-rotation. Replica index stamps, filtro de comando, selección de grupo y deltas; el motor conserva la transformación y las actualizaciones de colisión mediante `claimRotationAction`, `claimMoveAction` y `rotateObjects`.
- En escenarios mixtos o con datos faltantes hay fallback nativo. No se declara reemplazo total de la tubería de transformaciones todavía.
- Toggle opt-in y apagado por defecto. Gate siguiente: compilar Android/Windows, verificar Geode5 legacy, probar niveles con Move/Rotate y combinaciones, y comparar A/B.

## v0.10.55-beta.1 — extensiones conservadoras

- El modo agresivo opt-in combina el compute culling existente con el culling conservador de partículas. La ruta compute está limitada por capacidades GL, atlas limpio, shader estándar y formato del batch; en cualquier condición incierta se restaura el draw nativo.
- Los hooks Move/Rotate comparan tamaños de los contenedores de acciones y retornan únicamente cuando no existe ningún comando activo. No se altera la transformación de objetos que sí reciben triggers.
- El HUD FPS/dispositivo propio usa `geode::Label`; las labels BMFont del juego conservan su clase y su implementación nativa, con early return únicamente para texto idéntico.
- No se añade todavía un transform renderer GPU para grupos Rotate ni un FBO de resolución global. Ambos requieren validar la actualización de objetos/grupos y la composición de toda la escena; el recorte existente solo afecta ShaderLayer.
- Se mantienen desactivados por defecto los nuevos filtros experimentales hasta completar A/B visual y de FPS.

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


### Diagnóstico de orden Z y jerarquía (v0.10.5-beta.1; perfilador reorganizado en v0.10.6-beta.1)

- `BatchOrderTrace` registra, sin asignaciones dinámicas, los lotes válidos/visibles aceptados por el planner al iterar `m_batchNodes`.
- Mide recuento, valores Z distintos, transiciones Z adyacentes, cambios de padre, padres distintos, vertexZ no cero/inválido y monotonicidad no decreciente de la lista.
- Guarda las primeras 16 entradas como índice original, zOrder y ordinal del grupo padre; los contadores cubren toda la lista y el panel marca truncamiento.
- **Límite semántico:** esto es el orden de iteración de `m_batchNodes`, no una captura del orden real de visita de Cocos, la lista interna de hijos ni el orden de draw calls.
- No modifica la jerarquía, no cambia `setZOrder`, no elimina la barrera Z y no altera el renderer nativo.
- La traza sirve para decidir qué inspeccionar después: jerarquía real, recorrido de visita y preservación del orden visual.

## Fase 2 — inventario GLES por dispositivo (v0.10.3-beta.1, parcial implementada)

- Consulta el contexto GLES en el hilo de dibujo, después de que Geometry Dash haya renderizado el frame.
- Registra vendor, renderer, versión GLES/GLSL, máximo de textura, unidades de textura fragment/combined, atributos de vértice, varying vectors y precisión fragment highp.
- Detecta tokens exactos de extensiones para índices uint32, VAO y standard derivatives.
- Reintenta la consulta si el contexto aún no está disponible; deja la ruta nativa intacta.
- Muestra GPU, límites y extensiones en la gráfica, junto con el motivo principal por el que cada par de lotes no se fusionó.
- Consultas de solo lectura: no modifica bindings, shaders, buffers, blend state, viewport ni consume `glGetError`.
- Pruebas host cubren el parseo de tokens de extensión y los motivos de bloqueo del planner.

## Candidatos de reducción de trabajo — sujetos a evidencia

Antes del backend propio se investigarán, solo si las mediciones lo justifican:
- Culling de partículas: prototipo opt-in v0.10.34-beta.1; solo sistemas individuales no batched con bounds verificables. Update y dt originales intactos; requiere A/B visual y de rendimiento.
- Actualizaciones parciales de buffers únicamente si una captura del driver identifica uploads o sincronizaciones costosas.
- Descartar profundidad/stencil solo en una fase/framebuffer donde se demuestre que esos tests no intervienen y el estado pueda restaurarse exactamente.
- Fusión de lotes solo para entradas adyacentes con equivalencia completa de estado; el orden Z y de visita siguen siendo barreras inviolables.

Ninguna propuesta cambia el renderer nativo en esta etapa. Exige medición A/B, validación visual y rollback.

## Próximas fases — todavía no implementadas

3. **Captura de geometría:** estudiar el layout real de vértices/índices y estados de atlas de GD 2.2.1. No suponer el layout de otra versión de Cocos.
4. **Backend experimental aislado:** crear buffer temporal y shader multi-textura GLES 2.0, sin tocar el draw nativo por defecto. Conservar UV, color, índices, mezcla, Z y orden.
5. **Comparación y rollback:** detrás de una opción desactivada por defecto, comparar la salida experimental con la nativa. Desactivar el backend ante mismatch de estado, error GL, recurso perdido o discrepancia visual.
6. **Activación progresiva:** solo después de pruebas host, compilación ARM64 y validación física en el Xiaomi.

## Regla de seguridad del renderer

Nunca interceptar o saltar `CCSpriteBatchNode::draw` ni emitir un draw alternativo hasta que la captura de geometría, el inventario de estado, la comparación visual y el rollback estén completos y comprobados. La planificación sombra no autoriza por sí sola a fusionar llamadas reales.


### Legibilidad del perfilador móvil (v0.10.6-beta.1)

- Aumenta el alto del panel al 82% de la pantalla.
- Separa bloqueos, resumen Z, secuencia y GLES en filas independientes.
- Divide las 16 entradas de la traza en dos filas de hasta ocho elementos.
- No altera los datos capturados, la barrera Z ni la ruta de dibujo.


### Segunda mejora de legibilidad móvil (v0.10.7-beta.1)

- Las filas de métricas y diagnóstico usan escalas de 0.24–0.28; los encabezados de los dos gráficos, 0.33.
- El panel utiliza hasta el 90% del alto disponible sin salir de los márgenes.
- Los códigos de bloqueo se muestran agrupados en dos secciones de valores; el resumen Z se acorta sin descartar métricas.
- Se conserva la separación de secuencia A/B y GLES.
- No cambia la planificación, la captura ni el orden de dibujo.

### Corrección del autoajuste de etiquetas (v0.10.8-beta.1)

- setPerformanceGraphLabel actualiza texto, mide el ancho sin escalar, aplica la escala preferida y la limita al ancho interior del panel con 28 unidades de margen.
- El ajuste se aplica tanto al crear las etiquetas como después de cada actualización dinámica.
- Escalas preferidas de 0.42–0.48 para filas de datos; la escala efectiva puede ser menor en una cadena especialmente larga.
- No cambia muestras, traza, planner, barrera Z ni llamadas de dibujo.

### Reorganización de lectura en móvil (v0.10.9-beta.1)

- Divide las métricas en tres filas cortas: FPS/frame/objetos/pico; B/CORE/SAVE/Q/TEX; coste V/M/R y partículas.
- Mantiene los diez bloqueos, los contadores de orden Z, hasta 16 entradas A/B y el inventario de capacidades GLES.
- Panel: 92% del ancho y 94% del alto disponible.
- Mueve el gráfico de tiempo por frame y reduce la altura vertical de ambas curvas para dejar un espacio claro antes de los diagnósticos.
- No cambia cómo se miden los frames, el planner, la barrera Z ni las llamadas de dibujo nativas.


### Consulta de extremos FPS con contexto de muestra (v0.10.10-beta.1)

- El botón EXTREMOS del perfilador abre tarjetas para el FPS mínimo y máximo dentro de las últimas 48 muestras (hasta 24 segundos).
- Cada muestra conserva FPS, frame time, objetos cargados y porcentaje del nivel medido en el mismo ciclo.
- Usa PlayLayer::getCurrentPercent(), que contempla niveles normales y Platformer en GD 2.2091.
- Los extremos ignoran valores no finitos, no asignan memoria dinámica y mantienen el primer punto ante empates.
- El panel es solo de lectura; no modifica el juego ni el renderer.


### Filtro de pausas en los extremos FPS (v0.10.11-beta.1)

- Cada muestra del búfer circular conserva un bit `paused`, actualizado en `PauseLayer::onEnter/onResume/onExit` y reiniciado con el ciclo de vida del nivel.
- El selector EXTREMOS ignora muestras con `paused == true`; la gráfica de historial general sigue mostrando todo el tiempo de pantalla.
- El encabezado indica `SOLO JUEGO` y el número de muestras válidas que entraron en el cálculo.
- Si todas las muestras del intervalo se capturaron en pausa, las tarjetas muestran SIN MUESTRAS en vez de tratar el menú como gameplay.
- El cambio es de clasificación de muestras; no altera el medidor de FPS ni la ruta nativa de renderizado.


### Draw Divide Android + reducción selectiva de glow (v0.10.12-beta.1)

- Draw Divide usa el Hz real leído de Android Display y un acumulador temporal para limitar las visitas completas del director. Los ciclos intermedios actualizan CCScheduler con el delta del director y procesan nextScene; el dibujo se mantiene completo a la frecuencia de pantalla.
- Se activa solo cuando el usuario habilita `draw-divide`, hay PlayLayer activo, no hay pausa/editor y el refresco es válido. El valor predeterminado es false; tras un hitch el pacing falla abierto y dibuja inmediatamente.
- HUD y perfilador distinguen FPS visuales (frames completos del director) de TPS (ciclos del bucle durante gameplay).
- La optimización de glow usa `TopScoreSelector<GameObject,20>` con tabla fija; el score es el área del sprite glow después de sus transformaciones de nodo. Oculta como máximo 20 glows; mantiene sprite principal, nodos, colisiones y física.
- No se intercepta ni reemplaza `CCSpriteBatchNode::draw`; RenderCore sigue siendo diagnóstico sombra y la ruta nativa se ejecuta en cada frame visual.
- Cuatro pruebas host nuevas validan top-20, estabilidad de empates, pacing 240→90Hz y fallback ante hitch/frecuencia inválida.


### Draw Divide — protección de interacción y pausa (v0.10.13-beta.1)

- El pacer usa CCDirector::getActualDeltaTime(), igual que el Draw Divide original; frameMs local queda para diagnóstico.
- drawDivideMaySkip permite omitir dibujos solo en gameplay estable, sin pausa, escena pendiente, cooldown de input ni render completo forzado.
- PauseLayer::customSetup activa el gate antes de construir controles; onResume/onExit lo liberan.
- GJBaseGameLayer::handleButton y CCMenuItem::selected/unselected/activate fuerzan dibujos completos durante 80–250 ms; apertura y salida de pausa utiliza 500 ms.
- Se conserva el ciclo original: CCScheduler::update() y setNextScene() en ciclos omitidos; una transición marca el siguiente ciclo como dibujo completo.
- Añade un test host de safety gate para pausa, escena, input y render forzado.


## Port de escritorio — diagnóstico GLES por plataforma (v0.10.20-beta.1)

- El inventario de la fase 2 usa la API GLES2 y sus cabeceras solo se compilan en Android.
- Windows x64 conserva el planner RenderCore y el resto del perfilador, pero no intenta consultar GLES2: la función compartida devuelve capacidades no disponibles y la interfaz indica que el inventario es Android-only.
- No se infiere que el contexto GL de escritorio sea GLES2 ni se reutilizan constantes/funciones GLES sin una implementación desktop específica.
- Un futuro inventario OpenGL de Windows deberá investigar las APIs y extensiones que realmente usa Geometry Dash Windows, mantener las consultas en el hilo GL correcto y tener sus propias pruebas.
- Esta separación es de compatibilidad de compilación/diagnóstico; no cambia la ruta nativa de dibujo ni activa el backend RenderCore.


### Draw Divide — reloj por ciclo e input general (v0.10.21-beta.1)

- El intervalo del pacer proviene de `steady_clock` medido entre entradas a `CCDirector::drawScene`; `getActualDeltaTime()` no se usa para pacing mientras se omite la ruta nativa.
- Antes de cada `CCScheduler::update` de un ciclo omitido se llama `CCDirector::calculateDeltaTime()`, manteniendo sincronizado el reloj interno y evitando reutilizar el delta del último dibujo completo.
- `CCDirector::noteInput` y `GJBaseGameLayer::handleButton` fuerzan un dibujo nativo completo y reinician la fase durante 250 ms. No se añade un hook global de CCMenuItem.
- El ajuste queda apagado por defecto hasta que se validen artefactos visuales, velocidad y trayectoria en el dispositivo real.


### Draw Divide — suspensión temporal fail-closed (v0.10.22-beta.1)

- Se suspende por completo la omisión de dibujos tras el reporte de desplazamiento lateral de la vista y estática gris en pausa.
- `drawDivideMaySkip()` devuelve siempre false; el hook ya no contiene una rama de frames omitidos y todos los ciclos pasan por el renderer nativo.
- La configuración guardada true se ignora y se registra un aviso; el texto de Geode identifica la función como suspendida.
- La suite host y CI verifican el gate fail-closed y prohíben la actualización manual del scheduler dentro de `RenderDirector`.
- La reactivación exige rediseñar el pacing y validar cámara, trayectoria, velocidad, interacción y pausa en un dispositivo real.


### Selección top-K y perfilado bajo demanda (v0.10.28-beta.1)

- `TopScoreSelector` usa un min-heap de capacidad fija: el coste de conservar K máximos pasa a O(N log K), con orden estable de empates y ordenación final O(K log K). El consumidor `applyObjectGlowReduction` sigue limitando la selección a 64 sprites glow y no cambia objetos principales.
- Los cronómetros de visibilidad/movimiento/rotación y la inspección de `m_batchNodes` quedan bajo demanda mientras la gráfica está abierta. La ruta nativa se llama de la misma manera; la optimización reduce trabajo que añadía el propio perfilador.
- La prueba de stress genera 5.000 puntuaciones deterministas y compara el top-64 con una referencia `stable_sort`. Esto valida corrección algorítmica, no mide el rendimiento real del juego.
- La fase de renderer propio permanece bloqueada: no se reordena ni fusiona Z, no se intercepta `CCSpriteBatchNode::draw` y no se envía geometría alternativa.


## Fase de evidencia Adreno 642L — anterior a nuevas optimizaciones de GPU

- Herramienta primaria: APA System Profiler (Android 12+; USB/ADB; valida compatibilidad de driver y enumera contadores GPU disponibles).
- Alternativa de sistema: AGI si APA no valida el dispositivo o no expone contadores.
- Captura nativa GLES: probar Qualcomm Snapdragon Profiler Snapshot; no dar por hecho que el driver del Xiaomi permite la captura.
- No usar APA Frame Profiler como benchmark nativo GLES: su Frame Profiler usa ANGLE para OpenGL sobre Vulkan y la compatibilidad de dispositivos se centra en Pixel.
- Correlacionar utilización GPU, instrucciones vertex/fragment, ancho de banda y fetch stalls con GPU S/B1/B10 de Render. Además validar que los timer queries internos realmente representan GPU time en este driver.
- Tras identificar B1/B10, añadir metadatos de batch en modo diagnóstico (quads, descendientes, tamaño de atlas/textura, visibilidad) con memoria fija y sin tocar draws.
- Ninguna optimización de fragmentos, buffers, FBO, depth/stencil, shader o batching se implementa hasta que una traza pruebe el cuello de botella y una prueba visual confirme equivalencia de imagen y orden Z.

Consulta RENDER_ADRENO_PROFILING_PLAYBOOK.md para pasos y matriz de interpretación.



## Instrumentación de metadatos B0–B111 — completada en v0.10.36-beta.1

- El informe de lotes GPU conserva, por índice original, identidad del nodo, quads/capacidad del atlas, conteos de hijos/descendientes, visibilidad, nombre GL y tamaño en píxeles de la textura.
- Los datos se guardan en arrays fijos y se consultan por intervalo de captura; no hay recorrido de sprites individuales dentro de cada draw.
- Los dos lotes más costosos del historial compatible muestran esos metadatos directamente en GRAFICA.
- El historial de tiempos no mezcla snapshots con diferente identidad/carga. Las consultas asíncronas pendientes de un fingerprint antiguo se descartan y reservan su slot hasta que el driver informe que terminaron.
- El hook mantiene una única llamada a `CCSpriteBatchNode::draw()`; no se envía geometría alternativa ni se cambia secuencia de visita, Z, shaders o blending.
- Suite host ampliada a 67 casos. Compilación y empaquetado de Geode 5/6 aún deben confirmarse en CI para este commit.

### Siguiente etapa: correlación externa, no optimización especulativa

1. Hacer una traza breve de gameplay con APA System Profiler y registrar solo contadores que el Adreno/driver exponga.
2. Correlacionar el intervalo con B-index, quads, descendientes, atlas/textura y visibilidad reportados por Render.
3. Separar saturación de fragmentos, vértices, memoria, CPU/driver y throttling sostenido.
4. Seleccionar una sola hipótesis. Mantener fallback y opt-in si cambia render.
5. A/B con ruta nativa equivalente y validar visualmente orden Z, transparencia, shaders, físicas, colisiones y transiciones.

No habilitar fusión/reordenación de lotes, cambios de attachments, profundidad/stencil, shader, buffer parcial ni descarte por oclusión sin evidencia externa y validación específica. Los tiempos B son por llamada y no se suman como partición de GPU S.


## Reducción de coste del análisis de partículas — v0.10.37-beta.1

- El cálculo del AABB transformado cambia de cuatro esquinas a centro y semiextensiones de una transformación afín. Se valida cada intermediario, se añade un guard de redondeo de 32·epsilon por magnitud y se redondea hacia afuera un ULP; si algo no es finito, no se descarta.
- La intersección de viewport se comprueba en la primera partícula y luego cada cuatro partículas. La monotonía del bounds hace segura la reducción de sondas: una vez que el bounds acumulado toca el viewport, no puede volver a quedar fuera.
- La comprobación final del AABB completo se mantiene para sistemas cortos o cuando la intersección aparece entre sondas.
- En un sistema totalmente offscreen de 112 partículas se pasan de 112 sondas intermedias + final a 29 sondas + final. Es una reducción de trabajo aritmético repetido, no un resultado medido de GPU/FPS.
- Cuatro pruebas nuevas validan la secuencia, la equivalencia matemática contra la referencia de cuatro esquinas, que una partícula visible en cualquier índice nunca se descarte y que coordenadas grandes con cancelación fallen conservadoramente.
- El culling permanece opt-in y apagado por defecto. El objetivo es reducir el coste CPU del propio culling, para que la medición real pueda decidir si el ahorro GPU neto merece la pena.



## Priorización de propuestas CPU/visibilidad/glow — revisión 2026-12-21

Las seis ideas enviadas para Render se han auditado contra Geometry Dash 2.2091 y la implementación v0.10.39-beta.1. No se autoriza aplicar directamente los cambios de cámara, omisión global de updates ni purga de caché.

Orden acordado:
1. **Diagnóstico de visibilidad sin cambiar comportamiento.** Aprovechar la gráfica existente (Pre / Enter / Area / Particles / Other) para distinguir selección espacial de actualización de objetos activos. Si una parte domina, medir sus conteos antes de diseñar un culling.
2. **Evaluar el presupuesto de glow ya implementado.** La selección top-K oculta solo sprites m_glowSprite y conserva objetos/triggers; probar los límites existentes 0/20/64 bajo A/B.
3. **Evaluar límites de partículas ya implementados.** Probar cap e intervalo por separado. No reactivar culling offscreen por defecto: la experiencia previa del usuario fue negativa.
4. **Diagnóstico acotado de GJEffectManager.** Solo si la traza demuestra que updatePulseEffects/updateEffects pesa; no hacer frame skipping del gestor.
5. **Clasificación de objetos estáticos y labels.** Bloqueada hasta demostrar en cada clase que no existe update dinámico, vínculo a grupos/triggers, contador o acción.
6. **Memoria de texturas.** Bloqueada hasta demostrar crecimiento de memoria por texturas no referenciadas; nunca purgar dentro de PlayLayer::onExit sin controlar el fin de la transición y las referencias.

Invariantes: no estrechar m_cameraWidth; no ocultar todos los GameObjectType::Decoration; no retornar desde addGlow/customSetup en general; no cambiar dt, scheduler, orden Z, shaders, blending, simulación, físicas, colisiones ni input. Toda hipótesis de rendimiento necesita medición en el Xiaomi 11 Lite 5G NE / Adreno 642L y prueba A/B; el ranking "impacto alto" de una propuesta no sustituye un perfil.


## Referentes externos de renderizado — 2026-12-21

Consultar `RENDER_REFERENCE_MODS_RESEARCH.md` antes de diseñar nuevas rutas gráficas.

Prioridad:
1. Medir dimensiones reales del ShaderLayer render target original y del viewport, luego A/B del `shader-rt-cap` existente. Level Shaders Fix documenta targets de 2608² / 1304² / 652² y el uso de resolución nativa; Render ya tiene una reducción de render target de ShaderLayer, pero debe validar content scale, pixelate, rotación y efectos.
2. Usar APA/Adreno para distinguir limitación fragment/memory de CPU/transform/submit. Si no hay límite GPU, no diseñar el escalador global.
3. Si hay límite GPU fill/bandwidth, estudiar un render scale global de GJBaseGameLayer con una sola FBO/texture, bilinear upscale y estado GL preservado. Nunca combinar dos capturadores FBO al benchmarkear.
4. Bismuth es una referencia arquitectónica de investigación, no un port: su renderer requiere GL 4.3/WGL y multi-draw indirect, aunque Adreno anuncie GLES 3.2; la ruta Android necesitaría backend separado. Respetar estrictamente la cláusula de licencia anti-binario IA-modificado y no reutilizar código fuente.

No modificar runtime hasta obtener las dimensiones del target/viewport y una traza de hardware. La escala de resolución no reduce trabajo de CPU del gameplay.


## Paso 1 en curso — medición ShaderLayer RT/viewport

v0.10.40-beta.1 añade un log por identidad de target, también con `shader-rt-cap=false`. Primero se registra el RT original y el viewport/frame físico; con cap habilitado se registra la resolución reemplazada y la reducción de área real. El cap continúa OFF por defecto. No comenzar un escalador global hasta analizar logs reales y validar efectos visuales.


## Paso 2 — correlación CPU/GPU por lote (v0.10.41-beta.1)

- La captura interna añade `CPUcall Bx`: duración de pared de la llamada nativa `CCSpriteBatchNode::draw()` en el mismo índice seleccionado para la muestra GPU.
- La duración comienza después de configurar la query y termina inmediatamente después de la llamada; puede incluir espera del driver y no es CPU activa.
- Ventanas CPU se reinician cuando cambia el nodo, la carga/metadatos o desaparece el índice; las medias históricas se combinan solo si `sameGpuBatchWorkload` coincide.
- El draw nativo continúa ejecutándose exactamente una vez. Esta es instrumentación opt-in de captura, no una optimización de gameplay.
- Correlación externa pendiente: APA CPU scheduling (`Running`) + Adreno `GPU Queue 0` y contadores que el driver exponga. La reducción global de resolución sigue bloqueada hasta probar que fragment/fill/bandwidth es el límite.


## Siguiente subfase — separar batch CPU previo al atlas y llamada del atlas (diseño, no implementado)

La medición `CPUcall Bx` de v0.10.41-beta.1 cubre toda la llamada nativa `CCSpriteBatchNode::draw()`. Una referencia Cocos 2.x hace visible una división interna útil: actualización de transforms de hijos, seguida de `CCTextureAtlas::drawQuads()`. El atlas expone `isDirty()`, que indica que su VBO necesita actualización, y `getTotalQuads()`.

Diseño preferido, solo después de correlacionar la traza APA:
- Activar durante la captura opt-in y solo en el batch seleccionado.
- Tomar el timestamp en la entrada de `CCSpriteBatchNode::draw()`.
- En el `CCTextureAtlas::drawQuads()` del atlas coincidente, capturar el tiempo previo al atlas, `isDirty()`, número de quads y duración de la llamada nativa.
- Retener el tiempo completo `CPUcall Bx` como referencia.

No instrumentar cada `CCSprite::updateTransform()`, no recorrer hijos por segunda vez, no asignar memoria, no ejecutar GL extra ni alterar la llamada nativa. La duración del atlas incluye potencialmente binding, upload condicional, envío del draw y esperas del driver: `isDirty()` no demuestra una transferencia costosa por sí sola.

### Puertas de validación

1. Revisar el comportamiento real de Geode/GD 2.2091, porque la fuente consultada es un fork Cocos2d-x para OpenGD 1.71.
2. Probar que el hook de `CCTextureAtlas::drawQuads()` se activa una vez para el atlas objetivo y que el draw nativo no se duplica ni se omite.
3. Comparar la sobrecarga del perfilador con captura OFF y ON.
4. Compilar y pasar pruebas host/CI antes de distribuir.
5. No convertir el diagnóstico en una optimización de VBO hasta que APA y las métricas muestren que esa transferencia es un coste dominante.

Esta subfase no relaja orden Z, transparencia, shaders, geometría ni estados GL; no activa render scale ni cambia el renderer nativo.


## Optimización CPU aplicada antes del backend GLES — v0.10.42-beta.1

El primer cambio práctico no necesita sustituir el renderer ni capturar geometría completa: poda recorridos recursivos de subárboles de sprites batched completamente limpios. Cocos ya evita recalcular el quad de un sprite no dirty, pero su `CCNode::updateTransform()` todavía visita los descendientes. El hook de Render omite únicamente esa recursión de hijos; mantiene intacto `CCSprite::updateTransform()`. Render añade un tracker por sprite, propagación de dirty a ancestros, priming al activar y fail-open si la jerarquía no coincide.

Ajuste `skip-clean-sprite-subtrees` desactivado por defecto. No cambia el trabajo GPU, draw calls, el orden Z ni los estados de render. Su potencial es CPU y depende de cuántos subárboles permanezcan estáticos en el nivel. La fase debe superar CI y validación visual antes de considerar activarla.


### Nota de compatibilidad de hooks

Geode 6.1.0 no expone una dirección hookeable para `CCSprite::setDirty(bool)`; no usar ese método en `$modify`. El tracker ahora se alimenta desde setters públicos virtuales y `setDirtyRecursively(bool)`. En una rama con `m_bRecursiveDirty`, Render fuerza el recorrido completo de todos los descendientes durante ese frame; solo las ramas limpias fuera de ese caso se pueden podar.


### Cambios de jerarquía y dirty-recursive

La optimización ya considera `addChild`, `removeChild`, `removeAllChildrenWithCleanup` y `reorderChild`. El enlace `setBatchNode()` no sube por parent porque Cocos lo invoca durante algunos attach antes de establecer el parent; `addChild()` marca el padre tras completar la operación. `CCSprite::updateTransform()` observa `m_bRecursiveDirty` y fuerza el recorrido completo de todos los descendientes en el frame de un cambio recursivo, luego deja que el tracker se limpie nodo por nodo.


## v0.10.51-beta.1 — filtro conservador de quads degenerados

El filtro del atlas reconoce ahora, además del quad completamente colapsado, sprites con ancho o alto cero. La condición suficiente es que las cuatro posiciones XYZ sean finitas y contengan como máximo dos posiciones distintas. Por tanto, cualquier triángulo construido con esos vértices repite al menos un punto y tiene área geométrica nula, sin depender de la diagonal usada.

No se intenta detectar toda colinealidad posible ni aplicar tolerancias: los falsos negativos conservan el draw nativo; no se acepta descartar geometría casi degenerada. La integración conserva shader estándar, atlas limpio, allocations/contexto válidos, rangos originales y orden; iOS sigue nativo. Se agregan seis regresiones host. Build y A/B real pendientes, sin prometer FPS.


## v0.10.52-beta.1 — reducir coste del filtro de atlas

Se optimiza el predicado CPU de geometría degenerada. La ruta común de quads normales detecta una tercera posición XYZ distinta y sale inmediatamente, sin construir arrays temporales ni ejecutar el bucle de posiciones únicas. El criterio de descarte sigue limitado a cuatro posiciones finitas con como máximo dos posiciones distintas; no se amplía a tolerancias ni colinealidad aproximada. Dos regresiones host protegen el nuevo orden de comparaciones. Es una optimización del coste de reconstrucción de caché, no una promesa de FPS.


## v0.10.53-beta.1 — compactación experimental de índices

La nueva ruta opcional transforma el conjunto de quads supervivientes en un único stream de índices preservando su orden nativo. Se evita el límite de cuatro rangos y se envía un solo draw. La geometría, atlas, EBO original, blending y orden Z no se alteran. El toggle empieza desactivado; la compatibilidad real del puntero de índices cliente y el coste CPU/driver requieren pruebas en hardware. Prioridad posterior: dirty-range uploads con invalidación ante cualquier mutación estructural.


## v0.10.54-beta.1 — dos experimentos de coste de dibujo

La actualización parcial del atlas utiliza el rango min/max de updateQuad, conservando el VBO/EBO original. Estructura, resize, acceso bruto o cualquier identidad/contexto dudoso obligan al upload completo. El rango solo se sube en builds GLES/GL no-VAO/no-triangle-strip, gameplay y si cubre <=75% de quads. Debido a posibles sincronizaciones de glBufferSubData con frames previos, está desactivado por defecto.

El culling por quad proyecta los cuatro vértices de cada quad a clip-space usando la matriz real del batch. Eliminar solo cuando todo el bounding box queda fuera de pantalla con margen de 2%; no se culla con datos no finitos, w<=0, shader custom, grid ni sorting manual. El MVP entra en la caché para rehacer el listado al cambiar la cámara. Ambos toggles son independientes y opt-in. 120 pruebas host; A/B pendiente.


## v0.10.54-beta.1 — compute GPU en slots fijos

Render incorpora una tercera ruta para el mismo test screen-space: compute shader con un invocation por quad, SSBO de vértices y salida de índices en slots deterministas. Para no cambiar el blending, no usa atomic append ni compaction prefix-sum; deja el índice original por quad o repite el primer índice seis veces para producir área cero. No altera atlas, UV, color, Z, blend o física y no requiere readback CPU. GLES 3.1+ / GL 4.3+ únicamente; iOS y otros contextos caen al CPU/native. Off por defecto, caché de buffers para 8 atlas; resultados en hardware aún no medidos.


## Laggy Wave 2 — objeto duplicado, geometría y batches (2026-12-22)

El archivo `Laggy Wave 2.gdlvl` contiene 473,691 objetos, 49 IDs y 5,916 coordenadas X/Y distintas. Se identifican 461,783 registros exactos repetidos (97.486%). Los IDs 1, 289, 8 y 291 suman 381,333 objetos (~80.5%). La tabla y las variaciones de sus propiedades están en `RENDER_LEVEL_ANALYSIS_2026-12-22.md`.

### Por qué no deduplicar GameObjects

- Una instancia igual en el archivo no es una referencia compartida a un mismo objeto del motor. Cada instancia puede contribuir al recorrido de escena, blending, orden Z, visibilidad, grupos, triggers y colisiones.
- Los cuatro IDs principales presentan múltiples variantes serializadas, especialmente flips, rotación, canal de color y metadatos de editor/grupo. La igualdad de ID no es identidad de geometría/render state.
- Solo 2,299 runs consecutivos contienen 5,297 registros. La mayoría de los registros repetidos no son contiguos; una compactación local en el parser tampoco reduce el coste de las instancias que el motor ya creó.
- Las propiedades de escala 32/128/129 no están serializadas para esos cuatro IDs en este nivel; no asumir escalas distintas ni inyectar valores.

### Reutilización segura de datos

La única hipótesis que debe investigarse primero es reutilizar datos inmutables de plantilla (por ejemplo, la región de atlas/UV o topología local de quad) y mantener por instancia sus vértices transformados, color, alpha, Z, visibilidad y objeto de colisión. No compartir ni sobrescribir los slots de atlas de las instancias. Cocos ya agrupa sprites compatibles por nodo de batch/atlas; el recuento de IDs del archivo no corresponde al número de draw calls.

### Draw calls y siguiente paso

No combinar lotes por ID. Cualquier reducción real debe conservar secuencia nativa y solo puede considerar entradas adyacentes con estado completo compatible: atlas/textura, shader, blend, parent/grid, transform, cámara, vertex-Z y Z-order. RenderCore sigue siendo un planner sombra y no debe presentarse como reducción real de GL draws. La siguiente evidencia necesaria es una correlación en gameplay entre IDs/objetos cargados y metadatos B0–B111 del batch, más APA/Adreno para separar CPU submit, vertex, fragment y ancho de banda.

**Estado:** herramienta de análisis y pruebas host añadidas en la rama experimental; ningún hook de atlas ni draw custom reactivado. La prueba en el teléfono afectado para beta.2 sigue siendo la puerta previa a cualquier reactivación.


## v0.10.65-beta.1 — ampliar resolución global

La escena completa admite 20–100 % de escala interna. A 20 % se procesa aproximadamente 4 % del área de píxeles original. El valor predeterminado continúa en 80 % y el controlador adaptativo puede descender al suelo de 20 % solo tras presión sostenida. No es una optimización de CPU para niveles limitados por lógica; el efecto esperado es aliviar fragment/texture bandwidth en escenas limitadas por GPU, a cambio de nitidez. Validar con A/B en mismo nivel, tramo, dispositivo, refresco y temperatura. Sin cifra de FPS hasta medir.
