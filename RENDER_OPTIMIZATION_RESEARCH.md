# Hallazgos de redes y desarrolladores — 2026-12-21

## Move/Rotate propio v0.10.56-beta.1 — 2026-12-22

- Move 2.2091: Render reproduce `angle = -rotationXOffset * 0.017453292f`, rota el offset, aplica `scaleXOffset + 1` / `scaleYOffset + 1` y resta el offset original. Después recorre CCMoveCNode y aplica staticGroups y optimizedGroups en el mismo orden del juego.
- Para conservar stamps, disabled-object positions, hitboxes y secciones espaciales, el pass usa la primitiva `moveObjects`; ya no llama a `processMoveActions` cuando el modo custom está activo.
- Rotate: Render replica el filtro por `stepStamp`, marca los comandos del center-map, selecciona grupos estáticos/optimizados y calcula el delta. Conserva `claimRotationAction`, `claimMoveAction` y `rotateObjects` para aplicar la transformación y actualizar colisiones.
- Rotate solo se ejecuta de forma custom cuando no hay Move, Follow, PlayerFollow ni Transform simultáneos y no está activado lock-object-rotation. En mezclas o datos incompletos, conserva el procesador nativo.
- No se ha trasladado aún toda la matemática interna de OBB/colisiones a código Render; se conservan las primitivas de bajo nivel para mantener sincronizado el estado. Toggle opt-in, apagado por defecto.
- A/B de FPS y revisión visual en dispositivo pendientes; los tests de host solo validan matemáticas y gates.

## Implementación acotada v0.10.55-beta.1 — 2026-12-22

- Frustum: modo experimental opt-in que reutiliza el compute culling por quad existente y el culling conservador de dibujo de partículas. El compute solo se intenta en GLES 3.1+/OpenGL 4.3 compatible, atlas limpio, shader estándar y layouts sin VAO/triangle-strip. En modo agresivo no se añade otro escaneo CPU de quads si compute falla: se recupera el draw nativo.
- Partículas: el culling omite únicamente el draw de sistemas totalmente fuera de pantalla dentro del presupuesto existente; la simulación/update sigue ejecutándose. Es un filtro visual, no una desactivación de lógica.
- Rotate/Move: los bindings 2.2091 exponen vectores y mapas de acciones. Render evita entrar a las rutinas nativas solamente cuando todos esos contenedores están vacíos. No sustituye el cálculo de grupos activos por GPU.
- Labels: Geode `Label` se usa únicamente en el HUD propio de Render que actualiza FPS/dispositivo. BMFont mantiene la ruta nativa; se omiten asignaciones de texto exactamente iguales. No se cambia el tipo/vtable de labels del nivel.
- Resolución: sigue limitada a targets intermedios de ShaderLayer. Un FBO global de escena necesita controlar composición, stencil/depth, blending, shaders, resize y superposición de UI; no se añade sin un diseño y prueba visual separados.
- Las nuevas opciones siguen opt-in. No hay resultados de rendimiento real aún; cualquier ganancia requiere A/B en el mismo dispositivo y sección de nivel.

## Bismuth: señal experimental

Las publicaciones públicas de @ilias_hdz (octubre de 2026) muestran una prueba artificial con 32.770 cuadrados pequeños, usando culling y rotación en GPU, y publican una comparación de 75 a 800 FPS que luego llegó a 1.560 FPS tras retirar depuración. No son resultados transferibles a niveles normales ni a Android. El mismo autor reconoció que leer los resultados del culling desde GPU a CPU era un error. En una sección real con muchas acciones de movimiento dijo que aún quedaba lógica nativa de RobTop; en otra publicación describió una prueba que rotaba 19.500 objetos por frame y mostró 340–520 FPS en su entorno. Todo ello sirve para elegir qué medir, no para prometer FPS.

Bismuth sigue experimental. Su repositorio declara Windows / OpenGL de escritorio como ruta actual y su licencia añade una cláusula que impide distribuir binarios de una versión modificada con IA. Render no copia ni porta código, shaders ni binarios del proyecto.

Referencias: https://x.com/ilias_hdz ; https://github.com/iliasHDZ/Bismuth ; TechnicalExplanation.md y LICENSE.

## Cambio útil en Render

Render ya mide processMoveActions y processRotationActions durante captura oculta, pero antes solo guardaba el último tiempo de llamada por ventana. v0.10.45-beta.1 usa CpuPhaseWindow para agregar promedio, pico y cantidad de llamadas. Las funciones nativas continúan exactamente una vez. Es una mejora de diagnóstico, no acelera aún los triggers.

## Matriz de decisión

| Candidato | Evidencia | Decisión |
|---|---|---|
| Culling/transformación GPU | Prueba de estrés de Bismuth con muchos sprites. | Potencial alto si la CPU limita; no portar arquitectura. Requiere renderer GLES independiente, capacidades comprobadas y pruebas visuales amplias. |
| Move/Rotate triggers | Publicaciones describen secciones con muchas acciones. | Medición M/R por promedio/pico/calls implementada primero; optimizar solo si el coste domina repetidamente. |
| ShaderLayer RT reducido | Level Shaders Fix y Better Visuals manipulan superficies de render. | Mantener shader-rt-cap aislado; medir target/viewport y confirmar fill-rate/bandwidth antes de ampliar. |
| Escala global FBO + upscale | Reduce píxeles potenciales pero añade pases y estado GL. | No implementar sin demostrar límite por fragmentos/memoria. |
| Fusion de draws / depth-stencil / buffers parciales | Dependen del framebuffer y del orden/estado real. | Mantener condicionados a captura externa; no reordenar Z/transparencia ni invalidar attachments por intuición. |

## Siguiente orden

1. Usar M/R para localizar qué fase domina en niveles reales.
2. Contrastar con Android Performance Analyzer / contadores Adreno y GPU S/B/P/SH.
3. Si M/R domina, estudiar una optimización independiente de transformaciones con equivalencia numérica y rollback; nunca saltar ni retrasar triggers.
4. Si GPU fragment/memoria domina, evaluar primero el ShaderLayer RT existente; no añadir FBO global todavía.
5. Mantener culling de partículas, skip de sprites limpios y Draw Divide opt-in hasta A/B visual y de rendimiento.

No inferir mejoras FPS de redes sociales sin comparar el mismo nivel, tramo, dispositivo, ajustes y temperatura.

---

## Perfilado real del Adreno 642L y validación de GPU timers — 2026-12-21

La siguiente herramienta a priorizar es Android Performance Analyzer (APA) System Profiler. Desde mayo de 2026 Google lo presenta como el nuevo perfilador recomendado para trazas de sistema. Puede observar CPU, GPU, memoria y energía; Android 12+ proporciona la mejor experiencia con contadores GPU. La lista de contadores es dinámica y depende del driver del dispositivo.

Hallazgo específico: el Snapdragon 778G monta Adreno 642L y ofrece OpenGL ES 3.2. El objetivo del proyecto es OpenGL ES, así que la diferencia entre perfilado de sistema y captura de frame importa:
- APA System Profiler: mejor primer paso para correlacionar CPU/GPU/contadores en gameplay nativo.
- APA Frame Profiler: no es la elección principal para este juego. Google documenta soporte Vulkan; OpenGL requiere ANGLE y su compatibilidad de dispositivos se centra en Pixel 6+ con advertencia de incompatibilidades de otros dispositivos.
- Snapdragon Profiler: Qualcomm documenta capturas Snapshot de apps OpenGL ES y análisis de shaders; el FAQ indica Snapdragon 805+ y Android 6+, así que el 778G supera el requisito teórico. No se garantiza el soporte de Snapshot: Qualcomm advierte que depende de las actualizaciones del driver en el teléfono.
- AGI System Profiler: alternativa si APA no valida el teléfono o no muestra contadores; AGI puede leer contadores Adreno, aunque Google ya recomienda APA para perfilado de sistema.

Una segunda cautela afecta al dato interno de Render: Google Filament mantiene un workaround para Adreno que evita GL timer queries por observaciones históricas en las que devolvían tiempo de CPU y no GPU. No es prueba de un fallo actual del Adreno 642L, pero obliga a contrastar GPU S y B1/B10 con contadores externos/Snapshot antes de decidir una optimización.

Para interpretación se documentó una matriz de contadores: GPU utilization/queue; vertex/fragment instructions; read/write total; vertex/texture memory read; vertex/texture fetch stalls; average bytes per vertex; texture L1 miss. La guía APA dice que Adreno puede usar GPU % Utilization para aproximar frames si la carga no es sostenida; con GPU continuamente ocupada, Vertex Instructions/Second y Fragment Instructions/Second ayudan a delimitar los frames. En memoria, se comparan Read/Write Total, Vertex Memory Read y Texture Memory Read; % Vertex Fetch Stall, % Texture Fetch Stall y % Stalled on System Memory ayudan a localizar esperas. Un fetch-stall superior al 5% es una señal a investigar, no una sentencia universal.

La investigación establece que transparent overdraw y Z-order no se pueden optimizar reordenando globalmente los draws: el blending transparente depende del orden de composición. La salida más segura sigue siendo eliminar trabajo solo cuando se pueda demostrar que no afecta píxeles visibles, o reducir shader/texture cost del draw que el profiler identifique.

Ver playbook completo en RENDER_ADRENO_PROFILING_PLAYBOOK.md.

Fuentes primarias:
- APA blog (19 May 2026): https://developer.android.com/blog/posts/introducing-android-performance-analyzer-the-next-evolution-in-profiling-for-android
- APA System Profiler: https://developer.android.com/android-performance-analyzer
- APA frame profiler compatibility: https://developer.android.com/android-performance-analyzer/frame-profiler/compatibility
- APA Adreno frame timing: https://developer.android.com/android-performance-analyzer/analyze/frame-times
- APA Adreno memory efficiency: https://developer.android.com/android-performance-analyzer/analyze/mem-efficiency
- Qualcomm Snapdragon 778G: https://www.qualcomm.com/smartphones/products/7-series/snapdragon-778g-5g-mobile-platform
- Qualcomm Snapdragon Profiler and Snapshot: https://www.qualcomm.com/developer/software/snapdragon-profiler/support
- Filament Adreno timer-query workaround (historical behavior, engine workaround, not a Qualcomm guarantee): https://github.com/google/filament/blob/main/filament/backend/src/opengl/OpenGLContext.cpp

## Herramientas de perfilado específicas para el Adreno 642L — 2026-12-21

La documentación de Android confirma que Android GPU Inspector (AGI) puede muestrear contadores de GPU en Qualcomm Adreno, Mali e Imagination. Su perfilador de sistema es el primer candidato para observar contadores reales de carga/actividad de GPU en el teléfono. La captura de frame de AGI para OpenGL ES usa una compilación de ANGLE que traduce las llamadas GLES a Vulkan; sirve para inspeccionar recursos, draws y pipeline, pero esa ruta traducida no debe tomarse automáticamente como un benchmark idéntico al render nativo de Geometry Dash.

Para la ruta Adreno nativa, Qualcomm Snapdragon Profiler es un complemento especialmente pertinente: Qualcomm documenta métricas de CPU/GPU/DSP/memoria y más de 150 contadores, capturas Snapshot para análisis gráfico y soporte explícito para OpenGL ES. La disponibilidad exacta de contadores y captura depende del chipset, el firmware y los permisos del dispositivo; debe confirmarse con el Xiaomi conectado antes de elegir un contador.

Fuentes:
- AGI — soporte de System Profile y Frame Profile: https://developer.android.com/agi
- AGI — contadores GPU Adreno: https://developer.android.com/agi/sys-trace/counters
- AGI — Frame Profiler y la ruta OpenGL-on-ANGLE: https://developer.android.com/agi/frame-trace/frame-profiler
- Qualcomm Snapdragon Profiler — contadores, Snapshot, OpenGL ES: https://www.qualcomm.com/developer/software/snapdragon-profiler
- Android — el perfilador de GPU UI no funciona con aplicaciones que usan NDK; no confundirlo con un profiler nativo de juegos: https://developer.android.com/topic/performance/rendering/inspect-gpu-rendering

