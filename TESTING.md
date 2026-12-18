# Render v0.10.1-test.1 — Prueba del botón de pausa

1. Instala `damian.render.geode` y reinicia Geometry Dash.
2. Entra a un nivel y abre pausa.
3. Busca el botón verde `GRAFICA` en el espacio que RenderCore eligió tras inspeccionar los botones nativos.
4. Comprueba que no tape reanudar, práctica, reiniciar, editar ni salir.
5. Pulsa `GRAFICA`; el panel debe abrirse y `CERRAR X` debe cerrarlo.
6. Si no aparece, comparte una captura del menú de pausa y el log de Geode.

El posicionamiento se calcula a partir de los hitboxes de controles visibles y del tamaño real de `m_mainLayer`, no de una coordenada fija de pantalla.