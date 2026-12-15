#include "game/Game.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <GL/glew.h>
#include <GL/glu.h>
#include <iostream>
#include <cmath>
#include <cstdio>
#include "render/Texture.h"
#include "game/StageLoader.h"

Game::Game() {}
Game::~Game() {}

bool Game::Init() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        std::cerr << "[Game] Error SDL_Init: " << SDL_GetError() << "\n";
        return false;
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cerr << "[Game] Error SDL_mixer: " << Mix_GetError() << "\n";
        return false;
    }

    window = SDL_CreateWindow("Chaos Legion Port (Linux)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        800, 600, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    if (!window) return false;

    glContext = SDL_GL_CreateContext(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return false;

    glViewport(0, 0, 800, 600);
    glClearColor(0, 0, 0, 1);

    // Cursor del ratón
    Uint8 emptyPixel[4] = {0, 0, 0, 0};
    SDL_Surface* emptySurf = SDL_CreateRGBSurfaceFrom(emptyPixel, 1, 1, 32, 4,
        0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    SDL_Cursor* emptyCursor = SDL_CreateColorCursor(emptySurf, 0, 0);
    SDL_SetCursor(emptyCursor);
    SDL_FreeSurface(emptySurf);

    SDL_Surface* surf = SDL_LoadBMP("assets/mouse.bmp");
    if (surf) {
        glGenTextures(1, &mouseTex);
        glBindTexture(GL_TEXTURE_2D, mouseTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, surf->w, surf->h, 0,
                     GL_BGRA, GL_UNSIGNED_BYTE, surf->pixels);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        SDL_FreeSurface(surf);
    }

    bgTex = LoadTGA("TIM/TITLE/TITLEBG.tga");
    cursorTex = LoadTGA("TIM/TITLE/TITCURSOR.tga");
    pstTex = LoadTGA("TIM/TITLE/PSTBUTTON.tga");

    if (!textRenderer.LoadFont("TIM/COCK/CCFNT00.tga")) {
        std::cerr << "[Game] No se pudo cargar CCFNT00.tga\n";
    }

    menuBgTex = LoadTGA("TIM/MC/MCBG_A.tga");
    menuWindowTex = LoadTGA("TIM/MC/MWINDOW.tga");

    for (int i = 0; i < 7; i++) {
        char path[64];
        snprintf(path, sizeof(path), "TIM/MC/SICON%02d.tga", i + 1);
        iconTex[i] = LoadTGA(path);
        snprintf(path, sizeof(path), "TIM/MC/SICON%02d.tga", i + 8);
        iconSelTex[i] = LoadTGA(path);
    }

    sfxMove = Mix_LoadWAV("assets/sound/se/co_20.wav");
    sfxConfirm = Mix_LoadWAV("assets/sound/se/sy_com.wav");
    introAudio = Mix_LoadWAV("assets/CAPROGO.wav");

    if (!introVideo.Open("MOVIE/CAPROGO.mpg")) {
        state = GameState::TITLE;
    } else {
        state = GameState::INTRO_VIDEO;
    }

    if (!titleVideo.Open("MOVIE/TITLE.m1v")) {
        std::cerr << "[Game] No se pudo abrir el vídeo del título\n";
    }

    hud.Load();
    itemTex = LoadTGA("model/CLUSTER/item.tga");

    return true;
}

void Game::Run() {
    running = true;
    SDL_Event e;
    Uint32 lastTime = SDL_GetTicks();

    while (running) {
        Uint32 now = SDL_GetTicks();
        float dt = (now - lastTime) / 1000.0f;
        lastTime = now;
        if (dt > 0.1f) dt = 0.1f;

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;

            if (state == GameState::GAMEPLAY && player) {
                if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                    bool pressed = (e.type == SDL_KEYDOWN);
                    if (e.key.keysym.sym == SDLK_w) player->inputMask = pressed ? (player->inputMask | 0x01) : (player->inputMask & ~0x01);
                    if (e.key.keysym.sym == SDLK_s) player->inputMask = pressed ? (player->inputMask | 0x02) : (player->inputMask & ~0x02);
                    if (e.key.keysym.sym == SDLK_a) player->inputMask = pressed ? (player->inputMask | 0x04) : (player->inputMask & ~0x04);
                    if (e.key.keysym.sym == SDLK_d) player->inputMask = pressed ? (player->inputMask | 0x08) : (player->inputMask & ~0x08);
                }
            }

            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                if (state == GameState::MAIN_MENU) running = false;
                else if (state == GameState::MAP_SELECT ||
                         state == GameState::DIFFICULTY_SELECT ||
                         state == GameState::TUTORIAL_PROMPT ||
                         state == GameState::GAME_START_PROMPT) {
                    state = GameState::MAIN_MENU;
                } else {
                    state = GameState::TITLE;
                }
            }
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        switch (state) {
            case GameState::INTRO_VIDEO:     UpdateIntro(dt);           RenderIntro();           break;
            case GameState::TITLE:           UpdateTitle(dt);           RenderTitle();           break;
            case GameState::MAIN_MENU:       UpdateMainMenu(dt);        RenderMainMenu();        break;
            case GameState::DIFFICULTY_SELECT: UpdateDifficultySelect(dt); RenderDifficultySelect(); break;
            case GameState::TUTORIAL_PROMPT: UpdateTutorialPrompt(dt);  RenderTutorialPrompt();  break;
            case GameState::GAME_START_PROMPT: UpdateGameStartPrompt(dt); RenderGameStartPrompt(); break;
            case GameState::PROLOGUE_VIDEO:  UpdatePrologue(dt);        RenderPrologue();        break;
            case GameState::STAGE_INTRO:     UpdateStageIntro(dt);      RenderStageIntro();      break;
            case GameState::GAMEPLAY:        UpdateGameplay(dt);        RenderGameplay();        break;
            case GameState::MAP_SELECT:      UpdateMapSelect(dt);       RenderMapSelect();       break;
        }

        SDL_GL_SwapWindow(window);
    }
}