Plan para la siguiente investigación en el Xiaomi:
1. Capturar un tramo activo y representativo, no la pausa, con Render midiendo GPU S/B/P/SH.
2. Obtener en paralelo una traza del perfilador Adreno para distinguir fragment/overdraw, geometría/vertex, ancho de banda, stalls, cambios de render target y presión térmica.
3. Correlacionar la misma ventana de tiempo antes de implementar otro cambio. Si el límite es CPU, instrumentar la fase CPU caliente; si es GPU fragment-bound, cuantificar overdraw/shader cost; si es bandwidth-bound, inspeccionar cargas/almacenamientos de attachments y uploads.
4. No activar invalidación depth/stencil, cambios de shader, buffer streaming ni batching hasta demostrar la dependencia exacta del pase y su coste.

## Salida temprana conservadora en culling — v0.10.35-beta.1

Cada sistema individual se analiza para determinar si todo su conjunto activo de partículas queda fuera del viewport ampliado. Antes se inspeccionaban todas las partículas incluso cuando el sistema no podía descartarse. Ahora, después de incorporar cada partícula a un AABB conservador, Render comprueba si el límite parcial ya toca el viewport. Si lo toca, detiene el escaneo y dibuja el sistema por la ruta nativa. Esto reduce trabajo CPU en sistemas visibles o parcialmente visibles. La condición solo puede producir un falso negativo de culling (dibujar algo que quizá podría descartarse); nunca habilita el descarte de un sistema cuyo límite intersecta el área visible.

El depurador cuenta un motivo principal por intento: OFFSCREEN, BATCHED, EMPTY, STORAGE, BUDGET, SCENE, GRID, CAMERA, 3D-TRANSFORM, POSITION, FREE-ORIGIN, DIRECTOR, VIEWPORT, BOUNDS, VISIBLE-EARLY o VISIBLE-BOUNDS. Al detener captura, la ventana parcial final se agrega al historial en lugar de perderse entre muestras de 0,5 s.

### Investigación contrastada

- Android recomienda determinar primero si el cuello de botella es CPU o GPU, usar el profiler adecuado y repetir el mismo procedimiento A/B después del cambio: https://developer.android.com/games/optimize/gameperformance
- Para un límite de GPU, Android recomienda un frame debugger que analice render passes y draw calls. Sugiere eliminar pases sin llamadas o cuyo resultado no se use; la fusión solo es válida si comparten framebuffer/attachments, operaciones load/store compatibles y no hay barreras de dependencia: https://developer.android.com/games/optimize/optimization-tips
- La guía de Android detalla que la geometría, el overdraw y los attachments deben comprobarse con el profiler antes de cambiarlos. En particular, depth/stencil no se puede descartar globalmente porque algún pase o shader posterior podría leerlos: https://developer.android.com/games/optimize/optimization-tips
- Arm explica que las GPUs móviles tiled mantienen color/depth/stencil en tile memory; los attachments transitorios pueden invalidarse al terminar el pase solo si no se necesitan después. Un FBO puede dividirse en varios render passes si las llamadas se intercalan, aumentando cargas/almacenamientos: https://documentation-service.arm.com/static/6560a5942c8b3557fee70a16
- Samsung recomienda comunicar al driver cuándo un attachment no se preserva (glInvalidateFramebuffer en GLES 3.x, GL_EXT_discard_framebuffer en GLES 2.0), pero únicamente cuando su contenido no se necesita fuera del pase: https://developer.samsung.com/galaxy-gamedev/resources/articles/opengl.html
- En Android, Android GPU Inspector incluye System Profile y Frame Profiler para localizar cuellos de botella, aunque la compatibilidad de captura depende del dispositivo, API y GPU: https://developer.android.com/games/develop/vulkan/tools-and-advanced-features

### Qué se implementó y qué sigue pendiente

La salida temprana en bounds y el depurador de motivos ya están en el código. El culling permanece desactivado por defecto; el beneficio neto GPU no está demostrado y requiere A/B en el mismo dispositivo/tramo con GPU S, CPU de culling y frame time.

La siguiente investigación técnica debe inspeccionar capturas reales de Geometry Dash 2.2091 para saber si el coste dominante está en fragmentos/overdraw, geometría, cambios de FBO, uploads de texturas/buffers o CPU. Render no dispone todavía de una captura de frame de AGI/RenderDoc que permita atribuir esos costes a comandos concretos.

### Candidatos que no se activan por intuición

La actualización parcial de buffers, depth/stencil discard, simplificación de shaders y fusión de lotes siguen condicionados a evidencia. Primero hay que demostrar que la operación existe en un pase concreto, que sus dependencias están identificadas y que quitarla no altera la imagen. La orden Z, la secuencia de visita, blend y shaders permanecen como barreras.

## Candidatos gráficos añadidos tras la captura de 112 lotes — 2026-12-21

## Prototipo v0.10.34-beta.1 — culling de partículas fuera de pantalla

- Añade un prototipo opt-in y desactivado por defecto en el draw de CCParticleSystemQuad.
- Solo omite sistemas individuales no agrupados en CCParticleBatchNode cuando el AABB de todas sus partículas activas queda fuera del viewport más un margen de 160 puntos.
- Construye el límite desde m_pParticles, tamaño y tipo Free/Relative/Grouped, y lo transforma mediante la base mundial del emisor. Rechaza cámaras no estándar, grids, rotaciones X/Y, vertex-Z no cero, escenas desconectadas, world-position Free sin inicializar, límites de array incoherentes y datos no finitos.
- La simulación y update(dt) original continúan ejecutándose. El hook solo retorna antes de CCParticleSystemQuad::draw().
- Presupuesto fijo de 8.192 partículas y 256 sistemas examinados por frame; al agotarse, el resto dibuja normalmente. El coste CPU se captura junto a sistemas examinados/omitidos.
- No hay prueba A/B física; permanece apagado por defecto hasta verificar imagen y ahorro neto de GPU.



Estas propuestas son hipótesis de optimización posteriores al perfilado. No se activan en esta revisión.

| Candidato | Condición para investigarlo | Riesgo / criterio de aceptación |
|---|---|---|
| Culling de partículas fuera de pantalla | Prototipo opt-in v0.10.34-beta.1; requiere A/B y validación visual. | Mantener update(dt), jerarquía y orden. Aceptar solo si el ahorro GPU supera el coste CPU y no aparecen partículas tardías tras cámara, zoom, portal o gravedad. |
| Actualización parcial de buffers | Primero demostrar con una captura externa del driver que `glBufferData`, `glBufferSubData`, mapeos o esperas/sincronizaciones de buffers son parte relevante del tiempo. | No interceptar ni cambiar uploads de Cocos por intuición. Exigir ownership del buffer, rango modificado y política de sincronización conocidos; comparar visualmente y medir stutter antes/después. |
| Descartar profundidad/stencil | Verificar por framebuffer y fase qué attachments existen, si los tests están habilitados y si algún shader/efecto depende de ellos. | No deshabilitar estado GL global. Solo sería candidato en un contexto aislado con estado restaurado exactamente y comparación visual idéntica; el beneficio podría ser nulo en hardware donde esas pruebas ya sean baratas. |
| Fusionar lotes compatibles | Confirmar compatibilidad de lotes adyacentes y medir que el ahorro de llamadas/estado supera el coste de preparar geometría y texturas. | Preservar índice/orden, parent, shader, cámara, transform, vertex Z, Z-order, blend y límite de texturas. El planner actual es sombra; no autoriza sustituir draws nativos. |

**Orden recomendado:** terminar la cobertura de los 112 índices; inspeccionar los lotes que acumulan tiempo; usar Android GPU Inspector o una herramienta equivalente para comprobar overdraw, uploads y estado del pipeline; solo entonces prototipar un candidato aislado con rollback. Ninguna de estas técnicas debe activarse globalmente por una única captura.

## Fase 3 — desglose CPU de PlayLayer::updateVisibility (v0.10.32-beta.1)

- Se cronometra la llamada superior PlayLayer::updateVisibility y, dentro de ella, cuatro subrutinas: GJBaseGameLayer::preUpdateVisibility (PRE), processAreaEffects (AREA), updateEnterEffects (ENTER) y updateParticles (PART).
- En Geometry Dash 2.2091, la documentación de descompilación muestra que preUpdateVisibility calcula el rectángulo/OBB de cámara, actualiza sombras de terreno y gestiona secciones, listas de objetos visibles y objetos que se desactivan. updateVisibility llama además a las rutinas de efectos y partículas.
- processAreaEffects conserva su ABI por versión: gd::vector<EnterEffectInstance>* en los bindings 2.2081 y std::vector<EnterEffectInstance>* en 2.2091.
- La captura se habilita solo durante PlayLayer::updateVisibility cuando el usuario inició el perfilado y el panel está oculto. Los hooks de subfase pasan directamente a la función original sin cronómetro cuando la captura no está activa.
- Se conserva por llamada un total y acumuladores PRE/AREA/ENTER/PART. REST se calcula como max(0, total − fases medidas); cubre la parte restante de updateVisibility, como trabajo de objetos, color, opacidad, fade y otras rutinas no instrumentadas.
- Los renglones VIS muestran promedios y números de muestras por ventana. Las cantidades pueden diferir si una subrutina no se ejecutó o no produjo una muestra válida.
- Tres pruebas host validan la resta exacta, el descarte de fases inválidas y el límite para evitar residuales negativos/no finitos. Suite: 55 casos.
- No se modifica la lógica de culling/visibilidad, listas de objetos, activación, orden, cámara, draw calls, shaders, partículas, física ni colisiones. Es una fase diagnóstica; no afirma una mejora de FPS.

Referencias revisadas:
- GD 2.2091 PlayLayer::updateVisibility: https://gd.tcbot.pro/2.2091/win/GeometryDash.exe/broma/fn/PlayLayer::updateVisibility
- GD 2.2091 GJBaseGameLayer::preUpdateVisibility: https://gd.tcbot.pro/2.2091/win/GeometryDash.exe/broma/fn/GJBaseGameLayer::preUpdateVisibility
- Geode 2.2081/2.2091 signatures: https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/GeometryDash.bro

## Fase 2 — atribución GPU por índice de lote (v0.10.31-beta.1)

- Se conserva la medición de una sola llamada de CCSpriteBatchNode::draw por fotograma de sondeo, pero ahora la ventana de query se selecciona por identidad del objeto y su índice original en PlayLayer::m_batchNodes.
- La lista de nodos se refresca una vez por intervalo de captura y mantiene los índices originales, incluidos huecos; esto evita que B1 cambie de significado cuando un lote temporalmente no tiene quads.
- Se muestran hasta ocho índices B0–B7. El selector rota entre los índices disponibles y no agrega sus tiempos.
- El sondeo no requiere el análisis sombra de RenderCore, no invoca/reordena draws y no altera estado GL, Z, shaders, colisiones o simulación.
- Tres pruebas host cubren la rotación estable, el límite de capacidad y los índices/objetivos fuera de rango.
- Límite: el tiempo es GPU elapsed por llamada del lote, no una medida directa de fragmentos/overdraw; además, lotes posteriores al índice 7 quedan fuera de este resumen.

## Fase 1 — captura oculta y atribución de subregiones (v0.10.30-beta.1)

- La captura tiene un estado independiente de la visibilidad del panel. El usuario la inicia/detiene explícitamente; cerrar la UI o pausar no borra el historial.
- Las muestras se registran únicamente durante gameplay con el panel oculto. El informe puede abrirse después desde pausa.
- En Android, una de cada ocho pasadas mide el bloque completo de CCDirector. En otras pasadas, el anillo de queries mide una llamada representativa de CCSpriteBatchNode::draw, una llamada de partículas y una visita de ShaderLayer. Las consultas no se anidan: si una visita de ShaderLayer contiene lotes/partículas, esos draws quedan dentro de la muestra ShaderLayer y no se cuentan dos veces.
- Los tiempos B/P/SH son promedios por llamada en otros fotogramas, no sumas que deban igualar GPU S ni una partición exhaustiva de GPU.
- updateVisibility acumula promedio, pico y número de llamadas por intervalo para distinguir un pico de un coste repetido.
- Las muestras de batch ayudan a priorizar llamadas costosas, pero no miden directamente fragmentos, píxeles solapados ni overdraw real. Para ese diagnóstico hace falta una captura con herramientas del driver.
- Se conserva el renderizado nativo; no se reordenan lotes ni se modifican Z, shaders, colisiones, simulación o física.

# Render — investigación técnica de optimización
Fecha: 2026-12-20
Revisión objetivo: v0.10.28-beta.1
Ámbito: Geometry Dash 2.2081 / 2.2091, Geode 5.11.2 / 6.1.0, Android ARM64, Windows x64 e iOS ARM64.

## Resumen ejecutivo

