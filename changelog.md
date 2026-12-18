# Changelog

## v0.10.1-test.3 — versión sincronizada y HUD dinámico
- Actualiza el manifiesto para que Geode identifique esta entrega como una versión nueva.
- El HUD lee `Mod::get()->getVersion().toVString()`; deja de depender de una versión escrita manualmente.
- Sincroniza README, about, instrucciones de prueba y requisitos de compilación con Geode 6.1.0.
- La validación de GitHub Actions comprueba que la versión base de `mod.json` coincida con `CMakeLists.txt`.
- El workflow de Render se ejecuta únicamente en la rama `render`.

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
- Añade el primer módulo propio `src/renderer/RenderCore.*`, independiente del código de Bismuth.
- Agrupa lotes nativos adyacentes solo si coinciden la Z y el estado de mezcla.
- Mantiene el orden de llegada y admite hasta seis atlas de textura por rango candidato.
- Mide lotes, quads, texturas y llamadas de dibujo candidatas cada medio segundo.
- No sustituye aún el dibujo nativo: el backend sigue en modo sombra para validar el orden antes de activar un reemplazo.
- El botón GRAFICA DE RENDIMIENTO aparece siempre en el menú de pausa.

## v0.9.1-test.1 — botón de gráfica en pausa y optimización individual
- Añade el botón GRAFICA DE RENDIMIENTO al menú de pausa, además del acceso durante gameplay.
- Añade botón CERRAR X al panel para que siempre se pueda ocultar.
- El panel muestra cuántos objetos tienen su glow desactivado.
- Optimización reversible por objeto: oculta solo m_glowSprite de cada GameObject cargado y restaura el estado al salir del nivel.
- No modifica sprites principales, física, colisiones ni triggers.
- Identifica la versión en el HUD como TESTER 0.9.1.

## v0.9.0-test.1 — TESTER: gráfica de rendimiento y gobernador adaptativo
- Añade botón GRAFICA dentro del nivel.
- Muestra 24 segundos de FPS y frame-time en dos gráficas.
- Registra cantidad total de objetos cargados, actividad de partículas y tiempo de las rutinas de visibilidad/movimiento/rotación.
- Mejora el gobernador de estabilidad: responde a frames de 250 ms o más con alivio visual inmediato.
- Recupera partículas de forma gradual tras cuatro segundos estables.
- No instala un renderer alternativo ni cambia físicas, colisiones o entrada.

## v0.8.1-test.1 — TESTER: corrección del watchdog y diagnóstico
- Mueve la detección de lag crítico a intervalos entre `PlayLayer::postUpdate`.
- Solicita la pausa al final del ciclo de actualización, no desde `CCDirector::drawScene`.
- Rearma el watchdog al terminar la transición del nivel.
- Mueve el panel de diagnóstico a `PauseLayer::onEnter` y lo coloca directamente sobre el menú.
- El panel muestra el intervalo detectado y el umbral configurado.

## v0.8.0-test.1 — TESTER: ULDM nativo y diagnóstico
- Añade ULDM basado en el LDM nativo de Geometry Dash.
- Activa Extra LDM y omite partículas mientras ULDM está activo.
- Desactiva el render interno experimental de ShaderLayer durante ULDM.
- Restaura el indicador LDM original al salir; omite Platformer para proteger checkpoints.
- No usa hook global de `GameObject::visit()`.
- Añade HUD de FPS, Hz y frame-time, pausa automática y panel de diagnóstico.

## v0.7.2-test.1 — TESTER: retirada del culling costoso
- Retira el hook global de `GameObject::visit()` y vuelve a la ruta nativa de dibujo.

## v0.7.1-test.2 — TESTER: corrección de manifiesto y validación Android64
- Normaliza metadatos de Geode y verifica la biblioteca Android64.

## 0.7.0-test.1 — TESTER: culling trasero 2.2
- Primera prueba de culling de decoración primaria; se retiró tras regresiones de rendimiento.

## 0.6.0 — identificación y perfiles automáticos
- Añade detección del dispositivo, perfiles de rendimiento y HUD.

## 0.5.0 — detección de Hz y gobernador de partículas
- Detecta frecuencia de pantalla y añade adaptación opcional de partículas.

## 0.4.0 — reducción de ShaderLayer
- Añade render interno reducido con validación, respaldo y fail-safe.

## 0.3.0 — controles de partículas
- Añade límite, intervalo y desactivación opcional de partículas.

