# Smooth Frames

Mod de [Geode](https://geode-sdk.org) para Geometry Dash que renderiza a más FPS e **interpola** la posición entre ticks de física, para un movimiento más suave.

> ⚠️ No probado en el juego todavía. Puede requerir ajustes de nombres de miembros según tu versión de GD/Geode.

## Cómo funciona
La física corre a un paso fijo (`1 / TPS`). En cada frame se muestra una posición intermedia entre el tick anterior y el actual (retraso visual máximo de un tick). El offset se deshace antes del siguiente tick, así que la física no se ve afectada.

## Limitaciones
- Con un monitor de 60 Hz apenas se nota la diferencia.
- No es frame generation de GPU (como Lossless Scaling o AFMF).
- Solo interpola jugador 1, jugador 2 y cámara en X.
- No lo combines con otros mods de TPS bypass.

## Compilar
Requisitos: [Geode SDK y CLI](https://docs.geode-sdk.org/getting-started/).
```bash
geode build
```
O sube el repo a GitHub: el workflow de `.github/workflows/build.yml` compila para Windows y Android.

## Antes de publicar
1. Cambia `tunombre` en `mod.json`, `LICENSE` y `repository`.
2. Revisa que el ID sea único (`usuario.smooth-frames`).

## Licencia
MIT
