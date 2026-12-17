# Render — Geometry Dash Android

![Render cover](assets/render-cover.svg)

Mod experimental para Geometry Dash Android 2.2091 y Geode 6.0.0 (ARM64).

## v0.4.0 — port Android de render interno reducido

- Conserva el contador FPS y el optimizador de partículas de v0.3.0.
- Interviene en el `ShaderLayer::visit()` virtual, después de que el juego haya creado su textura original. No usa la dirección de Windows de `setupShader()`.
- Sustituye la textura intermedia por una más pequeña, conservando su proporción.
- Cambia el filtro de textura a nearest para una imagen pixelada.
- Ajusta las dimensiones y el factor de escala que ShaderLayer usa al dibujar y comprobar la textura.
- Añade validación de dimensiones, textura, sprite, escala y asignación.
- Mantiene la textura original durante las primeras visitas como respaldo. Si una validación falla en esa ventana, restaura la original y apaga el ajuste en Geode.
- Si falla la creación o la verificación inicial, el interruptor se desactiva y la ruta original del juego queda activa.

## Activar la resolución reducida

1. En Geode > Render, activa **Render interno reducido (experimental)**.
2. Deja **Resolución interna** en 0.50 para la primera prueba.
3. Entra de nuevo al nivel.
4. Comprueba que el log de Geode muestre `Render shader RT: ... -> ...`.
5. Compara el mismo tramo con el ajuste apagado.

0.50 representa la mitad de ancho y alto, aproximadamente una cuarta parte de los píxeles del render target. La imagen se verá más pixelada. No se garantiza una mejora si el límite está en CPU, lógica del nivel, temperatura o frecuencia de pantalla.

## Depurador y límites

El fail-safe comprueba punteros disponibles, textura, dimensiones, escala, y que la textura del sprite coincida con la del nuevo render target. Conserva temporalmente una referencia al target original para deshacer un fallo temprano. Si no puede crear o validar el reemplazo, desactiva el ajuste para el resto de la sesión y cambia el interruptor de Geode a apagado.

Un mod no puede capturar de forma segura todos los cierres nativos del proceso o fallos del driver/OpenGL. Por eso esta versión empieza con la función apagada: actívala manualmente y prueba primero 0.50. El fail-safe reduce riesgos de estado inválido, pero no puede garantizar protección ante un fallo nativo inesperado.

## Compatibilidad y alcance

- Geometry Dash Android 2.2091
- Geode 6.0.0
- Android64 / ARM64

No modifica físicas, colisiones, hitboxes, controles, temporización, input, progreso ni récords. El render interno reducido afecta la apariencia de los efectos de shader y puede cambiar cómo se ven pixelate, split-screen y motion blur.
