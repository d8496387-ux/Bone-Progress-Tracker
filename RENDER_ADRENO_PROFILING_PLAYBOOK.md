# Plan de perfilado externo de Render — Adreno 642L

**Estado:** instrumentación de metadatos B0–B111 implementada; captura física externa pendiente.  
**Versión de Render de referencia:** v0.10.41-beta.1.  
**Objetivo:** identificar si el coste dominante de Geometry Dash está en fragmentos/overdraw, texturas/memoria, vértices, CPU/envío de comandos o limitación térmica, sin cambiar el orden Z ni alterar el render nativo.

## 1. Hardware y API

El Snapdragon 778G incorpora Adreno 642L y anuncia OpenGL ES 3.2. El teléfono objetivo del proyecto es el Xiaomi 11 Lite 5G NE. La disponibilidad real de contadores depende del driver que instala el fabricante; no se debe asumir que todos los contadores documentados estarán disponibles en este modelo.

Fuentes:
- Qualcomm Snapdragon 778G / Adreno 642L: https://www.qualcomm.com/smartphones/products/7-series/snapdragon-778g-5g-mobile-platform
- APA System Profiler y familia Adreno: https://developer.android.com/android-performance-analyzer
- APA GPU counters y selección por GPU: https://developer.android.com/android-performance-analyzer/run

## 2. Herramienta principal: Android Performance Analyzer (APA) System Profiler

Desde el 19 de mayo de 2026, Google presenta Android Performance Analyzer como su nuevo perfilador y recomienda APA para perfilado de sistema en lugar de AGI. El System Profiler está en beta pública y recoge CPU, GPU, memoria y energía; el blog de Google indica que Android 12 o superior ofrece la mejor experiencia para contadores GPU y render stages.

Requisitos mínimos del System Profiler:
- PC Windows 10+ de 64 bits, macOS 12+ en Apple Silicon o Linux.
- Android SDK Platform-Tools y variable ANDROID_HOME.
- Dispositivo compatible con Android 12+, cable USB y ADB debugging.
- Validación inicial del dispositivo; diferentes GPU/driver exponen datos diferentes.

Guías:
- APA: https://developer.android.com/android-performance-analyzer
- Quickstart System Profiler: https://developer.android.com/android-performance-analyzer/quickstart
- Configurar y grabar traza: https://developer.android.com/android-performance-analyzer/run

**Importante:** APA permite elegir los contadores que efectivamente expone el GPU conectado. Si el diálogo GPU Counters no aparece o faltan contadores, se registra como limitación del driver/dispositivo, no como un fallo de Render. Google advierte que las trazas de más de un minuto deben usar menos fuentes para reducir impacto. Para esta investigación se usará una captura breve de gameplay (20–40 segundos) y una lista pequeña de contadores.

### Contadores Adreno que se deben buscar (solo seleccionar los que aparezcan)

| Grupo | Nombres documentados | Qué puede revelar |
|---|---|---|
| Actividad | GPU % Utilization, GPU Queue | Cuándo el GPU está ocupado y cuánto dura el trabajo |
| Fragmentos | Fragment Instructions/Second, Fragments Shaded/Second, % Time Shading Fragments | Presión de fragment shader; junto con otros datos puede apuntar a overdraw o shaders costosos |
| Vértices | Vertex Instructions/Second, Vertices Shaded/Second, % Time Shading Vertices | Trabajo de vertex shader y geometría |
| Memoria general | Read Total, Write Total | Transferencia total a través del bus de memoria |
| Memoria de vértices | Vertex Memory Read, Avg Bytes/Vertex, % Vertex Fetch Stall | Lectura de atributos y esperas del vertex fetch |
| Texturas | Texture Memory Read, Texture Memory Read BW, % Texture L1 Miss | Lectura de texturas y eficiencia de caché |
| Esperas | % Vertex Fetch Stall, % Texture Fetch Stall, % Stalled on System Memory | Trabajo parado esperando datos |

