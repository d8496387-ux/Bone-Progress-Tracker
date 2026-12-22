## Perfiles Draw Divide de 90/120/240/360/480 — v0.10.44-beta.1

1. Instala el build de esta versión y confirma que Geode/HUD muestra v0.10.44-beta.1.
2. Deja Draw Divide desactivado para comprobar el comportamiento normal y registra FPS/TPS/Hz.
3. Activa Draw Divide y confirma el aviso. Prueba primero Hz nativo y luego un objetivo fijo compatible con tu pantalla.
4. Comprueba que el objetivo efectivo nunca supera el Hz detectado. En una pantalla de 90 Hz, 120/240/360/480 se limitan a 90; por eso no ofrecen una tasa visual adicional.
5. Revisa FPS y TPS por separado: FPS cuenta dibujos completos de escena; TPS cuenta ciclos del scheduler/actualización nativa. Con objetivos más bajos es normal que FPS baje mientras TPS sigue su curso.
6. Verifica respuesta a controles, animaciones, transiciones, pausa, cámara, reinicio y salida del nivel. Desactiva la opción si se percibe cadencia irregular o latencia visual.
7. En tasas que no dividen exactamente la frecuencia de pantalla, revisa posibles repeticiones irregulares. Prefiere tasas alineadas con los Hz disponibles.

No interpretar una reducción de dibujos como FPS ganados. El beneficio esperado es margen de CPU/GPU al evitar reconstrucciones completas de escena; la mejora depende de cuánto costaba ese trabajo en la escena concreta.

## Fast path de sprites hoja limpios — v0.10.43-beta.1

1. Instala solo el paquete generado desde el commit de esta version y confirma v0.10.43-beta.1 en Geode/HUD.
2. En un nivel exigente de PC, deja `Saltar subarboles limpios (experimental)` apagado y recorre el mismo tramo 30 segundos. Anota FPS y frame time.
3. Activa ese ajuste, reinicia el nivel para que Render vuelva a preparar el tracker y repite exactamente el tramo.
4. Comprueba movimiento/rotacion, triggers, alpha/color, cambio de sprite, visibilidad, camara, portales y objetos con hijos. El fast path solo es para hojas limpias.
5. Repite con el ajuste apagado. Si hay cualquier diferencia visual, stutter o regresion repetible, desactivalo.
6. La mejora prevista es CPU de llamadas redundantes, no GPU/fragmentos ni draw calls. No sumar tiempos de lotes como si fueran el frame completo.
7. La opcion sigue OFF por defecto; no declarar ganancia hasta comparar ambas pasadas en la misma PC.

## Optimización CPU: saltar subárboles limpios — v0.10.42-beta.1

1. Instala el build de CI exitoso y confirma que Geode muestra v0.10.42-beta.1.
2. Deja `Saltar subarboles limpios (experimental)` apagado para la primera pasada; juega el mismo tramo 20–30 segundos y guarda FPS/frame time.
3. Activa el ajuste y reinicia el nivel para forzar el priming inicial; repite el mismo tramo con la misma configuración.
4. Comprueba visualmente movimiento/rotación de grupos, triggers, visibilidad, alpha/color, portales, cámara, objetos, partículas y Platformer.
5. Revisa Geode logs: debe aparecer `Render clean-subtree tracker primed`; no debe aparecer un aviso de optimización desactivada por jerarquía desconocida.
6. Compara FPS y frame time con GRAFICA y APA cerradas. Si hay cualquier diferencia visual o empeoramiento repetible, desactiva el ajuste y conserva los logs.
7. La configuración está OFF por defecto; solo reduce recorridos CPU, no draw calls ni trabajo de fragmentos GPU.

## Diagnóstico de culling y captura final — v0.10.35-beta.1

