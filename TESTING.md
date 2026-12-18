# Render v0.7.2-test.1 — Tester checklist

**Objetivo:** Geometry Dash Android 2.2.1 (2.2091), Geode 6.0.0, ARM64.

## Cambio principal
Se retiró el hook global de `GameObject::visit()` de la prueba anterior debido al reporte de 1 FPS en Peaceful. Esta versión vuelve a la ruta de dibujo nativa de Geometry Dash y conserva las funciones previas del mod.

## Prueba
- Confirma que Geode identifica el mod como `damian.render`.
- Abre Peaceful y anota los FPS con los mismos ajustes que usaste en 0.7.1-test.2.
- Compara también un nivel conocido y una sección equivalente.
- Revisa que HUD, perfiles y ajustes de partículas sigan apareciendo.
- No actives ajustes experimentales de resolución interna durante la primera comparación.

## Reporte
Incluye modelo del teléfono, versión de Android, versiones de GD/Geode, FPS en Peaceful y en otra sección, y si hubo parpadeos, cierres o congelamientos.

Esta es una versión tester. El objetivo de esta compilación es eliminar la regresión del culling; no se afirma que asegure 90 FPS en cualquier nivel.
