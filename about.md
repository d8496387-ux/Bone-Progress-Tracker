## v0.10.78-beta.1 — menú Liquid Glass

- Burbuja circular Render en el menú principal y en pausa.
- No se añade ningún overlay al PlayLayer; la burbuja se oculta al jugar y reaparece al pausar.
- Panel translúcido con cambio rápido de perfil y ULDM para el siguiente nivel.
- Ajustes avanzados conservan el panel nativo de Geode y la confirmación de Draw Divide.

## v0.10.77-beta.1 — fast path conservador para sprites hoja

- Evita llamadas nativas updateTransform() de sprites hoja batched solo si los flags nativos indican estado limpio y no hay hijos.
- No usa el tracker experimental de subárboles ni altera geometría, atlas, orden Z o gameplay.
- La optimización recursiva continúa desactivada mientras se completa la validación en Android.

## v0.10.76-beta.1 — reconstrucción del motor Draw Divide

- Se separa el decisor de Draw Divide en un motor puro y comprobable, con motivo explícito para cada dibujo nativo o replay.
- El replay exige gameplay activo, snapshot válido, escena visible/compatible, ausencia de pausa, input, transición y warmup completado.
- Cambios de objetivo, hitches y datos de pacing inválidos fuerzan dibujo completo y reanclan el reloj.
- El Director y el scheduler nativos siguen ejecutándose en cada ciclo; no se altera delta, input, físicas, colisiones, triggers ni orden Z.
- Se conserva el fast path de atlas/subárboles suspendido hasta una prueba de estabilidad en el Android afectado.
- Se añaden seis pruebas de equivalencia/seguridad del motor. La prueba en dispositivo y la comparación A/B siguen pendientes.

## v0.10.75-beta.1 — omitir pasada Follow vacía

- Añade una comprobación O(1) de la lista de acciones Follow antes de entrar en la rutina nativa.
- Si la lista está vacía, omite la pasada; si contiene al menos una acción, conserva el procesamiento nativo completo.
- Usa los nombres de campo correspondientes a Geode 5 / GD 2.2081 y Geode 6 / GD 2.2091.
- Si el gestor de efectos no está disponible, no aplica el atajo y mantiene la llamada nativa.
- No altera grupos, posiciones, velocidades, físicas, colisiones, triggers ni orden Z.
- Añade pruebas host para lista vacía y lista activa.


- Añade una comprobación O(1) de las colecciones activas antes de entrar en las rutinas nativas processMoveActions y processRotationActions.
- Si todas las colecciones relevantes están vacías, omite esa pasada; cuando hay al menos una acción registrada, se ejecuta el código nativo original sin modificaciones.
- Contempla los nombres de campos de Geode 5 / GD 2.2081 y Geode 6 / GD 2.2091.
- No cambia valores, tiempos, posiciones, rotaciones, grupos, triggers, físicas, colisiones ni orden Z.
- Mantiene las pruebas de regresión para cada colección y añade validación estática de ambas rutas de compatibilidad.

## v0.10.73-beta.1 — partículas con actualización escalonada

- Distribuye las actualizaciones iniciales de los sistemas de partículas entre distintos fotogramas, en lugar de ejecutar todos los emisores en el mismo ciclo.
- Conserva el intervalo configurado (2–4 fotogramas) y acumula el delta completo para cada simulación; la cadencia nativa se mantiene cuando el intervalo es 1.
- Recalcula la fase si cambia el intervalo y la reinicia al desactivar partículas o al omitir sistemas demostrados fuera de pantalla.
- Es una optimización de picos de CPU: no reduce por sí sola el trabajo medio total de simulación ni garantiza un aumento concreto de FPS.
- Solo afecta a partículas visuales; no toca objetos, hitboxes, colisiones, triggers, físicas ni orden Z.

## v0.10.72-beta.1 — pausa segura y niveles grandes
El menú de pausa se dibuja por la ruta nativa: Render descarta el fotograma almacenado de Draw Divide y desactiva el renderizado de resolución reducida mientras la pausa está activa. Al reanudar, fuerza un fotograma completo antes de volver a optimizar.

La política de niveles grandes permanece activa: intervalos de partículas de 2, 3 y 4 frames desde 50.000, 100.000 y 150.000 objetos, respectivamente.

## v0.10.71-beta.1 — niveles de 50k–150k objetos

Estado de validación: CI de Android ARM64 y Windows x64 pendiente.

- Política adaptativa para reducir actualizaciones de partículas en niveles enormes.
- Umbrales 50k/100k/150k con opción para desactivarla.
- Sin cambios en gameplay, colisiones, triggers ni físicas.

## v0.10.70-beta.1 — caché contextual de partículas

- Evita volver a recorrer todos los datos de un emisor demostrado fuera de pantalla cada cuatro fotogramas.
- Invalida la caché si cambia la transformada mundial, viewport, modo de posición o cantidad de partículas; realiza auditoría cada 120 fotogramas.
- Los resultados visibles o inciertos conservan la reevaluación cada cuatro fotogramas y la ruta nativa para estados no verificables.
- Tres pruebas host nuevas. La mejora real debe medirse con A/B en Android y Windows.

## v0.10.69-beta.1 — correcciones de estabilidad

# Render


