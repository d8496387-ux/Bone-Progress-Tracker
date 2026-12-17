# Render — Geometry Dash Android

Mod experimental para Geometry Dash Android 2.2091 y Geode 6.0.0 (ARM64).

## v0.6.0 — identificación y perfiles automáticos

- Lee localmente la marca, el modelo, la marca comercial y el identificador de hardware expuestos por Android.
- Estima la gama del dispositivo usando RAM física y cantidad de núcleos disponibles. La clasificación es orientativa; no es una prueba de rendimiento de la GPU.
- Añade perfiles Automático, Gama baja, Gama media, Gama alta y Manual.
- Añade dos prioridades: **Estabilidad sin caídas** y **Máxima potencia**.
- Muestra el modelo y el perfil activo en el HUD y registra las capacidades detectadas en el log de Geode.
- Mantiene el render interno reducido con su fail-safe y conserva los controles manuales.

## Perfiles

**Automático** elige una gama estimada según memoria y núcleos: menos de 4 GiB de RAM o hasta 4 núcleos disponibles se clasifica como gama baja; entre 4 y 7 GiB o hasta 6 núcleos, como gama media; por encima de esos umbrales, como gama alta. Si no se pueden leer esos datos, usa gama media como punto de partida.

**Estabilidad sin caídas** comienza con un ajuste visual más conservador. Si los FPS quedan por debajo del 90% de los Hz detectados durante tres muestras consecutivas, aumenta gradualmente el intervalo de actualización de partículas. Cuando se recupera al menos el 97% durante seis muestras, vuelve a reducirlo gradualmente. El cambio tiene límites y no modifica físicas, colisiones, hitboxes ni input.

**Máxima potencia** aplica una escala interna menor, topes de partículas más bajos y una simulación menos frecuente para priorizar FPS. Puede pixelar más la imagen y hacer que algunos efectos sean menos fluidos. No garantiza una frecuencia concreta.

**Manual** respeta los valores manuales de resolución interna, límite y frecuencia de partículas, además del interruptor de optimización adaptativa.

## Render interno reducido

1. En Geode > Render, activa **Render interno reducido (experimental)**.
2. En Automático, Render elige la escala según la gama y prioridad seleccionadas.
3. El perfil Manual permite controlar **Resolución interna** directamente.
4. Entra de nuevo al nivel para aplicar el cambio.

La función sigue apagada por defecto. El fail-safe valida punteros, textura, dimensiones, escala y asignación; conserva temporalmente la textura original como respaldo. Si falla una validación, restaura la textura original cuando es posible y desactiva la función durante esa sesión.

## Identificación y privacidad

La marca, el modelo, RAM y núcleos se leen en el propio teléfono y se usan solo para seleccionar el perfil y mostrar información local. Render no envía esos datos a ningún servidor.

Los nombres de modelo y los recursos de hardware no predicen perfectamente el rendimiento: diferentes variantes del mismo teléfono pueden usar chips, controladores, temperaturas y límites de energía distintos. Por eso el perfil es un punto inicial y el gobernador de estabilidad responde al comportamiento observado durante el juego.

## Compatibilidad y límites

- Geometry Dash Android 2.2091
- Geode 6.0.0
- Android64 / ARM64

El contador de FPS mide fotogramas procesados por el motor; no es una medición directa de los cuadros presentados por el panel. Un mod no puede capturar con seguridad todos los cierres nativos o fallos del driver/OpenGL. Las mejoras dependen del dispositivo, el nivel, la temperatura, el estado energético y si el cuello de botella está en CPU o GPU.
