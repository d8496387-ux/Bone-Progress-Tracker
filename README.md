# Render TESTER — Geometry Dash Android

**Versión de prueba: v0.8.0-test.1**

Mod experimental para Geometry Dash Android 2.2.1 (2.2091), Geode 6.0.0 y Android64/ARM64.

## ULDM — sacrificar efectos por FPS

ULDM usa el Low Detail Mode nativo de Geometry Dash. Activa temporalmente el indicador LDM del nivel, habilita Extra LDM y omite partículas. Geometry Dash filtra los objetos que el creador marcó **High Detail** durante la carga.

No se recorre cada objeto en cada fotograma ni se instala un hook global de `GameObject::visit()`. El cubo, el jugador, los objetos normales y la interfaz permanecen en la ruta nativa. Un creador puede marcar objetos especiales como High Detail; por eso el modo es experimental.

ULDM se omite en niveles Platformer para proteger checkpoints. La casilla LDM original del nivel se restaura al salir y no se guarda como preferencia permanente.

## Medición y depuración

- FPS calculados con contador de fotogramas Cocos y reloj monotónico, mostrados con un decimal.
- DISPLAY Hz representa la frecuencia nominal del modo de pantalla activo de Android, no FPS desbloqueados.
- Tiempo de fotograma actual, promedio de la ventana y pico observado.
- Contadores aproximados de actualizaciones y dibujos de partículas.
- Menú de pausa con diagnóstico de ULDM, ShaderLayer y pausa automática.

## Pausa automática por lag crítico

Por defecto, Render pausa la partida cuando detecta un intervalo entre fotogramas superior a 750 ms, después de un margen inicial de 3 segundos. El umbral puede ajustarse entre 400 y 1500 ms o desactivarse.

La pausa solo puede ejecutarse cuando el hilo del juego vuelve a procesar un fotograma; no puede interrumpir un bloqueo que todavía no haya devuelto el control al motor.

## Pruebas

1. Instala el archivo interno **damian.render.geode**.
2. Compara Peaceful con ULDM apagado y los mismos ajustes.
3. Activa ULDM y vuelve a entrar al nivel.
4. Comprueba que el cubo y los objetos normales sigan visibles y que solo se omita detalle marcado High Detail.
5. Si se activa la pausa, revisa el panel Render Debug.
6. Desactiva ULDM/pausa automática si ves objetos necesarios ausentes, cierres o pausas falsas.

## Compatibilidad

- Geometry Dash Android 2.2091
- Geode 6.0.0
- Android64 / ARM64

No se garantiza una cifra fija de FPS. El beneficio depende del nivel y de cuántos objetos High Detail tenga marcados el creador.