Referencias de Google:
- Estimar frames CPU/GPU en Adreno: https://developer.android.com/android-performance-analyzer/analyze/frame-times
- Eficiencia de memoria / contadores de Adreno: https://developer.android.com/android-performance-analyzer/analyze/mem-efficiency
- Ancho de banda de texturas: https://developer.android.com/android-performance-analyzer/analyze/texture-mem-bw
- Ancho de banda de vértices: https://developer.android.com/android-performance-analyzer/analyze/vertex-mem-bw

Los umbrales publicados por Google son guías de diagnóstico, no límites universales. En una app 2D, el reparto de ancho de banda puede diferir mucho del de un juego 3D. Por ejemplo, un valor alto de lectura de textura no demuestra por sí solo una textura defectuosa; hay que correlacionarlo con la utilización GPU, los fallos de caché, la duración del frame y una prueba A/B.

## 3. Captura de una sola escena

1. Comprobar la versión de Android del teléfono. Si es Android 12+, probar APA System Profiler. Si la versión o el driver no supera la validación, registrar el error y no atribuirlo a Render.
2. Conectar el teléfono por USB, habilitar ADB debugging y confirmar que APA valide el dispositivo.
3. Seleccionar Geometry Dash como aplicación observada y elegir solo un grupo pequeño de contadores Adreno disponibles: utilización GPU, instrucciones de vértices/fragmentos, lectura total y lecturas/stalls de textura/vértices.
4. Cargar el mismo nivel exigente y recorrer un tramo activo de 20–40 segundos. No usar una pantalla de pausa como muestra de gameplay: la pausa elimina gran parte del trabajo de escena que buscamos analizar.
5. Guardar la traza original y una nota con versión de Render, ajuste de culling OFF, nivel, zona aproximada, frecuencia de pantalla y duración.
6. Repetir el mismo tramo con los mismos contadores solo cuando haga falta verificar una diferencia. No mezclar la captura diagnóstica externa con una medición final de FPS: el profiler añade trabajo de instrumentación.

En la misma ventana temporal, anotar de Render GPU S, B1/B10, FPS/frame time y CPU de visibilidad. B/P/SH son medidas regionales representativas y no una partición aditiva del frame; no deben sumarse.

## 4. Herramienta de frame capture para OpenGL ES

APA Frame Profiler no es la primera elección para Geometry Dash:
- La compatibilidad documentada del Frame Profiler se centra en la mayoría de dispositivos Pixel desde Pixel 6 con Android 12+, y Google advierte que otros dispositivos pueden tener incompatibilidades incluso tras validar.
- Su API de frame profiling admite Vulkan. OpenGL no está soportado salvo que se fuerce una capa ANGLE para traducirlo a Vulkan.
- Esa ruta ANGLE puede ser útil para inspeccionar comandos, recursos y shaders, pero no debe considerarse un benchmark idéntico a la ruta GLES nativa del teléfono.

Fuentes:
- Compatibilidad APA Frame Profiler: https://developer.android.com/android-performance-analyzer/frame-profiler/compatibility
- Frame Profiler de AGI: https://developer.android.com/agi/frame-trace/frame-profiler
- Cómo AGI captura OpenGL con ANGLE: https://developer.android.com/agi/frame-trace/renderpasses

### Alternativa específica de Qualcomm: Snapdragon Profiler

La página actual de Qualcomm describe métricas en tiempo real, más de 150 contadores de hardware y capturas Snapshot para análisis de frames/shaders. Su FAQ técnica documenta Snapshot para apps OpenGL ES en dispositivos Snapdragon 805+ con Android 6+, y API OpenGL ES 3.2. El Snapdragon 778G/Adreno 642L supera el umbral de SoC documentado y declara GLES 3.2, por lo que merece una prueba de compatibilidad en el dispositivo.

