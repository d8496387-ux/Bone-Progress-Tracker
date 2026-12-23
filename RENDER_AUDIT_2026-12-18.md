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


## Reauditoría posterior del artefacto CI — 2026-12-18

El artefacto de la ejecución Actions `50218606732` (commit fuente `dfdfed7b0abc42a4255d11a23c072b438a80dbe9`) compiló y pasó los pasos del workflow existentes, pero una inspección independiente del `.geode` encontró que el logo empaquetado NO era válido:

- PNG de la versión CI: 4,360 bytes; SHA-256 `338f56a2ffa30af13f3a978c20f64591f185edc9acf778ab120bb6c2d31dd7eb`.
- El PNG original extraído del adjunto del usuario: 4,360 bytes; SHA-256 `1097bf603aa742a17d9bd6da325daa6f5d9510e97e646d082d5c71ee2ccde145`.
- Se detectaron diferencias en tres bytes (offsets 131, 1950 y 1951); en el artefacto CI fallaron los CRC de PLTE e IDAT, aunque IHDR e IEND pasaron.
- Por este motivo, el artefacto CI de `50218606732` queda **rechazado y no debe instalarse ni distribuirse**. Que Actions marque un job como success no basta si sus validaciones no cubren la integridad real del recurso.

Corrección: el logo fuente se reemplaza otra vez usando los bytes exactos extraídos del archivo original del usuario, no una cadena Base64 transcrita. El workflow incorpora validaciones obligatorias para PNG (todos los CRC, dimensiones 128×128 e IDAT descomprimible), comparación byte a byte entre el logo fuente y el empaquetado, coincidencia de las claves del manifiesto con el código, nombres ASCII, tipos/defaults/rangos/one-of de los ajustes y SONAME ELF.

**Estado:** commit correctivo y nueva ejecución Actions pendientes de verificación. La prueba física en el Xiaomi sigue pendiente. No entregar ningún `.geode` de esta corrección hasta que el workflow completo y el artefacto descargado pasen toda la auditoría.


## Reauditoría de la primera corrección de logo — 2026-12-18

La primera transferencia del PNG al árbol fuente cambió accidentalmente tres bytes al transcribir Base64. La ejecución Actions `50218606732` compiló y empaquetó, pero una inspección independiente reveló que PLTE e IDAT tenían CRC inválido. Ese artefacto queda **rechazado**; una compilación exitosa no significa que el paquete esté íntegro.

- PNG original extraído del adjunto del usuario: 4,360 bytes; SHA-256 `1097bf603aa742a17d9bd6da325daa6f5d9510e97e646d082d5c71ee2ccde145`.
- PNG del artefacto CI rechazado: 4,360 bytes; SHA-256 `338f56a2ffa30af13f3a978c20f64591f185edc9acf778ab120bb6c2d31dd7eb`.
- Diferencias en offsets 131, 1950 y 1951; CRC de PLTE e IDAT inválidos en el artefacto CI.

La fuente `logo.png` se reemplazó con Base64 generado automáticamente desde los bytes originales. El workflow ahora:
- valida firma, CRC de cada chunk, dimensiones 128×128 e IDAT descomprimible;
- compara el logo del `.geode` con `logo.png` fuente byte a byte;
- valida que las claves del manifiesto coincidan con las lecturas C++, nombres ASCII y tipos/defaults/rangos/one-of;
- comprueba ELF AArch64 y SONAME exacto.

También se corrigieron las secuencias de escape Python en el workflow antes de confiar en la nueva ejecución. El dry-run local del algoritmo PNG pasó. El build correctivo y la prueba física siguen pendientes.


## Última corrección de recurso — 2026-12-18

La imagen del paquete original se abrió y validó; para evitar una transferencia binaria extensa, el logo fuente se reexportó desde esa misma imagen a PNG de paleta optimizada de 32 colores. La apariencia visual se comprobó y se conserva. Nueva fuente:
- Tamaño: 2,528 bytes.
- SHA-256: `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Chunks: IHDR, PLTE, tRNS, IDAT e IEND; todos los CRC válidos.
- Dimensiones: 128×128; IDAT descomprimible.

El intento previo de PNG aún estaba corrupto: Actions run `50219372420` lo detectó en la validación previa al build y detuvo el proceso antes de compilar. Este fallo es una protección correcta, no un paquete instalable. Nuevo commit con el PNG reexportado y próxima ejecución Actions pendientes.


## Confirmación de baseline y desarrollo RenderCore — 2026-12-18

El usuario confirmó que `v0.10.1-beta.3` aparece correctamente en Geode en su Xiaomi. Esto demuestra identificación/instalación de esa versión; no demuestra mejoras de rendimiento, funcionamiento del botón de pausa ni un renderer GLES propio.

La nueva revisión `v0.10.2-beta.1` amplía el planner sombra con firmas de estado Cocos (padre, shader, cámara, grid, transformación afín y vertex Z), Z-order con signo y contadores de quads de 64 bits. Añade 10 pruebas host y una etapa CI antes del build Android. La ruta nativa sigue dibujando el nivel; no se sustituye ningún draw. Compilación y prueba física de esta nueva revisión pendientes.


## Resultado de v0.10.2-beta.1 — 2026-12-18

- Fuente: commit `27b53245aa77ab79a4b042c00fca198fbd7d04bf`.
- GitHub Actions: run `50221084635`, conclusion `success`; validación de metadatos, integridad de recursos/ajustes, 10 pruebas host, build Android64, verificación interna del paquete y subida completadas.
- Artifact: `17193810591`, `Render-v0.10.2-beta.1-Android64`.
- Inner package: `damian.render.geode`, 98,626 bytes; SHA-256 `5046e39fc3c7f5534d36e392820c702e33a5fcce24671a367ec611cf05f1a6cc`.
- `mod.json`: ID `damian.render`, versión `v0.10.2-beta.1`, Geode `6.1.0`, GD Android `2.2091`.
- ZIP interno íntegro; PNG `logo.png` 128×128, CRCs IHDR/PLTE/tRNS/IDAT/IEND correctos y datos IDAT descomprimibles.
- Las 20 claves de ajustes del manifiesto coinciden con las 20 referencias de código; nombres ASCII y validación de valores pasó en CI.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64, SONAME `damian.render.android64.so`.
- Pruebas host: 10 casos del planner superados.
- La nueva compilación no ha sido probada en el Xiaomi. El usuario solo confirmó la identificación de versión de v0.10.1-beta.3.

RenderCore sigue en planificación sombra. Los valores `CORE` y `SAVE` son candidatos/ahorros teóricos, no llamadas GLES realmente fusionadas ni FPS ahorrados. El dibujo nativo permanece activo.


## Prueba de dispositivo de v0.10.3-beta.1 — 2026-12-18

El usuario aportó una captura desde Geometry Dash en el Xiaomi 11 Lite 5G NE donde el HUD muestra v0.10.3-beta.1, el perfilador Render está abierto y el inventario informa OpenGL ES 3.2 / Adreno 642L. La fila de planificación muestra 16 lotes y 16 rangos (SAVE:0); el bloqueador de cámara (CA) es el único motivo no cero visible. Esto valida el funcionamiento en dispositivo del HUD, perfilador e inventario GLES, pero no un renderer propio ni mejoras de FPS.

Seguimiento de código: el planner usaba la dirección de CCCamera* como firma. Cocos documenta una cámara en cada CCNode; la cabecera incluida de Geode expone los vectores eye/center/up. La siguiente revisión cambia la comparación a esos valores, sin permitir cámaras distintas ni desconocidas. Build y prueba de v0.10.4-beta.1 pendientes.


## Fallo de validación de manifiesto — v0.10.4-beta.1

La ejecución Actions `50306545574` se detuvo antes de pruebas/build porque `mod.json` era una cadena JSON, no un objeto. `jq` informó `Cannot index string with string "geode"`. No se produjo ningún paquete. Se reconstruye el manifiesto como objeto desde el archivo válido previo y se agrega una validación explícita de tipo de raíz. La lógica de código no se modifica en esta corrección.


## Auditoría independiente de v0.10.4-beta.1 — 2026-12-18

- Run Actions `50306701878`, commit `db3db25dda1be1ac79043cb80c1573f17495ac2f`, conclusión success.
- Artifact ID `17231357096`; wrapper 102,621 bytes; digest SHA-256 `fc4db5601bc3b1cdb68e9e52548c302c26c3bb34fe483c6ef576a0d2680cf840`.
- Paquete interno `damian.render.geode`: 103,001 bytes; SHA-256 `15b6f3360d25b434e6bf6a3bd1b0e52b565e23f98e399f4014d410cbb331b079`.
- Manifiesto: `damian.render`, `v0.10.4-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes y nombres ASCII.
- ZIP interno sin errores. Logo PNG 128×128, chunks IHDR/PLTE/tRNS/IDAT/IEND con CRC válidos y datos IDAT descomprimibles; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64; SONAME `damian.render.android64.so`.
- Prueba física de v0.10.4-beta.1 en Xiaomi pendiente. No se afirma todavía que SAVE aumente o haya una mejora de FPS.


