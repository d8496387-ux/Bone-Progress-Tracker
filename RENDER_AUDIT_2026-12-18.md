# Auditoría de paquete Render — 2026-12-18

## Archivo revisado

Paquete adjunto por el usuario: `damian.render.geode`.

- Tamaño: **97,123 bytes**
- SHA-256: `4867ba6eab8248f0754ea35fe0e67435ffb092d7b4cd0ed5c3aaeb7ff88e57ac`
- ZIP interno: válido; no se encontraron miembros dañados.
- ID: `damian.render`
- Versión: `v0.10.1-beta.3`
- Campo `geode` del archivo adjunto: `v6.1.0`
- Geometry Dash Android: `2.2091`
- Ajustes: 20; las 20 claves coinciden exactamente con las 20 referencias de `src/main.cpp`.
- Valores predeterminados: todos dentro de sus límites y listas `one-of`.
- Nombres de ajustes: 14 etiquetas normalizadas; todos los nombres son ASCII.
- `logo.png`: PNG indexado 128×128; decodificación correcta; CRC correcto en IHDR, PLTE, IDAT e IEND.
- Biblioteca: `damian.render.android64.so`, ELF64 AArch64 (Machine 183), SONAME `damian.render.android64.so`.
- Cadena del HUD: `TESTER %s | %s | %s | %s | ULDM %s`; no contiene una versión fija en esa cadena.

## Correcciones verificadas

1. **Etiqueta `-test.3`: inválida.** El parser oficial reconoce `alpha`, `beta` y `prerelease` (también el alias `pr`), con sufijo numérico opcional. `test` no aparece en las opciones; por tanto, `v0.10.1-test.3` no debe usarse como versión del paquete. `v0.10.1-beta.3` cumple la gramática.
   - Fuente: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/loader/src/utils/VersionInfo.cpp
   - Declaración del tipo: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/loader/include/Geode/utils/VersionInfo.hpp

2. **Logo del repositorio:** el `logo.png` que estaba en la rama `render` tenía CRC incorrecto en el chunk `PLTE`. El PNG dentro del paquete adjunto sí pasa la validación y decodifica a 128×128. Esta imagen corregida se incorpora a la raíz del repositorio.
3. **Nombres de ajustes:** el manifiesto anterior tenía exactamente 14 nombres con diacríticos o guiones largos; se aplican los 14 nombres ASCII del paquete adjunto, sin cambiar las claves. Las 20 claves siguen coincidiendo con el código.
4. **Campo `geode`:** el paquete adjunto usa `v6.1.0`. El parser de runtime de Geode sí permite un `v` inicial; sin embargo, la comprobación CMake de este SDK lee el texto y aplica una regex que conserva el prefijo, por lo que `v6.1.0` no coincide con SDK `6.1.0`. Para compilar este proyecto con este workflow, el manifiesto fuente conserva `"geode": "6.1.0"`.
   - Fuente CMake: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/cmake/GeodeFile.cmake
   - Fallo histórico: Actions run `50210263945`.

## Límites de esta auditoría

- El adjunto no tiene asociación demostrada con un commit fuente ni una ejecución Actions. Es un paquete aportado manualmente, no un release reproducible.
- ZIP válido, PNG correcto y ELF correcto no demuestran que Geode cargue Render ni que funcione en el teléfono.
- No hubo prueba en dispositivo; sigue pendiente.
- El changelog/about mostrado en Geode puede proceder de la última versión del índice y no del paquete local. Usa la fila **Version** y el manifiesto interno para confirmar la versión instalada.
- Geode rechaza colas de mods con IDs duplicados. Mantén una sola copia de `damian.render`.
  - Fuente: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/loader/src/loader/LoaderImpl.cpp

## Estado de las correcciones fuente

El manifiesto, logo, workflow y documentación quedan actualizados en la rama `render`. La ejecución de Actions para el commit de esta revisión debe completarse y su artefacto interno debe verificarse antes de distribuir. La prueba en el teléfono sigue pendiente.