void Game::Shutdown() {
    textRenderer.Shutdown();
    if (introAudio) Mix_FreeChunk(introAudio);
    if (sfxMove) Mix_FreeChunk(sfxMove);
    if (sfxConfirm) Mix_FreeChunk(sfxConfirm);
    introVideo.Close();
    titleVideo.Close();
    if (bgTex) glDeleteTextures(1, &bgTex);
    if (cursorTex) glDeleteTextures(1, &cursorTex);
    if (pstTex) glDeleteTextures(1, &pstTex);
    if (menuBgTex) glDeleteTextures(1, &menuBgTex);
    if (menuWindowTex) glDeleteTextures(1, &menuWindowTex);
    if (mouseTex) glDeleteTextures(1, &mouseTex);
    for (int i = 0; i < 7; i++) {
        if (iconTex[i]) glDeleteTextures(1, &iconTex[i]);
        if (iconSelTex[i]) glDeleteTextures(1, &iconSelTex[i]);
    }
    hud.Shutdown();
    SDL_SetCursor(SDL_GetDefaultCursor());
    Mix_CloseAudio();
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

// ─── INTRO ───
void Game::UpdateIntro(float dt) {
    static bool introAudioPlayed = false;
    if (!introAudioPlayed && introAudio) {
        Mix_PlayChannel(-1, introAudio, 0);
        introAudioPlayed = true;
    }

    if (!introVideo.Update(dt)) {
        introVideo.Close();
        if (introAudio) Mix_HaltChannel(-1);
        state = GameState::TITLE;
    } else {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_KEYDOWN && (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_KP_ENTER)) {
                introVideo.Close();
                if (introAudio) Mix_HaltChannel(-1);
                state = GameState::TITLE;
                return;
            }
        }
    }
}

void Game::RenderIntro() {
    introVideo.Render();
    DrawMouse();
}

// ─── TITLE ───
void Game::UpdateTitle(float dt) {
    timer += dt;
    if (!titleVideo.Update(dt)) {
        titleVideo.Close();
        titleVideo.Open("MOVIE/TITLE.m1v");
    }
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_KEYDOWN && (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_KP_ENTER)) {
            state = GameState::MAIN_MENU;
            menuSelection = 0;
            timer = 0.0f;
            return;
        }
    }
}

void Game::RenderTitle() {
    if (titleVideo.GetWidth() > 0) {
        titleVideo.Render();
    } else if (bgTex) {
        glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, 800, 600, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, bgTex); glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(0, 0);
            glTexCoord2f(1, 0); glVertex2f(800, 0);
            glTexCoord2f(1, 1); glVertex2f(800, 600);
            glTexCoord2f(0, 1); glVertex2f(0, 600);
        glEnd();
    }
    DrawMouse();
}

