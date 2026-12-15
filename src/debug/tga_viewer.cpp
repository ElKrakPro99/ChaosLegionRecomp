#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <algorithm>
#include "render/Texture.h"

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("TGA Viewer",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, SDL_WINDOW_OPENGL);
    SDL_GLContext ctx = SDL_GL_CreateContext(window);
    glewInit();

    // Recopilar todas las TGAs
    std::vector<std::string> tga_files;
    for (const auto& entry : std::filesystem::directory_iterator("extracted_tgas")) {
        if (entry.path().extension() == ".tga") {
            tga_files.push_back(entry.path().string());
        }
    }
    std::sort(tga_files.begin(), tga_files.end());

    if (tga_files.empty()) {
        std::cerr << "No hay TGAs en extracted_tgas/\n";
        return 1;
    }

    std::cout << "Encontradas " << tga_files.size() << " TGAs\n";

    // Cargar todas
    std::vector<GLuint> textures;
    for (const auto& path : tga_files) {
        GLuint tex = LoadTGA(path.c_str());
        if (tex) textures.push_back(tex);
        else textures.push_back(0);
    }

    int current = 0;
    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (e.key.keysym.sym == SDLK_RIGHT) {
                    current = (current + 1) % tga_files.size();
                    SDL_SetWindowTitle(window, ("TGA Viewer - " + tga_files[current]).c_str());
                }
                if (e.key.keysym.sym == SDLK_LEFT) {
                    current = (current - 1 + tga_files.size()) % tga_files.size();
                    SDL_SetWindowTitle(window, ("TGA Viewer - " + tga_files[current]).c_str());
                }
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, 800, 600, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glEnable(GL_TEXTURE_2D);

        // Dibujar TGA en el centro
        if (textures[current]) {
            glBindTexture(GL_TEXTURE_2D, textures[current]);
            glColor4f(1, 1, 1, 1);
            glBegin(GL_QUADS);
                glTexCoord2f(0, 0); glVertex2f(200, 100);
                glTexCoord2f(1, 0); glVertex2f(600, 100);
                glTexCoord2f(1, 1); glVertex2f(600, 500);
                glTexCoord2f(0, 1); glVertex2f(200, 500);
            glEnd();
        }

        SDL_GL_SwapWindow(window);
    }

    SDL_Quit();
    return 0;
}