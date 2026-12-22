# Investigación de referentes de renderizado — Render / Geometry Dash 2.2091

**Fecha de auditoría:** 2026-12-21  
**Render revisado:** v0.10.39-beta.1, runtime commit `114a4d49bc0b35acee33a08a2d939969a70df2e9`  
**Dispositivo objetivo:** Xiaomi 11 Lite 5G NE, Snapdragon 778G / Adreno 642L, Android ARM64, Geometry Dash 2.2091 / Geode 6.1.0.

Esta revisión es de arquitectura y compatibilidad. No se copió ni se modificó código de los tres proyectos y no se cambió el runtime de Render. Los datos de versión describen los repositorios en los commits/ramas inspeccionados el día indicado; deben volver a verificarse antes de una integración futura.

---

## 1. Bismuth — renderer alternativo con compute shader

Repositorio: https://github.com/iliasHDZ/Bismuth  
TechnicalExplanation: https://github.com/iliasHDZ/Bismuth/blob/master/TechnicalExplanation.md  
Licencia: https://github.com/iliasHDZ/Bismuth/blob/master/LICENSE  
Manifest: https://github.com/iliasHDZ/Bismuth/blob/master/mod.json  
CMake: https://github.com/iliasHDZ/Bismuth/blob/master/CMakeLists.txt

### Arquitectura confirmada por TechnicalExplanation y código

Bismuth no es solo una llamada GPU de culling. Construye una ruta alternativa para los sprites de los objetos de gameplay, mientras otros elementos como ShaderLayer y efectos externos siguen usando sus rutas de GD.

1. Al entrar al nivel lee objetos, sprites, atlas, tipos de sprite, ZLayer/ZOrder, color channels, blend, glow y transformaciones; genera buffers de metadatos y geometría/mallas de sprites.
2. Construye combinaciones de grupos para evitar guardar una transformación completa por objeto. Cada combinación guarda transformación, offset y alpha que se actualizan desde triggers de movimiento/rotación/follow y acciones de grupo.
3. Conserva el orden por ZLayer, spritesheet y blending. Prepara variantes ordenadas para estados de blending distintos; WorkGroupScheduler genera esas variantes en otro hilo.
4. Cada frame actualiza datos de color y estado de grupos; un compute shader aplica transforms, culling, color/HSV/pulsos, opacidad y reglas de bloques invisibles. Escribe datos de sprites y draw commands en buffers GPU.
5. La fase de dibujo consume los buffers y usa indirect drawing por capa. No es simplemente «mandar el bounds a la GPU»: también reemplaza la generación de geometría, los buffers, la clasificación y parte del cálculo de los triggers.

La implementación inspeccionada incluye `Renderer::init`, `Renderer::draw`, `GroupManager::updateGroupStateBuffer`, `WorkGroupScheduler`, `ObjectBatch::predraw/draw`, `objectCulling.comp` y hooks en PlayLayer/GJBaseGameLayer. En optimization mode desactiva objetos de la ruta nativa y agrega nodos de batch propios. También intercepta movimiento/rotación/transformaciones y estados de checkpoints. Esto supone una sustitución arquitectónica del render de objetos, no una optimización local inocua.

### Compatibilidad real del código revisado

- El manifest actual declara Geode 6.0.0 y solo `gd.win = 2.2091`; no declara Android, iOS ni macOS. La versión publicada es `v1.1.1-alpha`; el README la identifica como experimental.
- `Renderer::init` exige OpenGL de escritorio 4.3 o superior.
- La implementación usa WGL/`wglGetProcAddress`, carga `OpenCL.dll` y consulta el contexto GL mediante extensiones WGL. El helper de conteo de cores marca Qualcomm como no detectado y el scheduler usa un valor ficticio de 8000 work groups cuando no obtiene un recuento.
- El render usa `glMultiDrawArraysIndirect`; ese multi-draw indirect es core de OpenGL de escritorio 4.3, pero no es una llamada core de OpenGL ES 3.2.
- OpenGL ES 3.1 sí define compute shaders, SSBO y draw-indirect simple (`glDrawArraysIndirect` / `glDrawElementsIndirect`). Eso significa que el hardware Adreno 642L tiene una base API capaz de ejecutar una implementación *diferente*, no que la ruta WGL/GL 4.3 de Bismuth pueda compilarse o ejecutarse tal cual. El multi-draw indirect requeriría una extensión verificada en tiempo de ejecución o un diseño alternativo con draws indirectos individuales/agrupación distinta. La disponibilidad de una extensión opcional no se debe inferir solo de «OpenGL ES 3.2».
- `objectCulling.comp` requiere `GL_ARB_shading_language_include`; hay que comprobar cómo se resuelven includes/macros y si existe equivalente compatible con el driver móvil.

