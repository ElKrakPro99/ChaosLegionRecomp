// src/debug/main_model_debugger.cpp
#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <string>

#include "entity/Entity.h"
#include "render/Renderer.h"

int main(int argc, char* argv[]) {
    std::string modelPath = (argc > 1) ? argv[1] : "model/cpc/p000.cpc";

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "[Debug] SDL_Init: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_CORE);

    SDL_Window* win = SDL_CreateWindow("Sieg - Chrome Test",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    if (!win) { std::cerr << SDL_GetError() << "\n"; return 1; }

    SDL_GLContext ctx = SDL_GL_CreateContext(win);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "[Debug] GLEW init failed\n";
        return 1;
    }

    Renderer renderer;
    if (!renderer.Init()) {
        std::cerr << "[Debug] Renderer::Init failed\n";
        return 1;
    }

    Entity player;
    player.position = glm::vec3(0, 0, 0);
    player.rotation = 0.0f;
    player.LoadModel(modelPath.c_str());

    if (player.numVertices == 0) {
        std::cerr << "[Debug] Modelo vacío. Path: " << modelPath << "\n";
        return 1;
    }

    player.BuildGPUResources();
    if (!player.gpuBuilt) {
        std::cerr << "[Debug] BuildGPUResources falló\n";
        return 1;
    }

    float angle = 0.0f;
    bool running = true;
    bool useChrome = false;   // ← EMPIEZA EN BASIC
    SDL_Event ev;

    std::cout << "[Debug] Controles:\n"
              << "  C = toggle chrome / basic\n"
              << "  SPACE = rotar\n"
              << "  ESC = salir\n";

    while (running) {
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (ev.key.keysym.sym == SDLK_SPACE) angle += 5.0f;
                if (ev.key.keysym.sym == SDLK_c) {
                    useChrome = !useChrome;
                    std::cout << "[Debug] Shader: "
                              << (useChrome ? "CHROME (vs_06+ps_06)" : "BASIC (vs_00+ps_basic)")
                              << "\n";
                }
            }
        }

        angle += 0.5f;
        player.rotation = angle;

        renderer.BeginFrame(1280, 720);

        glm::mat4 view = glm::lookAt(
            glm::vec3(0, 0, 20),     // ← cámara 20 unidades atrás (era 6)
            glm::vec3(0, -2, 0),     // ← mirar al centro del modelo (Y≈-2)
            glm::vec3(0, 1, 0));

        glm::mat4 proj = glm::perspective(
            glm::radians(45.0f),
            1280.0f / 720.0f,
            0.1f, 100.0f);

        if (useChrome) {
            renderer.RenderEntityChrome(player, view, proj);
        } else {
            renderer.RenderEntity(player, view, proj);
        }

        SDL_GL_SwapWindow(win);
    }

    renderer.Shutdown();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}