No se da por garantizado: la misma FAQ avisa de que algunas capturas Snapshot no funcionan en dispositivos cuyos drivers no tengan las actualizaciones necesarias. Además, la página de requisitos del FAQ es antigua; confirmar que la versión descargable actual conecta y captura correctamente antes de basar cambios en ella.

Fuentes:
- Qualcomm Snapdragon Profiler: https://www.qualcomm.com/developer/software/snapdragon-profiler
- FAQ de Snapshot/API GLES y limitaciones de driver: https://www.qualcomm.com/developer/software/snapdragon-profiler/support

## 5. Cautela nueva: validar los tiempos GPU internos de Render

Render utiliza GL_EXT_disjoint_timer_query para medir GPU S y regiones B/P/SH. Encontré una cautela importante: el código actual de Google Filament conserva un workaround para Adreno que desactiva timer queries porque, en pruebas históricas de ese motor, algunas consultas parecían devolver tiempo de CPU en lugar de tiempo de GPU. El comentario de Filament fecha la observación como "as of 3/20"; no demuestra que el driver del Adreno 642L actual tenga el defecto, pero sí impide tratar las mediciones de Render como autoridad única sin validación externa.

Fuente técnica (workaround de otro motor, no especificación de Qualcomm): https://github.com/google/filament/blob/main/filament/backend/src/opengl/OpenGLContext.cpp

Por tanto:
- Mantener los resultados internos como indicadores comparativos, no como verdad absoluta, hasta correlacionarlos con GPU Queue/counters o una captura Snapshot.
- No retirar el temporizador todavía: primero comparar sus valores con una traza independiente.
- Registrar vendor, renderer, versión GLES, versión del driver y disponibilidad real de la extensión en el dispositivo.
- Si Render GPU S difiere sistemáticamente del tiempo externo, abrir una investigación específica de validez del query antes de cualquier optimización basada en B1/B10.

## 6. Cómo interpretar los resultados

- **GPU % alto + más actividad de fragmentos:** el frame está cargado en fragment shader. Si además sube la lectura de textura y el miss L1, el problema puede estar en muestreo/caché; si no, investigar cantidad de fragmentos, transparencias y complejidad del shader. Los contadores por sí solos no distinguen de forma perfecta overdraw de coste de shader.
- **GPU % alto + actividad de vértices y stalls de vertex fetch:** estudiar geometría, tamaño/forma de atributos, cantidad de vértices por lote y esperas de lectura.
- **Read/Write Total alto + % Stalled on System Memory alto:** investigar presión de ancho de banda, cargas/almacenamientos de recursos y posibles sincronizaciones. No activar buffers parciales hasta identificar el upload o rango concreto que provoca la espera.
- **GPU % bajo + frame lento:** priorizar CPU, hilo de render, scheduler y esperas CPU↔GPU; separar tiempo activo ejecutando código de tiempo bloqueado/presentación.
- **Frecuencias GPU cayendo mientras sube temperatura durante gameplay prolongado:** separar throttling térmico de un cuello de botella algorítmico. Una captura corta y fría no prueba rendimiento sostenido.
- **GPU ocupada + B1/B10 elevados:** obtener metadatos de esos índices y una captura de frame antes de decidir si son caros por shaders, texturas, transparencias, geometría o cambio de estado.

## 7. Relación con overdraw y orden Z

Overdraw significa procesar el mismo píxel varias veces en un frame. Las capas transparentes necesitan que se dibuje primero el fondo y después la capa mezclada para que el blending sea correcto. Por eso una reordenación front-to-back no es un camino aceptable para las partes transparentes de Geometry Dash y queda prohibida como optimización global.

Sin modificar orden Z, las oportunidades conservadoras a investigar son:
- No dibujar un sistema completo que está realmente fuera de viewport, solo cuando los límites incluyen todos sus píxeles posibles (el culling de partículas existente ya intenta esto y continúa opt-in).
- Detectar contenido completamente transparente o totalmente cubierto solo si el estado de alpha, shader, parent, clipping y efectos permiten probar que no cambia la imagen. Un análisis de oclusión por píxel podría costar más que el draw que intenta evitar.
- Reducir trabajo de shader o lectura de textura solo tras una captura que identifique qué draw y recurso lo causa.
- No fusionar ni saltar draws nativos por la métrica SAVE sombra; no cambiar blend, depth/stencil, FBO, UV, textura, shader ni secuencia de visita sin una prueba visual reproducible.