## v0.10.68-beta.1 — optimizaciones runtime de Fase 3

- Reduce capas de glow decorativo redundantes cuando hay cuatro o más objetos No Touch próximos; conserva el objeto principal y los grupos con triggers.
- Limita la frecuencia de Area Move/Rotate/Scale/Fade/Tint solo si hay varios efectos activos y todos sus grupos están compuestos por decoración No Touch.
- En ULDM oculta textos 914 largos repetidos en cascada solo cuando son estáticos, No Touch y no pertenecen a grupos; restaura visibilidad al salir del nivel.
- Limita ciclos Spawn Multi Trigger de delay corto únicamente para grupos No Touch; la primera activación se conserva y los grupos ambiguos siguen la ruta nativa.
- Añade contadores runtime de cambios aplicados. No representa una medición de FPS ni garantiza una ganancia sin pruebas A/B en dispositivos.

## v0.10.67-beta.1 — caché de recursos gráficos entre sesiones

- Conserva un render target validado al salir del nivel y volver a entrar, siempre que el contexto OpenGL permanezca igual.
- Descarta el target secundario para limitar memoria retenida.
- Libera recursos de forma segura ante fallos o cambios de contexto.
- Esta caché aplica a recreaciones de PlayLayer; no acelera el botón de reinicio tras morir.
- No modifica objetos, geometría, físicas, triggers ni orden Z.

## v0.10.65-beta.1 — resolución global desde 20 %

- Amplía la escala interna de la escena completa de 50–100 % a 20–100 %.
- 20 % procesa aproximadamente el 4 % de los píxeles originales; 50 % procesa el 25 %.
- El valor predeterminado continúa en 80 %. El controlador adaptativo puede descender hasta 20 % ante presión sostenida y recuperar escala gradualmente.
- A escalas bajas la imagen pierde nitidez. No cambia física, colisiones, triggers, input, TPS ni scheduler.
- Ganancia FPS real pendiente de A/B en Android y Windows.

## v0.10.64-beta.1 — simulación de partículas fuera de pantalla

- En Máxima potencia, Render omite la simulación de sistemas de partículas demostrablemente fuera de pantalla, además de su dibujo.
- El veredicto de visibilidad se comparte entre update y draw y se renueva cada 4 fotogramas; los casos no verificables o con presupuesto agotado usan la ruta nativa.
- La opción manual de culling activa el mismo ahorro fuera de Máxima potencia.
- Es una optimización visual: los efectos pueden quedarse congelados mientras estén fuera del viewport. No modifica la simulación global, los objetos, triggers, colisiones ni físicas.
- 4 pruebas host nuevas para caché, caducidad, reset y contador de fotogramas. Mejora FPS real pendiente de A/B en Android y Windows.

## v0.10.63-beta.1 — resolución global dinámica de escena

- Añade un render target para reducir la resolución de **toda la escena** del nivel, en vez de limitarse a ShaderLayer.
- En **Máxima potencia** arranca al 80 % de escala; fuera de ese modo se puede activar manualmente entre 50 y 100 %.
- Ajuste dinámico con histéresis: reduce 10 puntos cuando la escena permanece lenta y recupera 5 puntos tras estabilidad.
- Reutiliza objetivos de render y valida contexto GL, textura y framebuffer. Si falla, vuelve a la visita nativa.
- Mantiene nativos Director, scheduler, TPS, input, física, colisiones, triggers y GameObjects.
- La calidad visual puede reducirse. La ganancia FPS requiere A/B real en dispositivo y no se da por demostrada todavía.

## v0.10.62-beta.1 — perfiles Draw Divide

- Añade el perfil fijo de **144 FPS** a Draw Divide.
- El planificador limita el objetivo a la frecuencia física detectada; no fuerza 144 Hz en pantallas que no lo admiten.
- No modifica la simulación ni el scheduler nativo. Draw Divide continúa siendo experimental y requiere confirmación para perfiles manuales.

## v0.10.61-beta.1 — acceso a configuración desde pausa

- Añade botón **RENDER** al menú de pausa.
- Abre la ventana de ajustes nativa de Geode para Render.
- Busca un espacio libre comprobando las áreas ocupadas por los botones existentes; no desplaza ni sustituye controles nativos.
- Las funciones avanzadas de la captura quedan en investigación: la imagen no identifica el mod ni aporta su código; no se copian algoritmos especulativos.
 
## v0.10.60-beta.1 — prueba por batch del estado de render (fase 4)

- Captura estado inmediatamente después del draw nativo, en un solo frame por ventana de informe de 0,5 s; evita consultas GL repetidas en todos los frames.
- Solo acepta el programa stock PositionTextureColor activo, escritura RGBA completa y blending desactivado o ADD con factores que anulan el destino cuando alpha fuente es 1.
- La prueba de clipping exige padres inspeccionados sin grid y stencil, scissor, depth, alpha-to-coverage, sample coverage, alpha-test y color logic op desactivados.
- Asocia la prueba a identidad de batch/atlas/textura, buffers, contexto GL y frame exacto; draws duplicados del mismo batch invalidan la prueba.
- 11 pruebas host nuevas; 183 totales. Ruta nativa intacta, sin culling ni promesa de FPS. Validación en dispositivo pendiente.


