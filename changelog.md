## v0.10.78-beta.1 — menú flotante Liquid Glass

- Añade una burbuja circular de acceso a Render en el menú principal y en el menú de pausa.
- La burbuja no se instala en PlayLayer, por lo que desaparece durante el gameplay y reaparece al pausar.
- Añade un panel Liquid Glass translúcido con controles rápidos para el perfil de rendimiento y ULDM del siguiente nivel.
- Conserva la pantalla nativa de Geode para todos los ajustes avanzados; Draw Divide mantiene su confirmación explícita.
- Reutiliza el botón existente de pausa y busca espacio libre para evitar solaparse con los controles nativos.

## v0.10.77-beta.1 — recuperar fast path seguro para sprites hoja

- Recupera una optimización temprana limitada a sprites hoja dentro de CCSpriteBatchNode.
- Omite updateTransform() solo cuando los flags nativos isDirty() y m_bRecursiveDirty están apagados y no existen hijos.
- No depende del tracker de subárboles, no modifica atlas/GL ni orden Z y conserva la ruta nativa para cualquier estado ambiguo.
- El fast path recursivo y el draw personalizado de subárboles siguen desactivados hasta completar pruebas de estabilidad Android.
- Añade una prueba host para todas las condiciones de entrada y salida.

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

## v0.10.69-beta.1 — correcciones de estabilidad en Fase 3

- El acumulador de Area Effects ahora separa cada conjunto de efectos por identidad y reinicia el tiempo pendiente al cambiar el conjunto o dejar de ser seguro; evita transferir delta de un grupo decorativo a otro.
- Spawn Multi Trigger con remapeo de grupos sigue siempre la ruta nativa; el throttle solo se aplica cuando no hay remapeo que pueda redirigirlo a objetos de gameplay.
- Añade una regresión de prueba para el aislamiento de acumuladores por conjunto de efectos.
- No elimina objetos ni triggers. Los casos ambiguos siguen la ruta nativa.

## v0.10.68-beta.1 — optimizaciones runtime de Fase 3

- Reduce glow decorativo duplicado en clústeres densos de objetos No Touch; conserva el objeto base.
- Limita actualizaciones Area solo con múltiples efectos y grupos objetivo verificados como decorativos, acumulando el tiempo para conservar la duración visual.
- En ULDM oculta duplicados largos de Text Object 914 estáticos, No Touch y sin grupos; restaura su visibilidad al salir del nivel.
- Limita repeticiones de Spawn Multi Trigger solo cuando el grupo objetivo se verifica como decorativo: Balanced ajusta temporalmente delays cortos y ULDM conserva la primera activación.
- Nunca elimina objetos ni triggers. Los grupos de gameplay, los objetos con hitbox y los casos ambiguos usan la ruta nativa.
- Añade contadores runtime y cinco pruebas de política. Sin afirmación de FPS hasta medir en dispositivos reales.

## v0.10.67-beta.1 — Caché acotada entre sesiones de PlayLayer

- Conserva un render target validado al salir del nivel y volver a entrar, cuando el contexto OpenGL permanece igual.
- Descarta el target spare al salir del nivel para limitar memoria retenida.
- Libera o abandona de forma segura recursos ante fallos o cambio de contexto.
- No modifica objetos, geometría, físicas, triggers ni orden Z.

## v0.10.65-beta.1 — resolución global desde 20 %

- Amplía el control de resolución global de escena a 20–100 % (antes 50–100 %).
- El 20 % usa alrededor del 4 % de los píxeles originales; mantiene el 80 % predeterminado.
- El controlador adaptativo también puede bajar hasta 20 %, con la misma histéresis, enfriamiento y recuperación lenta.
- Conserva validación GL/FBO, reutilización de objetivos y fallback al render nativo si falla.
- La calidad visual se reduce mucho en 20 %. Sin afirmación de FPS hasta completar A/B en dispositivo.

## v0.10.64-beta.1 — simulación de partículas fuera de pantalla

- Añade un early-out de CPU: los sistemas de partículas completamente fuera de pantalla omiten también su actualización, no solo su dibujo.
- Reutiliza un único veredicto conservador entre update y draw; se refresca cada 4 fotogramas y falla abierto al vencer, agotar presupuesto o encontrar jerarquías/cámaras/datos no compatibles.
- Máxima potencia lo activa automáticamente; el ajuste manual existente también lo controla. No se tocan objetos, triggers, colisiones, física ni scheduler global.
- Los efectos congelados pueden reanudarse desde su estado visual anterior al volver a la vista. Validación de rendimiento real pendiente de A/B en dispositivo.

## v0.10.63-beta.1 — resolución global dinámica de escena

- Añade un render target de resolución reducida para la escena completa del nivel en Android y Windows; deja de limitar el escalado a ShaderLayer.
- En **Máxima potencia** se activa automáticamente al 80 %; también hay ajuste manual de 50–100 % fuera de ese modo.
- Controlador adaptativo: baja 10 puntos tras presión sostenida y recupera 5 después de estabilidad prolongada, con enfriamiento entre cambios.
- Reutiliza un objetivo activo y otro de reserva; comprueba contexto GL, textura y framebuffer.
- Ante errores de asignación o validación restaura la visita nativa. No modifica objetos, colisiones, triggers, física, input, scheduler ni TPS.
- La escena puede verse menos nítida. La ganancia FPS queda pendiente de pruebas A/B reales en Android y Windows.

## v0.10.62-beta.1 — perfil 144 FPS

- Añade opción fija de 144 FPS a Draw Divide.
- Planificador y validador comprueban el nuevo objetivo y mantienen el límite de Hz físicos.
- Pruebas host ampliadas para el objetivo 144; Draw Divide sigue desactivado por defecto.

## v0.10.61-beta.1 — botón Render en pausa

- Añade acceso directo **RENDER** a la configuración completa del mod desde PauseLayer.
- La posición se calcula con el detector de áreas libres y vuelve a comprobar el espacio después de instalar el botón de gráfica.
- Abre el popup de ajustes de Geode; los valores siguen guardándose mediante el sistema normal de settings.
- No altera FPS, sincronización, simulación ni renderizado por sí mismo.

## v0.10.60-beta.1 — prueba por batch de shader/blend y clipping

- Captura GL state tras el draw nativo en un solo frame por ventana de informe de 0,5 s: programa stock activo, blending y máscara RGBA.
- Acepta solo blending ADD con factores compatibles con alpha fuente 1 o blending desactivado.
- Bloquea clipping si hay grid, stencil, scissor, depth, cobertura, alpha-test, color logic op o padres no verificables.
- Snapshot ligado a batch/atlas/textura/VBO/contexto y frame; doble draw invalida el resultado.
- 11 pruebas host nuevas; 183 totales. Sin cambios a la ruta nativa ni culling; FPS real pendiente de A/B.


- Añade caché LRU no propietaria de 16 máscaras RGBA8, keyed por dirección, ID Cocos, nombre GL, dimensiones y formato; no retiene objetos ni engancha destructores.
- Captura solo CCImage con alpha + 8 bpc que produce RGBA8888 y UV sin padding. Invalida entradas al reinitializar datos/PVR/ETC o liberar textura GL.
- Verifica el sampler real: filtros nearest/linear, clamp-to-edge, sin mipmaps, sampler objects no enlazados y anisotropía 1.
- Solo marca textureAlphaKnownOpaque. Shader/blend, clipping y estabilidad siguen desconocidos; no hay ocultación ni draw skip.
- No usa CCImage::getDataLen() porque devuelve ancho × alto, no bytes RGBA.
- 16 regresiones nuevas; 172 pruebas host totales. Android ARM64 + Windows x64.

