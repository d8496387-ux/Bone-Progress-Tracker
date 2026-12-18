# Changelog

## v0.8.0-test.1 — TESTER: ULDM nativo y diagnóstico de lag
- Añade ULDM usando el indicador LDM nativo de Geometry Dash.
- Activa Extra LDM y omite la simulación/dibujo de partículas mientras ULDM está activo.
- Desactiva el render interno experimental de ShaderLayer durante ULDM.
- Restaura el indicador LDM original al salir; omite Platformer para proteger checkpoints.
- No usa hook global de `GameObject::visit()` ni recorre objetos cada fotograma.
- Mejora el HUD: FPS decimal, Hz nominales del Display Android y tiempo de fotograma.
- Añade pausa automática por intervalo crítico configurable y margen de inicio.
- Añade diagnóstico en el menú de pausa con FPS, Hz, frame-time, pico, partículas y estado de optimizaciones.
- Cachea configuración de partículas y mantiene el nombre del paquete como `damian.render.geode`.

## v0.7.2-test.1 — TESTER: retirada del culling costoso
- Retira el hook global de `GameObject::visit()` y vuelve a la ruta nativa de dibujo.
- Conserva el nombre interno `damian.render.geode`.

## v0.7.1-test.2 — TESTER: corrección del manifiesto y validación Android64
- Normaliza metadatos de Geode y verifica la biblioteca Android64.

## 0.7.0-test.1 — TESTER: culling trasero 2.2
- Primera prueba de culling de decoración primaria; se retiró en 0.7.2 tras regresiones de rendimiento.

## 0.6.0 — identificación y perfiles automáticos
- Añade detección del dispositivo, perfiles de rendimiento y HUD.

## 0.5.0 — detección de Hz y gobernador de partículas
- Detecta la frecuencia de refresco del Display Android y añade adaptación opcional de partículas.

## 0.4.0 — reducción de ShaderLayer
- Añade render interno reducido con validación, respaldo y fail-safe.

## 0.3.0 — controles de partículas
- Añade límite de partículas, intervalo de actualización y desactivación opcional.

## 0.2.0 — HUD y partículas
- Corrige el HUD y añade controles iniciales de partículas.

## 0.1.0 — prototipo
- Añade HUD aproximado de FPS.