La documentación consultada converge en una regla: medir el cuello de botella y optimizar ese punto, no añadir cambios gráficos por intuición. Cocos2d-x identifica como fuentes habituales el exceso de draw calls y trabajo CPU por frame, además del overdraw y el ancho de banda GPU. Android recomienda separar primero límites CPU/GPU y después verificar cada cambio con capturas/perfiles A/B. Apple recomienda reducir cambios de estado y no introducir concurrencia hasta optimizar el flujo de un solo hilo.

Render es un mod que se integra en un motor cerrado. No controla la creación original de spritesheets, el empaquetado de atlas, la geometría del nivel ni el renderer completo. Por eso no todas las recomendaciones de un motor de juego se pueden ejecutar desde Geode de forma segura. La revisión conserva la ruta nativa y se centra en trabajo adicional que Render sí controla.

## Técnicas documentadas y decisión de aplicabilidad

| Técnica | Base documentada | Aplicabilidad en un mod Geode | Decisión |
|---|---|---|---|
| Perfilado antes de optimizar | Cocos pide identificar el cuello de botella y perfilar; Android separa CPU-bound y GPU-bound y recomienda comparar A/B. | Alta. Render ya mide FPS/TPS, tiempos de rutinas, partículas, lotes y dispositivo. | Implementado bajo demanda: la inspección pesada solo corre cuando la gráfica está abierta. |
| Reducir draw calls / batching | Cocos documenta CCSpriteBatchNode: un batch comparte una textura y sus sprites compatibles pueden dibujarse juntos. | Muy limitada. Geometry Dash ya controla m_batchNodes, texturas, blend, Z y jerarquía. Un mod no puede reagrupar objetos sin demostrar que conserva todos esos estados. | RenderCore sigue en sombra. No se intercepta CCSpriteBatchNode::draw ni se sustituyen draws. |
| Reducir cambios de estado | Apple explica que cambiar estado GL cuesta CPU y recomienda agrupar estados compatibles. | Limitada: el renderer nativo decide shaders, texturas, blend y orden. Modificar bindings externos puede romper la caché interna de Cocos. | No se fuerzan estados ni se ordenan lotes desde Render. |
| Reducir overdraw | Cocos y Android identifican el overdraw/transparencia como coste de fill-rate y ancho de banda. | Alta solo para capas visuales inequívocas. No es seguro apagar un GameObject completo. | Mantener reducción selectiva de m_glowSprite; combinar con LDM nativo y controles de partículas. |
| High Detail / LDM | Geometry Dash ya ofrece filtrado nativo de objetos marcados High Detail por el creador. | Alta, porque usa el camino oficial de carga del juego. | Render mantiene ULDM/Extra LDM y excluye Platformer para no arriesgar checkpoints. |
| LOD, frustum y occlusion culling | Android documenta simplificación de geometría y culling como métodos para reducir trabajo GPU. | Parcial/arriesgada: GameObject::isVisible, cámara, triggers y grupos no garantizan que el objeto sea solo decoración. Culling de nodos completos puede afectar lógica, efectos o visibilidad en transiciones. | No se aplica culling genérico. Futuro trabajo requiere clasificar solo nodos puramente visuales y probar cámara/zoom/portal/dual/gravity. |
| Reducir geometría | Android recomienda menos vértices y triángulos. | No se puede simplificar de forma general la geometría serializada del nivel sin reescribir objetos y mantener sus animaciones. | No se modifica la geometría de Geometry Dash. |
| Texture atlases | Cocos recomienda atlas por textura y estado compatible para batching. | En manos del creador y del motor: los assets originales ya están empaquetados por el juego. | No se repaquetan assets del usuario ni se cambia la textura de objetos existentes. |
| Compresión de texturas | Android documenta ETC1, ETC2 y ASTC; Apple documentó PVRTC para GPUs antiguas. | El loader/renderer nativo selecciona formatos y compatibilidad del dispositivo. Sustituir imágenes puede romper alpha, UV o formatos. | No se convierte el atlas de GD desde el mod. |
| Partículas | Cocos 2.2 documenta CCParticleBatchNode, pero solo para CCParticleSystemQuad y sistemas con la misma textura, blend y parámetros. | Parcial: Render ya intercepta CCParticleSystemQuad; no es seguro reparentar sistemas activos a un batch compartido. | Se mantienen límite de pool, intervalo de actualización y apagado visual opcional. |
| Menor resolución / render target | Reducir el objetivo intermedio puede reducir fill-rate y ancho de banda, pero pierde detalle y añade coste de copia/escalado. | Aplicable solo al ShaderLayer identificado y validado; no a toda la escena por defecto. | Se conserva shader-rt-cap experimental, opt-in y con rollback. No se convierte en default. |
| Shaders y precisión | Android recomienda revisar precisión y shaders con GPU debugger; Apple documenta minimizar trabajo del pipeline. | No es seguro reescribir shaders del juego desde un mod genérico. | No se sustituyen shaders ni se alteran sus uniforms. |
| Memoria y carga de assets | Cocos recomienda evitar I/O durante gameplay y precargar spritesheets/fuentes/audio. | El juego controla las cargas y sus referencias; cargar de nuevo recursos sin ownership puede duplicar memoria. | No se añaden precargas duplicadas ni purgas arbitrarias de cachés. |
| Evitar trabajo CPU por frame | Cocos advierte contra trabajo pesado repetido cada frame. | Alta para el propio perfilador de Render. | Los relojes detallados y el recorrido m_batchNodes ahora se suspenden cuando la gráfica está cerrada. |
| Estructuras top-K | Optimización algorítmica aplicable cuando solo se necesitan los K valores mayores. | Alta: Render solo conserva como máximo 64 brillos candidatos. | Se reemplaza inserción ordenada O(N·K) por min-heap O(N log K), con almacenamiento fijo y empate estable. |
| Multithreading | Apple recomienda optimizar primero el flujo single-thread y advierte sobre sincronización y ownership del contexto GL. | Baja para hooks que leen/modifican Cocos/GL o el estado vivo de objetos. | No se mueven nodos, partículas ni llamadas GL a hilos secundarios. |
| Frame pacing | Android documenta medir frame time y verificar consistencia. | Media, pero Render ya experimentó regresiones al omitir visitas; el Director/scheduler son críticos. | Draw Divide permanece desactivado por defecto y no se reactiva en esta revisión. FPS/TPS y governor siguen observando el ciclo nativo. |
| Migrar OpenGL ES a Metal | Apple marca OpenGL ES como deprecated desde iOS 12 y recomienda Metal para apps nuevas. | No es un cambio aislado de un mod: exigiría sustituir la infraestructura gráfica interna de Geometry Dash y su integración con Geode. | Fuera de alcance; Render mantiene compatibilidad con el renderer que el juego realmente usa. |

## Auditoría del código actual de Render

### Optimizaciones ya existentes

- ultra-low-detail: activa el LDM del propio Geometry Dash para objetos marcados High Detail, junto con Extra LDM. No altera el cubo ni objetos normales. Platformer se excluye.
- Partículas: limita pools, puede acumular delta para actualizar cada N frames y permite desactivar solo los sistemas de partículas.
- Alivio adaptativo: ante frame muy largo o caída extrema reduce temporalmente la carga de partículas; puede ampliar la selección de brillos si esa optimización y su presupuesto están habilitados.
- Brillos: selecciona sprites m_glowSprite grandes; no elimina el GameObject, trigger, hitbox o sprite principal.
- ShaderLayer: permite un render target intermedio reducido, experimental, solo gameplay y con validación/rollback.
- FPS/TPS, tiempos por fase, inventario GLES Android, resumen de lotes y perfilador.

### Cambio de esta revisión

1. Perfilador bajo demanda. updateVisibility, processMoveActions y processRotationActions siguen llamando una vez a las rutinas nativas. Sin la gráfica abierta, Render omite los dos accesos a steady_clock de cada cronómetro. El análisis de m_batchNodes y el historial de muestras tampoco se recopilan. Con la gráfica abierta, los datos vuelven a medirse. Cada apertura reinicia el búfer para no mostrar muestras antiguas como actuales.
2. Selección top-K con min-heap. El antiguo selector insertaba cada candidato en una lista ordenada, con desplazamientos hasta K posiciones. La nueva estructura mantiene el peor elemento en la raíz de un min-heap fijo; un candidato solo reemplaza la raíz si es mejor. K está limitado a 64; al terminar se ordena una vez para aplicar los mejores primero.
3. Prueba de stress determinista. 5.000 puntuaciones se comparan contra una referencia stable_sort, incluyendo puntuaciones repetidas. La suite host pasa a 43 casos.
4. Al reabrir el perfilador se limpia el historial y los diagnósticos almacenados; se comienza una nueva ventana de medida.

### Lo que no se cambia

- No se salta ni reemplaza CCDirector::drawScene.
- No se llama manualmente a CCScheduler::update ni se cambia el delta del juego.
- No se reordena m_batchNodes, no se relaja la barrera Z y no se intercepta CCSpriteBatchNode::draw.
- No se modifica input, colisiones, triggers, velocidad, checkpoints ni física.
- Draw Divide sigue apagado por defecto y no está disponible en iOS.
- No se declara un aumento de FPS sin una prueba A/B del mismo nivel y dispositivo.

## Fase 0 implementada en v0.10.29-beta.1 — medición GPU opcional

- Android anuncia la posibilidad mediante el token exacto GL_EXT_disjoint_timer_query; la extensión declarada no basta por sí sola.
- Render resuelve dinámicamente las funciones EXT con eglGetProcAddress, comprueba GL_QUERY_COUNTER_BITS_EXT y crea cuatro query objects fijos.
- La consulta envuelve la llamada nativa CCDirector::drawScene. El resultado se recupera en ciclos posteriores: primero se exige GL_QUERY_RESULT_AVAILABLE_EXT y después se lee el contador de 64 bits.
- Antes de recopilar resultados se comprueba GL_GPU_DISJOINT_EXT; ante discontinuidad se descartan las muestras pendientes. Si faltan funciones, el contador no tiene bits o cambia el contexto EGL, la medición queda desactivada y el panel muestra N/D/estado no disponible.
- Las consultas solo se usan con la gráfica abierta y se crean/leen/liberan en el hilo EGL de dibujo. No se modifican estados gráficos ni se llama a glFinish.
- El acumulador de plataforma neutral promedia únicamente resultados completados y descarta valores cero o mayores a 60 segundos. Tres pruebas host cubren promedio, valores inválidos y reinicio.
- Windows/iOS permanecen sin medición en esta fase; N/D no significa GPU ociosa. La disponibilidad real en Android exige una prueba del dispositivo.
- La métrica incluye el trabajo enviado dentro de CCDirector::drawScene, incluido el perfilador cuando está abierto; es una herramienta de diagnóstico, no un benchmark de FPS.

## Protocolo de experimentación y verificación

### Pruebas automatizadas

- Ejecutar tests/rendercore_tests.cpp con -Wall -Wextra -Werror -pedantic.
- Validar que el top-64 resultante coincida exactamente con una referencia estable para 5.000 puntuaciones.
- Validar que empates retengan el orden original y que puntuaciones no finitas/no positivas se rechacen.
- Ejecutar tools/validate_mod.py y los seis builds del paquete universal: Geode 5 y Geode 6 en Android64, Win64 e iOS.

### Pruebas A/B en hardware

Para comparar el perfilador, usar el mismo nivel, dispositivo, modo de energía, frecuencia y ajustes. Registrar una pasada con gráfica cerrada y otra con gráfica abierta. Comparar FPS, frame time, estabilidad y uso de CPU; la gráfica abierta es diagnóstico y puede añadir trabajo.

Para la selección de brillos, verificar nivel normal y denso, comprobar que los objetos principales permanecen visibles y que las colisiones/checkpoints siguen intactos. Comparar con la opción desactivada para separar la mejora de la pérdida visual deliberada.

Repetir Android, Windows e iOS por separado. La compilación iOS no demuestra que Render cargue o funcione en un dispositivo iOS real. No convertir una sola captura ni un valor de FPS aislado en una conclusión.

## Fuentes consultadas