- Implementa máscara CPU RGBA8 en celdas 8×8; un solo texel no opaco invalida el bloque.
- Las consultas UV amplían el área por un texel y usan suma prefija para verificar todos los bloques cubiertos.
- Falla cerrado con mipmaps, wrap o huella de filtrado desconocidos; rechaza UV no finitas/fuera de rango, stride/buffer inválidos y mapas excesivos.
- Añade 11 regresiones host (156 casos). No se conecta al runtime ni oculta quads: la fuente y vida útil de texturas quedan por verificar.
- Los paquetes actuales incluyen Android ARM64 y Windows x64; el manifiesto no declara iOS.

## v0.10.57-beta.1 — detector de superposición exacta (fase 1, diagnóstico)

- Captura hasta 8.192 quads limpios por muestra después del dibujo nativo; rota el tramo analizado en niveles grandes.
- Agrupa geometría convexa y plana bit-exacta únicamente dentro del mismo batch y atlas. Utiliza el índice del atlas para respetar el orden interno de dibujo.
- Añade nueve regresiones host para igualdad geométrica, límites de batch/atlas, coordenadas exactas, geometría inválida, NaN, opacidad y orden ambiguo.
- Los candidatos solo prueban coincidencia geométrica. No se infiere alpha opaco del atlas, del color ni del ID; shader/blend, clipping y estabilidad siguen sin demostrar.
- No hay culling en esta fase: ningún sprite ni GameObject se oculta. Se conserva la ruta nativa de Cocos y la contención Android beta.2.

## v0.10.56-beta.2 — hotfix de contención de crash Android

- La traza recibida termina en `CCTextureAtlas::~CCTextureAtlas()`; eso señala el punto del fallo, no demuestra por sí solo qué lo corrompió.
- Retira el hook de Render sobre `CCTextureAtlas` y sus cachés de seguimiento de atlas. Uploads, destrucción y dibujo del atlas vuelven a las implementaciones nativas.
- Suspende temporalmente filtrado/compactación/culling GPU de quads, subidas parciales de VBO y el fast path de subárboles batched, incluso en Máxima potencia.
- Revierte Move/Rotate propio al procesamiento nativo de Geometry Dash; se conserva solo la captura de tiempos.
- Se mantienen los controles de partículas, glow y ShaderLayer que no dependen del hook de atlas.
- Esta versión sirve para aislar el cierre; no se declara resuelto hasta repetir la prueba en el dispositivo Android afectado.

## v0.10.56-beta.1 — custom Move/Rotate scheduling (experimental)

- Adds an opt-in Render-owned Move pass for GD 2.2091. It reproduces dynamic offset rotation and per-axis scaling, processes static and optimized groups in native order, and delegates per-object bookkeeping to the low-level `moveObjects` primitive.
- Adds an opt-in isolated Rotate pass for GD 2.2091. Render owns command-index selection, center-group stamping, static/optimized group selection and rotation scheduling; low-level `claimRotationAction`, `claimMoveAction` and `rotateObjects` preserve collision/section updates.
- Custom Rotate falls back to the native processor when Move, Follow, player-follow or Transform actions overlap, lock-object-rotation is enabled, or required center/transform state is missing.
- The new setting is disabled by default. It is only compiled for GD 2.2091; Geode 5 / GD 2.2081 retains the original path.
- Adds six host regression tests (136 total). No FPS gain is claimed; device A/B and visual comparison are still required.

## v0.10.55-beta.1 — frustum culling, trigger fast paths and HUD labels

- Adds an opt-in aggressive frustum profile. It enables the existing GPU compute quad-culling path and conservative particle draw culling. Unsupported GPU compute, dirty atlases, incompatible shaders, and uncertain GL state retain the native atlas draw. Particle updates and simulation are not skipped.
- Adds empty-action gates before native Move/Rotate processing. The hook returns only if all matching action containers are empty; active trigger actions are executed by Geometry Dash exactly as before.
- Replaces Render's frequently refreshed FPS and device HUD nodes with Geode's `geode::Label`, and avoids rebuilding any BMFont label when an exact duplicate string is assigned.
- Memoizes GL compute support for the lifetime of the active context.
- Keeps the existing ShaderLayer-only render-target reduction; no global scene FBO or whole-scene dynamic resolution is introduced. UI remains native resolution.
- Adds four host tests (130 total). No hardware FPS improvement is claimed pending A/B tests.

## v0.10.54-beta.1 — VBO partial upload + screen-space quad culling (experimental)

- Partial VBO upload tracks updates through CCTextureAtlas::updateQuad and uses glBufferSubData for the contiguous min/max range only when the previous VBO contents are known complete.
- Atlas insert/remove/move/resize/total changes invalidate the tracker. getQuads and externally supplied setQuads pointers permanently disable partial updates for that atlas; unrecognized storage/context changes fall back to the native full upload.
- Upload is limited to Android/Windows non-VAO, non-triangle-strip builds, in active gameplay. A range wider than 75% of the atlas uses the full native upload.
- Adds optional per-quad clip-space culling using the batch projection × model-view matrix. It rejects only quads whose four finite vertices are in front of the eye and whose projected XY bounds lie wholly outside the clip rectangle plus 2% margin. Unknown matrix, non-finite values, vertices crossing the eye, grids, manual sorting or custom shaders use native drawing.
- Both switches are independent and off by default. 11 new host regressions; total 120 cases. A/B performance and visual validation remain pending. Partial glBufferSubData may synchronize with in-flight GPU work, so it is not assumed to be faster.

## v0.10.53-beta.1 — compactación experimental del índice del atlas

- Añade una alternativa opt-in al filtro por rangos: reúne en una lista compacta los seis índices originales de cada quad visible y los envía en una sola llamada glDrawElements.
- Puede filtrar atlas con quads descartables muy fragmentados, donde la ruta previa de cuatro rangos regresaba al draw completo.
- No modifica las posiciones, colores, UV, índices nativos ni VBO/EBO del atlas. Conserva la secuencia original de triángulos/atlas; usa el VBO original y un puntero de índices de cliente durante el draw, restaurando el EBO previamente enlazado.
- Limitado a 16.383 quads por los índices de 16 bits, shader PositionTextureColor, atlas limpio, sin grid ni ordenación manual, al menos 256 quads, 32 ocultos y un 25% descartable. Solo Android/Windows.
- Toggle independiente, apagado por defecto. Si la llamada compacta no está disponible, cae al draw nativo.
- Tres pruebas host cubren orden, umbral y lote totalmente colapsado. A/B de rendimiento y artefactos visuales pendientes; no se declara una ganancia de FPS.

## v0.10.52-beta.1 — clasificador rápido de quads degenerados

- Reescribe el predicado del filtro de atlas con un punto ancla y, como máximo, una posición alternativa.
- Los quads normales suelen rechazarse al detectar una tercera posición distinta, evitando arrays temporales y bucles de conteo.
- Conserva exactamente la condición segura anterior: solo descarta cuatro vértices XYZ finitos con una o dos posiciones distintas. Datos no finitos o tres/cuatro posiciones distintas fallan abierto.
- No cambia rangos, índices, orden Z, shaders, blending, física ni colisiones. iOS conserva el draw nativo.
- Añade dos regresiones host para el segundo punto en el último vértice y el rechazo temprano de una tercera posición. FPS real pendiente de A/B; esta mejora reduce el coste CPU de reconstruir la caché, no garantiza más FPS.

## v0.10.51-beta.1 — filtro conservador de geometría degenerada