### Licencia y límite del proyecto

El archivo LICENSE añade una cláusula explícita: si el programa se modifica con IA, no se puede distribuir un binario de ese programa modificado. También prohíbe usar el proyecto para facilitar generación o modificación de niveles de Geometry Dash mediante IA. Por tanto, Render no modificará ni redistribuirá un binario derivado de Bismuth. Esta investigación se limita a describir conceptos de arquitectura; no se copian archivos, shaders, clases ni implementaciones.

### Evaluación para Render

**Potencial teórico:** muy alto para reducir CPU de visibilidad/transforms y el coste de enviar sprites; puede también reorganizar el trabajo de draw por una ruta GPU propia.  
**Coste y riesgo:** extremos. Requiere cargar todos los objetos/sprites, reconstruir mallas y atlas, respetar Z/blend, calcular movimientos/rotaciones/alpha/pulsos, cubrir checkpoints, partículas y excepciones, mantener la ruta de rollback y validar la imagen en cada trigger.  
**Decisión:** no portar Bismuth ni empezar un renderer alternativo ahora. El código actual de RenderCore es un analizador/planner y no sustituye draws nativos. Considerar una investigación independiente futura solo si una traza demuestra que CPU de visibilidad/transformaciones domina de forma sostenida y se puede acotar un subconjunto seguro. No reutilizar código fuente de Bismuth.

---

## 2. Level Shaders Fix — corregir tamaño y coordenadas de ShaderLayer

Repositorio: https://github.com/cgytrus/LevelShadersFix  
README: https://github.com/cgytrus/LevelShadersFix/blob/main/README.md  
Código: https://github.com/cgytrus/LevelShadersFix/blob/main/src/main.cpp  
Shaders: https://github.com/cgytrus/LevelShadersFix/tree/main/resources/shaders  
Manifest: https://github.com/cgytrus/LevelShadersFix/blob/main/mod.json  
Releases: https://github.com/cgytrus/LevelShadersFix/releases

### Hallazgo cuantitativo del README

El README atribuye el problema a los render targets de efectos 2.2:
- Calidad alta: 2608 × 2608.
- Calidad media: 1304 × 1304.
- Calidad baja: 652 × 652.
El autor indica que el mod cambia la resolución del render de shaders a la resolución nativa de pantalla. Las dimensiones descritas son cuadradas, por lo que no se deben comparar con la resolución rectangular del panel como si fueran el viewport final sin leer el código de escalado/rotación.

Solo como comparación de tamaño de textura, 2608² son 6,801,664 píxeles; 1304² son 1,700,416 (25% del área original); 652² son 425,104 (6.25%). Esto da una explicación plausible de por qué el tamaño del render target puede importar a la carga de fragmentos, pero no es una medición de FPS del mod.

### Qué hace realmente el código

El hook modifica `ShaderLayer`:
- En `setupShader`, construye un programa de post-proceso propio y crea su `CCRenderTexture` a partir del tamaño de frame de `CCEGLView` multiplicado por el factor de display.
- En `visit`, ajusta temporalmente `CCDirector::m_fContentScaleFactor` a la relación entre los píxeles del render target y la altura de ventana para que el contenido se dibuje con la escala correspondiente.
- En `prepareTargetContainer`, corrige el cálculo de pixelate y la rotación de cámara: guarda la rotación del nodo de referencia, la neutraliza para preparar el contenedor, restaura la rotación y la manda a un uniform del shader.
- El fragment shader sigue implementando los efectos nativos y sus sample operations; el cambio de resolución/escala puede reducir el número de fragmentos, mientras los cambios de pixelate/rotación apuntan a corrección visual.