## v0.10.59-beta.1 — asociación segura de alpha de textura (fase 3)

- Captura máscaras solo desde CCTexture2D::initWithImage si CCImage tiene alpha, 8 bits por componente, textura RGBA8888 y dimensiones/UV máximas exactas.
- No usa CCImage::getDataLen(): Cocos devuelve ancho × alto, no bytes. El tamaño RGBA se calcula con overflow comprobado y formato validado.
- Asocia la máscara con dirección + CCObject::m_uID + nombre GL + tamaño + formato. Caché LRU de 16 entradas; no retiene CCTexture2D y se invalida al reinitializar datos/PVR/ETC o liberar GL.
- Consulta el sampler GL actual; acepta nearest/linear, clamp-to-edge, sin mipmaps, sampler objects no enlazados y anisotropía máxima 1.
- El analizador marca alpha de textura conocido para candidatos; shader/blend, clipping y estabilidad siguen bloqueados. safeHiddenQuads=0; no se omiten draws.
- 16 pruebas host nuevas; 172 casos totales. Contención Android preservada y producción intacta.

## v0.10.58-beta.1 — prueba conservadora de alpha de textura (fase 2)

- Helper CPU RGBA8: cada bloque 8×8 solo se marca opaco si todos sus texels tienen alpha 255.
- Consultas UV con suma prefija de bloques no opacos y margen de un texel para filtrado.
- Rechaza mipmaps, wrap o huella de filtro desconocidos, UV inválidas, buffers incompletos y texturas excesivas.
- 11 nuevas pruebas host; 156 casos totales.
- Primitiva aislada: no captura ni conserva fuentes de textura en runtime, no activa hooks ni cambia el dibujo.
- Atlas, shaders, uploads y Move/Rotate permanecen nativos.
- Paquetes actuales: Android ARM64 y Windows x64. Los manifiestos no anuncian iOS y los archivos .geode no incluyen binario iOS.

## v0.10.57-beta.1 — detector de superposición exacta (fase 1)

- Analiza los vértices reales de los quads de atlas limpios durante una captura explícita del perfilador.
- Agrupa geometrías convexas, planas y bit-exactamente iguales solo dentro del mismo batch y atlas; usa el índice del atlas para distinguir el quad posterior.
- Limita cada muestra a 8.192 quads y rota el tramo inspeccionado en niveles grandes.
- Informa coincidencias geométricas, pero no las declara seguras mientras no se prueben alpha de textura, shader/blend, clipping y estabilidad.
- No oculta sprites ni cambia GameObjects, colisiones, triggers, física u orden Z. El culling permanece desactivado.
- Mantiene la contención beta.2: dibujo, subida y destrucción nativos del atlas; Move/Rotate nativos.

## v0.10.56-beta.2

- Hotfix de contención: elimina el detour de Render sobre `CCTextureAtlas` y vuelve a uploads/draws/destrucción nativos.
- Suspende rutas experimentales de filtrado GPU/CPU de atlas y el batch fast path; los ajustes quedan ignorados temporalmente.
- Move/Rotate usa de nuevo los procesadores nativos de Geometry Dash. La captura de tiempos sigue disponible.
- Partículas, glow y ShaderLayer permanecen activos.
- La traza Android apunta al destructor del atlas, pero la causa raíz requiere confirmación en el dispositivo.

## v0.10.56-beta.1

- Experimental custom Move/Rotate scheduling for GD 2.2091, controlled by `experimental-custom-move-rotate` (off by default).
- Move uses Render's own traversal and the 2.2091 dynamic offset formula, including rotation and per-axis scale; static and optimized groups are both handled. The low-level `moveObjects` helper remains in use for command stamps, disabled-object positions, hitboxes and spatial-section bookkeeping.
- Rotate uses Render's own command-index scheduler, center-map stamping and static/optimized group selection. It reuses low-level `claimRotationAction`, `claimMoveAction` and `rotateObjects` to preserve pivot movement, collision and section bookkeeping.
- Custom Rotate is limited to isolated frames. When Move, Follow, player-follow or Transform actions overlap, lock-object-rotation is enabled, or required center/transform nodes are missing, it falls back to the native high-level Rotate processor. Geode 5 / GD 2.2081 also remains native.
- Six new host tests; 136 total. No measured FPS improvement is claimed until same-device A/B testing.

## v0.10.55-beta.1

- Adds an experimental aggressive frustum-culling mode: Android/Windows tries the existing GPU compute quad test and enables conservative offscreen-particle draw culling. Unsupported compute paths fall back to native drawing; particle simulation is preserved.
- Skips native Move/Rotate action processing only when all corresponding 2.2091 action containers are empty. Active triggers continue through the game's native functions.
- Uses Geode's optimized `geode::Label` for Render's frequently refreshed FPS/device HUD and skips exact duplicate `CCLabelBMFont::setString` updates.
- Caches the GL compute-version capability result per context, avoiding repeated GL_VERSION parsing on every batch.
- Existing ShaderLayer render-target scaling and particle quality controls remain available. This is not a whole-scene dynamic-resolution compositor; UI remains at native resolution.
- GPU rotation of active trigger groups and a global dynamic-resolution FBO are not included: both require a separate renderer/pass design to preserve group transforms, Z, shaders, UI, and object state.
- Four new host regression tests; 130 total. Hardware A/B remains pending.

