#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <GL/glew.h>
#include <string>
#include <memory>

#include "game/GameState.h"
#include "game/ItemSprite.h"
#include "game/Stage.h"
#include "game/Player.h"
#include "game/StageLoader.h"
#include "video/VideoPlayer.h"
#include "game/Hud.h"
#include "render/TextRenderer.h"
#include "render/StageRenderer.h"

struct SDL_Window;

class Game {
public:
    Game();
    ~Game();

    bool Init();
    void Run();
    void Shutdown();

    void SetState(GameState s) { state = s; }
    GameState GetState() const { return state; }

private:

    TextRenderer  textRenderer;
    StageRenderer stageRenderer;

    // ─── Update por estado ───
    void UpdateIntro(float dt);
    void UpdateTitle(float dt);
    void UpdateMainMenu(float dt);
    void UpdateDifficultySelect(float dt);
    void UpdateTutorialPrompt(float dt);
    void UpdateGameStartPrompt(float dt);
    void UpdatePrologue(float dt);
    void UpdateStageIntro(float dt);
    void UpdateGameplay(float dt);

    // ─── Render por estado ───
    void RenderIntro();
    void RenderTitle();
    void RenderMainMenu();
    void RenderDifficultySelect();
    void RenderTutorialPrompt();
    void RenderGameStartPrompt();
    void RenderPrologue();
    void RenderStageIntro();
    void RenderGameplay();

    // ─── Funciones auxiliares ───
    void DrawMouse();

    // ─── Miembros base ───
    GameState state { GameState::INTRO_VIDEO };
    bool running { false };
    SDL_Window* window { nullptr };
    void* glContext { nullptr };

    std::unique_ptr<Player> player;
    std::unique_ptr<Stage> currentStage;
    std::string currentStageID;

    VideoPlayer introVideo;
    VideoPlayer titleVideo;
    VideoPlayer prologueVideo;

    float timer { 0.0f };
    int menuSelection { 0 };

    Mix_Chunk* introAudio { nullptr };
    Mix_Chunk* titleAudio { nullptr };
    Mix_Chunk* sfxMove { nullptr };
    Mix_Chunk* sfxConfirm { nullptr };

    // ─── Variables del menú principal ───
    static constexpr int MENU_TOTAL = 7;
    int menuScroll { 0 };
    bool menuOptionEnabled[MENU_TOTAL] = {
        true, true, false, true, true, true, true
    };

    // ─── Variables para el flujo de New Game ───
    int difficultySelection { 1 };
    bool showTutorial { true };

    // ─── Texturas ───
    GLuint bgTex         { 0 };
    GLuint cursorTex     { 0 };
    GLuint pstTex        { 0 };
    GLuint menuWindowTex { 0 };
    GLuint menuBgTex     { 0 };
    GLuint mouseTex      { 0 };
    GLuint iconTex[7]    { 0 };
    GLuint iconSelTex[7] { 0 };

    Hud hud;

    float hudHpPercent { 1.0f };
    float hudSoulPercent { 1.0f };
    int hudExp { 0 };
    int hudHits { 0 };

    //item
    GLuint itemTex { 0 };
    std::vector<std::unique_ptr<ItemSprite>> items;

    // Añadir a la sección private:

    // MAP_SELECT
    int mapSelectCursor = 0;       // 0..13
    int mapSelectStage  = 1;       // 1..14 (selección actual)

    // Stage actual (para que GAMEPLAY sepa qué cargar)
    int currentStageId  = 0;       // 0..38 (G00..G38)
    int selectedDifficulty = 1;    // 0=EASY, 1=NORMAL, 2=HARD

    // Añadir las declaraciones de los handlers:
    void UpdateMapSelect(float dt);
    void RenderMapSelect();
};