1. Cocos2d-x — Optimizing Graphics: https://docs.cocos2d-x.org/cocos2d-x/v3/en/advanced_topics/optimizing.html
2. Cocos2d-x 2.2 — CCSpriteBatchNode: https://docs.cocos2d-x.org/api-ref/cplusplus/V2.2/dd/d95/classcocos2d_1_1_c_c_sprite_batch_node.html
3. Cocos2d-x 2.2.1 — CCParticleBatchNode: https://docs.cocos2d-x.org/api-ref/cplusplus/V2.2.1/d0/d0a/classcocos2d_1_1_c_c_particle_batch_node.html
4. Cocos2d-x — Sprite rendering guidance: https://docs.cocos2d-x.org/api-ref/cplusplus/v3x/d3/d5c/classcocos2d_1_1_sprite.html
5. Geode SDK — class modification/hooks: https://github.com/geode-sdk/docs/blob/main/tutorials/modify.md
6. Geode SDK — settings: https://github.com/geode-sdk/docs/blob/main/mods/settings.md
7. Android Developers — analyze and optimize game performance: https://developer.android.com/games/optimize/gameperformance
8. Android Developers — CPU and GPU optimization tips: https://developer.android.com/games/optimize/optimization-tips
9. Android Developers — inspect rendering speed and GPU overdraw: https://developer.android.com/topic/performance/rendering/inspect-gpu-rendering
10. Android Developers — reduce overdraw: https://developer.android.com/topic/performance/rendering/overdraw
11. Android Developers — texture formats ETC1/ETC2/ASTC: https://developer.android.com/games/optimize/textures
12. Apple — OpenGL ES design guidelines (archived): https://developer.apple.com/library/archive/documentation/3DDrawing/Conceptual/OpenGLES_ProgrammingGuide/OpenGLESApplicationDesign/OpenGLESApplicationDesign.html
13. Apple — OpenGL ES concurrency guidance (archived): https://developer.apple.com/library/archive/documentation/3DDrawing/Conceptual/OpenGLES_ProgrammingGuide/ConcurrencyandOpenGLES/ConcurrencyandOpenGLES.html
14. Apple — OpenGL ES status and EAGL overview: https://developer.apple.com/documentation/opengles/
15. Microsoft Learn — OpenGL performance tips: https://learn.microsoft.com/en-us/windows/win32/opengl/opengl-performance-tips

Nota de alcance: estas fuentes documentan patrones generales y requisitos de APIs. No demuestran que cada técnica sea aplicable al renderer cerrado de Geometry Dash; la tabla registra expresamente qué queda fuera del control seguro de un mod.


## Metadatos de lote y validez de la historia GPU — v0.10.36-beta.1

Se añadió instrumentación de lectura para enlazar cada índice B0–B111 con su contenido observable sin modificar la ruta de dibujo:

- Identidad del objeto batch y estado de visibilidad.
- Total de quads y capacidad del `CCTextureAtlas`.
- Cantidad de hijos directos y descendientes declarados por `CCSpriteBatchNode`.
- Nombre del recurso GL y dimensiones en píxeles de `CCTexture2D`.

La captura consulta las 112 posiciones en un intervalo del perfilador, con memoria fija. No itera los sprites, no copia vértices/índices y no añade trabajo a cada llamada `draw()`. El informe muestra metadatos de los dos índices más calientes.

**Control de cohortes:** el promedio de un batch solo incluye muestras con el mismo nodo y los mismos metadatos. Cuando el fingerprint cambia, se vacía su acumulador. Como GL timer queries pueden finalizar después de iniciada otra ventana, el query pendiente se desvincula del acumulador antiguo y su slot permanece reservado hasta que el resultado esté disponible; ese resultado se consume y descarta, nunca se añade al batch nuevo.

**Alcance:** el fingerprint no describe el contenido completo de cada quad, shader, UV o estado por sprite. Es un contexto de tamaño/recursos para priorizar la investigación, no una identidad exhaustiva de la carga GPU. Un batch con igual cantidad de quads puede seguir cambiando geometría, coordenadas o colores entre frames. La captura externa y la correlación con contadores Adreno continúan siendo necesarias.

No se introduce optimización ni se proclama ahorro de GPU/FPS. La secuencia original y la única llamada nativa de `CCSpriteBatchNode::draw()` permanecen intactas.


## Investigación de optimizaciones seguras adicionales — 2026-12-21

### Candidatos comprobados y descartados

1. **Saltar nodos invisibles:** `CCNode::visit` en Cocos ya retorna inmediatamente cuando `m_bVisible` es false y evita visitar sus hijos. Repetir ese gate en un hook no reduce la carga del engine.
2. **Saltar lotes vacíos:** la implementación de referencia de `CCSpriteBatchNode::draw` ya retorna cuando `CCTextureAtlas::getTotalQuads()==0`. Render no necesita duplicar ese fast path.
3. **Reducir llamadas de dibujo:** un `CCSpriteBatchNode` ya dibuja sus sprites del mismo atlas en una sola llamada nativa. Render no tiene el control completo de materiales, atlas y visita de GD para crear batches nuevos sin alterar contenido u orden.
4. **Ordenar draws para bajar overdraw:** Cocos 2D mantiene orden atrás-hacia-delante cuando hay transparencia para que alpha blending sea correcto. Ordenar globalmente por textura o mover opaque/translucent sin demostrar clases de mezcla puede cambiar la imagen, así que se descarta.
5. **Polygon sprites / trimming:** los quad sprites incluyen píxeles transparentes, y los polígonos pueden reducir fragmentos, pero cambiar la geometría de sprites dentro de `CCTextureAtlas` toca UVs, índices, transforms y updates dinámicos. No es seguro como modificación genérica del juego cerrado.
6. **Occlusion culling de lotes:** `m_batchNodes` agrupa por textura y puede contener sprites en zonas separadas. Un bounds de nodo o el content size de su contenedor no demuestra que todos los quads estén fuera de pantalla; recorrer descendants en cada frame puede costar más que el draw ya batched. No se implementa.
7. **Depth/stencil, attachments y render targets:** quitar estado o attachments solo ayuda si se prueba que son innecesarios para los passes reales; el mod no posee el render graph de Geometry Dash y no debe alterar estado GLES global.
8. **Buffers parciales y streaming:** dependen de la estrategia real de subida de `CCTextureAtlas`/GL y del perfil del driver; no deben suponerse desde el tamaño del atlas.
9. **Textura/precision/mipmap/filtering:** pueden ser útiles para assets propios y shaders controlados, pero no es posible recomprimir o cambiar en bloque los recursos del juego sin afectar compatibilidad visual, alfa, mip levels o memoria.
10. **Dirty transform / sprite updates:** la implementación Cocos de referencia revisa `CCSprite::isDirty()` antes de recalcular el quad; otra optimización superficial que duplique dirty checks no elimina el trabajo importante.

### Mejora elegida e implementada: probes dispersos y AABB afín

El análisis del culling experimental hacía una transformación de cuatro esquinas del bounds acumulado después de **cada** partícula. Como ese bounds solo se amplía, no hace falta medir la intersección cada vez.

- Se calcula el AABB world-space de la transformación afín usando centro + semiextensiones y valores absolutos de cada eje.
- Cada extremo se expande con `std::nextafter` hacia afuera para preservar conservadurismo numérico; cualquier valor no finito falla abierto.
- La primera partícula se comprueba de inmediato. Después, la prueba de viewport se hace cada cuatro partículas. Una partícula que intersecta entre sondas sigue dentro del bounds acumulado; la próxima sonda o el check final evita su descarte.
- Un sistema completamente offscreen de 112 partículas pasa de 113 transformaciones de bounds (112 sondas y una final) a 30 (29 sondas y una final): aproximadamente 73.5% menos llamadas a la operación de transformación de bounds en ese caso acotado. No equivale a 73.5% menos CPU total porque el scan de posiciones y el coste de incluir partículas siguen existiendo.
- Para una partícula visible que aparece tras una sonda, el algoritmo puede inspeccionar hasta tres entradas adicionales antes de salir. La actualización/dibujo siguen por la ruta original.

### Validación de seguridad

- Cuatro tests host nuevos validan el schedule 1,4,8,...; la equivalencia con una referencia independiente de cuatro esquinas para matrices identity/rotación/reflexión/escala/shear; que colocar una partícula visible en cualquier índice dentro de 32 no permite descartar el sistema; y grandes coordenadas con cancelación.
- El culling continúa opt-in/OFF por defecto. No se afirma mejora de FPS hasta A/B en el dispositivo.
- Si el perfil muestra que el coste CPU del culling aún supera el tiempo GPU ahorrado, debe permanecer desactivado.

### Fuentes nuevas de la investigación

- Cocos2d-x optimizing graphics: https://docs.cocos2d-x.org/cocos2d-x/v3/en/advanced_topics/optimizing.html
- Cocos2d-x SpriteBatchNode batching contract: https://github.com/aloaf812/cocos2d-x/blob/main/cocos2dx/sprite_nodes/CCSpriteBatchNode.h
- Cocos 1.71 reference SpriteBatchNode implementation (empty atlas early return): https://github.com/ItzZyann/OpenGD-1.71-cocos2dx/blob/main/cocos2dx/sprite_nodes/CCSpriteBatchNode.cpp
- Android CPU/GPU optimization tips: https://developer.android.com/games/optimize/optimization-tips
- Qualcomm Adreno low-power profiling/optimization (Aug 5, 2025): https://www.qualcomm.com/developer/blog/2025/08/optimize-performance-and-graphics-for-adreno-gpu-low-power-gaming



## Segunda revisión OpenGL ES / Cocos / Adreno — 2026-12-21

Se amplió la investigación a recomendaciones actuales de Samsung GameDev, Android Developers, Cocos2d-x 2.2 y Qualcomm.

### Técnicas documentadas y aplicabilidad real a Geometry Dash

- **Batching por atlas:** Cocos2d-x 2.2 documenta que un CCSpriteBatchNode con hijos compatibles puede dibujarlos en una única llamada OpenGL. Render ya muestra el atlas y el número de quads; no puede fusionar lotes arbitrarios porque el motor ya aplica batching por textura y el orden/estado pueden ser distintos.
- **Mipmaps:** Android documenta que pueden reducir ancho de banda y mejorar cache locality al elegir niveles por tamaño del fragmento, pero añaden aproximadamente 33% de memoria a la textura. Geometry Dash usa recursos existentes y Render no puede cambiar el mip-chain de todos los assets sin reconstrucción de texturas y riesgo de artefactos en sprites 2D de tamaño/posición variables. No se activa automáticamente.
- **Buffer orphaning / multi-buffering:** Samsung explica que modificar buffers todavía usados por draws en vuelo puede causar sincronización y stalls; orphaning y multi-buffering pueden reducir dependencias, pero el primero puede duplicar memoria y causar OOM. El mod no posee la estrategia de subida del CCTextureAtlas de Geometry Dash, así que añadir uploads/buffers paralelos sería una segunda ruta de geometría sin medir el driver.
- **Texture uploads / atlas orphaning:** Samsung documenta que uploads de texturas pueden bloquear la copia del host y que cambios frecuentes del atlas pueden provocar orphaning en drivers móviles. Render no sube los atlas del juego ni posee su calendario de carga; modificar o recargar texturas durante gameplay sería contraproducente y potencialmente inseguro. Sí es una hipótesis que APA/Adreno puede ayudar a confirmar si el nivel muestra stalls de textura o tráfico anormal.
- **Texture warm-up y shader compile cache:** se recomiendan para juegos que controlan creación de texturas y compilación de shaders, especialmente para evitar stutters al primer uso. El código actual de Render no crea ni administra los shaders/atlas de GD, y no debe emitir draws ficticios ni recompilar programas ajenos para intentar calentar recursos.
- **Shader precision:** Samsung avisa de que los drivers pueden promocionar qualifiers lowp/mediump y de que reducir precisión puede crear artefactos entre GPU/driver. Render no controla los shaders de Geometry Dash, por lo que parchearlos globalmente no es una optimización segura ni verificable.
- **Framebuffer attachments / invalidate:** en GPUs tile-based, los cambios de framebuffer entre draws pueden forzar partial renders y tráfico de memoria; glInvalidateFramebuffer puede descartar attachments que realmente ya no sean necesarios al final de un pass. Geometry Dash controla esos passes y el mod no conoce qué depth/stencil/color serán leídos después. No se añade invalidate, clear ni cambio de attachment sin frame capture de cada pass y control del render graph.
- **Opaque/transparent ordering:** Samsung recomienda separar opaque, alpha-test y blended para poder usar depth rejection en escenas que controlan el depth buffer. Geometry Dash mezcla numerosos sprites y efectos 2D con composición/transparencia. Cambiar su orden o forzar depth/stencil no es equivalente y se descarta sin demostrar el contrato de todos los draws.
- **Frustum culling:** Samsung respalda que una llamada no enviada es la más barata, pero la decisión de culling debe ser más barata que el trabajo evitado y usar bounds correctos. El culling de partículas de Render es la única implementación local con un conjunto de objetos y bounds que podemos observar conservadoramente; por eso se optimizó su propio coste mediante probes monótonos.