## v0.10.54-beta.1

- Experimental partial VBO upload: sends only the contiguous dirty quad range when all changes are tracked through updateQuad and the previous VBO is known complete.
- Structural atlas operations and raw quad pointer access invalidate/disable tracking; uncertain cases retain the native full upload.
- Experimental per-quad screen culling: projects all four quad corners through the active batch MVP and skips only quads fully outside the viewport plus margin.
- Both features are Android/Windows opt-in and disabled by default. 120 host tests. Hardware A/B pending.

# Render

## v0.10.53-beta.1

- Experimental opt-in: compacta los índices de quads retenidos en una sola lista de cliente y usa una única llamada GL, incluso cuando están dispersos por el atlas.
- Mantiene el VBO original y los índices fuente en el mismo orden. No altera geometría, UV, color, Z ni blending.
- Android/Windows, shader estándar, atlas limpio y hasta 16.383 quads; desactivado por defecto. A/B pendiente.

# Render

## v0.10.52-beta.1

- Acelera la clasificación CPU de quads degenerados: rechaza geometría normal al detectar una tercera posición XYZ distinta, sin arrays temporales ni bucles de conteo.
- Mantiene el mismo criterio conservador de dos posiciones finitas como máximo y el fallback nativo ante incertidumbre.
- Es una reducción del coste de reconstruir la caché del filtro; no se atribuye una ganancia de FPS sin A/B.

# Render

## v0.10.51-beta.1

- CPU/GPU: filtra quads colapsados y geometría de ancho/alto cero en batches limpios con el shader estándar.
- Solo omite quads cuyos cuatro vértices finitos contienen como máximo dos posiciones XYZ distintas; cualquier triángulo resultante repite un vértice y tiene área cero.
- Conserva índices y orden del atlas. Dibuja únicamente rangos contiguos nativos; caché por atlas hasta que su geometría cambia.
- Requiere al menos 256 quads, 32 ocultos y ahorro proporcional a los rangos; si el filtro no compensa, usa el draw completo original.
- Fallback nativo para datos no finitos, geometría incierta, atlas dirty, shaders personalizados, grid, sorting o demasiados rangos. iOS conserva el draw nativo.
- Incluye las mejoras de Máxima potencia de v0.10.48 y el fast path de batches de v0.10.49.
- No cambia Z, shaders del juego, blending, geometría visible, física ni colisiones. FPS real pendiente de A/B.

# Render

## v0.10.49-beta.1

- CPU batch fast path: Android/Windows omite el despacho virtual `updateTransform()` de raíces cuyo subárbol batched está verificado limpio.
- Conserva array de hijos en orden, setup de shader, blend y llamada única al atlas; cualquier estado desconocido vuelve a la ruta nativa.
- iOS conserva el draw stock por falta del binding 2.2091 de `drawQuads()`.
- Mantiene las optimizaciones de Máxima potencia de v0.10.48: partículas 16/24/48, glow adicional y ShaderLayer reducido por gama.
- No altera Z, geometría, física ni colisiones. La ganancia FPS requiere A/B real.

# Render

## v0.10.48-beta.1

- CPU: salta la llamada completa `updateTransform()` para subárboles batched verificados limpios.
- GPU: Máxima potencia duplica el presupuesto de glow decorativo (tope 64), usa pools de partículas 16/24/48 y activa ShaderLayer a escala lineal 0.30/0.42/0.58 según gama.
- ShaderLayer solo se autoescala con perfil automático; Manual y Estabilidad conservan control explícito.
- Cualquier fallo del tracker/RT usa la ruta nativa o restaura el target original. No cambia Z, blending de gameplay, física ni colisiones.
- La calidad de efectos puede reducirse; ganancia FPS pendiente de A/B.

## v0.10.46-beta.1

- Separa el tiempo CPU previo al atlas (`PRE`) de la llamada completa `CCTextureAtlas::drawQuads()` (`AT`).
- Añade `D:x/y`, muestras con `isDirty()` activo antes del draw.
- Solo mide el atlas del lote seleccionado durante CAPTURA; el método nativo se ejecuta una vez.
- Hook Android/Windows; omitido en iOS por falta del binding 2.2091.
- Diagnóstico: no promete FPS ni mide bytes VBO.


## v0.10.45-beta.1

- Grafica M/R con promedio, pico y cantidad de llamadas de movimiento y rotacion por ventana.
- Las rutinas nativas siguen intactas; mejora el diagnostico, no promete FPS extra.


## v0.10.44-beta.1

- Añade objetivos fijos de Draw Divide: 90, 120, 240, 360 y 480 FPS.
- Cada objetivo se limita automáticamente a los Hz reales de la pantalla y conserva el aviso de cadencia fraccionaria.
- El Director y scheduler nativos siguen ejecutándose; Draw Divide solo reduce la frecuencia de dibujos completos de escena.
- Dos pruebas host nuevas. Experimental, requiere confirmación y continúa desactivado por defecto; no disponible en iOS.

## v0.10.43-beta.1