Por eso, su beneficio de rendimiento más directo es controlar el tamaño de la textura sobre la que se procesan los efectos, no una reescritura general de los efectos ni una eliminación de sus cálculos.

### Compatibilidad y decisión

El manifest inspeccionado marca Geode 3.3.0 y Geometry Dash 2.206 para Android/Windows; release v1.0.3. No es un binario compatible declarado con Geode 6.1.0 / GD 2.2091. La fuente sí puede servir para comprender la relación entre tamaño del render target, factor de escala, pixelate y rotación, pero cualquier adaptación requiere revisar símbolos/ABI de 2.2091 y comparar visualmente cada tipo de shader trigger. No copiar código sin resolver antes la licencia: el árbol de ese commit no contiene un archivo LICENSE.

**Evaluación para Render:** es el referente más próximo a la característica `shader-rt-cap` que Render ya tiene. No añadir otro hook independiente que vuelva a reemplazar `ShaderLayer::setupShader/visit`. Primero comparar el tamaño real del target original, el viewport físico y el target reducido de Render; registrar las dimensiones y el factor efectivo. Después probar un target limitado a la resolución física/nativa o a una fracción controlada, validando pixelate, blur, shockwave, glitch, split-screen, rotación de cámara y transición/resize.

---

## 3. Better Visuals and FPS — escala global de la capa de juego y post-procesado

Repositorio: https://github.com/ItMe12s/BetterVisuals  
README: https://github.com/ItMe12s/BetterVisuals/blob/master/README.md  
Código principal: https://github.com/ItMe12s/BetterVisuals/blob/master/src/main.cpp  
Pipeline FBO: https://github.com/ItMe12s/BetterVisuals/blob/master/src/render/PostProcessPipeline.cpp  
Restauración de GL state: https://github.com/ItMe12s/BetterVisuals/blob/master/src/render/GlStateGuard.cpp  
Manifest: https://github.com/ItMe12s/BetterVisuals/blob/master/mod.json

### Escalado de resolución

El README recomienda:
- 0.5× + bilinear + AA desactivado para priorizar FPS.
- 0.7× + bilinear (o FSR 1) + AA desactivado como punto intermedio.
- 1× + SMAA High cuando se prioriza calidad.

El mod permite Nearest, Bilinear y FSR 1/EASU. También admite FXAA, SMAA y SSAA. Su manifest inspeccionado declara por defecto `render-scale = 1.0` y `SMAA High`; por tanto, su instalación no activa automáticamente el perfil «FPS máximo». Requiere cambiar la configuración.

Reducción teórica de área:
- Escala 0.5 en ambos ejes = 0.25 veces los píxeles, es decir, 75% menos fragmentos de salida potenciales.
- Escala 0.7 = 0.49 veces los píxeles, es decir, 51% menos fragmentos potenciales.

Estos porcentajes describen el tamaño del target, no una ganancia equivalente de FPS. La simulación, visibilidad, triggers, transformaciones, CPU, llamadas de dibujo y ancho de banda de otros recursos siguen activos. El pase de upscale/FBO añade trabajo y puede compensar parte del ahorro. El mayor beneficio se espera cuando el gameplay está limitado por fragmentos/overdraw/bandwidth de GPU, no cuando domina el CPU.

### Arquitectura y costes adicionales encontrados

El código envuelve `GJBaseGameLayer::visit` y puede capturar esa capa en una textura de menor resolución; hay una ruta opcional de escena completa mediante `CCNode::visit`, apagada por defecto. Obtiene el framebuffer y viewport originales, crea dos texturas/FBO para ping-pong, un renderbuffer depth/stencil, cambia viewport y scissor durante la captura, ejecuta pases opcionales y escala de vuelta con quad fullscreen.

Incluye `GlStateGuard` para guardar/restaurar programa, texturas, buffers, viewport, scissor, máscaras, blending, depth/stencil, framebuffer/renderbuffer y atributos de vértice. Es importante para no dejar estado GL contaminado, pero también es trabajo extra que debe incluirse en el benchmark. Bloom, VHS, CRT, blur y los demás filtros pueden añadir pasadas y coste, por lo que el modo destinado a FPS debe comenzar sin efectos extra.

