#pragma once

enum class GameState {
    INTRO_VIDEO,
    TITLE,
    MAIN_MENU,
    DIFFICULTY_SELECT,   // NEW GAME -> elegir dificultad
    TUTORIAL_PROMPT,     // Preguntar si quiere tutorial
    GAME_START_PROMPT,   // "GAME START" / "EXIT"
    PROLOGUE_VIDEO,      // Reproducir PROLOGUE.mpg
    STAGE_INTRO,         // Animación de cámara y Sieg
    GAMEPLAY,             // Juego en sí
    MAP_SELECT
};
