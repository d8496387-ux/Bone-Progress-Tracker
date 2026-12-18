# Changelog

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