- Añade un fast path CPU para omitir updateTransform solo en sprites batched hoja confirmados limpios y sin hijos.
- Usa el tracker de subarboles, respeta priming, dirty propio/recursivo y recorridos forzados; no lee offsets privados.
- Mantiene CCSpriteBatchNode::draw, atlas, blending, orden Z, shaders, fisica y colisiones nativos.
- Experimental, OFF por defecto; nueve pruebas host. Prueba visual/A-B en PC y Android pendiente.

## v0.10.42-beta.1

- Añade poda experimental de la recursión CPU de `CCNode::updateTransform()` para subárboles de sprites batched completamente limpios; `CCSprite::updateTransform()` sigue ejecutándose.
- Un tracker por sprite recibe cambios de setters públicos, `setDirtyRecursively` y cambios de jerarquía; el motor nativo sigue actualizando los sprites modificados y dibujando los atlas.
- OFF por defecto y fail-open para estructuras no reconocidas.
- No cambia Z, shaders, blending, draw calls, buffers, física o colisiones.
- Cuatro pruebas host nuevas; prueba de rendimiento y visual en Xiaomi pendiente.

## v0.10.41-beta.1

- Añade medición de duración de llamada CPU para el mismo lote nativo que se selecciona para la muestra GPU.
- Los tiempos se toman alrededor de `CCSpriteBatchNode::draw()` y se guardan por índice B0–B111; la llamada nativa sigue ejecutándose exactamente una vez.
- El panel muestra el lote con mayor duración media de llamada como `CPUcall Bx`, separado de `GPU HOT Bx`.
- La métrica CPU es tiempo de pared dentro de la llamada: puede incluir espera/bloqueo del driver y no equivale a CPU ejecutando instrucciones. Debe contrastarse con APA.
- Las ventanas se descartan cuando cambia la identidad o carga del lote; no se mezclan objetos distintos.
- Diagnóstico únicamente: no cambia Z, shaders, blending, buffers, FBO, física, colisiones ni el dibujo nativo. Suite host: 72 casos.

## v0.10.40-beta.1

- Amplía el diagnóstico de ShaderLayer: registra las dimensiones originales del render target y del viewport/pantalla física, incluso con el recorte desactivado.
- Al activar el recorte, informa la resolución resultante y el porcentaje real de área de píxeles conservada/reducida.
- La captura se realiza una vez por identidad de render target; no consulta GL ni escribe logs en cada frame.
- No cambia la resolución, los shaders, los filtros, el blending, el orden Z ni la ruta nativa. Es instrumentación para medir el siguiente paso.
- Suite host: 72 casos; requiere una captura en el dispositivo para obtener las dimensiones reales.

## v0.10.39-beta.1

- El hook de Draw Divide retorna directamente a CCNode::visit cuando la función está desactivada; evita comparar el puntero de cada nodo y evaluar condiciones de replay en cada visita.
- Render solo construye el contexto de replay, consulta la escena pendiente y verifica la geometría de la captura cuando Draw Divide está activo.
- Los hooks de CCSpriteBatchNode, CCParticleSystemQuad y ShaderLayer evitan la lógica del temporizador cuando no hay captura GPU o se está midiendo la escena completa; solo finalizan una query que realmente comenzó.
- Conserva las llamadas nativas de dibujo/visita, el scheduler, el orden Z, shaders, blending, simulación, colisiones y físicas.
- Suite host: 72 casos. Cambio estructural del coste de instrumentación; la mejora de FPS debe medirse con A/B en el dispositivo.

## v0.10.38-beta.1

- Reduce la sobrecarga de la captura GPU: el lote objetivo se resuelve una vez por fotograma y se selecciona por identidad de puntero, sin recorrer hasta 112 entradas dentro de cada llamada draw.
- Limita a un intento por fotograma las consultas de lote, partículas y ShaderLayer. Si el pool de queries está ocupado o el driver no inicia la consulta, Render no repite el sondeo en cada objeto.
- Mantiene el muestreo asíncrono y una única llamada nativa de dibujo. No altera contenido, orden Z, shaders, blending, partículas, colisiones ni físicas.
- Añade una prueba host para el gate de intento único; suite total: 72 casos.
- Es una reducción del coste del perfilador durante la captura, no una promesa de más FPS con GRAFICA cerrada. La ganancia de gameplay requiere A/B sin instrumentación.

## v0.10.37-beta.1

- Optimiza el análisis CPU del culling experimental: mantiene una comprobación inmediata y luego consulta intersección cada cuatro partículas mientras acumula los límites.
- Sustituye la transformación repetida de cuatro esquinas del AABB por la fórmula afín de centro y semiextensiones; añade un margen de error proporcional a la magnitud numérica y redondea hacia afuera; falla abierto ante resultados no finitos.
- El conjunto acumulado sigue creciendo de forma monótona. Ninguna partícula que interseque el viewport se descarta: los sistemas pequeños también reciben la comprobación final conservadora.
- Añade cuatro pruebas host de cadencia, equivalencia con la referencia de cuatro esquinas, partículas visibles en cualquier posición y cancelación numérica grande; suite total: 71 casos.
- El culling continúa opt-in y apagado por defecto. Esto reduce trabajo del análisis cuando se activa, pero aún requiere medir su coste real y el ahorro neto en el Xiaomi. No se afirma una mejora de FPS.
- No cambia el dibujo nativo, orden Z, shaders, blending, actualización de partículas, físicas ni colisiones.

