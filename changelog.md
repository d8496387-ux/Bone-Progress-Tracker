# Changelog

## v0.7.2-test.1 — TESTER: retirada del culling costoso y paquete canónico
- Retira el hook global de `GameObject::visit()` y el cálculo de límites de cámara de la prueba 0.7.0.
- La retirada responde al reporte de 1 FPS en Peaceful; se prioriza recuperar la ruta de dibujo normal mientras se diseña una alternativa con mediciones.
- Conserva las funciones base de 0.6.0: HUD, detección/perfiles de Android, partículas y render interno con fail-safe.
- Corrige el HUD para mostrar TESTER 0.7.2.
- El paquete entregado se llama exactamente `damian.render.geode`, igual que el ID del mod.
- El workflow valida el manifiesto en la raíz y la arquitectura Android64 antes de subir el artefacto.

## v0.7.1-test.2 — TESTER: corrección de manifiesto y validación Android64
- Normaliza los metadatos de Geode y verifica la biblioteca Android64.
- La prueba de culling se mantenía apagada por defecto.

## 0.7.0-test.1 — TESTER: primera prueba de culling trasero 2.2
- Añadió culling de dibujo para decoración primaria detrás de cámara.
- La prueba se retira en 0.7.2-test.1 tras un reporte de regresión de rendimiento.

## 0.6.0 — identificación y perfiles automáticos
- Lee marca, modelo, marca comercial e identificador de hardware expuestos por Android.
- Estima la gama usando RAM física y núcleos disponibles.
- Añade perfiles Automático, Gama baja, Gama media, Gama alta y Manual.
- Añade prioridades Estabilidad sin caídas y Máxima potencia.
- Muestra el modelo y perfil en el HUD.

## 0.5.0 — Display refresh detection and adaptive particle governor
- Detecta la frecuencia de refresco del display Android y la muestra en el HUD.
- Añade un gobernador adaptativo opcional para partículas.

## 0.4.0 — Android shader render-target downscaling
- Añade render interno reducido de ShaderLayer con validación, respaldo y fail-safe.

## 0.3.0 — Particle performance controls
- Añade límite configurable de partículas, intervalo de actualización y modo opcional de desactivación.

## 0.2.0 — Particle fast paths and HUD fix
- Corrige el HUD y añade un salto seguro de dibujo para sistemas de partículas sin partículas activas.

## 0.1.0 — Initial Render prototype
- Añade HUD aproximado de FPS.
