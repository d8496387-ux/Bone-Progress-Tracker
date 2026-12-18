# Render v0.8.0-test.1 — Tester checklist

**Objetivo:** Geometry Dash Android 2.2.1 (2.2091), Geode 6.0.0, ARM64.

## Línea base
- Instala el archivo interno `damian.render.geode`.
- Deja ULDM apagado.
- Compara Peaceful en el mismo tramo y con la misma frecuencia de pantalla.
- Anota FPS, DISPLAY Hz, tiempo de fotograma y cualquier pausa automática.

## ULDM
- Activa **ULDM — sacrificar efectos por FPS** y entra de nuevo al nivel.
- Deben omitirse objetos marcados High Detail y los efectos Extra LDM.
- Las partículas quedan desactivadas.
- Comprueba que el cubo, los objetos normales y los elementos necesarios sigan visibles.
- ULDM no se aplica a Platformer y la casilla LDM original se restaura al salir.

## Pausa automática
- Por defecto se activa ante un intervalo entre fotogramas mayor de 750 ms, después de 3 segundos de margen.
- El umbral se puede ajustar entre 400 y 1500 ms o desactivar.
- Revisa el panel Render Debug al abrirse la pausa.
- La pausa se ejecuta cuando el hilo del juego recupera el control; no interrumpe una llamada bloqueada.

## Reporte
Incluye teléfono, versión de Android, versiones GD/Geode, nivel y tramo, FPS/Hz/frame-time con ULDM apagado y encendido, objetos que hayan desaparecido y el texto del panel de pausa.
