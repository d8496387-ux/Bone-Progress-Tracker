# Render — optimizador avanzado de niveles locales (herramienta complementaria)

Este optimizador se distribuye dentro del repositorio de Render, pero se ejecuta como herramienta Python externa. No se carga dentro del proceso del juego ni cambia el renderizador del mod.

## Uso

Requiere Python 3.10 o superior. Cierra Geometry Dash antes de escribir el guardado.

```bash
# Lista los niveles y sus claves k_N
python3 tools/optimize_level_render.py --input /ruta/CCLocalLevels.dat --list

# Simula primero; no escribe ni crea backup
python3 tools/optimize_level_render.py --input /ruta/CCLocalLevels.dat --aggressive --dry-run

# Aplica la optimización al nivel k_N numéricamente más alto
python3 tools/optimize_level_render.py --input /ruta/CCLocalLevels.dat --aggressive

# Elige un nivel exacto
python3 tools/optimize_level_render.py --input /ruta/CCLocalLevels.dat --level-index 12 --aggressive
```

Sin `--aggressive`, el modo es de solo análisis. Usa `--json` para obtener estadísticas estructuradas.

## Reglas de seguridad

- Solo considera decoraciones con `No Touch = 1` (propiedad 121) como objetos sin hitbox.
- Deduplica por firma de todas las propiedades; no fusiona objetos que solo parecen coincidir por ID y posición.
- Solo retira microdetalles de escala uniforme menor al umbral (propiedad 32) y Z extrema (propiedad 24) si no tienen grupos.
- Los flags 96/64/67 solo se aplican a decoraciones No Touch.
- Para grupos Move (901) y Rotate (1346), solo desvincula miembros No Touch de grupos pesados que no tengan referencias conflictivas.
- Conserva objetos desconocidos, registros ambiguos y objetos con posible interacción.
- Valida el plist, el `k4` y el contenedor `.dat`; crea un backup verificado y escribe de forma atómica.

Los cambios agresivos pueden alterar el aspecto visual. Prueba primero con `--dry-run`, conserva el backup y revisa el nivel dentro del juego. No se garantiza una ganancia fija de FPS.

## Relación con el optimizador previo

`tools/optimize_gd_save.py` se conserva sin cambios para compatibilidad. Esta versión avanzada añade deduplicación estricta, limpieza de microdecoración/Z y análisis conservador de membresías en grupos Move/Rotate. Ambas son herramientas offline separadas del `.geode`.

## Pruebas

```bash
python3 -m unittest discover -s tools -p 'test_optimize_level_render.py' -v
```
