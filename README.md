# Render — Geometry Dash (Android + Windows)

**Versión candidata: `v0.10.21-beta.1`**

**Compatibilidad objetivo:** Geode 6.1.0 · Geometry Dash 2.2091 · Android ARM64 (`arm64-v8a`) y Windows x64 (`Win64`).

## Paquete

El flujo de GitHub Actions compila ambas plataformas y combina las bibliotecas en un solo archivo `damian.render.geode`. Usa ese mismo paquete en Android o en Windows; Geode selecciona la biblioteca correspondiente a la plataforma. La compilación Android no se elimina ni se reemplaza por la de PC.

## Actualización

- Mantén el ID `damian.render`; cambiarlo crearía otra instalación y otra configuración.
- Comprueba la fila **Versión** de Geode después de instalar. Debe mostrar `v0.10.21-beta.1`.
- Si Geode conserva una copia antigua, reinstala el paquete combinado del mismo ID. No instales paquetes Android-only y Windows-only con el mismo ID uno encima del otro.
- Los ajustes ya guardados pueden conservar valores anteriores: revisa Draw Divide y el perfil seleccionado después de actualizar. La nueva configuración predeterminada mantiene Draw Divide apagado.

## Draw Divide y optimización

Draw Divide mide cada intervalo con un reloj monotónico. En los ciclos omitidos actualiza primero el delta real del Director y luego el scheduler, para que la simulación no reutilice el tiempo del último dibujo. Cualquier entrada táctil/teclado, pausa o transición fuerza un dibujo nativo completo. La opción queda desactivada por defecto hasta completar el retest físico; si se activa, los perfiles permiten objetivos de hasta 60/45/30 FPS.

RenderCore sigue siendo un analizador en sombra: sus candidatos y ahorros teóricos no se presentan como fusiones reales de draw calls.

## Compatibilidad de plataforma

- Android conserva la lectura JNI del dispositivo y los Hz de pantalla.
- Windows x64 usa las APIs Win32 para consultar CPU, RAM y la frecuencia del monitor donde está el juego; el código de Android no se compila en Windows.
- La versión de escritorio no es un port de Android recompilado sin cambios: el acceso a las funciones específicas del sistema se separó por plataforma.

## Mantenimiento

- La versión del HUD se obtiene de los metadatos del mod cargado por Geode.
- Mantén sincronizados `mod.json`, `CMakeLists.txt`, `about.md` y `changelog.md`.
- CI comprueba el manifiesto, las claves de ajustes, la imagen PNG, las pruebas host y los builds Android64/Win64.
- Un build correcto no sustituye las pruebas en dispositivos y equipos reales.

Consulta [RENDER_CONTINUITY.md](RENDER_CONTINUITY.md) para el historial técnico.

## Diferencias de diagnóstico por plataforma

- Android mantiene el inventario del contexto GLES2 (GPU, límites y extensiones).
- Windows x64 compila el mismo RenderCore y las métricas del mod, pero no invoca el sondeo GLES2; el panel indica que ese diagnóstico es exclusivo de Android.
- Esto no sustituye el renderer nativo ni afirma fusiones reales de draw calls. El planner continúa siendo diagnóstico sombra.
