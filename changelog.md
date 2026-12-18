# Changelog

## v0.10.1-beta.3 — correcciones de manifiesto y recursos
- Sustituye la etiqueta inválida `-test.3` por `-beta.3`, aceptada por Geode.
- Reexporta el logo original con paleta optimizada de 32 colores (128×128); CRC y descompresión validados. CI comprueba CRC, descompresión y coincidencia del logo dentro del paquete. El artefacto anterior `50218606732` fue rechazado tras detectar corrupción de CRC.
- Normaliza a ASCII los 14 nombres de ajustes que contenían tildes o guiones largos.
- Mantiene las 20 claves de ajustes sincronizadas con el código; valores predeterminados, rangos y listas comprobados.
- Mantiene `mod.json.geode` como `6.1.0` sin `v`, necesario para la comparación CMake del SDK fijado.
- Añade validación estricta de etiquetas al workflow para que un `-test` no alcance la compilación.
- Compilación y prueba en dispositivo de esta revisión pendientes hasta completar Actions y confirmación física.

## v0.10.1-test.3 — intento anterior, etiqueta no válida para el loader
- Se conserva en el historial, pero la auditoría posterior detectó que `-test` no es un `VersionTag` aceptado por Geode. No reutilizar ni distribuir esa versión.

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
- Añade el primer módulo propio `src/renderer/RenderCore.*`.
- Agrupa lotes nativos adyacentes solo si coinciden la Z y el estado de mezcla.
- Mantiene el orden de llegada; no sustituye todavía el dibujo nativo.

## v0.9.1-test.1 — botón de gráfica en pausa y optimización individual
- Añade botón GRAFICA DE RENDIMIENTO y cierre del panel.
- Oculta solo el sprite de glow individual, restaurando su visibilidad al salir del nivel.

## v0.9.0-test.1 — TESTER: gráfica y gobernador adaptativo
- Añade gráficas de FPS/frame-time, objetos cargados y actividad de partículas.

## v0.8.1-test.1 — corrección del watchdog y diagnóstico
## v0.8.0-test.1 — ULDM nativo y diagnóstico
## v0.7.2-test.1 — retirada del culling costoso
## v0.7.1-test.2 — corrección de manifiesto y validación Android64
