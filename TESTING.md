# Render v0.10.1-beta.3 — prueba de versión y botón de pausa

> **Antes de instalar:** usa solo el archivo de la última ejecución completa y exitosa de Actions, con artefacto descargado y verificado. El manifiesto interno debe indicar ID `damian.render`, versión `v0.10.1-beta.3`, `geode: 6.1.0` sin prefijo `v` y GD `2.2091`.

1. Conserva una sola copia de `damian.render`; Geode puede rechazar paquetes duplicados con el mismo ID.
2. Instala el `damian.render.geode` de la última ejecución exitosa de Actions y reinicia Geometry Dash.
3. En la lista de mods instalados, confirma `v0.10.1-beta.3`.
4. Entra a un nivel y comprueba que el HUD indique `TESTER v0.10.1-beta.3`, junto al dispositivo, perfil y modo.
5. Abre el menú de pausa y busca `GRAFICA`.
6. Comprueba que no tape reanudar, práctica, reiniciar, editar ni salir.
7. Pulsa `GRAFICA`; el panel debe abrirse y `CERRAR X` debe cerrarlo.
8. Si la fila **Version** y el HUD no coinciden, comparte capturas de ambos y revisa si queda una copia antigua.

**Nota sobre el changelog:** Geode puede cargar changelog/about desde la versión más reciente del índice, no desde el paquete local. Un changelog antiguo no demuestra por sí solo que el binario sea antiguo. Confirma la versión local con la fila **Version** y el `mod.json` interno.

La prueba en el dispositivo sigue pendiente hasta que el usuario confirme el resultado.
