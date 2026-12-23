# Render — Geometry Dash 2.2 Level Optimizer

Configuración por perfiles para optimizar niveles guardados en `CCLocalLevels.dat` de Windows/Linux. Requiere Python 3.10+ y no necesita dependencias externas.

> Haz primero `--dry-run`, cierra Geometry Dash antes de escribir y conserva el backup `.bak`. Los perfiles agresivos cambian el aspecto del nivel; no existe una ganancia fija de FPS garantizada.

## Estructura

```text
render/
├── config.json
├── main.py
├── README.md
├── core/
│   ├── __init__.py
│   ├── crypto.py
│   ├── parser.py
│   ├── optimizer.py
│   └── game_data.py
└── tests/
    ├── test_optimizer.py
    └── test_profiles.py
```

## Perfiles

| Perfil | Comportamiento |
|---|---|
| `safe` | Deduplicación exacta, No Glow y Don't Fade en decoraciones No Touch; elimina decoraciones explícitamente ocultas por Alpha inicial en cero. |
| `balanced` | Añade deduplicación con tolerancia configurable, microdecoración, Z extrema, objetos estáticos fuera del área, reducción de triggers idénticos y grupos Move/Rotate pesados. |
| `ultra_ldm` | Quita shaders 2.2 y emisores Custom Particles, desactiva efectos decorativos, poda capas extremas y conserva aproximadamente el 50% de decoración No Touch estática. |
| `potato` | Modo layout: elimina decoración estática No Touch no agrupada/estructural, shaders y emisores de partículas; conserva objetos con hitbox, triggers y portales esenciales. |

`potato` no elimina objetos agrupados, padres, animados o enlazados cuando su función no se puede demostrar con seguridad. Es deliberadamente menos destructivo que borrar indiscriminadamente todo objeto sin hitbox.

## Uso

```bash
# Listar niveles locales y perfiles
python main.py --input CCLocalLevels.dat --list
python main.py --input CCLocalLevels.dat --list-profiles

# Simular perfiles
python main.py --input CCLocalLevels.dat --profile safe --dry-run
python main.py --input CCLocalLevels.dat --profile balanced --level-name "Bloodbath" --dry-run
python main.py --input CCLocalLevels.dat --profile ultra_ldm --level-name "Bloodbath" --dry-run
python main.py --input CCLocalLevels.dat --profile potato --level-name "Bloodbath" --dry-run

# Aplicar una vez revisado el informe
python main.py --input CCLocalLevels.dat --profile balanced --level-name "Bloodbath"

# Usar otra configuración o ajustar valores desde CLI
python main.py --input CCLocalLevels.dat --config ./mi-config.json --profile balanced --dedup-tolerance 0.25 --heavy-group-threshold 120 --dry-run
```

Si hay varios niveles con el mismo nombre exacto, se selecciona la entrada `k_N` con mayor sufijo entre las coincidencias. `--level-index` permite elegir una clave exacta. Sin nombre ni índice se elige el `k_N` numéricamente más alto; no se afirma que sea el editado más recientemente.

## Editar `config.json`

`default_profile` determina el perfil usado si no se pasa `--profile` (el paquete inicia en `safe`). Cada bloque de `profiles` puede editarse y los valores de `overrides` se aplican a todos los perfiles. Un ejemplo:

```json
{
  "default_profile": "balanced",
  "profiles": {
    "balanced": {
      "max_group_objects": 100,
      "min_deco_scale": 0.35,
      "dedup_tolerance": 0.5,
      "remove_shaders": false,
      "remove_particles": false,
      "disable_glow": true,
      "keep_custom_backgrounds": true
    }
  },
  "overrides": {}
}
```

Parámetros principales:

- `max_group_objects`: tamaño a partir del cual se considera pesado un grupo.
- `min_deco_scale`: escala uniforme mínima para conservar microdecoración.
- `dedup_tolerance`: distancia euclídea máxima en píxeles para deduplicar decoraciones No Touch con el resto de propiedades iguales.
- `remove_shaders`, `remove_particles`: elimina triggers de shader 2.2 y el objeto Custom Particles (2065).
- `disable_glow`, `set_dont_fade`, `set_dont_enter`: flags visuales para decoración segura.
- `keep_custom_backgrounds`: conserva objetos de capas Z de fondo extremo durante la poda Z.
- `deco_density`: fracción de decoración estática No Touch que se conserva (0.5 = aproximadamente 50%).
- `remove_auto_particles`: activa `No Effects` (propiedad 116) en decoraciones No Touch. La propiedad 97 es Custom Rotation Speed, no No Effects.

## IDs y correcciones de 2.2

`core/game_data.py` contiene un subconjunto curado y citado de IDs de portales/orbs/pads, partículas y shaders. Los IDs desconocidos se conservan; la clasificación de decoración se basa en `No Touch = 1` (propiedad 121), no en rangos adivinados.

Los IDs de shader verificados para 2.2 son `2904, 2905, 2907, 2909–2917, 2919–2924`. La lista del usuario tenía desplazadas varias etiquetas: por ejemplo, `2905` es Shock Wave y `2910` es Chromatic Aberration. `2065` es Custom Particles. La propiedad `116` es No Effects; `97` es Custom Rotation Speed y no se modifica.

Fuentes técnicas:
- [Catálogo comunitario de IDs GD](https://flowvix.github.io/gd-info-explorer/ids)
- [Referencia de propiedades del level string](https://github.com/gd-programming/gd.docs/blob/main/docs/resources/client/level-components/level-string.md)
- [Switch de shaders del cliente 2.2091](https://gd.tcbot.pro/2.2091/win/GeometryDash.exe/broma/fn/SetupShaderEffectPopup%3A%3Ainit)

## Seguridad del formato

- `.dat` Windows/Linux: XOR `0x0B` → Base64 URL-safe → gzip/zlib/deflate.
- `k4`: Base64 URL-safe → gzip/zlib/deflate.
- La descompresión tiene límites de tamaño; se rechazan XML con declaraciones `ENTITY`.
- El parser conserva claves/nodos plist desconocidos, `DOCTYPE` y booleanos vacíos.
- Antes de escribir se valida XML, `k4` y el `.dat` empaquetado; se crea backup verificado y el reemplazo es atómico.
- macOS usa otro formato de guardado y se rechaza en lugar de adivinarlo.

Ningún parser puede prometer seguridad absoluta frente a cualquier archivo futuro o variante no documentada de GD; el comportamiento es fail-closed para datos que no se reconocen.

## Pruebas

```bash
python -m unittest discover -s tests -v
python -m compileall -q core main.py tests
```

Las pruebas usan plists y niveles sintéticos; no abren ni modifican partidas reales.
