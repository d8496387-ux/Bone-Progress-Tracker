# Render TESTER — Geometry Dash Android

**Versión de prueba: v0.7.2-test.1**

Mod experimental para Geometry Dash Android 2.2.1 (2.2091), Geode 6.0.0 y Android64/ARM64.

## Corrección de rendimiento

La prueba de culling de GameObject introducida en 0.7.0 se retiró en esta compilación después de un reporte de rendimiento de 1 FPS en Peaceful. El hook de dibujo personalizado afectaba a la ruta de visita de todos los GameObjects y se considera demasiado costoso hasta contar con un diseño medido y más selectivo.

Esta versión conserva las funciones existentes de 0.6.0: HUD, detección de dispositivo, perfiles, controles de partículas y render interno reducido con fail-safe. No modifica física, colisiones, hitboxes, controles ni progreso.

## Paquete e instalación

El artefacto de GitHub Actions es un ZIP contenedor. Dentro contiene **damian.render.geode**, que es el archivo que se debe instalar. El archivo interno mantiene ese nombre canónico; no se instala el ZIP exterior. El workflow valida que el nombre del paquete sea exactamente igual al ID del mod, que `mod.json` esté en la raíz y que la biblioteca sea ELF AArch64.

## Compatibilidad

- Geometry Dash Android 2.2091
- Geode 6.0.0
- Android64 / ARM64

No se garantiza una cifra fija de FPS. Hay que comparar en el mismo dispositivo y sección, con ajustes equivalentes.