- Amplía el filtro de Máxima potencia: además de quads con los cuatro vértices idénticos, reconoce sprites de ancho o alto cero y otros casos con posiciones repetidas.
- Solo omite un quad si sus cuatro vértices finitos contienen como máximo dos posiciones XYZ distintas. Cualquier triángulo formado con esos vértices repite un punto y tiene área cero, independientemente de la diagonal.
- No usa tolerancias ni intenta detectar toda colinealidad. Geometría con tres o cuatro posiciones distintas, datos no finitos, shader custom, atlas dirty, grid/sorting y estados dudosos conservan el draw nativo.
- Mantiene índices/rangos y orden del atlas; no modifica quads, UV, Z, shader, blending, física ni colisiones. iOS sigue usando el draw nativo.
- Se agregan seis pruebas host: ancho cero, alto cero, vértices repetidos, geometría que debe conservarse y datos no finitos. Suite: 104 casos.
- CI y A/B del dispositivo pendientes. No se atribuye una cifra de FPS sin prueba real.

## v0.10.50-beta.1 — filtrado conservador de quads colapsados

- Máxima potencia ya no ejecuta un draw completo del atlas cuando puede omitir quads que Geometry Dash dejó con sus cuatro vértices en la misma posición.
- Solo se usa con shader estándar `PositionTextureColor`, atlas limpio (`isDirty=false`), VBO/EBO nativos presentes, sin grid ni ordenación pendiente.
- Escanea una vez por generación de geometría y guarda hasta cuatro rangos contiguos. Reutiliza la caché mientras el atlas y el shader no cambien.
- Dibuja los rangos con `CCTextureAtlas::drawNumberOfQuads`, conservando los índices originales y el orden del atlas. El blending y el shader del batch permanecen nativos.
- Exige al menos 256 quads, 32 colapsados y una reducción mínima de 25–70% según el número de rangos para amortizar las llamadas extra.
- Atlas dirty, shader diferente, geometría no finita, grid, sorting pendiente, demasiados rangos o captura activa: draw nativo completo. iOS mantiene su ruta de batch nativa.
- Suite host: 98 casos. Ganancia FPS real pendiente de A/B en dispositivo; no se atribuye una cifra sin esa prueba.

## v0.10.49-beta.1 — batch fast path sin despacho virtual para subárboles limpios

- En Android/Windows Máxima potencia, Render reproduce el orden de la rutina de dibujo stock: comprobación de atlas, `CC_NODE_DRAW_SETUP()`, recorrido del array de hijos sin reordenar, blend nativo y un solo `drawQuads()`.
- Para raíces batched cuyo subárbol está verificado limpio, omite por completo el despacho virtual `updateTransform()`. Ramas dirty, no verificadas, en priming o con tracker fallido ejecutan la llamada normal.
- El loop personalizado usa el array Cocos original y no mueve nodos ni quads. Si el almacenamiento del array es inválido, vuelve al método stock.
- iOS conserva `CCSpriteBatchNode::draw()` nativo porque el binding de `CCTextureAtlas::drawQuads()` de GD 2.2091 no expone dirección llamable en esa plataforma.
- El atlas se dibuja una sola vez; se preservan shader setup, blending y orden. No cambia Z, geometría, físicas ni colisiones.
- Suite host: 94 casos. Build completo y A/B de dispositivo pendientes; no se atribuyen FPS sin medir el juego real.

## v0.10.48-beta.1 — optimización de CPU, partículas y overdraw

- En Máxima potencia, el fast path salta la llamada completa `updateTransform()` de subárboles batched verificados como limpios, no solo el trabajo de hojas.
- Los perfiles automáticos de Máxima potencia reducen los límites de partículas por sistema a 16/24/48 según gama y actualizan cada 4/3/3 frames con dt acumulado.
- Máxima potencia duplica el presupuesto base para eliminar sprites glow transparentes; en niveles densos el límite sigue topado en 64. Nunca oculta el objeto principal.
- ShaderLayer se reduce automáticamente solo en Máxima potencia con perfil de dispositivo automático: escala lineal 0.30/0.42/0.58 por gama. Estabilidad conserva el control manual. Se mantiene validación y restauración fail-safe del target original.
- No se cambia orden Z, blending del gameplay, física, colisiones, triggers ni scheduler. Los efectos pueden verse más simples/pixelados en Máxima potencia.
- Suite host: 93 casos. FPS real por dispositivo pendiente de A/B; no se atribuye una cifra sin esa prueba.

## v0.10.47-beta.1 — optimización CPU de subárboles limpios

- Máxima potencia activa automáticamente la poda de ramas batched verificadas como limpias y el fast path de hojas limpias.
- Evita recorridos recursivos de `updateTransform()` y llamadas de transformación que no modifican geometría en ramas estáticas.
- La ruta nativa se conserva durante el priming, cambios recursivos, sprites dirty, ramas con hijos no verificadas y cualquier fallo de tracker.
- Estabilidad sin caídas mantiene la opción manual apagada por defecto. No se cambia el orden Z, shaders, blending, atlas, física ni colisiones.
- Suite host ampliada de 87 a 91 casos. Ganancia FPS pendiente de A/B en dispositivo; no se atribuye una cifra sin esa prueba.

## v0.10.46-beta.1 — perfilado CPU previo y dentro de TextureAtlas

- Separa PRE (entrada de batch hasta el atlas) y AT (duración completa de `CCTextureAtlas::drawQuads()`) para el mismo lote B0–B111 elegido por CAPTURA.
- Cuenta si `CCTextureAtlas::isDirty()` estaba activo antes del draw; no mide bytes transferidos ni demuestra un upload costoso.
- Solo mide el atlas exacto del lote seleccionado. El método nativo `drawQuads()` se ejecuta exactamente una vez.
- Hook Android/Windows; excluido de iOS por ausencia de dirección en Geode 6.1.0 / GD 2.2091.
- Descarta ventanas al cambiar identidad de lote, atlas o carga. No añade GL, segundo recorrido, upload manual o draw extra; no cambia Z, shaders, blending, buffers, físicas o colisiones.
- Diagnóstico, no promesa de FPS.

## v0.10.45-beta.1 — perfilado de triggers M/R

- Acumula el tiempo de cada llamada nativa a processMoveActions y processRotationActions durante la ventana de captura.
- La grafica informa promedio, pico y cantidad de llamadas por fase.
- Reutiliza CpuPhaseWindow; descarta ventanas al reiniciar la captura y no mide cuando esta inactiva.
- No modifica triggers, fisica, colisiones ni renderizado. Es diagnostico, no una promesa de FPS.

## v0.10.44-beta.1 — perfiles Draw Divide de 90/120/240/360/480 FPS

- Añade perfiles fijos 90, 120, 240, 360 y 480 FPS sin eliminar Auto, Hz nativo, 30/45/60 ni Personalizado.
- Los objetivos se limitan a los Hz físicos detectados; se informa cadencia fraccionaria cuando no coincide con un divisor entero.
- Draw Divide sigue sustituyendo solo visitas visuales intermedias por la captura almacenada. Director, scheduler y TPS nativos continúan en todos los ciclos.
- Dos pruebas host nuevas cubren los cinco perfiles y el límite de pantalla. Suite total: 87 casos.
- No cambia la física ni la frecuencia física del monitor. Los FPS mostrados por Render son dibujos completos de escena, no los ciclos TPS. A/B y estabilidad pendiente.

## v0.10.43-beta.1 — fast path de sprites hoja limpios

- Amplia `skip-clean-sprite-subtrees` con una salida temprana para sprites batched hoja cuyo tracker ya confirma estado limpio.
- Evita entrar a `CCSprite::updateTransform()` cuando no hay vertices que recalcular ni hijos que recorrer. No usa offsets de memoria ni reemplaza `CCSpriteBatchNode::draw()`.
- Exige batch valido, tracker limpio, fuera del priming/recorrido forzado, dirty propio y recursivo falsos y cero hijos; sprite debug draw conserva el camino nativo.
- Mantiene atlas, shader setup, blending, orden Z, shaders, fisica y colisiones intactos.
- Nueve pruebas host nuevas. A/B en Windows y Android pendiente; ajuste OFF por defecto.