// ─── MAIN MENU ───
void Game::UpdateMainMenu(float dt) {
    timer += dt;
    if (!titleVideo.Update(dt)) {
        titleVideo.Close();
        titleVideo.Open("MOVIE/TITLE.m1v");
    }

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_UP) {
                int prev = menuSelection;
                menuSelection = (menuSelection - 1 + MENU_TOTAL) % MENU_TOTAL;
                while (!menuOptionEnabled[menuSelection]) {
                    menuSelection = (menuSelection - 1 + MENU_TOTAL) % MENU_TOTAL;
                    if (menuSelection == prev) break;
                }
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_DOWN) {
                int prev = menuSelection;
                menuSelection = (menuSelection + 1) % MENU_TOTAL;
                while (!menuOptionEnabled[menuSelection]) {
                    menuSelection = (menuSelection + 1) % MENU_TOTAL;
                    if (menuSelection == prev) break;
                }
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_KP_ENTER) {
                if (sfxConfirm) Mix_PlayChannel(-1, sfxConfirm, 0);
                switch (menuSelection) {
                    case 0: // NEW GAME
                        state = GameState::DIFFICULTY_SELECT;
                        difficultySelection = 1;  // NORMAL por defecto
                        break;
                    case 1: // LOAD GAME
                        state = GameState::MAP_SELECT;
                        mapSelectCursor = 0;
                        mapSelectStage = 1;
                        break;
                    case 2: // CONTINUE (disabled por ahora)
                        break;
                    case 3: // OPTIONS
                        std::cout << "[Menu] OPTIONS (stub)\n";
                        break;
                    case 4: // EXTRA
                        std::cout << "[Menu] EXTRA (stub)\n";
                        break;
                    case 5: // MAP SELECT
                        state = GameState::MAP_SELECT;
                        mapSelectCursor = 0;
                        mapSelectStage = 1;
                        break;
                    case 6: // QUIT GAME
                        running = false;
                        break;
                }
            }
        }
    }
}

void Game::RenderMainMenu() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 800, 600, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (titleVideo.GetWidth() > 0) {
        titleVideo.Render();
    }

    // Degradado oscuro
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.0f, 0.0f, 0.0f, 0.4f);
    glBegin(GL_QUADS);
        glVertex2f(200, 280);
        glVertex2f(600, 280);
        glVertex2f(600, 460);
        glVertex2f(200, 460);
    glEnd();

    // Opciones
    const char* options[MENU_TOTAL] = {
        "NEW GAME", "LOAD GAME", "CONTINUE", "OPTIONS",
        "EXTRA", "MAP SELECT", "QUIT GAME"
    };

    for (int i = 0; i < MENU_TOTAL; i++) {
        float y = 320.0f + i * 24.0f;

        SDL_Color col;
        if (i == menuSelection) {
            col = {255, 200, 0, 255};
        } else if (!menuOptionEnabled[i]) {
            col = {100, 100, 100, 255};
        } else {
            col = {255, 255, 255, 255};
        }

        textRenderer.Draw(options[i], 300.0f, y, col, false);
    }

    DrawMouse();
}

// ─── DIFFICULTY SELECT ───
void Game::UpdateDifficultySelect(float dt) {
    timer += dt;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_UP) {
                difficultySelection = (difficultySelection - 1 + 3) % 3;
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_DOWN) {
                difficultySelection = (difficultySelection + 1) % 3;
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_RETURN) {
                if (sfxConfirm) Mix_PlayChannel(-1, sfxConfirm, 0);
                selectedDifficulty = difficultySelection;
                state = GameState::TUTORIAL_PROMPT;
                showTutorial = true;
            }
        }
    }
}

void Game::RenderDifficultySelect() {
    if (titleVideo.GetWidth() > 0) titleVideo.Render();

    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 0.7f);
    glBegin(GL_QUADS);
        glVertex2f(250, 220); glVertex2f(550, 220);
        glVertex2f(550, 400); glVertex2f(250, 400);
    glEnd();

    textRenderer.Draw("DIFFICULTY", 320.0f, 240.0f, {255, 255, 100, 255}, false);

    const char* diffs[3] = { "EASY", "NORMAL", "HARD" };
    for (int i = 0; i < 3; i++) {
        SDL_Color col = (i == difficultySelection) ? SDL_Color{255, 200, 0, 255}
                                                    : SDL_Color{255, 255, 255, 255};
        textRenderer.Draw(diffs[i], 380.0f, 280.0f + i * 24.0f, col, false);
    }

    DrawMouse();
}