Referencia de transparencia/overdraw: https://developer.android.com/topic/performance/rendering/overdraw

## 8. Decisión de implementación

No se añade una nueva optimización gráfica en esta etapa: todavía falta la traza del teléfono y cualquier cambio de buffer, shader, stencil o batching sería una apuesta.

El siguiente cambio de bajo riesgo, una vez que se confirme qué lotes dominan, es enriquecer el perfil de lote con metadatos de lectura única durante la captura (índice original, número de quads/descendientes, tamaño del atlas/textura y estado de visibilidad), usando buffers fijos y sin entrar en la ruta de dibujo. Esto conectaría B1/B10 con el trabajo que contienen sin cambiar el render.

Después:
1. Correlacionar B1/B10 con GPU counters y/o captura Snapshot.
2. Elegir una sola hipótesis respaldada por la evidencia.
3. Implementarla detrás de un ajuste opt-in con fallback nativo.
4. Verificar orden Z, shaders, transparencia, colisiones/física y transiciones.
5. Comparar con perfilador externo apagado para medir el beneficio final sin instrumentación.



## 9. Refinamiento seguro del análisis de culling — v0.10.37-beta.1

El culling opcional ahora reduce las comprobaciones repetidas del bounds sin cambiar la decisión conservadora:

- Primera partícula: comprobar intersección inmediatamente.
- Siguientes partículas: comprobar en múltiplos de cuatro.
- Al terminar el scan, comprobar el bounds completo para decidir si está totalmente fuera.
- Para cada prueba se transforma el AABB con centro/semiextensiones afines en lugar de transformar cuatro esquinas. Se añade un margen de 32·epsilon proporcional a los términos y luego se amplía un ULP hacia afuera; cualquier valor inválido o overflow falla abierto.

Para un sistema fuera de pantalla de 112 partículas dentro del presupuesto, son 29 sondas durante el scan y una final, frente a 112 + 1 antes. Esto reduce el número de transformaciones de bounds repetidas; no predice el porcentaje de CPU ganado ni el FPS.

La secuencia mantiene una garantía simple: el bounds acumulado nunca se reduce. Una partícula visible que aparezca entre sondas permanece dentro del bounds y será detectada en la siguiente sonda o en la comprobación final. La única diferencia de coste es que puede examinar hasta tres partículas más después de una intersección que antes; no cambia el render.

En el test de dispositivo, comparar culling OFF/ON con el perfilador cerrado. El culling permanece OFF por defecto hasta confirmar que su CPU cuesta menos que el draw GPU evitado.


## 10. Reducir sesgo del perfilador interno — v0.10.38-beta.1

La captura interna de Render debe evitar convertirse en otro cuello de botella:

- La lista B0–B111 se inspecciona durante la captura periódica, no desde cada draw para volver a descubrir el lote objetivo.
- La versión anterior buscaba el nodo objetivo recorriendo hasta 112 punteros por cada CCSpriteBatchNode::draw. La versión actual calcula el puntero objetivo antes de la visita de escena y el hook compara una sola identidad.
- Cada categoría (batch, partículas, ShaderLayer) intenta iniciar una query como máximo una vez por fotograma elegible. Un begin fallido no activa un nuevo sondeo del pool en cada nodo restante.
- Se conserva la naturaleza asíncrona: el resultado solo se consume cuando el driver informa que está disponible; no se añade espera activa ni glFinish.

Esta mejora hace que GRAFICA/CAPTURA contamine menos la escena mientras recoge datos. No optimiza el frame de Geometry Dash cuando la captura está cerrada. El benchmark de FPS debe hacerse con GRAFICA y CAPTURA cerradas; la captura interna/APA se usa en sesiones separadas.


