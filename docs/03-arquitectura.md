# Arquitectura del Port - Chaos Legion

## Capas
1. **Game Loop (SDL2):** eventos, update, render.
2. **Máquina de estados (GameState):** INTRO, TITLE, MENU, GAMEPLAY, etc.
3. **Entidades:** Player, Enemy, Legion, ItemSprite.
4. **Recursos:** TGA (texturas), OGG/WAV (audio), MPG/M1V (vídeo), JSON (config).
5. **Render:** OpenGL (legacy, sin shaders modernos).

## Estructura de clases
- `Game`: máquina de estados, loop, recursos globales.
- `Player`: movimiento, colisiones, stats, modelo (Entity).
- `Entity`: parser .cpc (parcial), render de puntos/triángulos.
- `ItemSprite`: billboard 2D con rotación y brillo.
- `Hud`: barras de vida/alma, iconos, texto.
- `Stage`: enemigos, puertas, triggers, colliders.
- `Texture`: cargador TGA (tipo 1,2,3,10).
- `VideoPlayer`: decodificador FFmpeg.

## Dependencias
- SDL2, SDL2_mixer, OpenGL, GLEW, GLM, FFmpeg, nlohmann-json, CMake.
