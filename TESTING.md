# Render v0.9.1-test.1 — Prueba Android 64

1. Instala el archivo interno `damian.render.geode` y reinicia Geometry Dash.
2. Entra a un nivel: el HUD debe decir `TESTER 0.9.1`.
3. Abre el menú de pausa: debe aparecer `GRAFICA DE RENDIMIENTO` en la parte inferior.
4. Pulsa el botón. El panel debe mostrar FPS, frame-time, objetos cargados, glow desactivados, coste de visibilidad/movimiento/rotación y partículas.
5. Pulsa `CERRAR X` para regresar al menú.
6. Prueba en el mismo tramo pesado y revisa si el glow reducido mejora la estabilidad visual.
7. Confirma que orbes, portales, plataformas, colisiones y controles siguen funcionando.

La optimización individual solo oculta sprites de glow; no cambia objetos de colisión.