## v0.10.42-beta.1 — poda experimental de subárboles de sprites limpios

- Añade `skip-clean-sprite-subtrees`, desactivado por defecto, para evitar la recursión CPU de `CCNode::updateTransform()` en ramas batched completamente limpias; conserva el método nativo `CCSprite::updateTransform()`.
- Rastrea dirty propio/descendiente mediante setters virtuales exportados, `setDirtyRecursively` y cambios de jerarquía; fuerza el recorrido completo en frames `m_bRecursiveDirty`, primea al activar y falla abierto ante jerarquías no reconocidas. No engancha el método inline `setDirty`.
- Los sprites modificados conservan la implementación nativa de actualización de transforms y atlas.
- No cambia orden Z, shader, blending, UV/color, GL state, buffers, FBO, físicas o colisiones.
- Cuatro pruebas host nuevas. A/B visual y de rendimiento en Xiaomi pendiente; no se afirma mejora de FPS.

## v0.10.41-beta.1 — medición CPU por lote nativo

- Mide el tiempo de pared de la llamada `CCSpriteBatchNode::draw()` para el lote seleccionado en los mismos frames de muestreo GPU.
- Reporta el lote con mayor duración media como `CPUcall Bx`, de forma independiente a los milisegundos GPU.
- Las muestras se asocian a metadatos estables; se descartan cuando cambia el nodo o su carga. La llamada nativa ocurre exactamente una vez.
- La duración puede incluir espera del driver; no representa CPU activa por sí sola. Contrastar con APA System Profiler.
- Sin cambios de renderizado ni comportamiento de Geometry Dash; 72 pruebas host.

## v0.10.40-beta.1 — auditoría de ShaderLayer RT y viewport

- El diagnóstico funciona también con el recorte desactivado y registra una instantánea del target original al entrar en gameplay.
- Registra tamaño del RT en píxeles y puntos, frame físico de CCEGLView, viewport/FBO de entrada, ventana/área visible, content scale y campos de escala de ShaderLayer.
- Al aplicar el cap informa dimensiones antes/después y porcentajes reales de área retenida/reducida.
- Cada textura se audita una sola vez; no se realizan consultas GL ni logs por frame.
- No modifica los targets ni el comportamiento visual cuando el cap está apagado. El cap sigue apagado por defecto.
- Suite host: 72 casos. Las dimensiones del hardware real se obtienen en la siguiente captura de dispositivo.

## v0.10.39-beta.1 — bypass de instrumentación inactiva

- Cuando Draw Divide está apagado, el hook global CCNode::visit llama directamente a la visita nativa y retorna sin hacer la comparación de identidad ni evaluar replay/captura.
- El contexto y la validación geométrica de Draw Divide solo se preparan cuando el ajuste está habilitado; el modo por defecto deja de consultar el gate en cada frame.
- Los hooks de lote, partículas y ShaderLayer solo evalúan temporizadores GPU en frames de captura de regiones. En el gameplay normal y en muestras de escena completa, llaman al método nativo una vez y omiten el finalizador de query inactivo.
- No se omite ni se duplica ninguna visita o draw nativo; scheduler, orden Z, shaders, blend, partículas, colisiones y físicas conservan el flujo original.
- 72 pruebas host existentes; validador ampliado para proteger los bypasses inactivos.

## v0.10.38-beta.1 — sondeo GPU directo y consultas acotadas

- Resuelve por adelantado el puntero del lote GPU seleccionado en cada fotograma elegible. El hook de CCSpriteBatchNode::draw compara la identidad del nodo en O(1), en vez de recorrer la lista completa de hasta 112 lotes en cada draw.
- Las consultas de lote, partículas y ShaderLayer hacen como máximo un intento por categoría y fotograma. Un fallo al comenzar una query no provoca reintentos que vuelvan a consultar el estado del pool en todos los objetos posteriores.
- Conserva el muestreo rotatorio, los resultados asíncronos, la comprobación de GPU disjoint y la única llamada de dibujo nativa. No cambia la secuencia de dibujo de Geometry Dash.
- Añade una prueba del gate de intento único; 72 pruebas host esperadas.
- Optimiza la sobrecarga de diagnóstico cuando GRAFICA/CAPTURA está activa; no garantiza FPS adicionales en gameplay sin perfilador.

## v0.10.37-beta.1 — culling de partículas con menos comprobaciones repetidas

- Mantiene la primera prueba de viewport inmediata y después comprueba la intersección del AABB cada cuatro partículas escaneadas.
- La reducción de frecuencia es segura porque el AABB acumulado solo se expande: cuando intersecta el viewport, no puede volver a quedar completamente fuera al añadir partículas.
- El resultado final todavía aplica una comprobación completa conservadora. Los sistemas de menos de cuatro partículas que no activan una sonda temprana fallan abierto si el AABB final toca el viewport.
- La conversión del AABB usa centro/semiextensiones y los valores absolutos de los dos ejes de la transformación afín, en vez de transformar cuatro esquinas y recorrer arrays temporales en cada sonda.
- Los límites se amplían con un margen proporcional a la magnitud de los términos (32·epsilon) y luego se redondean un ULP hacia afuera con `std::nextafter`; cualquier overflow/no finito impide descartar el sistema.
- Añade cuatro pruebas host: secuencia de sondas, comparación con oráculo de cuatro esquinas en transformaciones afines, partículas visibles en todos los índices y grandes coordenadas con cancelación. Suite: 71 casos.
- El culling sigue opcional y desactivado por defecto. Se optimiza el coste CPU de analizar partículas, no la simulación ni el draw nativo. La ganancia neta debe medirse en dispositivo.

## v0.10.36-beta.1 — metadatos de lotes GPU

- La captura de GRAFICA conserva metadatos de los 112 índices originales de `PlayLayer::m_batchNodes`: quads y capacidad del atlas, hijos, descendientes, visibilidad, nombre GL y dimensiones en píxeles de la textura.
- El informe asocia esos datos a los dos lotes con mayor tiempo GPU registrado, para que B1/B10 y otros índices tengan contexto de contenido.
- El perfil usa arrays de tamaño fijo y no enumera sprites individuales. `CCSpriteBatchNode::draw()` sigue siendo la única ruta de dibujo.
- Si cambia el nodo o alguno de los metadatos observados, se descarta el promedio anterior y se desvinculan consultas GPU asíncronas pendientes hasta que terminen; sus resultados no se reasignan al nuevo contenido.
- Tres pruebas host nuevas validan identidad y cambios de carga; suite total: 67 casos.
- No añade una optimización de GPU: orden Z, shaders, blending, simulación, colisiones y dibujo nativo permanecen intactos. Falta correlacionar con APA System Profiler en el dispositivo y comprobar cualquier hipótesis mediante A/B.

## v0.10.35-beta.1 — salida temprana y depurador de culling

- Reduce el coste CPU del análisis de partículas: cuando los bounds acumulados tocan el viewport, deja de escanear el resto del sistema y conserva su dibujo nativo.
- Registra motivos por sistema: fuera de pantalla, batched, vacío, almacenamiento inválido, presupuesto, jerarquía, grid, cámara, transformación 3D, posición, viewport, bounds o visibilidad.
- La GRAFICA muestra el motivo dominante, su frecuencia, el total de resultados, fotogramas capturados y estado del temporizador GPU.
- Al detener una sesión, guarda el intervalo parcial final antes de marcar la captura como terminada.
- Añade dos pruebas host; suite total: 64 casos.
- No modifica update(dt), orden Z, shaders, scheduler, colisiones ni física. Culling sigue desactivado por defecto y falta medir el ahorro neto en dispositivo.

## v0.10.34-beta.1 — culling experimental de partículas

