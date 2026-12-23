# Optimizador conservador de CCLocalLevels.dat

`optimize_gd_save.py` modifica un solo nivel local de Geometry Dash 2.2.

- Decodifica el contenedor de Windows/Linux mediante XOR `0x0B`, Base64 URL-safe y gzip/zlib/deflate.
- Abre el plist XML abreviado y descomprime la cadena de nivel `k4`.
- Activa la propiedad `96 = 1` (Disable Glow) en los registros de objetos reconocidos. No modifica Z Layer `24` ni Z Order `25`.
- Elimina solo los objetos ID `2065` (Custom Particles). No elimina otros IDs ni altera posiciones, grupos o triggers.
- Conserva IDs de gameplay como `901`, `1006`, `1007` y `1268`, así como bloques, portales, orbes y pads.
- Actualiza `k48` (Object Count) únicamente cuando elimina objetos y ese campo existe.
- Verifica el plist y el nivel descomprimido antes de reemplazar el archivo. Crea una copia `.bak` y usa reemplazo atómico.
- Detecta si el archivo original cambia durante la operación y aborta para evitar sobrescribir un guardado concurrente.

## Uso

Cierra Geometry Dash antes de modificar el guardado.

```bash
python3 tools/optimize_gd_save.py /ruta/CCLocalLevels.dat --list
python3 tools/optimize_gd_save.py /ruta/CCLocalLevels.dat --dry-run
python3 tools/optimize_gd_save.py /ruta/CCLocalLevels.dat
```

`--index N` selecciona la clave local exacta `k_N`. Si se omite, usa la clave `k_N` numéricamente más alta; eso no garantiza que sea el nivel editado más recientemente. `--name NOMBRE` selecciona por nombre exacto.

Para conservar partículas usa `--keep-custom-particles`; para no tocar Glow usa `--keep-glow`. `--dry-run` no crea copia de seguridad ni escribe datos.

El formato de guardado de macOS no está soportado. La eliminación de Custom Particles y el flag No Glow modifican efectos visuales, pero no garantizan una mejora de FPS: el resultado depende del uso de esos objetos y del dispositivo.