1. Activa Culling de particulas solo para esta prueba; permanece desactivado por defecto.
2. Abre pausa → GRAFICA → INICIAR CAPTURA; cierra el panel, reanuda y juega 20–30 segundos.
3. Pausa y abre GRAFICA. DEBUG muestra el motivo dominante y su cantidad: BATCHED, CAMERA, GRID, 3D-TRANSFORM, BUDGET, VISIBLE-EARLY, VISIBLE-BOUNDS, etc.
4. Comprueba GAME FR para saber cuántos fotogramas de gameplay se capturaron. Al detener la captura, el último intervalo parcial debe quedar guardado.
5. Si aparece NO CULL ATTEMPTS, confirma que la opción estaba activada durante el gameplay y que se ejecutaron draws de sistemas de partículas. No significa automáticamente que el motor carezca de partículas.
6. Repite el mismo segmento con culling apagado y encendido. Compara GPU S, frame time y CPU de culling; no sumes mediciones B/P/SH.
7. Revisa cámara, zoom, portales, gravedad y partículas libres/relativas. Desactiva culling si falta alguna partícula visible.

El early-out termina el análisis cuando los bounds parciales ya intersectan el viewport ampliado. Solo evita seguir inspeccionando partículas; el sistema se dibuja por la ruta nativa. El depurador cuenta un motivo por intento, no representa captura de píxeles ni mide overdraw por sí solo.

## Perfil GPU de los 112 lotes — v0.10.33-beta.1

## Culling experimental de partículas — v0.10.34-beta.1

1. Deja **Culling de particulas fuera de pantalla** desactivado y captura 30–60 segundos en el mismo tramo de un nivel exigente. Guarda GPU S, FPS, frame time y la fila PARTICLE CULL.
2. Activa el ajuste en Geode, reinicia la captura y repite exactamente el mismo tramo, con el mismo refresco y perfil.
3. Comprueba que TEST y SKIP aumenten, que CPU indique el coste del análisis y que BUDGET muestre si se agotó el máximo de sistemas o partículas por fotograma.
4. Compara GPU S y frame time entre ambas pasadas. No sumes los tiempos B/P como si pertenecieran al mismo fotograma.
5. Revisa cámara, zoom, portales, gravedad y partículas libres/relativas. Si una partícula visible desaparece o aparece tarde, desactiva el ajuste y conserva la captura.
6. El culling falla abierto para sistemas batched, cámaras/grid no estándar, jerarquías ajenas a la escena activa, datos inconsistentes o presupuesto agotado. La simulación update(dt) no se omite.



1. Inicia una captura oculta y juega al menos 30 segundos en el mismo nivel exigente.
2. Pausa y abre GRAFICA. La línea GPU muestra HOT y hasta cuatro índices con mayor promedio ponderado en el historial conservado.
3. Cada B# corresponde al índice original de PlayLayer::m_batchNodes, no al orden garantizado de draw calls.
4. El contador /N es el número de consultas válidas acumuladas para ese lote en las muestras retenidas; compara promedios solo cuando tengan suficientes muestras.
5. Se inspeccionan hasta 112 entradas. Si el nivel tiene más, el sufijo +N indica cuántas quedan fuera del límite.
6. No sumes tiempos B ni los compares con GPU S como si pertenecieran al mismo fotograma: se miden en llamadas/fotogramas distintos.

La rotación usa un contador separado de las muestras de escena completa; B0 ya no queda excluido por coincidir con los fotogramas 0, 8, 16, etc. El informe agrega hasta 48 ventanas para evitar que un lote desaparezca por no haber sido consultado en el último intervalo corto.

## Desglose CPU de visibilidad — v0.10.32-beta.1