El último commit inspeccionado es `c95241582cf53875f5ddce933c06794ccf186ac5` (2026-11-24); el manifest declara v2.3.3, Geode 6.0.0-beta.3 y GD 2.2091 para Android/Windows/macOS/iOS. El repositorio no contiene un archivo LICENSE en el árbol revisado; no copiar su implementación sin comprobar los avisos/licencias aplicables a cada componente.

### Diferencia con Render

Render ya ofrece `shader-rt-cap`, pero solo reemplaza el render target de `ShaderLayer` (efectos 2.2); no reduce la resolución del render de toda `GJBaseGameLayer`. Son dos niveles distintos:
- **ShaderLayer scale:** afecta las superficies de efectos de shader, manteniendo el resto de los objetos del nivel a resolución normal.
- **GameLayer render scale:** captura la mayor parte del gameplay en una resolución reducida y hace upscale al viewport, lo que puede reducir trabajo de fragmentos de muchos objetos a la vez.

No se debe activar una escala global y la escala de ShaderLayer a la vez sin decidir explícitamente si sus factores se multiplican y medir el resultado. Tampoco se debe instalar/ejecutar otra implementación que capture simultáneamente `GJBaseGameLayer::visit`, `CCNode::visit` o modifique el viewport sobre los hooks de Render; podría haber doble captura, estado GL restaurado en orden incorrecto o un target que una capa pisa a la otra.

---

## 4. Comparación y prioridad para Render

| Referente | Principal coste que intenta atacar | Potencial para Render Android | Riesgo |
|---|---|---:|---:|
| Bismuth | CPU de visibilidad/transformación + generación de sprites/draws mediante renderer propio | Muy alto teórico; no portable directamente | Extremo |
| Level Shaders Fix | Render targets oversized de ShaderLayer y correcciones de escala/coordenadas | Alto si ShaderLayer domina; Render ya tiene un control parcial | Medio-alto por efecto visual/símbolos |
| Better Visuals | Píxeles del render de gameplay completos con FBO + upscale | Alto solo si Adreno está limitado por fragmentos/bandwidth | Alto por pipeline global y GL state |

### Orden recomendado

1. **Auditar el target de ShaderLayer de Render antes de escribir otra ruta.** Registrar (a) tamaño original de textura, (b) tamaño de viewport físico, (c) tamaño del target con `shader-rt-cap`, (d) `m_scaleFactor`/content scale y formato/filtro. Comparar 1.0x, 0.7x, 0.5x, 0.25x en el mismo efecto. Asegurar rollback ante fallo.
2. **Medir si el cuello de botella es GPU fragment/memory.** Usar APA System Profiler/contadores Adreno con benchmark externo y Render CAPTURA cerrada. Si el CPU está limitado por visibilidad, trigger updates o driver submission, reducir resolución no resolverá la parte dominante.
3. **Solo si la GPU está limitada por fill/bandwidth:** diseñar un render-scale global mínimo e independiente: un FBO, una textura de color a escala, upscale bilinear y AA apagado, sin bloom/FSR/otros filtros en la primera versión. Debe preservar viewport/scissor/framebuffer/estado GL, tener fallback fail-open y apagarse en menús/editor si no han sido diseñados para captura.
4. **No portar Bismuth como patch incremental.** Si el perfil futuro prueba un límite CPU de transforms/culling, crear una propuesta separada de renderer Android compatible GLES 3.1+, con lista de capacidades comprobadas en runtime y pruebas de orden/visual; no depender de OpenGL 4.3, WGL ni `glMultiDrawArraysIndirect` core.
5. **No combinar varios mods de captura FBO al probarlos.** Un benchmark de Render debe aislar un único dueño del framebuffer para poder atribuir resultados.

### Matriz de validación