- Añade un ajuste opt-in, desactivado por defecto, para omitir el draw de sistemas individuales completamente fuera del viewport.
- Mantiene la actualización nativa y el dt original; no toca partículas, jerarquía, orden, colisiones ni física.
- Sistemas batched, cámaras/grid no estándar, escenas desconectadas y datos inválidos fallan abierto.
- Añade margen conservador y presupuestos fijos de 8.192 partículas y 256 sistemas por fotograma.
- El perfilador muestra intentos, draws omitidos, partículas examinadas, presupuesto agotado y coste CPU medio/pico.
- Seis pruebas host nuevas; suite total: 62 casos.
- La ganancia GPU y la integridad visual siguen pendientes de prueba A/B física.

## v0.10.33-beta.1 — cobertura GPU de los 112 lotes

- Amplía el sondeo GPU por índice original de `m_batchNodes` de 8 a 112 entradas.
- Separa la rotación de lotes del contador de fotogramas de escena completa; B0 y los índices múltiplos de ocho ya no quedan privados de muestras.
- Muestra los cuatro lotes con mayor promedio ponderado de tiempo GPU en el historial retenido, en vez de depender solo del último intervalo.
- Mantiene consultas asíncronas y dibujo nativo; los tiempos B son por llamada, no son aditivos.
- Añade pruebas host para cobertura de 112 índices y rotación independiente. Suite: 56 casos.
- Incorpora culling de partículas invisibles, buffers parciales, descarte depth/stencil y fusión de lotes como hipótesis condicionadas; ninguna se activa.
- No cambia simulación, actualización de partículas, orden Z, shaders, colisiones ni físicas.

## v0.10.32-beta.1 — desglose CPU de updateVisibility

- Añade medición independiente de preUpdateVisibility, processAreaEffects, updateEnterEffects y updateParticles dentro de PlayLayer::updateVisibility.
- Muestra PRE, AREA, ENTER, PART y REST en una nueva fila VIS del perfilador; cada dato es promedio por actualización / cantidad de muestras.
- REST se calcula como el tiempo total de updateVisibility menos las fases medidas, con límite inferior cero y validación de valores no finitos.
- Las consultas de reloj se ejecutan únicamente durante una captura activa; la actualización original y sus subrutinas se llaman sin cambios.
- La firma processAreaEffects distingue gd::vector (GD 2.2081) de std::vector (GD 2.2091) según GEODE_COMP_GD_VERSION.
- Se añaden tres pruebas host del residual de visibilidad. Suite host: 55 casos.
- No se modifica el culling, el orden de objetos, orden Z, shaders, físicas, colisiones ni la ruta de dibujo.

## v0.10.31-beta.1 — GPU por lote individual

- Sustituye el promedio agregado de lotes por ventanas independientes B0–B7, asociadas a los índices originales de PlayLayer::m_batchNodes.
- El sondeo rota un lote por fotograma entre los primeros ocho índices. No cambia el orden, no omite lotes ni altera el draw nativo.
- El perfil de lotes se mantiene disponible aunque se desactive el análisis sombra de RenderCore.
- Se añaden tres pruebas host para la rotación estable, el límite de ocho índices y entradas fuera de rango. Suite host: 52 casos.
- Los tiempos son muestras GPU asíncronas por llamada; no deben sumarse ni interpretarse como una partición exhaustiva del tiempo de escena.

## v0.10.30-beta.1 — captura oculta y desglose GPU

- La captura tiene un estado independiente del panel: se inicia desde GRAFICA, continúa con la interfaz cerrada y conserva hasta 48 muestras para consultarlas al volver a pausar.
- Cerrar GRAFICA ya no detiene la captura ni borra el historial. Solo se detiene desde el control explícito o al salir del nivel.
- Una de cada ocho pasadas mide la escena completa; las demás toman muestras GPU asíncronas y no anidadas de un lote de sprites, una llamada de partículas y una visita de ShaderLayer.
- La fase CPU de updateVisibility informa promedio, pico y cantidad de llamadas por intervalo.
- Se agregan tres pruebas host para el acumulador de fase CPU. Suite host: 49 casos.
- Los tiempos de subregión son muestras por llamada en fotogramas distintos; no son aditivos ni miden directamente fragmentos o overdraw por píxel.
- No se altera el orden Z, los shaders del juego, las colisiones, la simulación ni el renderizado nativo.

# Changelog

## v0.10.29-beta.1 — diagnóstico GPU asíncrono

- Añade medición opcional mediante GL_EXT_disjoint_timer_query en Android cuando la extensión, el contador y todas las funciones del controlador están disponibles.
- La gráfica muestra el promedio GPU y la cantidad de muestras completadas; N/D significa que no hay datos válidos o que el dispositivo no ofrece soporte.
- Usa cuatro consultas en rotación, comprueba disponibilidad antes de leer el resultado de 64 bits y descarta muestras si GL_GPU_DISJOINT_EXT informa una discontinuidad.
- Las consultas se gestionan en el hilo/contexto EGL de dibujo; no se usa glFinish ni lectura síncrona.
- Windows/iOS quedan como N/D en esta fase; no se aproxima el tiempo GPU a partir del tiempo CPU.
- El medidor envuelve la llamada nativa del Director sin reemplazarla ni cambiar estados gráficos, orden Z, shaders, simulación o lógica del juego.
- Tres pruebas nuevas validan promedio, muestras inválidas y reinicio del intervalo. Suite host: 46 casos.


- Solo se mide visibilidad, acciones de movimiento/rotación y lotes nativos mientras la gráfica de rendimiento está abierta.
- Al cerrar la gráfica no se recorren los lotes nativos ni se guardan muestras históricas; se conservan el HUD, FPS/TPS, gobernador, watchdog y llamadas nativas.
- Cada apertura empieza una ventana de medición limpia y borra los puntos antiguos del perfilador.
- `TopScoreSelector` usa un min-heap de capacidad fija y un orden estable para empates; la salida se ordena una sola vez al acabar la selección.
- Se añade una prueba determinista de 5.000 candidatos y el total de pruebas host pasa a 43.
- No se cambia la ruta de dibujo ni se prometen FPS adicionales; falta medir el impacto en dispositivo.

## v0.10.27-beta.1 — alivio adaptativo de decoración

- El presupuesto adaptativo de brillos se duplica desde 50.000 objetos y queda limitado a 64.
- En caídas críticas de FPS, el alivio automático puede ocultar temporalmente hasta 64 sprites de brillo grandes, siempre que la optimización de brillos esté habilitada y su límite sea mayor que cero.
- Tras 4 segundos de FPS estables, Render recupera el presupuesto de brillos configurado.
- Se conserva el objeto principal y su visibilidad funcional; no se modifican triggers, colisiones, física ni el scheduler.
- La suite host conserva sus 42 casos y CI valida el umbral y la ruta de recuperación. La prueba en dispositivo sigue siendo necesaria.

## v0.10.26-beta.1 — invalidación completa de la caché Draw Divide

- La captura ahora se identifica por origen X/Y y dimensiones del viewport físico, además del tamaño lógico de la ventana.
- Si cambia cualquiera de esos datos, Render descarta el frame almacenado, fuerza una visita nativa completa y crea una captura nueva.
- Añade dos pruebas host para origen, dimensiones, tamaño lógico, valores inválidos y tolerancia de coma flotante.
- No cambia el ciclo del Director ni del scheduler; Draw Divide permanece desactivado por defecto y requiere confirmación versionada.
- La prueba real en Android/Windows queda pendiente; CI no comprueba el comportamiento visual de OpenGL en dispositivo.

## v0.10.25-beta.2 — fusión multiplataforma con iOS