1. Instala la versión nueva y entra en el mismo nivel exigente que usaste para la captura anterior.
2. Abre pausa → GRAFICA → INICIAR CAPTURA.
3. Cierra GRAFICA, reanuda y juega entre 20 y 30 segundos.
4. Vuelve a pausar y abre GRAFICA. Lee el renglón VIS: PRE, AREA, ENTER, PART y REST.
5. Cada campo muestra promedio en ms por actualización y cantidad de muestras. Un `--` o `0` indica que no hubo muestras válidas de esa fase en el intervalo.
6. REST representa el tiempo que quedó fuera de las cuatro rutinas medidas. No es una función única y no debe interpretarse como un componente independiente del motor.

PRE = preUpdateVisibility; AREA = processAreaEffects; ENTER = updateEnterEffects; PART = updateParticles. Estos cuatro bloques son llamadas internas observadas dentro de PlayLayer::updateVisibility. Se miden sin omitir ni duplicar ninguna llamada original.

## Perfil GPU por lote — v0.10.31-beta.1

1. Inicia una captura oculta y juega al menos 20–30 segundos.
2. Pausa y abre GRAFICA.
3. Lee B0, B1, B2, etc. Cada índice corresponde a la posición original en PlayLayer::m_batchNodes, no al orden de render garantizado.
4. Compara solo valores con muestras (/N). Un valor -- significa que ese lote no produjo una muestra válida en esa ventana.
5. El sondeo rota entre los primeros ocho índices. Si el nivel tiene más de ocho entradas, las restantes no se muestran en este desglose.
6. No sumes B0–B7 ni los compares como si fueran segmentos del mismo fotograma: son mediciones independientes en llamadas/fotogramas distintos.

## Captura oculta y desglose — v0.10.31-beta.1

1. Abre pausa → GRAFICA → INICIAR CAPTURA.
2. Cierra el panel, reanuda el nivel y juega durante 20–30 segundos.
3. Vuelve a pausar → GRAFICA. Deben aparecer las muestras tomadas con el panel oculto.
4. Comprueba GPU S (escena), B (lote), P (partículas), SH (ShaderLayer) y CPU V (promedio/pico/llamadas).
5. Detén la captura desde CAPTURA ACTIVA — DETENER. El informe debe permanecer visible hasta salir del nivel.

S es una muestra de la escena completa cada ocho fotogramas; B/P/SH son muestras representativas de otros fotogramas, no una descomposición aditiva del mismo frame. Una región sin muestras puede indicar que no hubo una llamada elegible durante esa ventana. Para medir overdraw por fragmento se necesita una herramienta externa del driver, como Android GPU Inspector o Snapdragon Profiler.

# Render v0.10.31-beta.1 — instalación y pruebas

> **Antes de instalar:** usa únicamente el archivo `.geode` de la última ejecución Actions completa y exitosa. El manifiesto interno debe indicar ID `damian.render`, versión `v0.10.31-beta.1`, Geode `6.1.0` sin prefijo `v` y Geometry Dash Android `2.2091`.

1. Mantén una sola copia del mod ID `damian.render`.
2. Instala el `.geode` de la última ejecución Actions y reinicia Geometry Dash si Geode lo solicita.
3. Confirma `v0.10.31-beta.1` en la fila **Version** y en el HUD.
4. Abre el perfilador en el mismo nivel de prueba.
5. Comprueba que las métricas estén separadas y abre el botón EXTREMOS. Verifica que MINIMO y MAXIMO muestren FPS, objetos, porcentaje y frame time del mismo punto histórico, y que el encabezado indique SOLO JUEGO.
6. Las filas usan cadenas más breves y escalas preferidas mayores; el autoajuste sigue impidiendo que una etiqueta larga salga del panel.
7. Comprueba que el nivel se ve igual que antes. RenderCore sigue en modo sombra y no emite draws alternativos.
8. Prueba un nivel normal, uno con muchos efectos y uno Platformer; comprueba pausa, checkpoints, completar, salir y volver a entrar.
9. Envía una captura de la gráfica y cualquier mensaje de error de Geode.

## Diagnóstico de tiempo GPU — v0.10.31-beta.1