## v0.10.36-beta.1

- Amplía el diagnóstico de B0–B111 con metadatos de lectura: quads/capacidad del atlas, hijos/descendientes, dimensiones de textura y visibilidad.
- Muestra los metadatos de los dos lotes con mayor tiempo GPU observado para ayudar a identificar qué recursos contienen.
- Usa almacenamiento fijo y conserva el índice original de `PlayLayer::m_batchNodes`; no recorre sprites individuales ni modifica la ruta nativa de dibujo.
- Invalida promedios y consultas asíncronas pendientes cuando cambia la identidad o la carga observada de un lote, evitando mezclar cohortes distintas.
- Añade tres pruebas host; suite total: 67 casos.
- Es instrumentación diagnóstica, no una optimización gráfica ni una promesa de FPS. La correlación con APA/Adreno y el beneficio de cualquier cambio posterior siguen pendientes de captura física.

## v0.10.35-beta.1

- Añade salida temprana conservadora al culling: deja de recorrer partículas cuando el límite acumulado ya toca el viewport, sin suprimir el dibujo nativo.
- Incorpora un depurador que cuenta por qué cada sistema no se descarta: batch, cámara, grid, transformación 3D, datos, presupuesto o partículas potencialmente visibles.
- Muestra fotogramas capturados y conserva el intervalo parcial al detener la captura.
- Añade dos pruebas host para la salida temprana y la atribución del motivo dominante. Suite total: 64 casos.
- El culling sigue opt-in y apagado por defecto; ahorro neto e integridad visual pendientes de A/B físico.

## v0.10.34-beta.1

- Añade culling experimental, opt-in y desactivado por defecto, de sistemas de partículas individuales completamente fuera del viewport.
- Conserva la actualización nativa y el dt; sistemas batched y transformaciones no verificables usan el dibujo original.
- Añade presupuestos fijos por fotograma y métricas de CPU, sistemas omitidos y partículas examinadas.
- Añade seis pruebas host de bounds, modos Free/Relative/Grouped, esquinas rotadas y datos inválidos.
- La ganancia GPU y la integridad visual requieren A/B físico.


## v0.10.33-beta.1

- Amplía el perfil GPU a 112 índices originales de m_batchNodes y corrige la rotación para que B0 también reciba muestras.
- Muestra los cuatro lotes con mayor promedio ponderado en el historial capturado.
- Conserva consultas asíncronas y dibujo nativo; no fusiona ni reordena lotes.
- Añade dos pruebas host; suite total: 56 casos.
- Culling de partículas, buffers parciales y cambios depth/stencil/batching siguen siendo candidatos condicionados, no optimizaciones activadas.


## v0.10.32-beta.1

- Desglosa el coste CPU de updateVisibility en PRE, AREA, ENTER, PART y REST, con promedios y cantidades de muestras.
- Solo cronometra durante captura activa; no altera culling, objetos, cámara, orden Z, shaders ni simulación.
- Añade tres pruebas host; suite total: 55 casos.

## v0.10.31-beta.1

- Muestra el coste GPU de cada uno de los primeros ocho índices de m_batchNodes (B0–B7) por separado, con muestras rotatorias y estables.
- La captura de lotes funciona aunque el análisis sombra de RenderCore esté desactivado; no altera orden, dibujo ni estado gráfico.
- Añade tres pruebas host; suite total: 52 casos.

## v0.10.30-beta.1

- Añade captura independiente de la visibilidad del panel, con historial persistente al pausar/reanudar.
- Separa muestras GPU de escena completa, lotes de sprites, partículas y ShaderLayer, con consultas asíncronas no anidadas.
- La medición de updateVisibility muestra promedio, pico y número de llamadas.
- Tres nuevas pruebas host validan el acumulador de fase CPU; suite total: 49 casos.

## v0.10.29-beta.1

- Añade medición GPU opcional con GL_EXT_disjoint_timer_query en Android, bajo demanda y solo cuando las funciones del controlador están disponibles.
- Comprueba disponibilidad antes de leer cada resultado; no usa glFinish ni espera a la GPU.
- Descarta resultados durante GL_GPU_DISJOINT_EXT y cuando cambia o se pierde el contexto EGL. Windows/iOS muestran N/D.
- El temporizador solo envuelve la llamada nativa CCDirector::drawScene; no modifica estado GL, orden Z, shaders, simulación, física ni colisiones.
- Añade tres pruebas host del acumulador GPU; la suite pasa a 46 casos.

- El perfilador ahora es bajo demanda: al cerrar la gráfica se omite el recorrido de `m_batchNodes`, el almacenamiento de muestras históricas y los cronómetros detallados por frame; al abrirla se reinicia el historial.
- La selección de brillos usa un min-heap fijo O(N log K), conservando empates estables y un máximo de 64 candidatos sin asignaciones por entrada.
- Se añaden 43 pruebas host, incluida una comparación de 5.000 candidatos contra una referencia estable.
- No se modifica el Director, scheduler, orden de dibujo, física, controles ni colisiones.

## v0.10.27-beta.1

