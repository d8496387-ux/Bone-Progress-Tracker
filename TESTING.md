# Render v0.8.1-test.1 — Tester checklist

**Objetivo:** Geometry Dash Android 2.2.1 (2.2091), Geode 6.0.0, Android64.

1. Instala el archivo interno `damian.render.geode`.
2. Entra al mismo nivel/tramo donde la versión anterior cayó a 1 FPS.
3. Confirma que el HUD muestre FPS y DISPLAY.
4. Al superar 750 ms entre actualizaciones, el watchdog debe abrir la pausa.
5. El panel debe aparecer sobre el menú y mostrar el intervalo detectado y el umbral.
6. Usa Continuar y comprueba que no se active una pausa repetida durante 5 segundos.
7. Si hace falta, prueba el umbral ajustado entre 400 y 1500 ms.

Reporta si se abrió la pausa, el texto del diagnóstico y si el cubo/objetos necesarios siguen visibles. ULDM sigue siendo experimental.