### Resultado de la búsqueda

No aparece otro cambio genérico de GPU, aplicable solo con un hook Geode y demostrable sin acceder al render graph/assets internos de Geometry Dash. La única nueva optimización segura de esta ronda es v0.10.37: menos transformaciones de AABB en el culling opt-in. Las demás técnicas son válidas para un renderer/asset pipeline que controle sus recursos; no son un patch ciego que Render deba aplicar a un motor cerrado.

### Referencias añadidas

- Samsung Developer — OpenGL ES Usage Recommendations: https://developer.samsung.com/galaxy-gamedev/resources/articles/opengl.html
- Android Developers — Textures: https://developer.android.com/games/optimize/textures
- Cocos2d-x 2.2 — CCSpriteBatchNode: https://docs.cocos2d-x.org/api-ref/cplusplus/V2.2/dd/d95/classcocos2d_1_1_c_c_sprite_batch_node.html
- Qualcomm Adreno profiling and low-power gaming (Aug 5, 2025): https://www.qualcomm.com/developer/blog/2025/08/optimize-performance-and-graphics-for-adreno-gpu-low-power-gaming


## Coste de instrumentación GPU: lookup y reintentos — 2026-12-21

Una segunda auditoría encontró una sobrecarga del propio perfilador, distinta del trabajo gráfico de Geometry Dash:

- En el hook de CCSpriteBatchNode::draw, buscar el objetivo por índice original recorría la lista de hasta 112 nodos en cada draw. El target cambia por fotograma, pero la lista de punteros capturados no; por tanto, esa búsqueda se resuelve una vez antes del recorrido de escena.
- El hook de partículas y el de ShaderLayer trataban el éxito de beginGpuRegionTimer como indicador de que ya se había intentado. Si el pool de queries estaba lleno o temporalmente ocupado, podían volver a consultar el pool en otros objetos del mismo fotograma.
- La especificación EXT_disjoint_timer_query describe resultados asíncronos y la consulta QUERY_RESULT_AVAILABLE para evitar bloquear esperando el resultado. La instrumentación no debe convertir la indisponibilidad transitoria en nuevos intentos desde cada sistema durante el mismo frame.

### Cambio de implementación v0.10.38-beta.1

- La selección de lote mantiene el índice rotatorio y resuelve g_gpuBatchProbeNode una vez por fotograma.
- CCSpriteBatchNode::draw se limita a una comparación de puntero antes de llamar al método nativo; no recorre la matriz de 112 nodos.
- Se limita a un intento de consulta GPU por categoría y fotograma (batch, partículas y ShaderLayer). El intento se marca antes de llamar a beginGpuRegionTimer, incluso si el pool no acepta la consulta.
- Se conserva el temporizador asíncrono, el control disjoint y el draw nativo. Esta optimización afecta a la sobrecarga de CAPTURA; no se presenta como FPS extra al jugar con la gráfica cerrada.

### Otras hipótesis examinadas

- CCParticleBatchNode puede combinar varios sistemas compatibles en una llamada OpenGL, pero solo cuando comparten textura, blend y parámetros. No se deben forzar los sistemas del juego a un batch nuevo sin confirmar esos requisitos y la semántica de orden.
- Cocos documenta que CCParticleSystemQuad soporta batched rendering, pero eso no significa que cada sistema ya esté batched ni que el mod pueda reestructurar el árbol de nodos de forma segura.
- El coste por partícula y por draw debe medirse por separado; que un sistema fuera de pantalla evite un draw no demuestra que inspeccionarlo resulte más barato que dejar que Cocos lo dibuje.

Fuentes:
- Cocos2d-x 2.2.3 CCParticleSystemQuad (soporta batched rendering): https://docs.cocos2d-x.org/api-ref/cplusplus/V2.2.3/d9/df5/classcocos2d_1_1_c_c_particle_system_quad.html
- Cocos2d-x 2.2.3 CCParticleBatchNode (una llamada para sistemas compatibles con textura/estado compartidos): https://docs.cocos2d-x.org/api-ref/cplusplus/V2.2.3/d0/d0a/classcocos2d_1_1_c_c_particle_batch_node.html
- Khronos EXT_disjoint_timer_query: https://github.com/KhronosGroup/WebGL/blob/main/extensions/EXT_disjoint_timer_query/extension.xml
- Android Performance Analyzer: https://developer.android.com/android-performance-analyzer


## Eliminar trabajo de hooks inactivos — v0.10.39-beta.1

La auditoría de los hooks mostró que algunas herramientas de Render siguen envolviendo visitas/draws nativos aunque el modo al que pertenecen esté apagado.

- Draw Divide instala un hook de CCNode::visit en Android/Windows. Su rama inactiva hacía una comparación de puntero por nodo y varias condiciones antes de reenviar al método base. La versión actual retorna al método nativo inmediatamente cuando g_cachedDrawDivideEnabled es false.
- El Director armaba el contexto de replay y evaluaba estado de cámara/grid/pausa incluso con Draw Divide apagado. El contexto queda dentro de la condición de función activa.
- Los hooks de CCSpriteBatchNode, CCParticleSystemQuad y ShaderLayer prueban primero si el frame es elegible para captura GPU. Cuando no hay captura o se mide la escena completa, omiten consultas y finalizadores de queries que no empezaron.
- Se conserva cada llamada nativa una sola vez. No se altera contenido, Z, shader, blend, scheduler, dt, física ni colisiones.

La regla resultante es que una función experimental desactivada no debe imponer trabajo por nodo o por draw además de una rama de bypass. La mejora debe verificarse en el dispositivo con GRAFICA cerrada; la captura activa es un escenario distinto.


## Auditoría de seis propuestas de optimización — Geometry Dash 2.2091 — 2026-12-21

Se contrastaron las seis propuestas con el código de Render v0.10.39-beta.1, la descompilación Windows de Geometry Dash 2.2091 y la documentación Cocos2d-x 2.2.x. Los impactos "muy alto/alto/medio" de la lista original no se consideran mediciones: no se aceptan sin un perfil de CPU/GPU y una prueba A/B.

### 1. Reducir el margen de PlayLayer::updateVisibility — NO cambiar m_cameraWidth

La función no es un simple bucle de culling. En 2.2091 invoca GJBaseGameLayer::preUpdateVisibility, procesa colores/pulsos, calcula color de fondo y recorre m_activeObjects para actualizar colores principales/secundarios, acciones de entrada/salida, activación, opacidad/fade, glow, animaciones y efectos adicionales. preUpdateVisibility mantiene el índice espacial por secciones, OBB/cámara y las listas active/visible; también desactiva objetos que salen de las listas visibles. updateInvisibleBlock usa m_halfCameraWidth, m_cameraUnzoomedX y m_fadeMargin para el fade de bloques invisibles.

Reducir temporalmente m_cameraWidth o modificar la posición de cámara no es un culling aislado: cambia el ancho con el que el motor selecciona objetos/secciones y calcula fade, efectos y bounds. Puede producir pop-in, animaciones/efectos tardíos o diferencias en los objetos activos. No implementar el hook que estrecha la cámara hasta haber demostrado exactamente qué margen redundante existe y que no se comparte con otro cálculo.

La etiqueta GameObjectType::Decoration tampoco demuestra que el objeto sea estático. Decoraciones pueden participar en grupos, pulsos de color, opacity, move/rotate/scale triggers, enter/exit effects, animaciones o cambios de visibilidad. No ocultar todo Decoration como política general. El ULDM de Render ya usa el LDM nativo: filtra objetos marcados High Detail, activa Extra LDM y aplica el tratamiento de partículas existente; no convierte todos los objetos decorativos en descartables.

Prueba admisible siguiente: usar primero los tiempos Vis / Pre / Enter / Area / Particles / Other existentes en la gráfica de Render. Si Pre domina, estudiar el coste de selección espacial y el número de secciones/objetos, sin alterar cámara; si Other domina, perfilar la actualización de m_activeObjects. Cualquier futuro culling propio debe tener bounds conservadores, margen basado en tamaño real, fallback fail-open y equivalencia visual en los bordes de cámara.

### 2. Eliminar glow — mantener la reducción selectiva, no bloquear addGlow/customSetup

Esta capacidad ya está implementada. reduce-object-glow está habilitado por defecto; glow-object-limit tiene valor inicial 20 y rango 0–64; adaptive-glow-budget puede ampliar el presupuesto en niveles de 50.000 objetos o más. applyObjectGlowReduction selecciona los sprites glow visibles por área transformada, oculta solo m_glowSprite y guarda el estado original para restaurarlo. El objeto principal, su Z, sus hitboxes y sus triggers permanecen en la escena.

No retornar desde addGlow sin analizar todos sus caminos de inicialización: la función filtra por estado/editor/ID y crea el glow cuando corresponde. customSetup es aún más amplio y configura tipos, sprites y comportamiento de varios IDs. No se ha demostrado que forzar m_hasNoGlow sea un gate único y completo para toda la creación de brillo en 2.2091.

La afirmación "blending aditivo rompe siempre el batch" es demasiado amplia. CCSpriteBatchNode requiere textura compatible y el blend function pertenece al nodo de batch, por lo que sprites con textura/estado distintos no se pueden fusionar indiscriminadamente; eso no demuestra que cada glow genere su propio draw call. No forzar cambios de blend ni reparenting.

Prueba siguiente: A/B de la opción existente con límite 0, 20 y hasta 64 en la misma escena, tramo y modo térmico; medir frame time y overdraw/fragment counters con APA si están disponibles. La reducción de glow cambia la imagen, así que debe seguir siendo configurable y restaurable.

### 3. Reducir CCParticleSystemQuad — ya existe; no aplicar división global adicional

Render ya intercepta initWithTotalParticles y setTotalParticles antes/después de la asignación según corresponda, limita cada pool con particle-cap (predeterminado 64, rango 8–512) y permite particle-update-interval (predeterminado 1, rango 1–4), acumulando dt antes de llamar a la actualización nativa. disable-particles existe apagado por defecto. ULDM aplica su perfil de partículas. El ajuste cull-offscreen-particles es experimental y apagado por defecto.

No dividir todo totalParticles entre cuatro ni omitir update de "partículas decorativas" por tipo supuesto: sistemas que parecen decorativos pueden ser señales visuales de gameplay y la reducción altera densidad/fluidez. La prueba anterior del usuario indicó que el culling de partículas no mejoró FPS y agregó lag; no volver a activarlo como default. Mantener el draw y update nativos según el ajuste elegido y medir el coste CPU del control contra el trabajo evitado.

### 4. unscheduleUpdate en etiquetas/objetos supuestamente estáticos — no hacer un hook por tipo

unscheduleUpdate elimina la llamada update programada de ese CCNode; no demuestra que el nodo no tenga callbacks dinámicos ni identifica por sí solo si depende de contador, trigger o actualización de estado. También es una operación distinta de detener acciones Cocos. No hay evidencia de que todos los LabelGameObject consuman tiempo significativo ni de que estén programados para update por defecto. No desprogramar LabelGameObject, EffectGameObject ni triggers en lote.

Solo considerar un objeto concreto cuando el código/descompilación confirme que scheduleUpdate se invoca, que su update no afecta estado dinámico, texto de contadores, triggers ni transformaciones y que no hay otros callbacks asociados. Preferir no tocarlo si no se puede probar esta clasificación.

### 5. Saltar un frame de updatePulseEffects — no saltar el gestor completo

En 2.2091 updateEffects llama a updatePulseEffects(dt). La rutina gestiona acciones de pulso con estado temporal (deltaTime, fade-in, hold, fade-out, startTime y currentValue) en vectores/mapas. Saltar cada segundo frame sin acumular dt ralentiza el efecto; acumular 2·dt preserva el tiempo total pero reduce la frecuencia de muestreo y puede producir saltos visibles en color/opacity. No aplicar frame skipping global a GJEffectManager ni alterar dt, scheduler o el orden de updates.

Si el perfil demuestra que esta rutina es un cuello de botella, medir por separado duración y cantidad de acciones activas bajo captura; estudiar después una optimización de datos/iteración que mantenga la misma semántica temporal. No se atribuye impacto alto sin esa medición.

