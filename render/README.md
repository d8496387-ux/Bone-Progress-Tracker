# Render — Geometry Dash 2.2 Level Optimizer

Optimizador Python offline para niveles locales de Geometry Dash 2.2 guardados en CCLocalLevels.dat. Requiere Python 3.10+ y no necesita dependencias externas.

Antes de escribir: cierra Geometry Dash, ejecuta dry-run y conserva la copia .bak. Los perfiles agresivos cambian el aspecto del nivel; no existe una ganancia fija de FPS garantizada.

## Perfiles

| Perfil | Comportamiento |
|---|---|
| safe | Deduplicación exacta, flags visuales en decoración No Touch y limpieza limitada de elementos demostrablemente invisibles. |
| balanced | Deduplicación con tolerancia, microdetalles, poda Z, estáticos fuera del área, triggers redundantes y grupos Move/Rotate pesados; optimiza ciclos Spawn decorativos demostrados. |
| ultra_ldm | Quita shaders y Custom Particles, reduce efectos decorativos, poda capas extremas, limita texto decorativo largo y corta repetición de Spawn loops decorativos. |
| potato | Elimina decoración estática No Touch no esencial, shaders, emisores, textos decorativos y repetición de Spawn loops demostrablemente decorativos. Conserva hitboxes, triggers y lógica ambigua. |

Ningún perfil elimina objetos desconocidos ni asume que todo objeto No Touch es seguro de borrar.

## Uso

Lista niveles:
python main.py --input CCLocalLevels.dat --list

Lista perfiles:
python main.py --list-profiles

Simula:
python main.py --input CCLocalLevels.dat --profile balanced --level-name "Bloodbath" --dry-run

Aplica tras revisar el informe:
python main.py --input CCLocalLevels.dat --profile balanced --level-name "Bloodbath"

## Fase 3 — optimizaciones profundas (v0.12.0)

1. Blending denso: busca cuatro o más objetos No Touch dentro de 15 unidades. Solo desactiva la casilla Blending (propiedad 17) de un Color Trigger cuando todos los objetos que usan ese canal son decoración segura y sus posiciones forman clústeres densos. No escribe la propiedad 17 en objetos normales ni toca canales compartidos con gameplay.
2. Area Triggers: reconoce Area Move, Rotate, Scale, Fade y Tint. Elimina únicamente registros íntegros e idénticos duplicados si el grupo objetivo es puramente decorativo. Los efectos distintos se conservan. No se modifica radio/Length porque la clave interna no está verificada suficientemente.
3. Texto 914: decodifica el contenido Base64 de propiedad 31. ultra_ldm y potato pueden quitar textos largos fuera de los límites Y o repeticiones idénticas en cascada, solo si no tienen grupos ni activación Touch/Spawn.
4. Spawn loops: construye un grafo de grupos a partir de Spawn 1268 marcados Spawn Triggered. Solo interviene en ciclos donde todos los grupos son decorativos y los triggers son reconocidos. balanced aumenta delays positivos cortos; ultra_ldm/potato desactivan Multi-Trigger (propiedad 87), preservando la primera activación. Nunca borra triggers Spawn.
5. Reporte: muestra conteos de objetos eliminados, flags/canales cambiados y ajustes Spawn. El porcentaje es reducción neta de registros del nivel, no una medición de CPU/GPU ni una predicción de FPS.

## Configuración Fase 3

| Opción | safe | balanced | ultra_ldm | potato |
|---|---:|---:|---:|---:|
| disable_blending_on_deco | false | false | true | true |
| remove_redundant_area_triggers | false | true | true | true |
| remove_long_decorative_text | false | false | true | true |
| optimize_decorative_spawn_loops | false | true | true | true |
| disable_decorative_spawn_loops | false | false | true | true |

Parámetros ajustables: blending_cluster_radius, blending_cluster_min_objects, text_min_chars, text_repeat_min_count, text_cascade_radius, spawn_loop_delay_multiplier, spawn_loop_min_delay y spawn_loop_max_original_delay.

## IDs y límites

- 3006–3010: Area Move, Area Rotate, Area Scale, Area Fade y Area Tint.
- 3011: Edit Area Move; se clasifica aparte y no se trata como Area Tint.
- 914: Text Object; contenido Base64 en propiedad 31.
- 1268: Spawn Trigger; propiedad 63 Delay, 62 Spawn Triggered y 87 Multi-Trigger.
- 17: checkbox Blending documentada en Color Trigger. Solo se edita a nivel de trigger/canal.

Fuentes técnicas:
- https://flowvix.github.io/gd-info-explorer/ids
- https://github.com/Wyliemaster/gddocs/blob/master/docs/resources/client/level-components/level-string.md
- https://uhdanke.github.io/gd_docs/triggers/area/area_triggers
- https://uhdanke.github.io/gd_docs/triggers/spawn/spawn_trigger
- https://www.robtopgames.com/files/GDEditor-ES.pdf

## Seguridad de datos

- El .dat Windows/Linux usa XOR 0x0B, Base64 URL-safe y gzip/zlib/deflate.
- k4 usa Base64 URL-safe y gzip/zlib/deflate.
- La descompresión tiene límites; se rechaza XML con declaraciones ENTITY.
- Se conservan nodos plist y propiedades desconocidas.
- Antes de escribir se validan XML, k4 y .dat; se crea backup verificado y el reemplazo es atómico.
- El formato macOS se rechaza en lugar de adivinarlo.

## Pruebas

Desde render:
python -m unittest discover -s tests -v
python -m compileall -q core main.py tests

Las pruebas usan plists y niveles sintéticos, no guardados reales. Ningún parser puede garantizar compatibilidad absoluta con variantes futuras no documentadas.