- Añade el target oficial Geode iOS en runner macOS y compila ARM64 junto a Android64 y Win64.
- Funde las tres bibliotecas en un único .geode y verifica los nombres damian.render.android64.so, damian.render.dll y damian.render.ios.dylib.
- Añade gd.ios: 2.2091, headers OpenGLES ES2 y validación de iOS al workflow.
- Draw Divide se mantiene desactivado y bloqueado en iOS hasta portar la identificación del contexto EAGL y probar captura/replay visual.
- Run 99 de v0.10.24 completó Android ARM64, Windows x64 y su combinación; este cambio requiere una nueva compilación de las tres plataformas.

## v0.10.24-beta.1 — Draw Divide con replay de escena

- Sustituye la omisión de ciclos del Director por la reproducción de una captura completa de la escena.
- Mantiene exactamente una entrada al CCDirector nativo por ciclo: delta, CCScheduler, transiciones, presentación y contadores continúan en la ruta de Geometry Dash.
- La visita raíz usa una imagen RGBA en los ciclos intermedios; entrada, pausa, transición, grid, viewport no coincidente, framebuffer no predeterminado o textura inválida fuerzan dibujo completo.
- Añade consentimiento versionado para que un ajuste true guardado en versiones anteriores no active esta ruta sin confirmación.
- Separa FPS de escena y TPS de gameplay, añade seis regresiones de gate y actualiza el enlace OpenGL de Windows.
- El ajuste queda desactivado por defecto hasta probarlo físicamente en Android y Windows.

## v0.10.23-beta.1 — planificador de Hz separado

- Amplía la detección de frecuencia de pantalla de 30–360 a 30–1000 Hz.
- Auto calcula objetivos mediante divisores enteros y Personalizado admite 20–1000 FPS, limitado a los Hz detectados.
- Los perfiles manuales requieren confirmación y Render no cambia los Hz físicos del dispositivo.

## v0.10.22-beta.1 — suspensión de emergencia de Draw Divide

- Desactiva los ciclos de dibujo omitidos incluso cuando el ajuste guardado de Geode está activado.
- Conserva el paso de todos los frames por el renderer nativo de Geometry Dash, incluida la pausa y las transiciones.
- Añade una prueba de regresión fail-closed; la reactivación queda pendiente de rediseño y prueba física.

# Changelog

## v0.10.21-beta.1 — sincronización de Draw Divide e input

- Refresca el reloj de CCDirector en cada ciclo de simulación omitido antes de actualizar CCScheduler; evita que getDeltaTime repita el delta del último frame dibujado y acelere la física.
- El pacer usa el tiempo monotónico real entre entradas a drawScene, porque getActualDeltaTime no se actualiza mientras se omite la ruta nativa.
- Añade protección de input en CCDirector::noteInput y fuerza un dibujo completo tras cualquier entrada; amplía el cooldown de press/release de gameplay.
- Añade prueba host con intervalos variables y guardas CI para el reloj, el input y el valor seguro por defecto.
- Draw Divide queda desactivado por defecto hasta completar la validación física en Android y Windows.

## v0.10.20-beta.1 — aislamiento de diagnóstico GLES para Windows

- Aísla `GLES2/gl2.h` y las llamadas GLES dentro de `__ANDROID__`.
- Windows y los tests host usan un stub de `queryCurrentGlesCapabilities()`; no intentan enlazar ni consultar GLES2.
- El perfilador identifica el inventario GLES como exclusivo de Android cuando se ejecuta en Windows.
- Agrega una prueba host del stub de escritorio y guardas CI para impedir que vuelva a filtrarse la dependencia GLES a Win64.
- Conserva el renderer nativo y el planner sombra; no activa fusiones reales de draw calls.

## v0.10.19-beta.1 — corregir versión visible y validación de Windows

- Sube mod.json y CMake a v0.10.19-beta.1 / 0.10.19 para distinguir el paquete nuevo del Android-only anterior.
- Corrige el validador de user32: ahora comprueba la sintaxis sin PRIVATE que realmente usa CMakeLists.txt.
- Exige que la primera sección de about.md y changelog.md coincida con mod.json, en lugar de aceptar una versión actual enterrada en el historial.
- Añade una guarda para asegurar que el HUD obtiene la versión desde los metadatos cargados por Geode.
- Mantiene Android ARM64 y Windows x64 en un paquete combinado; compilación y auditoría todavía pendientes.

## v0.10.18-beta.1 — port Windows x64 y sincronización de metadatos

- Cambia el nombre visible de «Render TESTER» a «Render».
- Declara Geometry Dash 2.2091 tanto para Android como para Windows en `mod.json`.
- Separa JNI y `unistd.h` detrás de `__ANDROID__`; Windows usa APIs nativas para consultar RAM, núcleos y la frecuencia del monitor del juego.
- Añade compilación Win64 y conserva Android64. El flujo de CI combina ambas bibliotecas en un solo paquete `.geode`.
- Sincroniza `mod.json`, CMake, About, README y changelog con `v0.10.18-beta.1`.
- Corrige tildes y redacción de los ajustes en español; la validación ya no rechaza nombres UTF-8.
- La compilación confirma compatibilidad de código; el funcionamiento en PC requiere completar CI y pruebas reales. No se declara todavía una publicación estable en el índice de Geode.

# Changelog

## v0.10.17-beta.1 — Draw Divide adaptable y perfiles de render agresivos

- Activa Draw Divide por defecto y lo configura inicialmente como Auto agresivo (60/45/30 FPS).
- Auto comienza en min(Hz de pantalla, 60). Si los FPS medidos quedan por debajo del 85% del objetivo durante dos muestras consecutivas de 0.5 s, baja a 45 y después a 30 FPS.
- Los descensos son estables durante el nivel y se reinician al cargar otro nivel para evitar oscilaciones.
- Añade perfiles Hz nativo, fijo 60, fijo 45 y fijo 30 para elegir el equilibrio entre fluidez y carga de dibujo.
- DrawDividePacer acepta un objetivo de render independiente del Hz de pantalla y siempre reancla con un dibujo completo cuando cambia el objetivo.
- Los ciclos omitidos continúan actualizando CCScheduler y procesando setNextScene; pausa, input, interacción y transiciones conservan el gate de dibujo completo.
- Añade tres pruebas host para el gobernador de objetivos, los perfiles y el pacing a 45 FPS desde 240 ciclos/s. 28 pruebas host en total.
- Reduce el trabajo de dibujo; no acelera el parseo/cargado de niveles ni garantiza 60 FPS en hardware que no pueda sostenerlos. Build y prueba física pendientes.

## v0.10.16-beta.1 — perfil Astral Divinity y glow adaptativo

- Detecta Astral Divinity por su ID oficial 58811846 y, si el nuevo ajuste esta activo, habilita su ULDM mediante las banderas nativas del nivel.
- Agrega un limite configurable de 0–64 sprites glow; conserva 20 como valor predeterminado.
- Duplica el presupuesto de glow en niveles con 100.000 objetos o mas, con techo de 64.
- Solo cambia la visibilidad de los sprites glow seleccionados; restaura su estado al salir del nivel y no altera objetos principales, colisiones, triggers ni fisicas.
- Agrega pruebas host para el ID del nivel, umbral, opt-out y limites del presupuesto adaptativo.
- No modifica la ruta de dibujo GLES nativa ni promete eliminar el overdraw de transparencias.
- Build y prueba fisica pendientes.

## v0.10.15-beta.1 — retirar hook global CCMenuItem tras SIGILL