### 6. removeUnusedTextures en PlayLayer::onExit — no ejecutar ahí de forma automática

La API Cocos removeUnusedTextures elimina de la caché texturas con retain count 1; la documentación la recomienda después de iniciar una escena nueva. PlayLayer::onExit se ejecuta durante la salida del nodo y no demuestra que la escena y sus referencias ya se hayan liberado. Llamarla en ese punto puede no liberar las texturas aún retenidas; hacer una purga en cada transición también puede eliminar recursos cacheados que el siguiente nivel volverá a cargar, creando stutter de carga. No soluciona recursos que siguen retenidos por otras referencias.

Solo investigar este frente si una traza de memoria entre niveles prueba acumulación de texturas no utilizadas. La limpieza, si se necesitara, debe ocurrir tras una transición completada y tras confirmar que las referencias de la escena anterior desaparecieron; medir memoria liberada y tiempo de recarga antes de mantenerla.

### Orden de trabajo aprobado

1. Medir la descomposición de visibilidad ya disponible (Pre, Enter, Area, Particles y Other) en el mismo tramo de nivel, primero sin gráfica/captura para el benchmark y luego con captura solo para diagnóstico.
2. A/B de reducción de glow existente, porque elimina sprites completos y no muta el objeto principal; cuantificar beneficio visualmente y en frame time.
3. A/B de límites/intervalo de partículas existentes por separado; no combinarlo con culling de partículas.
4. Si la visibilidad Other o el coste de efectos domina, añadir un diagnóstico acotado para localizar la rutina concreta; no saltar updates de todo el gestor.
5. Investigar memoria/cache únicamente con medidas de memoria por transición.

Criterio de aceptación: una sola variable por prueba, mismo nivel/zona/cámara y condiciones térmicas comparables; registrar median/p95/p99 de frame time y FPS sostenido, no solo un pico. Cualquier cambio visual requiere comparación de imagen y verificación de orden Z, shaders, blending, input, física y colisiones. Sin A/B del dispositivo no se afirma ganancia de FPS.


## Referentes de renderer Geode — auditoría 2026-12-21

Se añadió el análisis completo a `RENDER_REFERENCE_MODS_RESEARCH.md`. Conclusiones resumidas:
- Bismuth sí usa compute shaders, pero es un renderer alternativo de objetos con buffers, mallas, group-combination states, generación de lotes por blending y draw-indirect; no es un culling aislado. El código actual declara Windows/GD2.2091, Geode 6.0.0 y exige GL 4.3/WGL. La cláusula de licencia impide distribuir un binario modificado mediante IA. No copiar/modificar/distribuirlo.
- El hardware Adreno 642L declara GLES 3.2 y GLES 3.1 incluye compute + indirect draw simple, pero no proporciona por core `glMultiDrawArraysIndirect` de escritorio GL 4.3; una ruta móvil requeriría un backend diferente y una comprobación de extensiones/funciones.
- Level Shaders Fix README identifica targets de 2608² / 1304² / 652² a High/Medium/Low y afirma que los ajusta a resolución de pantalla nativa. Es el referente más próximo a Render `shader-rt-cap`; el código también corrige content scale, pixelate y camera rotation. Su manifest sigue en Geode 3.3.0 / GD 2.206, por lo que no es directamente instalable en nuestro target.
- Better Visuals captura `GJBaseGameLayer::visit` a menor resolución con FBO ping-pong y upscale. 0.5× conserva 25% del área de píxeles; 0.7× conserva 49%, pero solo puede mejorar FPS si la GPU está limitada por fragmentos/bandwidth. Render `shader-rt-cap` solo reduce ShaderLayer, no el gameplay completo.
- Próximo paso: medir original ShaderLayer RT vs viewport y validar el cap existente; obtener traza APA/Adreno; solo si hay límite de fill/bandwidth plantear un render-scale global mínimo. Evitar solapar hooks/FBO de mods de postproceso. Sin cambio runtime ni promesa de FPS.


## Paso 1 ejecutado: auditoría de ShaderLayer target/viewport — v0.10.40-beta.1

Se añadió instrumentación de una sola instantánea por identidad de CCRenderTexture:
- Con `shader-rt-cap` apagado, el diagnóstico registra el target original sin reemplazarlo.
- Con el cap encendido, registra el target stock antes del swap y el target final después de la validación.
- La instantánea registra píxeles/puntos del RT, frame size físico de CCEGLView, framebuffer y GL_VIEWPORT de entrada, win/visible size, content scale y campos internos de escala de ShaderLayer.
- El resultado del cap informa el área porcentual retenida/reducida tras redondear dimensiones y validar la textura asignada por el driver.
- Las consultas GL y el log ocurren una vez por textura, no cada frame. El target no cambia cuando el cap está apagado.

El ajuste `shader-rt-debug` funciona independientemente de `shader-rt-cap`, para poder capturar primero la línea base. El cap sigue apagado por defecto. Los valores reales del Xiaomi requieren una captura en dispositivo.


## Perfilado CPU por lote y correlación APA — 2026-12-21 / v0.10.41-beta.1

La auditoría del hook CCSpriteBatchNode confirmó que el perfilador anterior medía GPU por lote pero no la duración de la llamada nativa desde el hilo de render. Se añadió una ventana CPU fija por cada índice B0–B111. En el mismo frame en que se selecciona un lote para GPU, Render mide con `steady_clock` el tiempo de pared alrededor de su única llamada `CCSpriteBatchNode::draw()`. El dato se acumula en memoria fija, se reinicia cuando cambia la identidad/metadatos del lote y se agrega solo contra snapshots de trabajo iguales.

La gráfica añade `CPUcall Bx` (el lote con mayor duración media de llamada) junto a `GPU HOT Bx`. No es CPU activa: el intervalo puede incluir espera dentro del driver. APA debe revisar estados `Running` del hilo principal para CPU activa y `GPU Queue 0` para el trabajo efectivo Adreno. No sumar tiempos B ni compararlos como partición aditiva de un mismo frame.

No se añadió ninguna optimización del renderer. La llamada nativa sigue ejecutándose una vez y se mantienen el orden Z, shaders, blending, buffers y FBO intactos. La decisión sobre reducción de resolución global queda bloqueada hasta que APA pruebe que GPU fill/fragment/bandwidth limita el frame.


## Coste interno de SpriteBatchNode: transforms y actualización del atlas — 2026-12-21

### Hallazgo en el camino Cocos2d-x de referencia

La revisión del código de referencia `OpenGD-1.71-cocos2dx` muestra que el `CCSpriteBatchNode::draw()` contiene dos fases conceptualmente separables:
- Recorre sus hijos y llama a `CCSprite::updateTransform()`.
- Configura la mezcla y termina llamando a `CCTextureAtlas::drawQuads()`.

