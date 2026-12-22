# Build Render — Android ARM64 + Windows x64 + iOS ARM64

## Versión y plataformas

- Mod ID: damian.render
- Versión candidata: v0.10.44-beta.1
- Geode SDK: 6.1.0
- Geometry Dash: 2.2091 para Android, Windows e iOS
- Rama: render
- Salida: un único damian.render.geode con:
  - damian.render.android64.so
  - damian.render.dll
  - damian.render.ios.dylib

## Reglas de versión y metadatos

1. Lee RENDER_CONTINUITY.md y RENDER_AUDIT_2026-12-18.md antes de editar metadatos, empaquetado o instalación.
2. mod.json.version debe usar la gramática Geode vX.Y.Z o los sufijos -alpha.N, -beta.N, -prerelease.N; no uses -test.
3. Mantén mod.json.geode exactamente en 6.1.0, sin prefijo v.
4. La versión base de CMakeLists.txt debe coincidir con mod.json.version.
5. mod.json.gd debe declarar android, win e ios como 2.2091.
6. Las 26 claves de ajustes deben coincidir con el código; valida tipos, valores predeterminados, rangos y listas one-of.
7. Los primeros encabezados de versión de about.md y changelog.md deben coincidir con el manifiesto.
8. Valida el logo PNG: firma, dimensiones 128×128, CRC de todos los chunks e IDAT descomprimible.

## Dependencias de plataforma

- Android: JNI, EGL y GLES2 quedan aislados con __ANDROID__; CMake enlaza EGL.
- Windows: Win32 y OpenGL se aíslan con _WIN32; CMake enlaza user32 y opengl32.
- iOS: compila con el target oficial iOS en macos-latest; usa TargetConditionals.h y OpenGLES/ES2. Geode SDK añade los frameworks de plataforma, incluido OpenGLES, y fija deployment target iOS 14.0. El hook de replay de CCNode se excluye del binario iOS.
- Draw Divide: activo solo con consentimiento en Android/Windows. En iOS el toggle queda forzado a desactivado, porque aún no hay implementación de identidad EAGL ni pruebas de captura.

## GitHub Actions

1. Valida manifiesto, versión, claves, guardas de plataforma y PNG.
2. Ejecuta los tests host C++20 con warnings como errores.
3. Compila Android ARM64 en Ubuntu, Windows x64 en Windows e iOS ARM64 en macOS mediante geode-sdk/build-geode-mod@main.
4. Cada job usa combine: true; el job final ejecuta geode-sdk/build-geode-mod/combine@main.
5. Verifica que el .geode contenga las tres bibliotecas y que mod.json anuncie las tres plataformas en GD 2.2091.
6. Sube el artefacto Render-v0.10.44-beta.1-Android64-Win64-iOS.

## Auditoría y entrega

- Usa solo el artefacto asociado al commit exacto que terminó Actions con éxito.
- Comprueba ZIP exterior e interior, mod.json, las tres bibliotecas, nombre/SONAME de ELF Android, DLL Windows, Mach-O ARM64 iOS, PNG CRC/IDAT y SHA-256.
- Entrega el .geode combinado, no el ZIP exterior de Actions.
- Compilar iOS no demuestra instalación, carga ni funcionamiento en iPhone/iPad. No afirmar prueba física sin evidencia del usuario.

## Límites de Render

El replay visual de Draw Divide no debe cambiar el scheduler, delta, entrada, físicas ni colisiones. En Android/Windows se conserva una llamada nativa a CCDirector::drawScene() por ciclo. En iOS, Draw Divide queda deshabilitado hasta portar y probar la captura EAGL.

RenderCore sigue siendo un analizador en sombra; sus ahorros teóricos no representan fusiones reales de draw calls.