1. En Android, abre un nivel y la gráfica Render.
2. Comprueba la fila GLES: TQ ON indica que el contexto anuncia la extensión y el controlador expone las funciones necesarias. NO EXT, API NO o BITS 0 indican falta de soporte.
3. Deja la gráfica abierta unos segundos. La fila GPU debe mostrar el promedio y número de consultas completadas; mientras no haya datos válidos debe indicar GPU N/D.
4. Cierra la gráfica y vuelve a abrirla. Las consultas se liberan/reinician en el siguiente ciclo de dibujo y el promedio empieza desde una ventana nueva.
5. Repite tras salir y volver a entrar al nivel. Comprueba que no aparecen errores de GL ni cambios visuales.
6. El tiempo GPU mide los comandos enviados durante la llamada nativa CCDirector::drawScene; no es tiempo CPU ni FPS.
7. En Windows e iOS se espera GPU N/D en esta primera fase. La compilación no sustituye pruebas físicas.

**Límites:** no todos los controladores Android exponen GL_EXT_disjoint_timer_query. Una compilación correcta no confirma que el Xiaomi 11 Lite 5G NE tenga soporte. La consulta recupera resultados sin esperarlos y no llama a glFinish.

## Reducción adaptativa de decoración

1. Entra a un nivel decorado normal y comprueba que Render oculta solo los brillos grandes seleccionados; los objetos principales y sus colisiones deben seguir activos.
2. En niveles con 50.000 objetos o más, el presupuesto adaptativo debe duplicar el límite configurado hasta 64.
3. Durante una caída real de FPS, si el alivio automático y la optimización de brillos están activos, se amplía temporalmente la reducción hasta 64 brillos.
4. Después de 4 segundos de FPS estables, se recupera el presupuesto normal; salir del nivel también restaura la visibilidad original.
5. Comprueba por separado un nivel con LDM nativo, un nivel normal y un nivel Platformer. No declares la prueba aprobada sin comprobarlo en el dispositivo.

**Límites:** esta optimización solo oculta capas de brillo. No elimina GameObjects ni cambia hitboxes, triggers, colisiones, velocidad o físicas; CI no sustituye la prueba real.


10. Revisa que el porcentaje de nivel corresponda al momento muestreado, tanto en niveles normales como Platformer. Si no existe una muestra válida, debe aparecer N/D en vez de un valor inventado.
11. Activa Draw Divide en Ajustes de Render y coloca el FPS bypass por encima de los Hz de la pantalla. Durante gameplay, compara FPS visuales con TPS; los FPS deben aproximarse al refresco detectado mientras TPS conserva el ritmo del bucle. Desactiva la opción y confirma que el dibujo vuelva a cada ciclo.
12. Entra a un nivel con más de 20 objetos con glow. Confirma en el log que se desactivan como máximo 20 brillos grandes visibles; sprites principales, objetos, colisiones, físicas y objetos restantes deben permanecer intactos.
13. Abre pausa, editor y menús: Draw Divide debe dejar de omitir dibujos completos. Con frecuencia Android no válida debe fallar de forma segura al render normal. No marcar prueba física como aprobada sin comprobarlo en el Xiaomi.


11. Deja el perfilador abierto durante gameplay, entra en pausa durante más de 0.5 s y vuelve a abrir EXTREMOS. Comprueba que la muestra de pausa no se convierta en FPS máximo; verifica que el encabezado muestre cuántas muestras de gameplay válidas se usaron. La curva de FPS del historial puede seguir reflejando el menú de pausa.


## Regresión visual de Draw Divide — v0.10.27-beta.1