## Prueba física de v0.10.4-beta.1 — resultado de la firma de cámara — 2026-12-18

El usuario instaló v0.10.4-beta.1 y proporcionó una nueva captura del Xiaomi 11 Lite 5G NE:
- Versión HUD: TESTER v0.10.4-beta.1.
- Planner: B:16 CORE:16 SAVE:0.
- Bloqueos: U:0, P:0, SH:0, CA:0, G:0, T:0, VZ:0, Z:16, BL:0, TX6:0.
- La cámara pasó de ser el único bloqueo visible en la captura anterior a CA:0. La firma de nueve componentes eye/center/up eliminó el falso bloqueo de identidad en esta muestra.
- El siguiente bloqueo es Z-order. No se ha eliminado: Cocos documenta que setZOrder modifica el orden de dibujo y reorganiza la lista de hijos del padre. No se debe permitir fusionar lotes con distinto Z sin demostrar que el orden visual y de visita se conserva.
- Render: 81.2 FPS / 90 Hz, frame visible 12.0 ms, PEAK de sesión 1618.6 ms. No usar una captura aislada como benchmark ni atribuir los FPS a Render.
- GLES: OpenGL ES 3.2 / Adreno 642L.

Conclusión: firma de cámara compilada y probada en dispositivo; diagnóstico de Z-order validado como siguiente barrera. No hay todavía draw calls reducidas ni backend alternativo probado.


## Nueva revisión v0.10.5-beta.1 — traza diagnóstica Z-order

El siguiente trabajo se limita a una traza de solo lectura de la lista `PlayLayer::m_batchNodes`. Registra índices originales, `zOrder`, grupo ordinal del padre, transiciones, valores distintos y `vertexZ`; conserva hasta 16 entradas y marca truncamiento. Los contadores globales cubren todos los lotes aceptados.

Límite clave: `m_batchNodes` iteration order no se presenta como Cocos visit order ni como draw-call order. No se modifica la jerarquía, no se cambia `setZOrder`, no se relaja la barrera Z y no se sustituye el renderer nativo. Se añaden tres casos host, incluido vertexZ no finito y saturación de únicos. Versión, build y prueba en dispositivo pendientes.

## Auditoría independiente de v0.10.5-beta.1 — 2026-12-18

- Source commit: `4239205da7c8f03555139c962d6bc58ae8277e83`.
- Actions run: `50326021748`, conclusión `success`; validación de metadatos, PNG/ajustes, 14 pruebas host, compilación Android64, verificación y subida pasaron.
- Artifact ID: `17240256691`, nombre `Render-v0.10.5-beta.1-Android64`, wrapper 105,901 bytes; SHA-256 `c5659c14faed37763c84ceaf9ec4cf5ea70efad6a4562d64c4e4d7d1ed9c9a0f`.
- Inner `.geode`: 106,483 bytes; SHA-256 `4f39b0bc8102c378fdd13e9ef13af154ffd615c79c087df2e06f1498d846c163`.
- `mod.json`: ID `damian.render`, versión `v0.10.5-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 settings, display names ASCII.
- ZIP interno sin miembros dañados. PNG 128×128; CRC todos válidos; IDAT descomprimible; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- `damian.render.android64.so`: ELF64 AArch64 y SONAME exacto `damian.render.android64.so`.
- Prueba física de v0.10.5-beta.1 sigue pendiente. No afirmar que esta traza optimiza ni reduce draw calls reales.

## Revisión v0.10.6-beta.1 — legibilidad de perfilador

La captura del usuario de v0.10.5-beta.1 confirmó que la traza se actualiza, pero todas sus métricas y entradas se concatenaron en una sola línea pequeña. v0.10.6 divide bloqueos, resumen Z, secuencia A/B y GLES en filas independientes y amplía el panel verticalmente. No cambia captura, planner, barrera Z ni renderer. Build y prueba de dispositivo pendientes.


## Auditoría independiente de v0.10.6-beta.1 — 2026-12-18

- Commit fuente: `2336e4944d69827d3dd5a19a08c541f03bfdde52`.
- Actions run `50337699742`, conclusión success; 14 pruebas host, build Android64, verificación interna y upload aprobados.
- Artifact ID `17245905160`; wrapper 107,184 bytes; SHA-256 `5f291f963ba2357214fee943a1950b73db05d80ece6f3015de5a4a4b94ca704c`.
- Inner `damian.render.geode`: 107,847 bytes; SHA-256 `71f090f612093bd0dda2d105b776712d2c33b05994760d3373425e8ba799a433`.
- Manifiesto: ID `damian.render`, versión `v0.10.6-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes.
- ZIP interno íntegro. Logo 128×128, CRC válidos en todos los chunks, IDAT descomprimible; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64, SONAME exacto.
- La prueba física en Xiaomi sigue pendiente. La revisión solo mejora la legibilidad; no cambia el planner ni implica mejora de FPS.