// ─── TUTORIAL PROMPT ───
void Game::UpdateTutorialPrompt(float dt) {
    timer += dt;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_LEFT) {
                showTutorial = true;
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_RIGHT) {
                showTutorial = false;
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_RETURN) {
                if (sfxConfirm) Mix_PlayChannel(-1, sfxConfirm, 0);
                state = GameState::GAME_START_PROMPT;
            }
        }
    }
}

void Game::RenderTutorialPrompt() {
    if (titleVideo.GetWidth() > 0) titleVideo.Render();

    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 0.7f);
    glBegin(GL_QUADS);
        glVertex2f(250, 250); glVertex2f(550, 250);
        glVertex2f(550, 380); glVertex2f(250, 380);
    glEnd();

    textRenderer.Draw("DO YOU WANT TUTORIAL?", 290.0f, 270.0f, {255, 255, 100, 255}, false);
    textRenderer.Draw("YES", 320.0f, 320.0f,
                      showTutorial ? SDL_Color{255, 200, 0, 255} : SDL_Color{200, 200, 200, 255}, false);
    textRenderer.Draw("NO", 460.0f, 320.0f,
                      !showTutorial ? SDL_Color{255, 200, 0, 255} : SDL_Color{200, 200, 200, 255}, false);

    DrawMouse();
}

// ─── GAME START PROMPT ───
void Game::UpdateGameStartPrompt(float dt) {
    timer += dt;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_UP || e.key.keysym.sym == SDLK_DOWN) {
                // Alterna entre GAME START y EXIT (usamos difficultySelection como cursor)
                difficultySelection = (difficultySelection == 0) ? 1 : 0;
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_RETURN) {
                if (sfxConfirm) Mix_PlayChannel(-1, sfxConfirm, 0);
                if (difficultySelection == 0) {
                    state = GameState::PROLOGUE_VIDEO;
                } else {
                    state = GameState::MAIN_MENU;
                }
            }
        }
    }
}

void Game::RenderGameStartPrompt() {
    if (titleVideo.GetWidth() > 0) titleVideo.Render();

    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 0.7f);
    glBegin(GL_QUADS);
        glVertex2f(280, 260); glVertex2f(520, 260);
        glVertex2f(520, 360); glVertex2f(280, 360);
    glEnd();

    SDL_Color colStart = (difficultySelection == 0) ? SDL_Color{255, 200, 0, 255}
                                                     : SDL_Color{255, 255, 255, 255};
    SDL_Color colExit  = (difficultySelection == 1) ? SDL_Color{255, 200, 0, 255}
                                                     : SDL_Color{255, 255, 255, 255};

    textRenderer.Draw("GAME START", 340.0f, 280.0f, colStart, false);
    textRenderer.Draw("EXIT",       340.0f, 320.0f, colExit,  false);

    DrawMouse();
}

// ─── PROLOGUE ───
void Game::UpdatePrologue(float dt) {
    // El vídeo de prólogo no existe en el port (no hay PROLOGUE.mpg).
    // Saltamos directo a STAGE_INTRO tras un breve fade.
    timer += dt;
    if (timer > 1.0f) {
        state = GameState::STAGE_INTRO;
        timer = 0.0f;
    }
}

void Game::RenderPrologue() {
    // Placeholder: negro con texto
    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 1);
    glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(800, 0);
        glVertex2f(800, 600); glVertex2f(0, 600);
    glEnd();

    textRenderer.Draw("PROLOGUE...", 330.0f, 290.0f, {200, 200, 200, 255}, false);
    DrawMouse();
}

// ─── STAGE INTRO ───
void Game::UpdateStageIntro(float dt) {
    timer += dt;
    // Después de 3 segundos, empieza el gameplay
    if (timer > 3.0f) {
        state = GameState::GAMEPLAY;
        timer = 0.0f;
    }
}

void Game::RenderStageIntro() {
    // Placeholder: negro con texto "STAGE 1"
    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 1);
    glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(800, 0);
        glVertex2f(800, 600); glVertex2f(0, 600);
    glEnd();

    char buf[64];
    snprintf(buf, sizeof(buf), "STAGE %d", currentStageId + 1);
    textRenderer.Draw(buf, 340.0f, 290.0f, {255, 255, 200, 255}, false);
    DrawMouse();
}