## 11. Camino de gameplay sin instrumentación — v0.10.39-beta.1

Los hooks de perfilado GPU y Draw Divide tienen una ruta de bypass cuando su función no está activa:

- Draw Divide apagado: Render pasa directamente a CCNode::visit. Solo compara identidad de nodo y comprueba replay si la opción está realmente habilitada.
- Captura GPU apagada: los hooks de batch, partículas y ShaderLayer llaman al método nativo sin iniciar ni finalizar una query inactiva.
- En muestras de escena completa, el único temporizador activo sigue siendo el del Director; los hooks de subregión no intentan abrir consultas anidadas.
- El método base se ejecuta una vez. La captura y el replay se miden por separado del benchmark normal.


## 12. Correlación CPU por lote — v0.10.41-beta.1

Render ahora mide dos tiempos separados para el mismo lote seleccionado:
- `GPU Bx`: duración de la consulta `GL_EXT_disjoint_timer_query`, si el driver entrega un resultado válido.
- `CPUcall Bx`: duración de pared de la llamada nativa `CCSpriteBatchNode::draw()` desde el hilo de render.

La métrica CPUcall **puede incluir espera dentro del driver**. No equivale a CPU activa ni se debe sumar con los tiempos GPU. APA es la verificación independiente: en la pista del hilo de Geometry Dash distinguir segmentos `Running` (CPU ejecutando) de estados bloqueados/preempted, y revisar `GPU Queue 0` para la actividad GPU Adreno. Google documenta que, cuando hay slices GPU disponibles en Adreno, se muestran secuencialmente en GPU Queue 0 y permiten estimar el trabajo GPU de cada frame; si no aparecen, utilizar contadores disponibles como aproximación. No asumir que el driver expone todos los contadores posibles.

### Captura recomendada

1. En APA, seleccionar Geometry Dash como proceso y habilitar CPU scheduling/thread slices y GPU activity. En GPU Counters, elegir solo contadores que realmente aparezcan para el dispositivo (por ejemplo utilización GPU, instrucciones fragment/vertex, lectura/misses de textura y stalls de memoria, si existen).
2. Registrar 20–40 segundos del mismo tramo exigente. Mantener la traza breve para limitar el coste del perfilador; no usar esa captura como benchmark final de FPS.
3. En Render, con GRAFICA cerrada durante el juego, iniciar CAPTURA desde pausa; reanudar el nivel y recorrer el tramo. Volver a pausar, abrir GRAFICA y detener CAPTURA para volcar la última muestra parcial.
4. Enviar captura de APA donde se vean CPU del hilo principal, GPU Queue 0 y contadores disponibles, junto con las líneas de GRAFICA que muestren `GPU S`, `HOT B`, `CPUcall B`, `CPU V` y los metadatos B.
5. Repetir el tramo bajo condiciones comparables. Para el benchmark A/B de FPS, cerrar APA y GRAFICA: la instrumentación añade carga.

### Interpretación cautelosa

- CPU `Running` sostenido alto, GPU Queue 0 con huecos: investigar CPU, envío de comandos, recorrido/actualización o sincronización; no reducir resolución como primer arreglo.
- GPU Queue 0 ocupado casi todo el presupuesto, CPU activa menor y contadores de fragmentos/texturas elevados: investigar fragment/overdraw/bandwidth; un render-scale global podría merecer un experimento separado.
- CPUcall alto con CPU `Running` bajo o con tramos de espera: sospechar espera/bloqueo del driver o sincronización, no concluir que el lote consume CPU pura.
- GPUcall/CPUcall de un B concreto se comparan solo cuando el snapshot de metadatos (nodo, quads, hijos, atlas, textura y visibilidad) es el mismo.
- Las muestras de lote y escena completa se recogen en fotogramas distintos. No sumar B0–B111 ni sumar subregiones para reconstruir el tiempo total de escena.