- Refuerza la optimización de decoración: duplica el presupuesto de brillos desde 50.000 objetos y lo limita a 64.
- Ante lag crítico, el alivio automático puede ocultar temporalmente hasta 64 de los sprites de brillo más grandes; restaura el presupuesto configurado tras 4 segundos de FPS estables.
- Mantiene el filtrado High Detail por LDM nativo y no elimina objetos de gameplay, triggers, colisiones ni físicas.

## v0.10.26-beta.1

- Refuerza la caché de Draw Divide: compara origen X/Y, dimensiones físicas y tamaño lógico.
- Ante rotación, desplazamiento del viewport o cambio de resolución, descarta la captura antigua, dibuja una escena nativa completa y vuelve a capturar.
- Añade dos pruebas host para invalidación de geometría y tolerancia de redondeo. Sigue experimental, desactivada por defecto y sin validación física.

## v0.10.25-beta.2

- Amplía el flujo oficial de compilación y fusión a Android ARM64, Windows x64 e iOS ARM64.
- El paquete combinado verifica las tres bibliotecas: damian.render.android64.so, damian.render.dll y damian.render.ios.dylib.
- Añade compatibilidad de metadatos para Geometry Dash iOS 2.2091.
- iOS incluye el resto de Render con OpenGLES ES2; Draw Divide queda desactivado y no puede habilitarse hasta implementar y probar la propiedad del contexto EAGL.
- El replay de escena continúa preservando la entrada nativa al Director en Android/Windows. La compilación no sustituye pruebas reales de dispositivo.

## v0.10.24-beta.1

- Rediseña Draw Divide para reutilizar una captura completa de la última escena en los ciclos de dibujo intermedios.
- El CCDirector nativo sigue ejecutándose en todos los ciclos. Conserva delta, CCScheduler, transiciones, contador de frames y presentación.
- El hook solo sustituye la visita visual del nodo raíz; pausa, entrada, transiciones, grid, resolución distinta, textura inválida y framebuffer fuera de pantalla fuerzan el dibujo nativo.
- Draw Divide permanece desactivado por defecto y exige confirmación nueva en cada versión.

## v0.10.22-beta.1

- Suspende Draw Divide por completo tras el reporte de desplazamiento lateral de la vista y estática gris en pausa.
- El gate del pacer ahora falla cerrado siempre; ni una configuración Geode guardada en `true` puede omitir un dibujo nativo.
- El scheduler vuelve a avanzar exclusivamente dentro de `CCDirector::drawScene()`; se elimina la actualización manual de ciclos omitidos del camino activo.
- Añade una prueba host que exige que Draw Divide nunca omita frames hasta una reescritura y un retest visual en dispositivo.
- Las demás optimizaciones y el renderer nativo permanecen sin cambios.

# Render

## v0.10.21-beta.1

- Corrige el reloj de Draw Divide: cada ciclo omitido actualiza el delta del Director antes de ejecutar el scheduler, evitando reutilizar el tiempo del último dibujo y acelerar la simulación.
- El pacing visual usa el intervalo monotónico medido entre entradas a drawScene, no un getActualDeltaTime que queda desactualizado durante los ciclos omitidos.
- El hook general de entrada del Director y el input de gameplay fuerzan un dibujo nativo completo durante el cooldown; esto protege también las rutas táctiles que no pasan por GJBaseGameLayer::handleButton.
- Draw Divide queda desactivado por defecto mientras se completa el retest físico de artefactos y sincronización.

## v0.10.20-beta.1

- Aísla el inventario GLES2 por plataforma: Android conserva las consultas activas y Windows compila un stub sin dependencias GLES.
- El panel de rendimiento indica que el sondeo GLES es exclusivo de Android en vez de mostrar un contexto eternamente pendiente en PC.
- Añade una prueba host para el stub de escritorio y refuerza CI para impedir que GLES2 se filtre a Win64.
- Conserva RenderCore, las opciones compartidas, los metadatos Android/Windows y el objetivo de paquete combinado.

# Render

## v0.10.19-beta.1

- Corrige la validación de la dependencia Win32 para que coincida con la sintaxis CMake usada por Geode.
- CI comprueba que la primera versión de About y Changelog coincida exactamente con mod.json, evitando encabezados antiguos por encima de la versión actual.
- El HUD conserva la lectura dinámica de la versión del mod cargado por Geode; no usa un número fijo.
- Mantiene un único paquete combinado para Android ARM64 y Windows x64. La nueva build debe superar CI y la auditoría del artefacto.
- Conserva el ID damian.render y Geode SDK 6.1.0.

# Render

## v0.10.18-beta.1

- Unifica el nombre visible del mod como **Render** y sincroniza la versión actual en los metadatos y la documentación que muestra Geode.
- Declara compatibilidad de Geometry Dash 2.2091 para Android y Windows; ya no deja a Windows sin una plataforma admitida en `mod.json`.
- Añade un adaptador de Windows x64 para consultar memoria RAM, núcleos de CPU y frecuencia del monitor donde está la ventana del juego, sin cargar JNI ni cabeceras POSIX.
- Mantiene el adaptador JNI y la compilación Android ARM64; ambas plataformas se compilan por separado y se combinan en un único paquete Geode.
- Corrige tildes, nombres y descripciones de los ajustes en español; permite Unicode en los nombres visibles y valida que manifiesto y código tengan las mismas claves.
- El retest en Android y Windows sigue dependiendo de pruebas reales en Geometry Dash.

