# Render — Geometry Dash Android

![Render cover](assets/render-cover.svg)

Mod experimental para Geometry Dash Android 2.2091 y Geode 6.0.0 (ARM64).

## v0.5.0 — detección de Hz y optimización adaptativa

- Conserva el render interno reducido de v0.4.0 y su fail-safe.
- Detecta la frecuencia activa de la pantalla Android mediante la vista Cocos del lanzador Geode.
- El HUD muestra los FPS medidos y los Hz detectados, por ejemplo: `FPS: 120 | 120Hz`.
- Añade una optimización adaptativa opcional para partículas. Si el juego queda por debajo del 90% de los Hz detectados durante 1.5 segundos, agrupa la simulación de partículas cada 2 fotogramas. Si recupera al menos el 97% de la frecuencia durante 3 segundos, restaura la simulación normal.
- La adaptación es conservadora, reversible y no cambia físicas, colisiones, hitboxes, controles, input ni temporización del nivel.

## Qué significa llegar a 120 FPS

Render no fuerza una frecuencia que el teléfono no tenga. El lanzador Android de Geode solicita la frecuencia máxima admitida por la pantalla; Render lee la frecuencia activa y adapta una parte de la carga de CPU cuando hace falta. Una pantalla de 90 Hz seguirá teniendo un objetivo de 90 Hz, mientras que un teléfono compatible con 120 Hz puede aspirar a 120 FPS si también tiene capacidad suficiente para sostenerlos.

El contador de Render es una estimación de fotogramas procesados por el motor, no una medición directa de los cuadros que el panel presenta físicamente. La detección de Hz depende de la clase Java del lanzador Geode. Si no está disponible, el HUD muestra `Hz:--` y la optimización adaptativa permanece inactiva.

## Activar resolución reducida

1. En Geode > Render, activa **Render interno reducido (experimental)**.
2. Comienza con **Resolución interna** en 0.50; 0.75 conserva más calidad y reduce menos píxeles.
3. Entra de nuevo al nivel para aplicar el cambio.
4. Comprueba el log de Geode para ver las dimensiones originales y reducidas.

0.50 representa la mitad del ancho y alto, aproximadamente una cuarta parte de los píxeles del render target. La imagen puede verse pixelada. El resultado depende del dispositivo, el nivel, la temperatura, la carga de CPU/GPU y la frecuencia elegida por Android.

## Activar optimización adaptativa de partículas

En Geode > Render, activa **Optimización adaptativa de partículas (experimental)**. Por defecto está apagada para no cambiar la apariencia del juego sin permiso. Cuando entra en acción, las partículas se actualizan cada dos fotogramas acumulando el delta de tiempo. Algunos efectos pueden verse menos fluidos. La función vuelve a la frecuencia manual cuando detecta estabilidad.

La optimización adaptativa reduce trabajo de simulación de partículas en CPU; no garantiza mejorar niveles limitados por GPU o por lógica del nivel. El ajuste manual **Frecuencia de simulación de partículas** siempre tiene prioridad cuando usa un intervalo mayor.

## Depurador y límites

El fail-safe de render interno valida punteros, textura, dimensiones, escala y asignación. Conserva temporalmente la textura original como respaldo durante las primeras visitas. Si falla la creación o una validación, desactiva el render interno reducido para la sesión y restaura la textura original cuando todavía es posible.

Un mod no puede capturar con seguridad todos los cierres nativos del proceso o fallos del driver/OpenGL. La función de render interno sigue siendo experimental y empieza apagada. No se garantiza una subida fija de FPS.

## Compatibilidad y alcance

- Geometry Dash Android 2.2091
- Geode 6.0.0
- Android64 / ARM64

No modifica físicas, colisiones, hitboxes, input, controles, progreso, récords ni partidas guardadas.