## Revisión v0.10.7-beta.1 — segunda mejora de legibilidad móvil

La captura de v0.10.6-beta.1 confirma que las filas separadas se muestran, aunque la tipografía de diagnóstico sigue demasiado pequeña. v0.10.7 aumenta las escalas de filas a 0.24–0.28 (títulos 0.33), amplía el panel al 90% del alto y compacta rótulos sin omitir contadores. No cambia planner/captura/barrera Z/renderer. Build, auditoría y prueba en dispositivo pendientes.


## Revisión v0.10.8-beta.1 — corrección del autoajuste del perfilador

El origen del texto pequeño en v0.10.7 es el uso de escalas 0.24–0.28 en chatFont.fnt. La captura posterior confirma que el intento de subirlas no bastó. v0.10.8 añade una función común que actualiza el texto, mide su ancho real, lo ajusta a la anchura interior del panel y repite el cálculo en cada actualización. Escalas preferidas 0.42–0.48. No cambia planner, trazas, barrera Z ni renderer. Build/auditoría/prueba física pendientes.

## Auditoría de versión y ortografía — v0.10.8-beta.1

- Versión actual en mod.json: v0.10.8-beta.1. La etiqueta beta.1 es válida; no contiene el sufijo inválido -test.
- Base CMake: 0.10.8; coincide con la versión del manifiesto.
- Geode 6.1.0 sin v, GD Android 2.2091; coinciden con el workflow y el SDK fijado.
- Los 20 nombres de ajustes son ASCII y no duplicados. Las descripciones en UTF-8 contienen tildes válidas; no hay caracteres U+FFFD.
- Los valores de one-of Automático, Estabilidad sin caídas y Máxima potencia coinciden exactamente con los literales que consulta el código. No quitar tildes solo en el manifiesto o solo en C++.
- Los 20 IDs de ajustes coinciden con el código, los defaults/rangos/opciones son válidos y todas las dependencias enable-if apuntan a ajustes booleanos existentes.
- Actions run 50358094502 finalizó success en todos los pasos. Artefacto ID 17253804911; wrapper 108,232 bytes (SHA-256 fef3ff9331b06f52f99feecaf35e42cde232c7083dea02fdc3eaaaa318bd3a71); paquete interno 108,759 bytes (SHA-256 28eb5e3c9dfdfdf8b0def6958115a3a38800313bbc1655298c4e124c43582f7f). ZIP, PNG CRC/IDAT, ELF64 AArch64 y SONAME validados.
- No se encontró incompatibilidad por ortografía, tildes o nombre de versión. Prueba física de v0.10.8-beta.1 en Xiaomi pendiente.

## Revisión visual del perfilador — v0.10.9-beta.1

La captura nueva muestra que el autoajuste de v0.10.8 evita salir del ancho, pero no garantiza legibilidad: varias métricas muy largas se reducen a una escala efectiva pequeña y la fila principal queda demasiado cerca de la curva de tiempo por frame.

La corrección fuente:
- separa FPS/frame/objetos/pico, B/CORE/SAVE/Q/TEX/GLOW y COST V/M/R/partículas en tres filas;
- conserva los contadores de los diez bloqueos, los campos del resumen Z, las 16 entradas de la traza y los detalles GLES;
- reduce etiquetas redundantes, sin borrar los valores medidos;
- amplía el panel al 92% del ancho y 94% del alto;
- reubica las curvas a height - 100 y height - 164 y limita su altura a 30 unidades para evitar la colisión visual con las filas de datos.

No se cambia el código de captura de frames, el planificador sombra, el orden Z ni el renderer nativo.

**Validaciones pendientes al registrar esta revisión:** comprobar manifiesto v0.10.9-beta.1, CMake 0.10.9, Geode 6.1.0, GD Android 2.2091, parity de los 20 ajustes, PNG CRC/IDAT, 14 pruebas host, build Android64, paquete interno, ELF64 AArch64 y SONAME. No hay todavía resultado CI ni confirmación física de legibilidad en el Xiaomi.


## Resultado de build y auditoría independiente — v0.10.9-beta.1

- Commit fuente: `78c080fa9be599f7f2a9892daf8c0ca92f87e116`.
- GitHub Actions run `50363044692`: conclusión `success`; todos los pasos terminaron correctamente: metadata, PNG/ajustes, 14 pruebas host, compilación Android64, verificación interna y upload.
- Artifact ID `17257180897`, nombre `Render-v0.10.9-beta.1-Android64`.
- Wrapper: 108,756 bytes; SHA-256 `aac433029d3ee07cf09a4c6fddf226d768135b23a4203c5e2c8584d73617b599`.
- Inner `damian.render.geode`: 109,227 bytes; SHA-256 `e3b4837f7fcb31f7c03a31f20ab7200b1861947e52bf1846b2705d2709657f3a`.
- ZIP wrapper y paquete interno superan `testzip`; el paquete incluye changelog, about, manifiesto, logo, cache y biblioteca AArch64.
- Manifiesto interno: ID `damian.render`, versión `v0.10.9-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 claves de ajustes. Las 20 claves C++ son únicas y coinciden exactamente con las del manifiesto.
- PNG logo 128×128, 2,528 bytes, SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`; chunks IHDR/PLTE/tRNS/IDAT/IEND con CRC correcto e IDAT descomprimible.
- Biblioteca `damian.render.android64.so`: 369,984 bytes; ELF64, Machine AArch64, SONAME exacto `damian.render.android64.so`; SHA-256 `0e6873e5d441f80ac9a67a095cf6a7e079e508cb3998b59a64a1861386328f2a`.
- Esta auditoría valida el artefacto generado; no sustituye la instalación ni la revisión visual en el Xiaomi. La prueba física y la confirmación de legibilidad siguen pendientes.


