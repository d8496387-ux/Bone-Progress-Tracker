## Medicion de triggers M/R — v0.10.45-beta.1

La captura agrega todas las llamadas a processMoveActions() y processRotationActions() en cada ventana, con promedio, pico y cantidad de llamadas. Antes solo se guardaba el ultimo tiempo y podian perderse picos entre muestras. Las funciones nativas siguen ejecutandose una sola vez y sin modificar calculos. Es una mejora de diagnostico, no una optimizacion directa de FPS.

## Draw Divide — perfiles de 90 a 480 FPS — v0.10.44-beta.1

Se agregan objetivos fijos de 90, 120, 240, 360 y 480 FPS a los perfiles
de Draw Divide. El objetivo siempre queda limitado a la frecuencia real de la
pantalla; un monitor de 144 Hz, por ejemplo, no puede presentar una escena a
240 FPS. Los ciclos omitidos reutilizan la captura, pero el Director y scheduler
nativos siguen ejecutándose. El contador FPS de Render cuenta dibujos completos
de escena; TPS cuenta ciclos de actualización. Draw Divide reduce trabajo de
dibujo: no promete aumentar el FPS del contador ni está disponible en iOS.

## Optimizacion CPU adicional — v0.10.43-beta.1

Amplia el ajuste experimental de subarboles limpios con una salida temprana en
`CCSprite::updateTransform()`: solo omite la llamada para sprites batched cuyo
tracker confirma que siguen limpios, sin hijos, sin dirty propio/recursivo y fuera
de cualquier recorrido forzado. La ruta nativa `CCSpriteBatchNode::draw()` sigue
ejecutandose exactamente una vez; no se sustituye shader setup, blending ni
`drawQuads()`. El ajuste sigue OFF por defecto y necesita A/B visual y CPU.

## Optimización CPU experimental — v0.10.42-beta.1

Render puede omitir únicamente la recursión base `CCNode::updateTransform()` en subárboles de sprites batched verificados como limpios; `CCSprite::updateTransform()` continúa ejecutándose. Los setters virtuales exportados, `setDirtyRecursively` y los cambios de jerarquía marcan los ancestros; los sprites cambiados continúan en la ruta nativa. El ajuste está OFF por defecto y falla abierto ante una jerarquía no reconocida. No cambia el draw nativo ni el orden Z.

## Diagnóstico de culling y captura final — v0.10.35-beta.1

El culling deja de escanear un sistema cuando el AABB conservador de las partículas ya inspeccionadas toca el viewport ampliado. Esa salida temprana solo evita análisis adicional: conserva el dibujo normal y no puede descartar un sistema visible. Los presupuestos por frame siguen limitando el peor caso.

GRAFICA incorpora un depurador que muestra el motivo dominante por el que cada sistema no se descarta (BATCHED, CAMERA, GRID, BUDGET, VISIBLE-EARLY, BOUNDS, etc.), el total de resultados, los fotogramas capturados y el estado de las consultas GPU. Al detener una captura, Render guarda el último intervalo parcial antes de cerrar la sesión.

El culling sigue desactivado por defecto. El ahorro CPU por la salida temprana y el beneficio neto de GPU todavía requieren comparación A/B en el mismo dispositivo y tramo.

## Desglose CPU de visibilidad — v0.10.32-beta.1

## Culling experimental de partículas — v0.10.35-beta.1

El ajuste opt-in, desactivado por defecto, omite únicamente el draw de sistemas individuales que estén completamente fuera del viewport ampliado. La actualización nativa y el dt original se mantienen. Los sistemas batched, cámaras o grids no estándar, jerarquías fuera de la escena activa y datos no verificables pasan por el dibujo original.

La captura muestra sistemas examinados/omitidos, partículas inspeccionadas, presupuesto agotado y coste CPU medio/pico. No se afirma una mejora automática: debe compararse GPU S con el ajuste apagado y encendido en el mismo nivel y dispositivo.



El renglón `VIS` separa el tiempo de `PlayLayer::updateVisibility` en `PRE` (preUpdateVisibility/cálculo de cámara y objetos visibles), `AREA` (processAreaEffects), `ENTER` (updateEnterEffects), `PART` (updateParticles) y `REST` (tiempo restante de la actualización). Cada valor se muestra como promedio en ms por actualización y número de muestras. `REST` es el residual después de restar las fases instrumentadas; no identifica por sí solo una función concreta.

