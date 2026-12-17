# Changelog

## v0.7.1-test.2 — TESTER: corrección de identificación e instalación
- Corrige el campo de versión objetivo de Geode al valor exacto requerido por el SDK 6.0.0: 6.0.0.
- Normaliza la versión del mod al formato Geode con prefijo v.
- Refuerza el flujo Android64: toma el paquete del directorio de salida oficial, valida el ZIP interno, comprueba el manifiesto y verifica que la biblioteca sea ELF AArch64.
- El paquete de tester mantiene el culling trasero apagado por defecto; no amplía el alcance de objetos.

## 0.7.0-test.1 — TESTER: primera prueba de culling trasero 2.2
- Añadido un interruptor opcional, apagado por defecto, para probar el descarte del dibujo de decoración primaria completamente fuera de cámara por la izquierda.
- Se conserva primero la actualización nativa de visibilidad de Geometry Dash.
- Se excluyen triggers, objetos de gameplay, UI, decoración secundaria, objetos con partículas e hijos animados.
- No se cambian visible, scheduling, actualizaciones ni estado de gameplay.
- Se etiqueta la compilación como TESTER y se añade una guía de pruebas.
- Culling de partículas y otros objetos quedan fuera de esta versión.

## 0.6.0 — identificación y perfiles automáticos
- Lee localmente la marca, el modelo, la marca comercial y el identificador de hardware expuestos por Android.
- Estima la gama del dispositivo usando RAM física y cantidad de núcleos disponibles.
- Añade perfiles Automático, Gama baja, Gama media, Gama alta y Manual.
- Añade prioridades Estabilidad sin caídas y Máxima potencia.
- Muestra el modelo y el perfil activo en el HUD.
- Mantiene el render interno reducido con su fail-safe y los controles manuales.

## 0.5.0 — Display refresh detection and adaptive particle governor
- Added Android display refresh-rate detection through the Geode launcher Cocos surface.
- Extended the HUD to show measured FPS and detected display Hz.
- Added an opt-in adaptive particle governor with hysteresis.
- Kept the adaptive feature disabled by default.

## 0.4.0 — Android shader render-target downscaling
- Added reduced internal ShaderLayer render target for Android64.
- Added render-target validation, temporary backup and fail-safe disable.

## 0.3.0 — Particle performance controls
- Added configurable particle pool cap and update interval.
- Added optional particle-disable mode.

## 0.2.0 — Particle fast paths and HUD fix
- Fixed the HUD so it starts with a numeric FPS value and refreshes twice per second.
- Added a safe draw skip for particle systems with zero live particles.
- Added a configurable per-system particle pool cap.

## 0.1.0 — Initial Render prototype
- Added an approximate in-level update-rate HUD.
- Kept gameplay and save data untouched.