Para cada escala: mismo nivel, misma sección de gameplay, mismo modo gráfico/calidad del nivel, mismo Hz/energía y condición térmica comparable. Registrar mediana, p95 y p99 de frame-time, FPS sostenido, temperatura/clock si la herramienta los ofrece y screenshots de los mismos fotogramas. Hacer una pasada con el perfilador cerrado para rendimiento y otra con APA/diagnóstico para explicar el cuello. Comprobar efectos (pixelate/blur/shockwave/glitch/split screen), transparencia, Z, texto/UI, pausa, muerte, checkpoint, resize/rotate y salida de nivel. No declarar mejora sin ese A/B en el Xiaomi.

---

## Fuentes primarias y requisitos gráficos

- Bismuth TechnicalExplanation: https://github.com/iliasHDZ/Bismuth/blob/master/TechnicalExplanation.md
- Bismuth Renderer / ObjectBatch / hooks: https://github.com/iliasHDZ/Bismuth/tree/master/src/renderer
- Bismuth compute shader: https://github.com/iliasHDZ/Bismuth/blob/master/resources/shaders/objectCulling.comp
- Bismuth license and manifest: https://github.com/iliasHDZ/Bismuth/blob/master/LICENSE ; https://github.com/iliasHDZ/Bismuth/blob/master/mod.json
- Level Shaders Fix README/source/manifest/releases: https://github.com/cgytrus/LevelShadersFix
- Better Visuals README/source/manifest: https://github.com/ItMe12s/BetterVisuals
- Qualcomm Snapdragon 778G API declaration (Adreno 642L; GLES 3.2, OpenCL 2.0 FP, Vulkan 1.1): https://www.qualcomm.com/smartphones/products/7-series/snapdragon-778g-5g-mobile-platform
- Khronos OpenGL ES 3.1: compute shaders and indirect draw commands: https://www.khronos.org/news/press/khronos-releases-opengl-es-3.1-specification
- OpenGL ES 3.2 specification: https://registry.khronos.org/OpenGL/specs/es/3.2/es_spec_3.2.pdf
- OpenGL ES 3.1 draw-indirect API: https://docs.gl/es3/glDrawArraysIndirect
- Desktop multi-draw indirect is core in OpenGL 4.3, not the same core GLES API: https://wikis.khronos.org/opengl/GLAPI/glMultiDrawArraysIndirect


## Paso 1 ejecutado: auditoría de ShaderLayer target/viewport — v0.10.40-beta.1

Se añadió instrumentación de una sola instantánea por identidad de CCRenderTexture:
- Con `shader-rt-cap` apagado, el diagnóstico registra el target original sin reemplazarlo.
- Con el cap encendido, registra el target stock antes del swap y el target final después de la validación.
- La instantánea registra píxeles/puntos del RT, frame size físico de CCEGLView, framebuffer y GL_VIEWPORT de entrada, win/visible size, content scale y campos internos de escala de ShaderLayer.
- El resultado del cap informa el área porcentual retenida/reducida tras redondear dimensiones y validar la textura asignada por el driver.
- Las consultas GL y el log ocurren una vez por textura, no cada frame. El target no cambia cuando el cap está apagado.

El ajuste `shader-rt-debug` funciona independientemente de `shader-rt-cap`, para poder capturar primero la línea base. El cap sigue apagado por defecto. Los valores reales del Xiaomi requieren una captura en dispositivo.


## 4. Frame Guard — fast path de batch y limite de portabilidad

Repositorio: https://github.com/Hornlime12/Frame-guard

El codigo consultado presenta una optimizacion de `CCSpriteBatchNode::draw` que omite sprites limpios y sin hijos. Sin embargo, identifica `m_bDirty` y `m_pChildren` mediante offsets de memoria vinculados a Geometry Dash 2.2081 / Windows y reemplaza toda la funcion nativa de draw, incluyendo shader setup, blending y presentacion del atlas. Su validacion periodica de offsets no demuestra que sean correctos en 2.2091, Android o iOS.

**Decision para Render:** conservar la idea semantica de no ejecutar trabajo que se sabe vacio, pero no portar offsets ni sustituir el draw. v0.10.43-beta.1 añade una salida temprana limitada a `CCSprite::updateTransform`, usando metodos publicos/campos ya enlazados por Geode y solo para hojas limpias batched. El draw nativo se mantiene intacto en las tres plataformas. La opcion sigue desactivada por defecto hasta la prueba A/B.