- El registro Android 13 / arm64-v8a muestra SIGILL con PC en `libcocos2dcpp.so + 0xd654e8`, simbolizado como `CCMenuItem::unselected()`; la pila pasa por `CCMenuItemSprite::unselected()`.
- La ruta coincide directamente con el hook global `RenderMenuItem : CCMenuItem` añadido en v0.10.13, que interceptaba selected/unselected/activate y llamaba al método base.
- Se elimina el hook y su include para dejar intacta la dispatch chain de Cocos.
- Se conserva la protección de pausa (PauseLayer::customSetup/onEnter hasta onResume/onExit) y el cooldown de GJBaseGameLayer::handleButton.
- Se incorpora una barrera en CI que impide reintroducir el hook global.
- Build/25 tests y paquete Android64 pendientes; la confirmación definitiva requiere instalar y probar en el Xiaomi.
## v0.10.14-beta.1 — ancla de dibujo completo al rearmar Draw Divide

- El primer ciclo después de activar/resetear el pacer o cambiar de Hz siempre ejecuta un dibujo nativo completo.
- El acumulador empieza desde ese frame completo; evita que la primera llamada con delta pequeño se omita al salir de cooldown, pausa o cambio de modo de pantalla.
- Conserva el fallback ante delta/Hz inválidos y los hitches; Draw Divide continúa desactivado por defecto.
- Añade dos pruebas host: reactivación/reanclaje y fail-open para NaN, infinito, cero, negativo y Hz fuera de rango.
- Primer intento CI `50442050338`: validación de metadatos/recursos pasó; las pruebas host fallaron porque los dos casos nuevos no estaban invocados desde `main()`. Se registraron ambos casos; repetir CI, build Android64 y auditoría del paquete.
## v0.10.13-beta.1 — corrección de artefactos visuales al interactuar

- El pacing usa CCDirector::getActualDeltaTime(), igual que el Draw Divide original.
- Los botones del jugador y los eventos CCMenuItem::selected/unselected/activate fuerzan dibujos nativos completos durante una ventana corta.
- PauseLayer se marca activo antes de construir su interfaz y permanece fuera de Draw Divide hasta salir o reanudar.
- Se conserva la secuencia original scheduler update + setNextScene(); cualquier transición fuerza un dibujo completo en el siguiente ciclo.
- Añade prueba host para input, pausa, escena pendiente y render forzado.
- Build, auditoría del paquete y prueba física pendientes.

## v0.10.12-beta.1 — Draw Divide Android y selección de 20 glows

- Porta el comportamiento Draw Divide al hook Android de CCDirector usando el Hz de pantalla detectado por JNI; desactivado por defecto y solo gameplay.
- En ciclos sin render hace la actualización del scheduler y procesa cambios de escena, evitando la visita/clear/swap completos.
- Añade TPS del bucle de gameplay separado del FPS visual para medir el efecto real.
- La opción de glow ahora selecciona hasta 20 objetos visibles con mayor área de brillo y oculta solo sus sprites glow.
- No se altera la ruta de draw nativa, los sprites principales, colisiones ni físicas.
- Añade 4 pruebas host para pacing y selección top-20. Actions run `50382333016` terminó `success` con 22 pruebas host, Android64, verificación interna y upload. Artifact `17262784871`: wrapper 116,455 bytes (SHA-256 `491525d68a9f4be939988aee75164f6274d3db30265a4423da1b09259f7be41e`); `.geode` 117,094 bytes (SHA-256 `5114bfdfe4c6702c5a9c52005f63bbd6a44d69a7525a5d9d2dbb078ea5594f20`). ZIP, manifest/21 ajustes, PNG CRC/IDAT y ELF64 AArch64/SONAME verificados. Prueba física Xiaomi pendiente.

## v0.10.11-beta.1 — extremos de FPS solo durante gameplay

- Marca cada muestra con el estado de pausa usando el ciclo de vida de PauseLayer.
- Excluye las muestras de pausa al seleccionar FPS mínimo y máximo; la gráfica histórica general no se filtra.
- El encabezado de las tarjetas indica SOLO JUEGO y el número real de puntos elegibles.
- Añade dos pruebas host: máximo de pausa ignorado y ventana formada solo por muestras de pausa.
- No modifica la frecuencia de muestreo, los datos por muestra, el planner ni el renderer nativo.
- Build, auditoría del artefacto y prueba física en Xiaomi pendientes.

## v0.10.10-beta.1 — análisis de los extremos de FPS

- Añade el botón EXTREMOS al perfilador; abre un panel comparativo MINIMO/MAXIMO.
- Busca ambos extremos en las últimas 48 muestras (hasta 24 segundos), ignorando FPS no finitos y conservando la primera muestra en caso de empate.
- Cada muestra ahora guarda el porcentaje del nivel obtenido mediante PlayLayer::getCurrentPercent junto con FPS, objetos y frame time.
- Las tarjetas muestran FPS, objetos cargados, porcentaje y milisegundos del mismo punto histórico.
- Añade dos pruebas host para extremos, empates, ventanas vacías y valores no finitos.
- No cambia la captura de FPS, el planificador sombra ni el renderer nativo.
- Actions run `50368195200` terminó `success`: 16 pruebas host, Android64, verificación interna y upload pasaron. Artifact `17258733576`; wrapper 113,060 bytes (SHA-256 `062b19f02db8b94db3fef81e6675c8b740da5e51a194323a89c45897b69763cb`); paquete interno 113,827 bytes (SHA-256 `7857a1199b389ce75ffb6ef7b2d3b087a8c102292c947b81136f7f1674bfd7fc`). ZIP, manifiesto/20 ajustes, PNG CRC/IDAT y ELF64 AArch64/SONAME validados independientemente. Prueba física del botón en Xiaomi pendiente.

## v0.10.9-beta.1 — perfilador móvil reorganizado

- Divide las lecturas principales en tres filas: FPS/frame/objetos/pico, lotes/CORE/SAVE/Q/TEX/GLOW y costes V/M/R/partículas.
- Acorta las cadenas de bloqueos, resumen Z, secuencia A/B e inventario GLES sin retirar sus contadores.
- Amplía el panel a 92% del ancho y 94% del alto disponible.
- Separa verticalmente las dos gráficas y desplaza el renglón de tiempo por frame para que no comparta zona con los diagnósticos.
- No cambia la captura de muestras, el planner, la barrera Z ni el renderer nativo.
- Actions run 50363044692 pasó los 14 tests host, build Android64, verificación interna y upload. Artifact 17257180897: wrapper 108,756 bytes (SHA-256 aac433029d3ee07cf09a4c6fddf226d768135b23a4203c5e2c8584d73617b599); paquete interno 109,227 bytes (SHA-256 e3b4837f7fcb31f7c03a31f20ab7200b1861947e52bf1846b2705d2709657f3a). ZIP, manifiesto, 20 ajustes, PNG CRC/IDAT y ELF64 AArch64/SONAME validados independientemente. Prueba en Xiaomi pendiente.

## v0.10.8-beta.1 — corrección de tamaño y desbordamiento de etiquetas

- Añade setPerformanceGraphLabel: después de actualizar texto, mide el ancho de la etiqueta y calcula la escala que cabe en el panel con un margen interior.
- Las métricas, bloqueos y secuencia pasan de escalas 0.24–0.28 a escalas preferidas 0.46–0.48; GLES 0.42 y títulos 0.42.
- El ajuste se recalcula cada vez que cambia el contenido, evitando desbordes cuando varían los valores del HUD.
- El botón de cierre aumenta de 0.34 a 0.42.
- No cambia el planner, la captura, el orden Z, los datos ni el renderer nativo.
- Actions run 50358094502 pasó validación, 14 pruebas host, Android64, verificación y upload; paquete interno auditado. Prueba física en Xiaomi pendiente.

## v0.10.7-beta.1 — tipografía y lectura del perfilador

- Aumenta las escalas de las filas de datos (aprox. 0.24–0.28) y títulos de gráficos (0.33).
- Amplía el panel al 90% del alto disponible.
- Simplifica el renglón de bloqueos agrupando contadores y el resumen Z para facilitar su lectura.
- Reubica las filas inferiores con separación uniforme; mantiene secuencia A/B y línea GLES independientes.
- No cambia planner, captura, límites de traza, barrera Z ni renderer nativo.
- Build y prueba física en Xiaomi pendientes.