## Cambio de interfaz — inspector de extremos FPS v0.10.10-beta.1

El usuario solicita consultar la muestra de FPS mínimo y la muestra de FPS máximo, incluyendo FPS, objetos cargados y porcentaje del nivel. La implementación añade `levelPercent` a `PerformanceSample`, usando `PlayLayer::getCurrentPercent()` al registrar la misma muestra de 0.5 s. El botón EXTREMOS abre dos tarjetas, cada una con FPS, objetos, porcentaje y frame time del mismo punto histórico. Las muestras proceden del búfer circular de hasta 48 puntos (aprox. 24 s); el selector ignora valores FPS no finitos y conserva la primera ocurrencia de cada extremo.

Se añade una cabecera pura `PerformanceExtremes.hpp` con pruebas host para extremos, empates, ventanas vacías y valores NaN/infinito. No se modifica la ruta de dibujo ni se añade trabajo al ciclo de cada frame aparte de capturar un float de porcentaje al mismo ritmo de 0.5 s.

**Validaciones pendientes al registrar:** versión v0.10.10-beta.1, CMake 0.10.10, 16 pruebas host, build Android64, ZIP/manifest/settings/PNG/ELF/SONAME, hashes del artefacto y prueba física del botón en Xiaomi.


## Build y auditoría independiente — v0.10.10-beta.1

- Commit fuente: `fa6e4ef7909f7d5915b9d3fbd46d63d9a0fab6c7`.
- GitHub Actions run `50368195200`: `completed / success`; validación de metadatos, recursos/ajustes, 16 pruebas host, build Android64, verificación interna y upload completados.
- Artifact ID `17258733576`, nombre `Render-v0.10.10-beta.1-Android64`.
- Wrapper ZIP: 113,060 bytes; SHA-256 `062b19f02db8b94db3fef81e6675c8b740da5e51a194323a89c45897b69763cb`.
- Paquete interno `damian.render.geode`: 113,827 bytes; SHA-256 `7857a1199b389ce75ffb6ef7b2d3b087a8c102292c947b81136f7f1674bfd7fc`.
- Wrapper e inner package pasan `testzip`; el paquete contiene `changelog.md`, `mod.json`, `.geode_cache`, `about.md`, `logo.png` y la biblioteca Android64.
- Manifiesto interno: ID `damian.render`, versión `v0.10.10-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes. El manifiesto contiene 20 claves únicas coincidentes con las 20 claves únicas del código C++.
- Logo PNG 128×128, 2,528 bytes, SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`; chunks IHDR/PLTE/tRNS/IDAT/IEND pasan CRC e IDAT se descomprime.
- `damian.render.android64.so`: 378,656 bytes; ELF64 AArch64; SONAME exacto `damian.render.android64.so`; SHA-256 `08e5c6221c2ec5f5867c2b0d21ee0d8ab3a206dffd80bf069009bc69ceb727f0`.
- La build no prueba todavía la interacción física del botón ni la legibilidad del panel en el Xiaomi. Esa confirmación requiere la captura del usuario.


## Corrección de extremos contaminados por la pausa — v0.10.11-beta.1

**Evidencia de usuario:** screenshot de v0.10.10-beta.1 con FPS mínimo 0.8 / frame 547.3 ms y FPS máximo 93.1 / frame 10.8 ms; el usuario confirma que el punto máximo se tomó mientras el juego estaba pausado. El medidor de director sigue dibujando frames al mostrar PauseLayer, por lo que el selector de extremos no debe tratar esas muestras como gameplay.

**Cambio propuesto:** marcar cada `PerformanceSample` con `paused`; actualizar `g_gameplayPaused` por el ciclo de vida `PauseLayer::onEnter/onResume/onExit` y reiniciarlo con PlayLayer. El selector de extremos acepta un predicado de elegibilidad y solo compara muestras no pausadas; contabiliza los puntos considerados y el título de la tarjeta indica `SOLO JUEGO`. La serie principal de la gráfica mantiene todas las muestras, para seguir representando el comportamiento de la pantalla en todo momento.

Se añaden dos pruebas host para un máximo más alto que pertenezca a pausa y para una ventana compuesta íntegramente por muestras pausadas. Versionado: `v0.10.11-beta.1`, CMake `0.10.11`. Build y auditoría del artefacto pendientes al registrar esta nota.


## Implementación — Draw Divide Android + optimización top-20 glow (v0.10.12-beta.1)

- Draw Divide se implementa en `RenderDirector::drawScene` usando elapsed wall-time del hook y el refresh rate Android ya detectado por JNI. Es opt-in y solo gameplay; el valor inicial de setting es false.
- En frames que se saltan, actualiza `CCScheduler` con `getDeltaTime()` (sin invocar `calculateDeltaTime_()`) y procesa `nextScene`. No realiza visita, clear ni swap en ese ciclo. En fallbacks de menú, pausa, editor, Hz inválidos, inicialización y hitches, llama al render nativo normalmente.
- Se agrega un contador TPS del bucle de gameplay, diferenciado de FPS visual medido por frames completos del director.
- La optimización de glow recorre los objetos al inicializar el nivel y conserva en una tabla fija los 20 sprites glow visibles con mayor área transformada; los demás objetos y los sprites principales quedan intactos.
- Se añade `MobileRenderOptimizations.hpp` con `TopScoreSelector` y `DrawDividePacer`, y cuatro pruebas host nuevas.
- El workflow mantiene `-Wall -Wextra -Werror -pedantic` en las pruebas.

**Riesgo restante:** el comportamiento de FPS bypass depende del ritmo de llamadas real de Geometry Dash Android. Es necesario comprobar el pacing en Xiaomi; la opción queda desactivada por defecto y el fallback es el director original.

