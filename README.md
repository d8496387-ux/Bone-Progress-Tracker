# Render TESTER — Geometry Dash Android

**Versión de prueba: v0.7.1-test.1**

Mod experimental para Geometry Dash Android 2.2.1 (2.2091), Geode v6.0.0 y ARM64.

Esta compilación es exclusivamente para testers. Corrige el formato del manifiesto Geode y refuerza la verificación del paquete Android64. La función de culling continúa desactivada por defecto y no debe considerarse una versión estable.

## v0.7.1-test.1 — Corrección de paquete y prueba de culling

- Añade una prueba limitada a objetos decorativos primarios marcados por Geometry Dash.
- Solo omite el recorrido de dibujo si el objeto completo queda detrás del borde izquierdo visible, con un margen de seguridad.
- Conserva el procesamiento nativo de visibilidad de Geometry Dash antes de calcular el área visible.
- No usa setVisible(false), no pausa nodos ni altera actualizaciones, triggers, físicas, hitboxes, colisiones o controles.
- Excluye triggers, objetos de gameplay, elementos de interfaz, decoración secundaria y objetos con partículas o hijos animados.
- La función se puede activar y desactivar desde Geode y viene apagada por defecto.
- No incorpora todavía culling de partículas ni de otros tipos de objetos.

## Cómo probar v0.7.1-test.1

1. Instala esta compilación TESTER y conserva la posibilidad de volver a 0.6.0.
2. En Geode > Render TESTER, activa **Culling de decoración detrás de cámara (TESTER)**.
3. Entra a Peaceful y juega una sección comparable con la opción apagada; anota los FPS y observa la decoración.
4. Repite la misma sección con la opción activada y compara los resultados.
5. Comprueba que ningún objeto delante del jugador desaparezca, que la decoración reaparezca al volver a entrar en pantalla y que el nivel siga funcionando igual.
6. Si aparecen objetos ausentes, parpadeos, errores visuales o cierres, desactiva la opción y reporta el problema.

### Datos útiles para el reporte

- Modelo del teléfono y versión de Android.
- Versión de Geometry Dash y Geode.
- Nivel y sección probada.
- FPS aproximados con la opción apagada y encendida.
- Si viste objetos delante del jugador desaparecer, decoración que no reaparece, parpadeo o cierre.

## Versiones y alcance

La siguiente versión tester podrá ampliar la prueba a decoración secundaria solo después de revisar los reportes de esta versión. Las partículas y otros tipos de objetos tendrán pruebas separadas para reducir el riesgo y poder localizar regresiones.

## Funciones heredadas de 0.6.0

Render conserva los perfiles automáticos, el HUD, el límite de partículas existente y el render interno reducido con su fail-safe. Esas funciones no se han ampliado en esta versión.

## Compatibilidad

- Geometry Dash Android 2.2091
- Geode v6.0.0
- Android64 / ARM64

No se garantiza alcanzar 90 FPS en todos los niveles o dispositivos. El resultado depende del hardware, la temperatura, los controladores y el tipo de carga del nivel.