El desglose solo se mide durante una captura activa y mientras GRAFICA está oculta. No cambia la lista de objetos visibles, su activación, cámara, orden Z, shaders, partículas, colisiones ni la simulación.

## GPU por lote individual — v0.10.33-beta.1

El campo GPU ahora muestra B0, B1, etc., cada uno asociado al índice original de PlayLayer::m_batchNodes. Así se puede comparar qué lote cuesta más sin mezclar sus tiempos. Render rota una muestra por fotograma elegible entre los primeros 112 índices originales. La rotación es independiente de los fotogramas reservados para medir la escena completa, por lo que B0 ya no queda excluido. La fila HOT muestra los cuatro lotes con mayor promedio ponderado entre las últimas 48 muestras. Los tiempos siguen siendo consultas asíncronas por llamada, no sumas de un mismo fotograma.

## Captura oculta — v0.10.33-beta.1

1. Abre GRAFICA desde la pausa.
2. Pulsa INICIAR CAPTURA.
3. Cierra el panel y reanuda el nivel. Render sigue recopilando datos mientras el panel está oculto.
4. Pausa de nuevo y abre GRAFICA para revisar las muestras guardadas.
5. Pulsa CAPTURA ACTIVA — DETENER para terminar; cerrar el panel no detiene la captura.

GPU S mide la escena completa, B mide una llamada representativa de un lote de sprites, P una llamada de partículas y SH una visita de ShaderLayer. Las muestras de subregión son asíncronas y se toman en fotogramas distintos; no se suman entre sí. CPU V muestra promedio/pico/número de llamadas de updateVisibility. El análisis sombra de lotes no demuestra el orden real de visita ni mide el overdraw por píxel.

# Render — Geometry Dash (Android + Windows + iOS)

**Versión candidata: `v0.10.35-beta.1`**

**Compatibilidad objetivo:** Geode 6.1.0 · Geometry Dash 2.2091 · Android ARM64 (`arm64-v8a`), Windows x64 (`Win64`) e iOS ARM64.

## Paquete

El flujo de GitHub Actions compila Android ARM64, Windows x64 e iOS ARM64 en runners compatibles y combina las tres bibliotecas en un único `damian.render.geode`. Usa el mismo paquete en cualquiera de las tres plataformas; Geode selecciona la biblioteca correspondiente.

## Actualización

- Mantén el ID `damian.render`; cambiarlo crearía otra instalación y otra configuración.
- Comprueba la fila **Versión** de Geode después de instalar. Debe mostrar `v0.10.35-beta.1`.
- Si Geode conserva una copia antigua, reinstala el paquete combinado del mismo ID. No instales paquetes separados por plataforma con el mismo ID uno encima del otro.
- Los ajustes ya guardados pueden conservar valores anteriores: revisa Draw Divide y el perfil seleccionado después de actualizar. Si Draw Divide estaba activado en una versión anterior, se restablece y requiere confirmación para esta versión.


## Compatibilidad iOS

El paquete incluye damian.render.ios.dylib para Geometry Dash iOS 2.2091, compilado como ARM64 con el target oficial iOS del SDK Geode. La compatibilidad de compilación no equivale a una prueba física en iPhone/iPad.

Draw Divide no está disponible en la compilación iOS de esta versión: su ruta de captura actual solo implementa los identificadores de contexto EGL (Android) y WGL (Windows). En iOS el interruptor se restaura a desactivado y un intento de activarlo informa que todavía no existe una ruta EAGL segura. El resto del código de Render también se compila para iOS, pero su instalación y funcionamiento aún necesitan pruebas en un dispositivo real.

## Draw Divide y optimización

Draw Divide usa una captura RGBA de la última escena completa para los ciclos visuales intermedios. La escena no se reconstruye en esos ciclos, pero CCDirector::drawScene() sigue ejecutándose: Geometry Dash calcula el delta real, actualiza el CCScheduler, procesa las actualizaciones de gameplay y realiza la presentación nativa. Render no llama al scheduler ni al reloj manualmente.

La captura se renueva tras cada visita completa del nodo raíz y se presenta como un sprite de pantalla completa. La caché se invalida cuando cambia el origen X/Y o el tamaño del viewport físico, o cuando cambia el tamaño lógico de la ventana; así no se reutiliza una imagen con escala o encuadre antiguos tras una rotación o cambio de resolución. Pausa, entrada, transiciones, grid, framebuffer no predeterminado o textura inválida fuerzan el dibujo nativo. Auto usa divisores enteros de la frecuencia detectada. El ajuste permanece apagado por defecto y requiere confirmación explícita para esta versión; una frecuencia de dibujo menor reduce la fluidez de las animaciones sin saltarse la simulación del juego.