// ─── MAP SELECT ───
void Game::UpdateMapSelect(float dt) {
    timer += dt;

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_UP) {
                mapSelectCursor = (mapSelectCursor - 1 + 14) % 14;
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_DOWN) {
                mapSelectCursor = (mapSelectCursor + 1) % 14;
                if (sfxMove) Mix_PlayChannel(-1, sfxMove, 0);
            } else if (e.key.keysym.sym == SDLK_RETURN) {
                if (sfxConfirm) Mix_PlayChannel(-1, sfxConfirm, 0);
                mapSelectStage = mapSelectCursor + 1;   // 1..14
                currentStageId = mapSelectCursor;       // 0..13 (G00..G13)
                state = GameState::GAMEPLAY;
            }
        }
    }
}

void Game::RenderMapSelect() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 800, 600, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (titleVideo.GetWidth() > 0) {
        titleVideo.Render();
    }

    // Panel oscuro
    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 0.85f);
    glBegin(GL_QUADS);
        glVertex2f(100, 60); glVertex2f(700, 60);
        glVertex2f(700, 560); glVertex2f(100, 560);
    glEnd();

    textRenderer.Draw("STAGE SELECT", 320.0f, 70.0f, {255, 255, 100, 255}, false);

    // Lista de 14 stages
    for (int i = 0; i < 14; i++) {
        char buf[64];
        // El original muestra "STAGE%d" + time + score
        // Placeholder: por ahora sin datos de save
        snprintf(buf, sizeof(buf), "STAGE%d      ---'--'--  -----", i + 1);

        SDL_Color col = (i == mapSelectCursor)
            ? SDL_Color{255, 200, 0, 255}
            : SDL_Color{200, 200, 200, 255};

        textRenderer.Draw(buf, 140.0f, 110.0f + i * 28.0f, col, false);
    }

    textRenderer.Draw("ENTER = PLAY   ESC = BACK", 260.0f, 520.0f,
                      {150, 150, 150, 255}, false);

    DrawMouse();
}

// ─── GAMEPLAY ───
void Game::UpdateGameplay(float dt) {
    if (!currentStage) {
        currentStage = std::make_unique<Stage>("stage01");
        currentStage->SetStageIndex(currentStageId);

        StageLoader loader;
        loader.Load(currentStageId, *currentStage, &textRenderer);

        CollisionBox floor;
        floor.min = glm::vec3(-2000, -10.0f, -2000);
        floor.max = glm::vec3( 2000,   0.0f,  2000);
        currentStage->AddCollider(floor);

        if (!player) {
            player = std::make_unique<Player>();
            player->OnSpawn(0, 0, 0);
            player->GetModel()->LoadModel("model/cpc/p000.cpc");
            player->SetHP(1000); player->SetHPMax(1000);
        }
    }

    if (player) {
        player->Update(dt, currentStage.get());
        hudHpPercent = (float)player->GetHP() / player->GetHPMax();
    }

    if (currentStage) {
        currentStage->Update(dt);
    }
}

void Game::RenderGameplay() {
    glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, 800.0f / 600.0f, 0.1f, 5000.0f);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (player) {
        glm::vec3 p = player->GetPosition();
        gluLookAt(p.x, p.y + 6.0f, p.z + 14.0f,
          p.x, p.y + 2.0f, p.z,
          0, 1, 0);
    }

    glEnable(GL_DEPTH_TEST);
    if (currentStage) currentStage->Render();
    if (player) player->Render();
    glDisable(GL_DEPTH_TEST);

    hud.Render(hudHpPercent, hudSoulPercent, 1, true, hudExp, hudHits, textRenderer);
    DrawMouse();
}

void Game::DrawMouse() {
    if (!mouseTex) return;

    int mx, my;
    SDL_GetMouseState(&mx, &my);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 800, 600, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindTexture(GL_TEXTURE_2D, mouseTex);
    glColor4f(1, 1, 1, 1);

    float w = 32.0f, h = 32.0f;

    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(mx, my);
        glTexCoord2f(1, 0); glVertex2f(mx + w, my);
        glTexCoord2f(1, 1); glVertex2f(mx + w, my + h);
        glTexCoord2f(0, 1); glVertex2f(mx, my + h);
    glEnd();
}