1. Activa Draw Divide y entra a un nivel. Pulsa y suelta los botones de gameplay repetidamente; no debe aparecer estática al hacer press/release.
2. Abre pausa; comprueba que se muestra un dibujo completo mientras aparece el menú. Selecciona, deselecciona y activa botones (reanudar, reiniciar, salir); la interfaz no debe parpadear ni dejar buffers antiguos.
3. Reanuda, reinicia y sal del nivel varias veces. Las transiciones deben mostrarse completas; comprueba que los controles y físicas sigan igual que con Draw Divide apagado.
4. Repite con Draw Divide desactivado como baseline. No declarar la estática resuelta hasta tener confirmación física en el Xiaomi.


## Matriz de compilación iOS — v0.10.27-beta.1

1. Verifica que Actions compile el target oficial iOS en un runner macos-latest.
2. Comprueba la presencia de damian.render.ios.dylib en el paquete final y que el manifiesto incluya gd.ios: 2.2091.
3. La compilación correcta no equivale a prueba real: falta instalación y carga de Geode en iPhone/iPad y comprobar HUD, menú, rendimiento y estabilidad.
4. Confirma que el ajuste Draw Divide se mantenga desactivado en iOS y que un intento de activarlo se rechace con el aviso correspondiente. No declarar replay visual en iOS hasta portar EAGL.
5. Mantén las pruebas físicas de Android y Windows separadas; los resultados de una plataforma no validan las otras.

## Draw Divide — invalidación de geometría de captura (v0.10.26-beta.1)

1. Con Draw Divide confirmado manualmente, inicia un nivel y verifica que los ciclos completos siguen actualizando la captura.
2. Cambia la orientación de pantalla o el modo/tamaño de ventana mientras el juego está en ejecución; Render debe abandonar el replay, mostrar una escena nativa completa y crear una captura nueva.
3. Cambia el origen X/Y del viewport manteniendo ancho y alto; la captura anterior no debe continuar reproduciéndose.
4. Cambia el tamaño lógico de la ventana sin cambiar las dimensiones físicas y comprueba que también invalide la caché.
5. Repite pausa, entrada táctil, reanudar y transición. No marques la prueba como aprobada sin comprobación visual en Android y Windows.
## Rendimiento del perfilador y selector de brillos — v0.10.31-beta.1

1. Abre un nivel con la gráfica Render cerrada. Comprueba que el juego conserva el mismo comportamiento y que el HUD FPS/TPS continúa activo.
2. Abre la gráfica. Comprueba que aparecen las métricas de visibilidad, acciones y análisis de lotes; activa/desactiva `renderer-shadow-analysis` para comparar el panel.
3. Cierra la gráfica. El análisis de `m_batchNodes`, el historial del perfilador y los cronómetros de esas tres rutinas deben detener su recopilación; las rutinas originales del juego siguen ejecutándose. Vuelve a abrirla: debe mostrar una ventana de medición nueva, no puntos antiguos.
4. Comprueba niveles con pocos y muchos objetos. La selección debe conservar los brillos de mayor área, limitarse al presupuesto configurado y mantener el orden de empates.
5. Compara FPS/frame time con la gráfica cerrada y abierta usando el mismo nivel, dispositivo, frecuencia y ajustes. Registra también la carga del perfilador; no atribuyas diferencias de una sola pasada a Render.

**Límites:** los 43 tests host validan lógica y orden de selección, no FPS en el juego. La medición A/B física en Android, Windows e iOS sigue siendo necesaria.


## Perfilado de movimiento y rotacion — v0.10.45-beta.1

1. Entra a un nivel con muchos Move/Rotate triggers y abre GRAFICA.
2. Inicia CAPTURA, cierra el panel y juega el mismo tramo durante 30–60 segundos.
3. Pausa y revisa CPU: M:promedio/pico x llamadas corresponde a processMoveActions; R:promedio/pico x llamadas corresponde a processRotationActions.
4. Repite el mismo tramo con idénticas opciones. Compara llamadas, promedio y pico.
5. Esta medicion no cambia ni acelera los triggers por si misma. Cualquier cambio posterior requiere captura reproducible y verificar movimiento, rotacion, grupos, checkpoints y camara.