En el código de `CCSprite::updateTransform()`, el recálculo de la matriz y de los cuatro vértices ocurre cuando el sprite está dirty; al actualizar el quad se marca el atlas para actualización. El atlas tiene un indicador `isDirty()` que la API de Cocos documenta como “el array buffer del VBO necesita actualizarse”. Su implementación dibuja todos los quads mediante `drawQuads()` / `drawNumberOfQuads()`. Referencias de código:
- [CCSpriteBatchNode.cpp (OpenGD 1.71 Cocos fork)](https://github.com/ItzZyann/OpenGD-1.71-cocos2dx/blob/main/cocos2dx/sprite_nodes/CCSpriteBatchNode.cpp)
- [CCSprite.cpp (OpenGD 1.71 Cocos fork)](https://github.com/ItzZyann/OpenGD-1.71-cocos2dx/blob/main/cocos2dx/sprite_nodes/CCSprite.cpp)
- [CCTextureAtlas.cpp (OpenGD 1.71 Cocos fork)](https://github.com/ItzZyann/OpenGD-1.71-cocos2dx/blob/main/cocos2dx/textures/CCTextureAtlas.cpp)
- [API Cocos2d-x 2.2: CCTextureAtlas](https://docs.cocos2d-x.org/api-ref/cplusplus/V2.2/df/d3a/classcocos2d_1_1_c_c_texture_atlas.html)

### Qué aporta a Render

El `CPUcall Bx` de v0.10.41-beta.1 mide la llamada de batch completa. No distingue el coste previo al atlas (setup + iteración/transform de sprites) de la llamada de atlas (binding, posible actualización del VBO y draw). La API Geode 6.1.0 contiene los métodos necesarios para investigar una separación en una compilación dirigida:
- `CCSpriteBatchNode::getTextureAtlas()`
- `CCTextureAtlas::isDirty()`, `getTotalQuads()`, `drawQuads()`
- `CCSprite::updateTransform()`, `getTextureAtlas()`

Headers del SDK fijado: [CCTextureAtlas.h](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/textures/CCTextureAtlas.h), [CCSprite.h](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/sprite_nodes/CCSprite.h), [CCSpriteBatchNode.h](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/sprite_nodes/CCSpriteBatchNode.h).

**Límite importante:** el repositorio de referencia corresponde a OpenGD 1.71 y Cocos2d-x 2.x; no demuestra que Geometry Dash Android 2.2091 tenga idéntica implementación o configuración de VBO/VAO. Los headers Geode 6.1.0 confirman disponibilidad de la API, no el comportamiento interno exacto del binario del juego.

### Diseño preferido del siguiente diagnóstico

Evitar un hook por sprite: multiplicaría puntos de instrumentación en una ruta muy frecuente. El candidato más estrecho es:
1. Al entrar en el `draw()` del único batch seleccionado en la captura, guardar timestamp y puntero del atlas.
2. En el `drawQuads()` del atlas correspondiente, capturar duración previa al atlas, `isDirty()` y `getTotalQuads()`; medir la llamada nativa del atlas una sola vez.
3. Mantener `CPUcall Bx` como tiempo de pared completo del batch.

La lectura `isDirty()` no cuantifica bytes reales y la duración de atlas puede incluir espera del driver. No sumar los tiempos CPU y GPU ni deducir bandwidth solo desde el flag. El diagnóstico deberá activarse únicamente durante la captura ya opt-in, sin segunda iteración de hijos, nuevas llamadas GL, upload manual, asignaciones por frame ni draw extra.

### Decisión

No implementar todavía un cambio de renderer. Primero obtener traza APA del Xiaomi (CPU scheduling y GPU Queue 0/contadores disponibles) y confirmar que el lote `CPUcall Bx` es representativo. Si las trazas muestran GPU saturada en fragmentos, este diagnóstico no sustituye la investigación fill/overdraw; Android recuerda que el overdraw transparente requiere conservar el orden de composición para el alpha blending.

Fuentes adicionales:
- [Android Developers — Reduce overdraw](https://developer.android.com/topic/performance/rendering/overdraw?hl=en)
- [Arm — Optimization advice for graphics content on mobile devices, sección High overdraw, p. 19](https://documentation-service.arm.com/static/65952df1159ca73387227425)


## Optimización CPU: poda de ramas de sprites limpias — v0.10.42-beta.1

Fuente de oportunidad: la implementación Cocos2d-x 2.2.6 de `CCSprite::updateTransform()` recalcula la matriz/quad dentro del bloque `if (isDirty())`, pero luego llama a `CCNode::updateTransform()` para recorrer los hijos aun cuando el propio sprite está limpio. `CCNode::updateTransform()` implementa una visita recursiva a todos los hijos. El dirty flag nativo evita matemáticas de vértices, no el coste de descubrir que una rama completa está limpia.

Implementación Render:
- Añade un estado auxiliar por sprite para identificar dirty propio/descendiente. `setDirty(bool)` no se intercepta porque el método inline no tiene binding hookeable en Geode 6.1.0. En su lugar, se enganchan los mutadores virtuales exportados, `setDirtyRecursively(bool)` y los métodos de jerarquía `addChild/removeChild/reorderChild` para propagar cambios hacia ancestros. `setBatchNode()` reinicia el estado, pero no propaga marcas antes de que Cocos asigne el parent.
- El hook de `CCNode::updateTransform()` retorna antes de la recursión únicamente cuando el objeto actual es un CCSprite batched y el tracker confirma que su subárbol está limpio.
- `CCSprite::updateTransform()` siempre ejecuta su implementación nativa, incluido el trabajo posterior a la recursión (por ejemplo, el bloque de depuración si está compilado). Si `m_bRecursiveDirty` está activo, un contador de profundidad obliga a que todos los descendientes sigan la recursión original y se limpien sus estados de tracker.
- La activación inicializa todos los descendientes desde `PlayLayer::m_batchNodes`; nodos no reconocidos hacen fail-open y apagan la opción.
- La configuración está desactivada por defecto.

Fuentes:
- [CCSprite.cpp — updateTransform y SET_DIRTY_RECURSIVELY](https://github.com/cocos2d/cocos2d-x/blob/cocos2d-x-2.2.6/cocos2dx/sprite_nodes/CCSprite.cpp)
- [CCNode.cpp — updateTransform recursive child traversal](https://github.com/cocos2d/cocos2d-x/blob/cocos2d-x-2.2.6/cocos2dx/base_nodes/CCNode.cpp)
- SDK Geode 6.1.0: [CCSprite.h](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/sprite_nodes/CCSprite.h), [CCNode.h](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/base_nodes/CCNode.h).

Límite: la fuente de implementación consultada es Cocos2d-x 2.2.6; los headers oficiales Geode 6.1.0 confirman el API de modificación pero no prueban todos los call-sites/overrides del binario de GD 2.2091. Por esa razón la opción inicia OFF y se apaga si encuentra una estructura incompatible. Una prueba visual en Xiaomi es obligatoria.

Hipótesis de beneficio: niveles con grandes grupos de sprites estáticos pueden evitar recorridos recursivos completos cada frame. Niveles en los que casi todos los sprites cambian cada frame pueden mostrar poco beneficio o incluso coste adicional por los marcados. La comparación A/B decide el resultado; no se promete FPS.


### Ajuste tras la validación de Geode 6.1.0

El primer intento de hook a `CCSprite::setDirty(bool)` no compila: la generación de bindings marca que esa función inline no tiene una dirección disponible para hook. Se eliminó ese hook. La implementación actual marca las ramas mediante los mutadores virtuales exportados por los bindings de GD 2.2091 y `setDirtyRecursively(bool)`; el recorrido completo se fuerza cuando `m_bRecursiveDirty` indica un cambio recursivo. Se mantiene OFF por defecto hasta que la nueva compilación confirme todas las plataformas.


La instrumentación de mutaciones también cubre la jerarquía del sprite: `addChild`, `removeChild`, `removeAllChildrenWithCleanup` y `reorderChild`. En Cocos 2.2.6, un hijo puede pasar por `setBatchNode()` antes de que `CCNode::addChild()` lo conecte al parent; por eso el hook de attach reinicia el tracker sin recorrer ancestros, y el hook de addChild marca el padre solo después de que el vínculo está establecido.

El wrapper nativo de `CCSprite::updateTransform()` lee `m_bRecursiveDirty` antes de que la implementación nativa lo limpie. Si está activo, aumenta un guard de profundidad; el hook de `CCNode::updateTransform()` no poda durante esa recursión y limpia cada tracker que atraviesa. Esto deja que cualquier subárbol marcado recursivamente se actualice íntegro en el mismo frame.


Se evita reservar `m_fields` por cada sprite mientras la optimización está desactivada: `setBatchNode()` solo reinicia el estado si el ajuste está activo. La activación posterior inicializa todos los descendientes en el priming de una sola vez.


## v0.10.43-beta.1 — salida temprana para sprites hoja de batch

La investigacion de Cocos2d-x confirma que `CCSpriteBatchNode::draw` actualiza cada hijo raiz y luego somete el atlas; `CCSprite::updateTransform` solo recalcula el quad si `isDirty()`, pero aun llama a `CCNode::updateTransform()` para recorrer hijos. Un sprite hoja limpio no necesita ni recalculo de vertices ni recursion.

Render incorpora un gate estrecho en `CCSprite::updateTransform`:
- Ajuste experimental `skip-clean-sprite-subtrees` activado.
- Tracker del sprite confirma subarbol limpio y pertenencia a batch.
- No hay priming ni recorrido forzado.
- `isDirty()` y `m_bRecursiveDirty` son falsos, y no hay hijos.
- Con `CC_SPRITE_DEBUG_DRAW` activo se conserva el camino nativo.

El retorno anticipado evita ejecutar el cuerpo de transformacion no-op, pero no intercepta ni reemplaza `CCSpriteBatchNode::draw`: setup de shader, blend y `CCTextureAtlas::drawQuads` siguen siendo nativos y en el orden original. No se usan offsets privados como Frame Guard.

**Potencial:** ahorro pequeño por sprite/llamada al evitar dispatch/cuerpo de una funcion que no modifica estado para una hoja limpia. Puede acumularse en lotes grandes con muchas hojas. **Limite:** la propia comprobacion tambien cuesta CPU; solo A/B real demuestra beneficio neto. Opt-in y OFF por defecto. No reduce overdraw, fragmentos, draw calls ni ancho de banda.

Fuentes:
- Cocos2d-x: `CCSprite::updateTransform`, dirty-only quad recalculation.
- Cocos2d-x: `CCNode::updateTransform`, recursion sobre hijos.
- Cocos2d-x: `CCSpriteBatchNode::draw`, shader setup, transformacion de hijos, blending y atlas.
- Frame Guard: https://github.com/Hornlime12/Frame-guard


## Perfiles de frecuencia Draw Divide — v0.10.44-beta.1

Los perfiles fijos disponibles son 30/45/60/90/120/240/360/480 FPS, más Auto, Hz nativo y Personalizado. El planner calcula siempre `targetHz = min(refreshHz, requestedTarget)`; no intenta presentar más imágenes nuevas que la frecuencia física detectada. La alineación se considera entera cuando la proporción refresh/target está cerca de un entero; otras combinaciones siguen siendo válidas, pero pueden alternar intervalos entre refrescos.

El contador `FPS` de Render suma solo visitas completas de la escena (cuando no se reutiliza la captura); `TPS` cuenta los ciclos de actualización del gameplay. El scheduler y la entrada de Geometry Dash siguen ejecutándose en todos los ciclos. Por ello Draw Divide **no crea FPS ni aumenta directamente el FPS mostrado**: reduce su frecuencia para disminuir el coste de reconstrucción visual. Su efecto útil sería evitar caídas de TPS/frame pacing al quitar carga gráfica cuando el render era el cuello de botella.

Android documenta que los objetivos fluidos dependen de los modos de refresco admitidos y ofrece ejemplos como 90/45 FPS en pantallas de 90 Hz y 120/90/60/45/40/30 FPS en dispositivos de 120 Hz. Para tasas altas se mantiene el mismo límite físico: 240/360/480 solo tienen efecto como tasas visuales reales cuando la pantalla y el bucle las pueden sostener. Fuentes:
- https://developer.android.com/games/sdk/frame-pacing/
- https://developer.android.com/games/optimize/adpf/gamemode/fps-throttling
- https://support.microsoft.com/en-us/windows/hardware/display-graphics/change-the-refresh-rate-on-your-monitor



## v0.10.46-beta.1 — separar preparación de lote y llamada del atlas

Se instrumenta el límite `CCTextureAtlas::drawQuads()`:
- `PRE`: desde la entrada de `CCSpriteBatchNode::draw()` hasta entrar al atlas; incluye shader/blend y trabajo de sprites, no solo transforms.
- `AT`: duración completa de la llamada nativa del atlas; puede incluir upload VBO, draw y esperas.
- `D:x/y`: muestras donde `isDirty()` estaba activo. No cuantifica bytes ni ancho de banda.

Usa la identidad del atlas del batch seleccionado B0–B111 y solo captura en el frame de sondeo. No hay segundo recorrido de sprites ni llamadas GL extra; drawQuads se ejecuta exactamente una vez. Descarta ventanas si cambia nodo, atlas o carga. Los bindings Geode 6.1.0 / GD 2.2091 no publican dirección iOS, por lo que el hook se omite en esa plataforma.

**Límite:** se añade un hook/branch por draw del atlas aun con CAPTURA cerrada. Medir overhead; no es una optimización ni garantiza FPS.

Fuentes:
- https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/Cocos2d.bro
- https://github.com/geode-sdk/bindings/blob/main/bindings/2.2081/Cocos2d.bro
- https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/textures/CCTextureAtlas.h


## 2026-12-22 — convertir la poda de sprites limpios en optimización de Máxima potencia

El repositorio ya contenía un tracker de dirty propagation y dos rutas CPU conservadoras: saltar la recursión de `CCNode::updateTransform()` cuando todo el subárbol batched está verificado limpio, y omitir la llamada no-op de `CCSprite::updateTransform()` para una hoja limpia. Hasta v0.10.46-beta.1 la función estaba siempre desactivada salvo activación manual.

Cambio de política v0.10.47-beta.1:
- `Máxima potencia` solicita esta optimización automáticamente.
- `Estabilidad sin caídas` conserva el ajuste manual OFF por defecto.
- El priming solo ocurre al activar la optimización.
- Si el tracker detecta un padre no-sprite, una entrada inválida o una cadena que no alcanza su batch, activa fail-open permanente para el proceso.
- Si un sprite está dirty, tiene dirty recursivo, tiene hijos no validados o el traversal está forzado, no se poda.
- Se mantiene la llamada nativa para actualizaciones y el orden de visita de hijos; la poda solo elimina trabajo de exploración/transformación que el tracker acredita como no-op.

Esta es una optimización CPU de recorrido de escena, no culling gráfico ni ahorro de fragmentos. El beneficio es más probable en niveles con muchos sprites batched estáticos; puede ser menor cuando la escena cambia de forma continua. Se valida en PC y Android antes de cuantificar cualquier FPS. No se altera Z, shader, blending, VBO/FBO, simulación o colisiones.

## Investigación adicional — rutas de CPU y transparencia (2026-12-22)

### Hallazgos externos

- Android Developers define overdraw como dibujar el mismo píxel más de una vez y advierte que los píxeles transparentes requieren preservar capas previas para alpha blending. Reducir capas alfa superpuestas puede ahorrar fragment work; reordenar objetos transparentes no es una alternativa segura cuando la composición/Z importa. Fuente: https://developer.android.com/topic/performance/rendering/overdraw?hl=en
- Frame Guard publica un fast path de CCSpriteBatchNode que omite sprites limpios, pero usa offsets crudos específicos de GD 2.2081 Windows y verifica esos offsets periódicamente. No es portable al target 2.2091 Android/iOS. Render mantiene hooks de mutadores/bindings y fail-open sin offsets privados. Fuente: https://github.com/Hornlime12/Frame-guard
- LiteObject (MIT) aplica perfiles simplificados desactivando glow y partículas mediante variables de juego; confirma que esos efectos son un frente de optimización habitual, pero no se importa código ni se reemplaza la ruta granular de Render. Fuente: https://github.com/frostre1997/LiteObject
- Bismuth es un renderer alternativo experimental, con licencia que prohíbe distribuir un binario modificado mediante IA. Se estudia solo como referencia arquitectónica; no se copia ni se enlaza código al build de Render. Fuente: https://github.com/iliasHDZ/Bismuth

### Implementación v0.10.48-beta.1

1. **Sprite subtrees:** además de detener la recursión desde `CCNode::updateTransform()`, se retorna antes de entrar a la función nativa de CCSprite si la rama completa está marcada limpia. La llamada se permite solo si el tracker está inicializado/sano, el sprite pertenece a un batch y no hay dirty propio/recursivo, priming o forced traversal. El atlas sigue dibujándose exactamente en la llamada nativa del batch.
2. **Overdraw de glow:** el presupuesto se multiplica por 2 en Máxima potencia, y por 2 adicional en niveles >=50.000 objetos con adaptive activo; máximo 64. Esto elimina hasta 64 quads transparentes de glow seleccionados por área, no objetos completos ni colisiones.
3. **Partículas:** Máxima potencia automática usa 16/24/48 partículas por sistema en gama baja/media/alta, con update interval 4/3/3 y delta acumulado. Se reducen tanto el pool/draw como la frecuencia de simulación, sacrificando densidad/fluidez visual.
4. **ShaderLayer:** Máxima potencia y perfil automático activan el cap ya existente con escala lineal 0.30/0.42/0.58. Las áreas relativas son 9%, 17.64% y 33.64% del target original antes de redondeos; esto solo aplica al RT de ShaderLayer, no a toda la escena. El cap mantiene validación, backup y restauración ante fallo.

La ruta normal/Estabilidad conserva el cap ShaderLayer manual y presets de partículas previos. No se introduce culling de partículas fuera de pantalla (la prueba anterior del usuario encontró más lag) ni render backend nuevo. FPS real no se estima sin el A/B del dispositivo.

## v0.10.49-beta.1 — eliminar el despacho virtual de updateTransform por raíz limpia

La API oficial Geode 6.1.0:
- declara `CCSpriteBatchNode::draw()` virtual y expone `getTextureAtlas()`, `getBlendFunc()` y los miembros del atlas/blend;
- declara `CCNode::updateTransform()` virtual y documenta que este método recorre los hijos;
- expone el macro `CC_NODE_DRAW_SETUP()`, que habilita el estado GL, activa el shader y establece uniforms built-in;
- indica que los hijos de un CCSpriteBatchNode son sprites y no admite otras clases en ese árbol.

La implementación Cocos2d-x 2.2.6 consultada ejecuta este orden en draw: atlas con quads, `CC_NODE_DRAW_SETUP()`, `arrayMakeObjectsPerformSelector(m_pChildren, updateTransform, CCSprite*)`, blend y `drawQuads()`. Geode 6.1.0 / GD 2.2091 publica las APIs necesarias. Se referencia el cuerpo Cocos upstream como base, no se afirma que se haya inspeccionado el binario de RobTop.

Implementación:
1. Solo gameplay, no editor, tracker primed y sin fault.
2. Recorre el mismo array de hijos y conserva sus índices; no ordena ni altera children/atlas.
3. En una raíz limpia verificada, omite el dispatch virtual `updateTransform()`. En cualquier otro hijo llama al mismo método virtual de `CCNode`.
4. Ejecuta una sola vez shader setup, blending original y draw del atlas.
5. Array storage inválido vuelve al método stock. iOS mantiene draw stock: el binding GD 2.2091 de `CCTextureAtlas::drawQuads()` no tiene address callable para esa plataforma.

Fuentes:
- Geode 6.1.0 CCSpriteBatchNode.h: https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/sprite_nodes/CCSpriteBatchNode.h
- Geode 6.1.0 CCNode.h: https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/base_nodes/CCNode.h
- Geode 6.1.0 ccMacros.h: https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/include/ccMacros.h
- Cocos2d-x 2.2.6 CCSpriteBatchNode.cpp: https://github.com/cocos2d/cocos2d-x/blob/cocos2d-x-2.2.6/cocos2dx/sprite_nodes/CCSpriteBatchNode.cpp

Riesgos/limitaciones: el cuerpo upstream 2.2.6 sirve como referencia, pero el binario 2.2091 de Geometry Dash no fue inspeccionado directamente. Por eso la optimización permanece ligada al tracker validado, solo en gameplay Android/Windows, con fallback y sin cambios de estado/orden. No hay ganancia FPS atribuida todavía.

## 2026-12-22 — Minimum Reborn per-quad filter: portación conservadora por rangos nativos

### Referente investigado

Minimum Reborn documenta que los objetos de Geometry Dash residen en `CCSpriteBatchNode` y que, cuando un objeto se oculta, el juego puede colapsar sus cuatro posiciones del quad. Su filtro por quad crea una lista de índices compacta, descarta quads colapsados y conserva el orden del atlas. La versión publicada que se revisó se identifica como Windows/GD 2.2081/Geode 5.11.2; no se copian offsets, hooks ni backend de ese proyecto. El repositorio declara MIT y la presente implementación es independiente, usando APIs Cocos/Geode públicas.

Fuente de diseño: https://github.com/ziyyhhk/MinimumReborn (README, src/rendering.cpp, SHADER_CULLING.md, LICENSE).

### Verificación de APIs

- Geode 6.1.0 `CCTextureAtlas.h` expone `m_pQuads`, `m_pBuffersVBO[0..1]`, `m_bDirty`, `getTotalQuads()`, `getCapacity()`, `getTexture()`, `drawNumberOfQuads(n,start)`.
- `drawNumberOfQuads(n,start)` dibuja un rango del atlas original; la documentación Cocos especifica `n + start <= capacity`. La ruta de subida dirty del método tiene restricciones para rangos parciales, por lo que Render exige `isDirty()==false` y no intenta usarlo para subir buffers.
- Geode 6.1.0 `CCShaderCache.h` y `CCGLProgram.h` exponen `programForKey(kCCShader_PositionTextureColor)`. La comparación de puntero obliga al shader vertex estándar de posición/texture/color; los shader custom fallan abiertos.
- `CCTextureAtlas` aparece con `[[link(win, android)]]` en el binding 2.2091. A pesar de direcciones iOS aisladas en algunos métodos, la clase no se considera hookable desde el SDK y el custom batch path sigue excluido de iOS.

### Implementación Render v0.10.50-beta.1

1. Primero ejecuta el update de sprites del batch en el orden nativo (o salta raíces de subárboles limpios con el tracker existente).
2. Después solo considera filtrar si el atlas está limpio, tiene CPU quads y VBO/EBO, no hay grid/sorting pendiente y el shader del nodo coincide con el shader estándar cached.
3. Detecta únicamente quads donde las cuatro posiciones XYZ son finitas y exactamente iguales; los mantiene visibles en cualquier caso dudoso. No aplica frustum culling ni transforms de cámara.
4. Construye hasta cuatro rangos ascendentes de quads no colapsados. Usa `drawNumberOfQuads(count,start)` para cada rango: los índices nativos y su orden permanecen intactos, al igual que el vertex buffer, UV, colores, textura y blend.
5. Solo aplica si el batch tiene 256+ quads, 32+ quads colapsados y un porcentaje eliminado creciente según el número de GL draws (25/40/55/70% para uno/dos/tres/cuatro rangos). Si hay más de cuatro rangos o el coste no se amortiza, dibuja el atlas entero.
6. Cachea el resultado para batch/atlas/textura/programa/total/capacity/contexto GL/puntero de quads/VBO/EBO mientras `isDirty()==false`; al modificarse el atlas, cambiar cualquier asignación, cambiar de nivel o de modo se invalida. El shader stock se resuelve una vez por nivel (no por batch/frame). Si el contexto EGL/WGL cambia o deja de estar disponible, el filtro se desactiva para el resto del nivel y se mantiene draw nativo. Durante CAPTURA se fuerza draw stock para no contaminar el perfilador.

### Riesgos y límites

- No existe benchmark publicado del nuevo filtro per-quad en la release inspeccionada de Minimum Reborn; el README distingue medidas antiguas y afirma que algunas medidas más recientes siguen sin cuantificar. No tratar sus benchmarks como prueba de esta mejora.
- La ruta de rangos usa 1–4 draws nativos en vez de un único draw. El filtro exige suficiente geometría eliminada para compensarlo, pero el beneficio neto necesita A/B en hardware real.
- El filtro no toca quads bajo shaders vertex custom; no reduce overdraw de quads visibles; solo elimina geometría que ya es degenerada/colapsada.
- Si atlas dirty, índices/VBO no están disponibles, la jerarquía no es segura, grid/sorting está activo, shader difiere, datos no son finitos o la secuencia está fragmentada, Render mantiene un único draw nativo completo.
- iOS usa la ruta nativa. Ningún resultado de Minimum Reborn para Windows/GD2.2081 se extrapola como benchmark para Android, iOS o GD2.2091.



## v0.10.51-beta.1 — detector suficiente de geometría degenerada

La documentación oficial de Cocos2d-x 2.2.3 confirma que `CCTextureAtlas::drawNumberOfQuads(n, start)` permite dibujar un tramo desde un offset y exige que `n + start` no supere la capacidad del atlas. El atlas expone `isDirty()` para indicar si su VBO necesita actualización. Fuente: https://docs.cocos2d-x.org/api-ref/cplusplus/V2.2.3/df/d3a/classcocos2d_1_1_c_c_texture_atlas.html.

La optimización añadida no intenta resolver la colinealidad general (un predicado numérico más complejo podría producir falsos positivos). Solo marca un quad cuando sus cuatro posiciones XYZ son finitas y contienen como máximo dos posiciones distintas. Entonces cualquier triángulo que use tres de los cuatro vértices repite una posición y tiene área cero, con independencia de la diagonal. Es una condición suficiente, no necesaria: algunos quads degenerados con tres posiciones únicas permanecen dibujados.

El runtime mantiene el shader stock, atlas limpio, allocations/contexto válidos, límites de rangos y fallback nativo. No modifica índices ni datos de vértices; los tramos conservan el orden original. Se agregan seis tests para ancho/alto cero, posiciones repetidas, geometría que debe conservarse y datos no finitos. La utilidad neta depende de cuántos quads así existan en niveles reales; A/B en Adreno 642L pendiente.


## 2026-12-22 — optimización del coste de clasificación del atlas

Investigación de Bismuth: su explicación técnica describe el procesamiento de transformaciones y visibilidad en GPU, agrupación de trabajo y reconstrucción de lotes ordenados. Es una arquitectura de renderer completo, no un hook aislado: necesita reproducir los efectos de triggers, alpha, transformaciones, blending y el orden exacto. Su repositorio además establece restricciones de distribución para binarios modificados con IA, por lo que Render no toma ni porta su código ni shaders.

La implementación independiente inmediata acelera el filtro conservador existente: un quad ordinario se rechaza como candidato degenerado tan pronto como aparece una tercera posición XYZ distinta. El detector usa comparaciones directas, sin arrays temporales ni bucles. El coste ahorrado ocurre al crear/invalidar la caché de geometría estática; no se afirma que aumente FPS. La vía GPU compute queda como investigación separada hasta tener una implementación original compatible con GLES/GL, Windows/iOS, triggers y el orden Z.


## 2026-12-22 — compactación experimental de índices de atlas

La evidencia pública de Minimum Reborn describe un filtro CPU por quad, un índice compacto que conserva el orden original y una sola llamada de dibujo. Render implementa su propia variante: al reconstruir la caché, copia desde el array de índices nativo los seis elementos de cada quad no colapsado. El draw compactado usa el VBO original y memoria cliente para el índice; no muta el EBO ni las posiciones del atlas. Se limita a GLES/GL con atlas limpio, shader estándar, sin grid/sort y a 16.383 quads por el límite de índices de 16 bits. La función es experimental porque el uso de índices cliente y la ganancia real deben validarse en Android/Windows.

La vía de subidas parciales puede evitar transferir el VBO completo cuando solo cambian unos pocos quads; queda como siguiente implementación separada, ya que requiere seguir de forma correcta todas las mutaciones estructurales y reconstrucciones del atlas. El procesamiento GPU completo queda más lejos: requiere compute shaders y una ruta de renderer que el contexto actual de GLES2 no expone como capacidad garantizada.

## 2026-12-22 — actualizaciones parciales y descarte por matriz de cámara

Cocos2d-x 2.2.3 documenta updateQuad(index) y los métodos estructurales separados (insertQuads, removeQuads, moveQuadsFromIndex, resizeCapacity, fillWithEmptyQuadsFromIndex). El VBO nativo se marca dirty y se sube en el draw; glBufferSubData reemplaza una región del buffer, aunque puede bloquear si la GPU aún consume ese mismo recurso. En consecuencia, la ruta nueva solo confía en índices updateQuad y usa fallback completo en mutaciones estructurales, acceso raw o identidad/contexto distinto.

El culling screen-space usa la misma matriz del shader nativo del batch (projection × modelview) y un reject conservador de la bounding box NDC de los cuatro vértices. No usa el centro del sprite ni ignora rotaciones, y no descarta si w<=0 o hay datos no finitos. El MVP se parte de la clave de caché, evitando reutilizar una clasificación de cámara distinta.


## 2026-12-22 — compute culling en paralelo, sin readback ni reordenación

La documentación de OpenGL ES 3.1 y OpenGL 4.3 expone compute shaders, SSBO y memory barriers. El nuevo prototipo usa un invocation por quad y buffers de índices en slots fijos: el GPU evalúa clip-space y escribe el índice original del quad visible o un índice repetido para degenerar el quad descartado. Así conserva exactamente el orden del atlas, a diferencia de un append atómico que podría alterar blending. No lee el resultado a CPU ni reescribe VBO/EBO nativos.

Limitaciones: compute no está presente en contextos GLES 2.0/3.0 ni en OpenGL ES de iOS limitado a 3.0. La prueba consulta version string y resuelve funciones del contexto activo; cualquier fallo se degrada al filtro CPU/nativo. El shader es experimental porque los beneficios dependen del porcentaje de quads invisibles, coste de dispatch/barriers y driver. Se limita a un subconjunto sin VAO/triangle-strip, shader stock, atlas limpio y <=16.383 quads. No se infiere soporte del modelo del teléfono ni se promete FPS.