# Render

## v0.10.15-beta.1

- Retira el hook global `RenderMenuItem : CCMenuItem` después de un crash Android SIGILL en `CCMenuItem::unselected()`.
- No intercepta globalmente selected/unselected/activate; evita modificar la ruta base usada por CCMenuItemSprite.
- Mantiene el gate de Draw Divide durante todo el ciclo del menú de pausa y el cooldown de press/release de gameplay.
- Añade una regla CI para rechazar la reintroducción del hook global.
- Mantiene Draw Divide desactivado por defecto. El retest físico de arranque y navegación sigue pendiente.

## v0.10.14-beta.1

- Ancla el pacing a un dibujo nativo completo al activarse, después de resetearse y al cambiar el refresco de pantalla.
- Evita que el primer ciclo tras una interacción, pausa/reanudación o cambio de Hz empiece omitiendo el dibujo.
- Los valores delta/Hz inválidos y refrescos fuera del rango admitido siguen usando el dibujo completo.
- Añade pruebas host para reactivación, cambio de frecuencia, reset y entradas NaN/infinito/cero/negativas.
- Mantiene Draw Divide desactivado por defecto; no se modifica el scheduler ni el renderer nativo.

## v0.10.13-beta.1

- Corrige artefactos visuales al interactuar con Draw Divide.
- Usa CCDirector::getActualDeltaTime(), igual que el Draw Divide original.
- (Histórico) El hook global de CCMenuItem se retiró en v0.10.15-beta.1 por el crash SIGILL en unselected().
- Fuerza dibujos completos tras press/release de botones de gameplay.
- PauseLayer se marca activo antes de construir el menú y permanece excluido de Draw Divide durante la pausa.
- Mantiene scheduler update y setNextScene() del ciclo original; una transición fuerza el siguiente dibujo completo.
- Añade una prueba host para el gate de seguridad de input, pausa, escena y render forzado.

## v0.10.12-beta.1

- Adapta Draw Divide a Android mediante la frecuencia de pantalla detectada por JNI.
- Omite visitas/dibujos completos intermedios y ejecuta el scheduler del juego en esos ciclos; solo gameplay y con toggle apagado por defecto.
- Añade lectura separada de FPS visuales y TPS del bucle de juego en HUD/perfilador.
- Selecciona hasta 20 GameObjects visibles con glow de mayor área transformada y oculta únicamente esos sprites de brillo.
- Mantiene la ruta de dibujo nativa en los frames renderizados, conserva físicas/colisiones y restaura glows al salir del nivel.
- Añade 4 pruebas host para selección top-20 y pacing 240→90 Hz, fallback ante pausa larga y frecuencia no válida.

## v0.10.11-beta.1

- Excluye los intervalos muestreados en la pantalla de pausa al elegir FPS mínimo y máximo.
- La gráfica de historial sigue mostrando el FPS real del juego y de sus menús; solo las tarjetas EXTREMOS filtran la pausa.
- Cada muestra guarda si se tomó durante gameplay o pausa; la etiqueta indica `SOLO JUEGO` y muestra el número de puntos válidos.
- Añade dos pruebas host para confirmar que los extremos ignoran la pausa y que una ventana sin muestras de gameplay no inventa resultados.

Mod experimental de rendimiento y diagnóstico para Geometry Dash Android 2.2.1 (2.2091) / Geode 6.1.0.

## v0.10.10-beta.1

- Reorganiza el resumen FPS/frame/objetos/pico en una fila y separa los contadores B/CORE/SAVE/Q/TEX/GLOW del coste V/M/R y partículas.
- Mantiene los diez contadores BLOQ, el resumen de orden Z, las 16 entradas A/B y las capacidades GLES.
- Amplía el panel al 92% del ancho y 94% del alto disponible; desplaza las dos gráficas para dejar una zona de diagnóstico independiente.
- No modifica la captura de muestras, el planner, la barrera Z ni el dibujo nativo.

**Aviso:** RenderCore continúa como analizador en sombra; no afirma fusiones reales de draw calls ni mejoras de FPS.


## v0.10.10-beta.1

- Añade el botón EXTREMOS al perfilador en vivo.
- Abre dos tarjetas comparativas: FPS mínimo y FPS máximo de las últimas 48 muestras (hasta 24 segundos).
- Cada punto conserva FPS, objetos cargados, porcentaje nativo del nivel y tiempo por frame en el mismo instante.
- Los valores ausentes se muestran como N/D. El panel no modifica el juego ni el renderer.



## v0.10.54-beta.1 — Compute GPU experimental

- En Android/Windows compatibles, puede evaluar en paralelo la visibilidad por quad mediante compute shader. GLES 3.1+ o GL 4.3+, sin VAO ni triangle-strip; el ajuste empieza apagado.
- La salida usa slots de índices fijos, mantiene el orden original y reemplaza un quad rechazado por dos triángulos de área cero. No hay readback a CPU, mutación de VBO/EBO nativos ni reordenación.
- Si el contexto no soporta compute, fallan los puntos de entrada, el shader no compila o el atlas no cumple las condiciones, se utiliza el camino CPU/nativo.
- 126 pruebas host. La ganancia neta depende del coste del compute, el driver y la densidad de quads descartables; requiere A/B en hardware.
