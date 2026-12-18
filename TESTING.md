# Render v0.10.9-beta.1 — instalación y pruebas

> **Antes de instalar:** usa únicamente el archivo `.geode` de la última ejecución Actions completa y exitosa. El manifiesto interno debe indicar ID `damian.render`, versión `v0.10.9-beta.1`, Geode `6.1.0` sin prefijo `v` y Geometry Dash Android `2.2091`.

1. Mantén una sola copia del mod ID `damian.render`.
2. Instala el `.geode` de la última ejecución Actions y reinicia Geometry Dash si Geode lo solicita.
3. Confirma `v0.10.9-beta.1` en la fila **Version** y en el HUD.
4. Abre el perfilador en el mismo nivel de prueba.
5. Comprueba que FPS/frame/objetos/pico, B/CORE/SAVE/Q/TEX/GLOW y COST V/M/R estén en filas distintas; revisa BLOQ, resumen Z, secuencia A/B y GLES sin que las gráficas se crucen con el texto.
6. Las filas usan cadenas más breves y escalas preferidas mayores; el autoajuste sigue impidiendo que una etiqueta larga salga del panel.
7. Comprueba que el nivel se ve igual que antes. RenderCore sigue en modo sombra y no emite draws alternativos.
8. Prueba un nivel normal, uno con muchos efectos y uno Platformer; comprueba pausa, checkpoints, completar, salir y volver a entrar.
9. Envía una captura de la gráfica y cualquier mensaje de error de Geode.

**Límites:** esta revisión reorganiza la presentación del perfilador. No modifica planificación, barrera Z ni renderer, y no promete aumentos de FPS.