## v0.10.6-beta.1 — perfilador móvil legible

- Separa el renglón de bloqueos del resumen Z y de la secuencia de lotes.
- Divide las primeras 16 entradas en dos filas de hasta ocho entradas cada una.
- Muestra los contadores de secuencia y truncamiento en el resumen independiente.
- Aumenta el alto del panel al 82% de pantalla para alojar las filas con mayor legibilidad.
- No cambia la lógica de planificación, la barrera Z, el orden de lotes ni el renderer nativo.
- Requiere confirmación en el Xiaomi después de la instalación.

## v0.10.5-beta.1 — diagnóstico de secuencia Z y jerarquía

- Añade `BatchOrderTrace`, una traza fija y sin asignaciones dinámicas para lotes válidos iterados desde `m_batchNodes`.
- Cuenta valores `zOrder` distintos, transiciones Z adyacentes, cambios de padre, padres distintos y `vertexZ` no cero o inválido.
- El perfilador muestra las primeras 16 entradas como `índice:zOrder/grupoPadre` y marca las entradas omitidas si hay más.
- Añade pruebas host para orden de índices filtrados, transiciones, padres, vertexZ y truncamiento de secuencia.
- No elimina la barrera Z, no reordena lotes y no intercepta el renderer. La secuencia es el recorrido de `m_batchNodes`, no el orden real de visita de Cocos.
- GitHub Actions (14 pruebas host + Android64 + verificación y subida) y auditoría independiente del `.geode` pasaron. La prueba física de esta versión en el Xiaomi sigue pendiente.

## v0.10.4-beta.1 — firma real de cámara para RenderCore

- Reemplaza la comparación por dirección de `CCCamera*` por una firma basada en los nueve componentes eye, center y up.
- Cada `CCNode` tiene su propio objeto cámara; dos objetos pueden representar el mismo estado. La dirección del objeto no demuestra por sí sola que la cámara renderice distinto.
- Si falta la cámara, algún valor no es finito o los vectores difieren, la barrera `CA` permanece activa.
- Añade pruebas host de cámara equivalente, cámara diferente y cámara desconocida.
- No cambia el orden de los lotes, no elimina barreras de padre/shader/grid/transform/Z/mezcla y no sustituye el dibujo nativo.
- La nueva versión requiere una prueba en el Xiaomi para comprobar si `SAVE` deja de ser cero.

## v0.10.3-beta.1 — RenderCore: inventario GLES y diagnóstico de bloqueos

- Añade contadores con el motivo principal por el que cada lote no pudo incorporarse al rango anterior: estado desconocido, padre, shader, cámara, grid, transformación, vertex Z, Z-order, mezcla o límite de seis texturas.
- El perfilador muestra esos bloqueos para explicar por qué `SAVE` puede seguir en cero.
- Consulta en el hilo de dibujo el fabricante, GPU, versión GLES/GLSL, límites de textura, unidades de textura, atributos de vértice, varying vectors, precisión fragment highp y extensiones GLES relevantes.
- Las consultas de capacidades son de solo lectura; no cambian el estado GLES, no consumen errores GL y no dibujan geometría.
- Añade pruebas host para el diagnóstico de bloqueos y la coincidencia exacta de tokens de extensión.
- Fase de inventario GLES implementada parcialmente; captura de geometría y backend propio siguen pendientes. El dibujo nativo de Geometry Dash no se intercepta.

## v0.10.2-beta.1 — RenderCore: planificación con estado y pruebas

- Amplía el planificador propio para comparar shader, padre, cámara, grid, matriz afín, vertex Z, Z-order con signo y mezcla antes de agrupar lotes adyacentes.
- Los estados desconocidos y grids activos fallan de forma segura y permanecen en rangos individuales.
- Conserva el orden de entrada, separa rangos al exceder seis texturas y acumula quads en 64 bits.
- Añade 10 casos de pruebas host y los ejecuta en GitHub Actions antes de compilar Android64.
- El panel añade `SAVE`, fusiones potenciales calculadas; no representa FPS ni draw calls reales ahorradas.
- RenderCore sigue siendo sombra: Geometry Dash mantiene el dibujo nativo. El backend GLES propio aún no está activado.
- El usuario confirmó que v0.10.1-beta.3 ya muestra la versión correcta en su dispositivo. Esta revisión necesita una nueva prueba física.

## v0.10.1-test.3 — intento anterior, etiqueta no válida para el loader
- Se conserva en el historial, pero la auditoría posterior detectó que `-test` no es un `VersionTag` aceptado por Geode. No reutilizar ni distribuir esa versión.

## v0.10.1-test.2 — compatibilidad con Geode 6.1.0
- Corrige el formato del campo `geode` para el SDK 6.1.0.
- Incluye el código del botón de gráfica adaptativo del menú de pausa para pruebas en Android ARM64.
- Compilación Android64 validada en Actions, ejecución `50212493568`; paquete interno `damian.render.geode` verificado.

## v0.10.1-test.1 — colocación adaptativa del botón
- El botón de gráfica se crea en `PauseLayer::customSetup`, después de construir los controles nativos.
- Recorre los nodos del menú y detecta los rectángulos de todos los `CCMenuItem` visibles.
- Busca un espacio libre en las coordenadas reales de `m_mainLayer`, con margen táctil; reduce el tamaño del botón si hace falta.
- El botón se añade a `m_mainLayer`, no a una posición fija sobre la capa raíz.
- Registra en el log cuántos controles analizó y dónde ubicó el botón.

## v0.10.0-alpha.1 — RenderCore GLES 2.0 Shadow Planner
- Añade el primer módulo propio `src/renderer/RenderCore.*`.
- Agrupa lotes nativos adyacentes solo si coinciden la Z y el estado de mezcla.
- Mantiene el orden de llegada; no sustituye todavía el dibujo nativo.

## v0.9.1-test.1 — botón de gráfica en pausa y optimización individual
- Añade botón GRAFICA DE RENDIMIENTO y cierre del panel.
- Oculta solo el sprite de glow individual, restaurando su visibilidad al salir del nivel.

## v0.9.0-test.1 — TESTER: gráfica y gobernador adaptativo
- Añade gráficas de FPS/frame-time, objetos cargados y actividad de partículas.

## v0.8.1-test.1 — corrección del watchdog y diagnóstico
## v0.8.0-test.1 — ULDM nativo y diagnóstico
## v0.7.2-test.1 — retirada del culling costoso
## v0.7.1-test.2 — corrección de manifiesto y validación Android64



## v0.10.54-beta.1 — compute GPU paralelo para quad culling (experimental)

- Añade una ruta compute opt-in para GLES 3.1+ y OpenGL 4.3+, únicamente Android/Windows y builds sin VAO ni triangle-strip.
- Cada invocación evalúa un quad con la matriz MVP del batch; los quads totalmente fuera de pantalla o de área nula escriben seis índices degenerados en su slot original. Los supervivientes conservan los seis índices fuente empaquetados, sin compactación/reordenación ni readback CPU.
- Usa el VBO nativo como SSBO de solo lectura, buffers de índices GPU por atlas y barrera de memoria antes del draw. El shader stock se restaura antes de dibujar.
- Requiere todos los entry points compute disponibles, shader stock, atlas limpio, contexto estable, al menos 256 y máximo 16.383 quads. Cualquier incompatibilidad o fallo vuelve al filtro CPU / draw nativo.
- Ajuste independiente desactivado por defecto. Seis pruebas nuevas de la política de capacidades; total 126 host cases. Compilación/visual A/B pendientes; sin promesa de FPS.