**Build y auditoría completados:** commit `c1710fae17812c17e72f28c0df4413c6f98bb943`; Actions run `50382333016` terminó `completed / success`. Pasaron metadatos, 21 ajustes, 22 pruebas host, build Android64, verificación interna y upload.
- Artifact ID `17262784871`; wrapper ZIP 116,455 bytes; SHA-256 `491525d68a9f4be939988aee75164f6274d3db30265a4423da1b09259f7be41e`.
- Inner `damian.render.geode`: 117,094 bytes; SHA-256 `5114bfdfe4c6702c5a9c52005f63bbd6a44d69a7525a5d9d2dbb078ea5594f20`; `testzip` válido.
- Manifiesto: `damian.render`, `v0.10.12-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 21 settings y todas las claves coinciden con C++.
- PNG 128×128, 2,528 bytes, chunks IHDR/PLTE/tRNS/IDAT/IEND con CRC válidos e IDAT descomprimible; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- SO 381,976 bytes, ELF64 AArch64, SONAME `damian.render.android64.so`; SHA-256 `27a25ae2118341bf749b2a382e50369ea0b281b7737e328094516c7aa345725e`.
- La instalación y prueba física del pacing y del top-20 en Xiaomi siguen pendientes.


### Corrección del acumulador Draw Divide — primera ejecución host

La primera CI de v0.10.12 pasó manifest, recursos y paridad de 21 ajustes, pero el host test del pacer falló: se renderizaban más de 91 frames en la simulación 240→90 Hz. La causa fue comparar `accumulator + epsilon >= interval` y después aplicar `fmod(accumulator, interval)`; cuando el acumulador aún era ligeramente menor que el intervalo, el render ocurría sin consumir la fase. Se eliminó la tolerancia epsilon y ahora el render solo sucede cuando `accumulator >= interval`, después de lo cual se conserva el residuo. Repetir todas las pruebas y build.


## v0.10.13-beta.1 — mitigación de estática visual de Draw Divide

El usuario reportó estática tipo TV al pulsar durante gameplay y al interactuar con el menú de pausa. La revisión encontró que el pacing v0.10.12 usa el tiempo local medido entre llamadas a drawScene, no el delta real del director usado por Draw Divide original; la pausa se marca en onEnter y no antes de construir el menú; tampoco hay guardas en CCMenuItem::selected/unselected/activate ni en el método de input de gameplay.

La corrección usa getActualDeltaTime(), añade el gate puro drawDivideMaySkip, marca PauseLayer en customSetup y fuerza dibujos completos tras GJBaseGameLayer::handleButton (80 ms), CCMenuItem::selected/unselected (80 ms), activate (250 ms) y eventos de pausa (500 ms). Conserva el scheduler update + setNextScene() del upstream, y fuerza un dibujo completo tras una transición.

Se añade un test host del safety gate. CI, Android64, auditoría del paquete y confirmación física quedan pendientes.


### Fix de include Geode para el hook CCMenuItem

El primer build de v0.10.13 completó metadatos, recursos y 23 tests host, pero compilación Android64 falló con la aserción Geode "Modified class not recognized" para RenderMenuItem. El error requiere incluir explícitamente Geode/modify/CCMenuItem.hpp. Se añadió ese include y se debe repetir la build; el paquete no está listo mientras Android64 no termine correctamente.


## Revisión de seguridad del pacer — v0.10.14-beta.1

La revisión añade una garantía de presentación al rearmar Draw Divide: al iniciar una fase o detectar un cambio de refresco >= 0.1 Hz, el pacer limpia el acumulador y solicita un dibujo completo antes de comenzar a saltar ciclos. Esto cubre también los resets causados por interacción y pausa. El siguiente intervalo se mide desde ese dibujo completo.

La validación de entrada conserva el comportamiento fail-open ante delta o Hz no finitos, delta no positivo y refrescos fuera de 30–360 Hz. Los hitches mayores de cuatro intervalos siguen generando un dibujo inmediato. El ajuste Draw Divide permanece desactivado por defecto. Se añaden dos pruebas host y el total pasa de 23 a 25.

**Estado:** pendiente de CI/Android64, paquete, hashes y prueba física.


### Diagnóstico del primer intento CI v0.10.14

Run `50442050338`: metadata, PNG y los 21 ajustes pasaron. La compilación host falló porque las dos pruebas nuevas no estaban registradas en `main()`, provocando `-Werror=unused-function`. Se corrigió el registro; el build Android64 y la auditoría del paquete aún no se habían ejecutado.


## Auditoría del crash Android — CCMenuItem::unselected (2026-12-19)

El registro de Geode v6.1.0 en Android 13 / arm64-v8a señala SIGILL en `libcocos2dcpp.so + 0xd654e8`, con símbolo `cocos2d::CCMenuItem::unselected() + 0x0`. La pila muestra `CCMenuItemSprite::unselected() + 0x10` y un frame intermedio no simbolizado. En la fuente del mod estaba instalado `RenderMenuItem : CCMenuItem`, que interceptaba justamente `unselected()` y llamaba al original. La coincidencia convierte al hook global en sospechoso principal. `Faulty Mod: <Unknown>` no permite atribución absoluta, así que se requiere un retest sin Render y otro con v0.10.15.

La corrección elimina la modificación global CCMenuItem y su include, mantiene el gate de PauseLayer y el cooldown de GJBaseGameLayer, y añade un guard de CI para bloquear la reintroducción del hook. Build y validación de paquete pendientes.


## Actualización de versión/CI — v0.10.19-beta.1 (2026-12-19)

Se rastreó el informe de versiones antiguas hasta el flujo de compilación y los archivos de metadatos:
- El código del HUD usa `Mod::get()->getVersion().toVString()`; el rótulo no contiene una versión fija.
- Actions run `50524754639`, para el commit `cd95b4043e485d0d606bf804227e16b70c5578e3`, falló antes de iniciar las compilaciones de Android y Windows.
- `tools/validate_mod.py` buscaba `target_link_libraries(${PROJECT_NAME} PRIVATE user32)`, mientras que CMake ya usaba la sintaxis plain `target_link_libraries(${PROJECT_NAME} user32)`. El validador desactualizado bloqueó el build.
- Se prepara `v0.10.19-beta.1` con CMake `0.10.19`; ahora CI exige que el primer encabezado de About y Changelog sea la versión del manifiesto.
- Se conserva el ID `damian.render` y la compatibilidad declarada Android/Windows.

**Estado:** corrección fuente preparada; CI y artefacto combinado pendientes. No atribuir la versión nueva a una instalación sin comprobar el `mod.json` interno del `.geode` y confirmar su instalación.


## Corrección del validador — indentación CMake (2026-12-19)

Actions run `50525387392` falló en la validación de User32 porque la expresión regular inicial no admitía la indentación de cuatro espacios de la línea dentro del bloque `if (WIN32)`. El contenido de CMake era correcto; se amplió la expresión para aceptar espacios/tabs alrededor de la llamada, sin admitir la forma obsoleta con `PRIVATE`. El paquete v0.10.19-beta.1 continúa pendiente: esta ejecución no compiló ninguna plataforma.


## Port Windows x64 — error GLES2 y corrección (v0.10.20-beta.1; 2026-12-19)

Actions run `50525456605` para `v0.10.19-beta.1` terminó parcialmente:
- Android ARM64: éxito.
- Validación y pruebas host: éxito.
- Windows x64: falló compilando `src/renderer/RenderCapabilities.cpp` porque no existe `GLES2/gl2.h` en el runner Windows.
- La combinación no se ejecutó y no existe artefacto Android+Windows de esa ejecución.

Corrección preparada en `v0.10.20-beta.1`:
- El include GLES2 y las consultas `glGet*` se compilan solo con `__ANDROID__`.
- Windows dispone de un stub linkable que devuelve capacidades no disponibles; no se suponen ni se emulan funciones GLES en escritorio.
- El perfilador muestra el aviso Android-only en PC y conserva el resto de métricas.
- Se incorpora la compilación de `RenderCapabilities.cpp` a pruebas host y una prueba específica del stub, además de comprobaciones CI para el aislamiento de plataforma.

**Estado:** pendiente de validar por GitHub Actions y de probar en una instalación real de Geometry Dash para Windows. El paquete Android-only `v0.10.19-beta.1` sigue separado; no debe confundirse con la futura compilación combinada.


## Draw Divide — revisión de sincronización del reloj e input (v0.10.21-beta.1)

El reporte del tester indica estática gris al tocar, aceleración del juego y cambios de posición con Draw Divide. La revisión de `RenderDirector::drawScene` detectó dos fallos de sincronización: el pacer usaba `getActualDeltaTime()` en ciclos en los que no se ejecutaba el reloj nativo, y el scheduler reutilizaba `getDeltaTime()` sin recalcularlo por ciclo omitido. La corrección mide el intervalo monotónico entre entradas del hook y llama `CCDirector::calculateDeltaTime()` antes de cada actualización manual del scheduler. Además, `CCDirector::noteInput` fuerza un dibujo nativo completo y rearma el pacer durante 250 ms; gameplay input usa el mismo cooldown.

La opción Draw Divide vuelve a estar apagada por defecto. Esto es una protección de configuración, no una prueba de que el fallo esté resuelto. Pendientes: 30 pruebas host, Android ARM64, Windows x64, paquete combinado y retest físico con taps, mantener pulsado, pausa/reanudar y movimiento del jugador. No entregar ni recomendar la opción activada como probada hasta completar esas verificaciones.


### CI correction — validator pattern (v0.10.21-beta.1)

La primera ejecución Actions `50531667830` se detuvo en la validación porque la regla CI del pacer buscaba una secuencia literal de salto de línea demasiado estricta. El código del pacer usaba el intervalo monotónico correcto; se ajusta el validador para comprobar el argumento `frameMs / 1000.0` independientemente del formato de líneas. No hubo compilaciones ni paquete en esa ejecución.


## Suspensión de emergencia de Draw Divide — v0.10.22-beta.1 (2026-12-19)

**Nuevo comportamiento reportado:** con Draw Divide encendido, la pantalla se desplaza de lado a lado y regresa; al abrir la pausa aparece estática gris.

**Corrección aplicada:** la función `drawDivideMaySkip()` ahora falla cerrada siempre. Además, `refreshRuntimeSettings()` ignora el valor persistido del ajuste y fuerza el estado de ejecución a false; si Geode conserva true de una instalación anterior, el mod registra un aviso. La ruta de Director llama a `CCDirector::drawScene()` en cada ciclo; se elimina del hook toda la rama de frames omitidos y actualización manual de CCScheduler.

**Regresión cubierta:** el test host exige que no se omita un frame incluso si el usuario está en gameplay estable y el ajuste se solicita como true. El validador rechaza cualquier cambio que vuelva a permitir el gate, la actualización manual del scheduler o un default true.

**Límite:** esta es una suspensión para evitar las regresiones visuales, no una reparación definitiva del algoritmo de Draw Divide. La opción no debe reactivarse hasta diseñar y probar una ruta de presentación diferente.


### CI guard alignment — v0.10.22-beta.1

- Run `50534126123`: the first validator revision correctly rejected the retained manual scheduler branch. The branch was then removed from `RenderDirector::drawScene`, rather than left as unreachable code.
- Run `50534296970`: validation still required the previous monotonic pacer call in the Director hook. Since Draw Divide is suspended, that expectation was obsolete; it now rejects any active pacer call in the hook.
- Neither run reached the C++ tests or platform builds, and neither produced an installable artifact.

## Rediseño del sincronizador visual — v0.10.23-beta.1 (2026-12-19)

- `DisplaySyncPlanner.hpp` es un planificador puro separado del hook de dibujo; no opera sobre scheduler, delta del Director u objetos de gameplay.
- La detección Android/Windows admite 30–1000 Hz. El perfil automático utiliza objetivos `refreshHz / divisor entero`; perfiles fijos y personalizado calculan si generan cadencia fraccionaria.
- El modo personalizado admite 20–1000 FPS y nunca supera los Hz detectados. Esto calcula FPS objetivo; no modifica el refresco físico del monitor/teléfono.
- Cambios manuales de perfil y FPS personalizado se revierten hasta recibir confirmación mediante popup. Cancelar conserva el valor anterior.
- Se añaden pruebas host para 17 frecuencias, cambios adaptativos de divisor, objetivos manuales/no alineados y rangos inválidos.
- Draw Divide permanece fail-closed. No se reactiva la omisión de cuadros ni la actualización manual del scheduler.
- CI y el artefacto combinado Android64 + Windows x64 deben superar Actions. Las pruebas físicas de cámara, controles, velocidad/posición, pausa y reanudación siguen pendientes.


## Auditoría Draw Divide con replay de escena — v0.10.24-beta.1 (2026-12-19)

### Invariante de simulación

- RenderDirector::drawScene llama siempre a CCDirector::drawScene exactamente una vez.
- Se elimina toda ruta manual a CCScheduler::update y calculateDeltaTime.
- El motor mantiene su delta, update de scheduler, cambios de escena, notificaciones, contadores y presentación.
- No se omite el ciclo de juego ni se ralentiza directamente la física, colisiones o lectura de input.

### Invariante de presentación

- Solo se sustituye la visita del nodo raíz por una textura RGBA de la escena anterior.
- La captura se actualiza después de una visita raíz nativa completa y antes de los avisos del Director.
- El sprite de replay es opaco (GL_ONE, GL_ZERO) para no depender del alpha del framebuffer.
- Se sincroniza el binding de textura mediante ccGLBindTexture2D.
- Se comprueba el framebuffer predeterminado en Android y en Windows cuando la extensión FBO está disponible.

### Protección y límites

- Se excluyen escenas con transición, grid, invisibilidad, pausa o input reciente.
- Un cambio del tamaño del viewport invalida el caché antes de reproducirlo.
- Textura no válida, falta de captura y suspensión larga fuerzan dibujo completo.
- Se limita la captura a 16.7 MP; su coste de memoria puede alcanzar unos 64 MiB, además de la copia de imagen en cada reconstrucción visual.
- El toggle permanece apagado por defecto. El permiso guardado se asocia a la versión exacta; una actualización no hereda automáticamente el consentimiento previo.

### Pendiente

- CI debe validar fuente, tests host, Android ARM64, Windows x64 y el paquete combinado.
- Falta prueba física de rotación/resolución, orientación de la textura, cambio/recreación del contexto GL, shaders y FBO, cámara, jugador, input táctil, pausa, reanudación y transiciones.
- No anunciar Draw Divide como probado hasta superar esas pruebas físicas.


### Extensión de contexto GL y verificación de copia — v0.10.24-beta.1

- Se enlaza EGL explícitamente en Android y OpenGL32 en Windows para consultar el contexto actual y copiar texturas.
- Cada captura recuerda el EGLContext/HGLRC propietario. Al cambiar, Render invalida el nombre antiguo sin intentar eliminarlo en el contexto nuevo.
- El resultado de glCopyTexSubImage2D se comprueba mediante glGetError; ante error, no se marca la captura como lista y el siguiente frame vuelve a la escena nativa.
- Se eliminan las consultas glIsTexture por cada visita intermedia; la validación se conserva en la captura completa, reduciendo llamadas GL en el bucle de replay.
- El validador ahora comprueba la dependencia EGL/OpenGL, los encabezados específicos de Android, el contexto propietario y los siete tests puros del gate. La suite ejecuta 40 casos únicos según el registro de main.


### Error de integración del hook CCNode — v0.10.24-beta.1

- Actions run 98: validación de manifest/settings, PNG y 40 tests host pasaron.
- Android ARM64 compiló dependencias y fuentes previas, pero main.cpp falló en el nuevo hook RenderDrawDivideSceneNode porque Geode exige incluir explícitamente <Geode/modify/CCNode.hpp> para cada clase modificada.
- La corrección añade ese header y el validador comprueba su presencia antes de iniciar builds. No se produjo paquete de ese run; Windows no debe darse por aprobado.


## Build iOS ARM64 and merge validation — v0.10.25-beta.1 (2026-12-20)

### Official target and binary

- Adds Geode build action target iOS on macos-latest.
- Geode's iOS platform CMake selects ARM64, deployment target iOS 14.0, and suffix .ios.dylib.
- Combined package verification must require all three binary names: damian.render.android64.so, damian.render.dll, and damian.render.ios.dylib.
- mod.json.gd includes ios: 2.2091 beside Android and Windows 2.2091.

### Code isolation

- iOS includes TargetConditionals and OpenGLES ES2 headers so shared Cocos GL declarations compile. The cached-scene CCNode visit modifier and its version-consent state are excluded at compile time on Apple/iOS.
- The existing snapshot context identity is EGL on Android and WGL on Windows. There is no EAGL context owner in this build; therefore iOS forces Draw Divide off at load and rejects attempts to enable it.
- This guard is intentional. It prevents repeatedly attempting an unsupported texture capture and avoids implying that Draw Divide is available on iOS. The remaining Render code is compiled for the iOS target.

### Verification gates

- CI must compile all three targets, merge them, and verify the iOS dylib and gd.ios metadata.
- CI success is only a compile/package result. Device installation, Geode loading, HUD/menus, app lifecycle, graphics and runtime compatibility on iOS remain untested until physically confirmed.


## Candidate v0.10.25-beta.2 — compatibilidad del linker iOS

- Reemplazadas las cinco llamadas a CCMenuItemLabel::create(label,target,selector), cuyo símbolo no existe para iOS 2.2091. El helper crea un CCMenuItem base con target/selector y agrega el CCLabel como hijo; el tamaño del botón incluye la escala del texto y márgenes de toque.
- En Apple/iOS el filtro de la textura de ShaderLayer se configura con CCTexture2D::setAliasTexParameters o setAntiAliasTexParameters y actualiza m_antiAlias. En Android y Windows se conserva ShaderLayer::toggleAntiAlias.
- El validador comprueba que no queden llamadas CCMenuItemLabel::create, que el helper multiplataforma exista y que toggleAntiAlias solo quede en el bloque #else no-Apple.
- Se conserva Draw Divide desactivado por defecto en iOS. La captura de escena EGL/WGL no se declara compatible con EAGL.
- Esta corrección todavía requiere un run completo de validación, 40 tests, Android ARM64, Windows x64, iOS ARM64 y empaquetado de tres plataformas.

## Draw Divide — validación de geometría del snapshot (v0.10.26-beta.1)

- Hallazgo: la versión previa comparaba solamente ancho y alto del viewport. No detectaba cambios del origen X/Y ni del tamaño lógico de la ventana cuando las dimensiones físicas se mantenían.
- Cambio: `DrawDivideSnapshotGeometry` compara origen X/Y, ancho/alto físico y ancho/alto lógico. Los tamaños lógicos deben ser finitos y positivos; se toleran diferencias de redondeo de hasta 0.01 unidades.
- Integración: antes del replay y durante la captura se usa la misma comparación. Una diferencia libera la textura anterior, rearma el gate y obliga a presentar primero una escena nativa completa.
- Pruebas: dos casos host cubren origen, dimensiones físicas, tamaño lógico, datos inválidos y ruido de coma flotante. La suite pasa de 40 a 42 casos.
- Invariantes: cada ciclo sigue entrando una vez en `CCDirector::drawScene()`; no se añade actualización manual del scheduler ni se cambia la física. Draw Divide sigue fuera de iOS.
- Estado: CI y pruebas físicas Android/Windows pendientes. El ajuste sigue apagado por defecto y pide consentimiento para v0.10.26-beta.1.

## Auditoría del filtro conservador de quads degenerados — v0.10.51-beta.1 (2026-12-22)

- El clasificador es una condición suficiente: exige que las cuatro posiciones XYZ sean finitas y contengan como máximo dos posiciones distintas. Cualquier triángulo construido con ellas repite un punto y tiene área geométrica cero, sin depender de la diagonal.
- Se conservan quads con tres o cuatro posiciones distintas, datos no finitos, atlas dirty, shader no estándar, grid, sorting pendiente o estado no admitido. No se intenta detectar toda colinealidad.
- No se reescriben `m_pQuads`, índices, UV, VBO/EBO, textura, Z, shader ni blend. Los rangos conservan índices originales y orden.
- Seis pruebas host nuevas y guards del validador cubren ancho/alto cero, vértices repetidos, geometría que debe conservarse y coordenadas no finitas. Total registrado: 104.
- Validación de fuente y compilaciones Android ARM64, Windows x64 e iOS ARM64 pendientes del CI del nuevo commit. Las dos ejecuciones anteriores tuvieron jobs iOS cancelados sin runner macOS y no produjeron ZIP universal.
- Sin A/B real en el dispositivo, no se certifica ganancia FPS ni validación visual final.


## Auditoría de máscara de opacidad RGBA8 — v0.10.58-beta.1 (fase 2)

- La entrada debe ser RGBA8 con stride y byteCount explícitos. No deduce longitud de memoria mediante getters de tamaño de CCImage.
- Celdas 8×8; un solo alpha distinto de 255 invalida la celda. La región UV se amplía un texel y se comprueban todos los bloques tocados.
- Suma prefija de celdas no opacas, consulta rectangular O(1). Límites: dimensión 16.384 y 65.536 celdas; se validan dimensiones, stride y longitud antes de leer memoria.
- Requiere mipmaps desactivados, clamp-to-edge y huella de filtrado de hasta un texel; desconocidos rechazan la prueba.
- 11 pruebas host aisladas pasaron con C++20, -Wall, -Wextra y -Werror. CI debe ejecutar 156 casos y compilar Android/Windows/iOS.
- La máscara no está conectada al runtime ni demuestra shader/blend/clipping/orden/estabilidad. No habilita culling ni reactiva hooks suspendidos.


## Auditoría de empaquetado Android + Windows — v0.10.58-beta.1

- El objetivo de distribución de esta rama es Android ARM64 y Windows x64. Se elimina iOS de la matriz CI, del manifiesto gd y de las verificaciones de paquete.
- El ZIP universal mantiene Geode 5.11.2 / GD 2.2081 y Geode 6.1.0 / GD 2.2091; cada .geode se fusiona con Geode CLI desde los paquetes Android64 y Win64.
- El artefacto combinado Geode 6 verifica damian.render.android64.so, damian.render.dll, gd.android == 2.2091 y gd.win == 2.2091.
- No se debe anunciar compatibilidad iOS sin compilar e incluir damian.render.ios.dylib.
- Los builds Android ARM64 y Windows x64 de v0.10.58-beta.1 pasaron en CI; los nuevos empaquetadores deben confirmar ambos manifiestos y binarios antes de publicar los dos artefactos.


## Implementación y verificación de fase 3 — v0.10.59-beta.1 (2026-12-22)

### Fuente y gates de seguridad
- Commit de código: 7917db642bc9c23903d957b7c845f0b7603c5d1a en `render-v0.10.57-object-analysis`; producción `render` intacta.
- `CCTexture2D::initWithImage` registra solo imágenes con alpha, 8 bits por componente, textura resultante RGBA8888, datos presentes, dimensiones exactas y UV completas. Los formatos RGB, comprimidos, padded, sin datos o desconocidos fallan abierto.
- No se usa `CCImage::getDataLen()`: en Cocos devuelve width × height, no longitud en bytes. El código comprueba overflow y calcula RGBA como width × height × 4 después de validar formato y canal.
- La asociación es LRU fija de 16 entradas no propietarias: dirección del objeto + `CCObject::m_uID` + nombre GL + dimensiones + formato. No retiene `CCTexture2D`, no hace retain/release y no engancha destructores.
- Invalida al reinitializar por `initWithData`, PVR o ETC, y al liberar textura GL. Se consulta el sampler real con binding restaurado; solo nearest/linear, clamp-to-edge, no mipmaps, ningún sampler object enlazado y anisotropía ≤ 1.
- La fase 3 solo aporta evidencia de alpha de textura en diagnósticos. Shader/blend, clipping y estabilidad permanecen desconocidos; `safeHiddenQuads=0`, no se ocultan quads ni se omiten llamadas de dibujo.
- Se añadieron 16 regresiones host; total 172. La validación, tests, Android ARM64 y Windows x64 pasaron.

### CI y paquetes verificados
- Universal workflow run: 51211346228; combined Android+Windows workflow run: 51211346300. Ambos terminaron correctamente.
- Geode 5.11.2 / GD 2.2081: Android ARM64 + Windows x64.
- Geode 6.1.0 / GD 2.2091: Android ARM64 + Windows x64.
- ZIP universal: `Render-Universal-v0.10.59-beta.1.zip`, SHA-256 `2938da58cfdb3b87f27f0b548f7d67982d225c7d42e29940b22dc3b75d86ed93`.
- Paquete combinado: `Render-v0.10.59-beta.1-GD2.2091-Android-Windows.geode`, SHA-256 `594c95269f2f7230fbd619c2ca998e433c1e65da871df4eedb243740279c8bff`.
- Los manifiestos internos declaran solo Android/Windows. Se verificaron los miembros comprimidos Zstandard por descompresión, tamaños y CRC; Android es ELF AArch64 y Windows PE x86_64. No hay dylib iOS ni declaración `gd.ios`.
- La compilación CI no sustituye las pruebas de carga, vida útil y comportamiento en dispositivos reales. El incidente SIGILL Android sigue abierto hasta una retest del dispositivo afectado.


## 2026-12-22 — fase 4: auditoría de estado por batch

- SDK Geode 6.1.0 revisado para CCNode shader/grid, CCGLProgram y CCClippingNode; implementación de clipping consultada para identificar stencil/scissor y alpha-test del stencil.
- La captura usa solo el estado del draw nativo del mismo batch/frame. Sin grid y sin tests stencil/scissor/depth, coverage, alpha-test y color logic op es una condición conservadora, no equivalencia general para clipping activo.
- La regla de blending se limita a ADD y factores que, con source alpha 1 probado por vertex/texture alpha, anulan el destino en RGB y alpha. Estados desconocidos fallan cerrado.
- Snapshot no reutilizable entre frames; segunda llamada del mismo batch en el frame invalida el resultado.
- v0.10.60-beta.1; CI, paquetes y pruebas físicas pendientes de verificación.


### Captura acotada de fase 4

- `g_exactOverlapCaptureThisFrame` solo se activa cuando la ventana de informe de FPS alcanza 0,5 s y la captura de gameplay está activa.
- Las consultas de shader/blend/clipping se hacen después del draw nativo y se consumen en ese mismo ciclo de informe. En frames intermedios no hay consultas adicionales por batch.