## Reducción de decoración y efectos

- El LDM nativo de Geometry Dash filtra los objetos marcados como High Detail por el creador; Extra LDM y el límite de partículas reducen más efectos visuales.
- La optimización de brillos oculta únicamente sprites de resplandor grandes. En niveles de 50.000 objetos o más, el presupuesto adaptativo se duplica hasta 64.
- Si el gobernador detecta lag crítico y el alivio automático está activo, Render puede ampliar temporalmente la reducción hasta 64 brillos; después de 4 segundos de FPS estables restaura el presupuesto normal.
- Render no elimina GameObjects, cubos, obstáculos, triggers ni colisiones. No se promete una subida fija de FPS; el resultado depende del nivel y del dispositivo.

## Investigación y cambios de rendimiento — v0.10.28

- Cuando la gráfica está cerrada, Render ya no recorre `m_batchNodes`, no recopila muestras históricas del perfilador y evita lecturas del reloj en los medidores de visibilidad y acciones.
- Al abrir la gráfica, esas métricas se reactivan; el juego continúa llamando a las rutinas originales de Geometry Dash.
- La selección de brillos cambia a un min-heap de capacidad fija: O(N log K) para conservar los K brillos principales, en lugar de inserciones ordenadas O(N·K).
- Se añade una prueba determinista de 5.000 candidatos que compara la selección con una referencia estable.

## Diagnóstico de tiempo GPU — v0.10.30

- El perfilador mide el tiempo GPU de la llamada nativa de dibujo mediante GL_EXT_disjoint_timer_query cuando Android anuncia la extensión y proporciona todas las funciones necesarias.
- Cuatro consultas fijas se reutilizan en rotación; Render lee los resultados de forma asíncrona después de comprobar su disponibilidad.
- Si el reloj GPU declara una discontinuidad, cambia el contexto EGL o no existe soporte, las muestras afectadas se descartan y la gráfica muestra N/D.
- Windows e iOS quedan como N/D en esta primera fase; Render no deduce tiempo GPU a partir del tiempo CPU.
- No sustituye llamadas de dibujo, no cambia estados GL y no llama a glFinish.

## Perfilador optimizado

El análisis de lotes y los cronómetros detallados se activan solo al abrir la gráfica. Al cerrarla, Render no recorre `m_batchNodes`, no guarda muestras históricas ni consulta el reloj para esos cronómetros; las rutinas originales, FPS/TPS y el gobernador siguen activos. Al reabrirla, empieza un historial limpio. La selección de brillos usa un min-heap fijo O(N log K) y conserva los mismos candidatos top-K con empates estables.

RenderCore sigue siendo un analizador en sombra: sus candidatos y ahorros teóricos no se presentan como fusiones reales de draw calls.

## Compatibilidad de plataforma

- Android conserva la lectura JNI del dispositivo y los Hz de pantalla.
- Windows x64 usa las APIs Win32 para consultar CPU, RAM y la frecuencia del monitor donde está el juego; el código de Android no se compila en Windows.
- La versión de escritorio no es un port de Android recompilado sin cambios: el acceso a las funciones específicas del sistema se separó por plataforma.

## Mantenimiento

- La versión del HUD se obtiene de los metadatos del mod cargado por Geode.
- Mantén sincronizados `mod.json`, `CMakeLists.txt`, `about.md` y `changelog.md`.
- CI comprueba el manifiesto, las claves de ajustes, la imagen PNG, las pruebas host y los builds Android64/Win64.
- Un build correcto no sustituye las pruebas en dispositivos y equipos reales.

Consulta [RENDER_CONTINUITY.md](RENDER_CONTINUITY.md) para el historial técnico.

## Diferencias de diagnóstico por plataforma

- Android mantiene el inventario del contexto GLES2 (GPU, límites y extensiones).
- Windows x64 compila el mismo RenderCore y las métricas del mod, pero no invoca el sondeo GLES2; el panel indica que ese diagnóstico es exclusivo de Android.
- Esto no sustituye el renderer nativo ni afirma fusiones reales de draw calls. El planner continúa siendo diagnóstico sombra.
