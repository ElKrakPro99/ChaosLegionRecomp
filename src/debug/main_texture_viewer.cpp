#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <iostream>
#include <fstream>
#include "render/Texture.h"

// Variables globales del visor
float debugU = 0.0f;
float debugV = 0.0f;
float debugW = 0.01f;  // Ancho inicial (en UV)
float debugH = 0.01f;  // Alto inicial (en UV)
int atlasW = 0;
int atlasH = 0;
GLuint textureID = 0;

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    SDL_Window* window = SDL_CreateWindow("Texture Viewer - CCCM_08.tga",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, SDL_WINDOW_OPENGL);
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    glewExperimental = GL_TRUE;
    glewInit();

    glViewport(0, 0, 800, 600);
    glOrtho(0, 800, 600, 0, -1, 1);

    // Cargar textura
    textureID = LoadTGAEx("TIM/COCK/CCCM_08.tga", &atlasW, &atlasH);
    if (!textureID) {
        std::cerr << "No se pudo cargar la textura.\n";
        return 1;
    }

    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                float step = 0.01f;
                if (e.key.keysym.sym == SDLK_ESCAPE) running = false;
                
                // Mover rectángulo
                if (e.key.keysym.sym == SDLK_LEFT)  debugU -= step;
                if (e.key.keysym.sym == SDLK_RIGHT) debugU += step;
                if (e.key.keysym.sym == SDLK_UP)    debugV -= step;
                if (e.key.keysym.sym == SDLK_DOWN)  debugV += step;

                // Aumentar/Disminuir tamaño
                if (e.key.keysym.sym == SDLK_w) debugW += step;
                if (e.key.keysym.sym == SDLK_s) debugW -= step;
                if (e.key.keysym.sym == SDLK_e) debugH += step;
                if (e.key.keysym.sym == SDLK_d) debugH -= step;

                // Limites
                if (debugU < 0) debugU = 0;
                if (debugV < 0) debugV = 0;
                if (debugW < 0.001f) debugW = 0.001f;
                if (debugH < 0.001f) debugH = 0.001f;
                if (debugU + debugW > 1.0f) debugW = 1.0f - debugU;
                if (debugV + debugH > 1.0f) debugH = 1.0f - debugV;

                std::cout << "U=" << debugU << " V=" << debugV 
                          << " W=" << debugW << " H=" << debugH << "\n";
            }
        }

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, 800, 600, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // Dibujar textura completa
        glBindTexture(GL_TEXTURE_2D, textureID);
        glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(10, 10);
            glTexCoord2f(1, 0); glVertex2f(10 + atlasW, 10);
            glTexCoord2f(1, 1); glVertex2f(10 + atlasW, 10 + atlasH);
            glTexCoord2f(0, 1); glVertex2f(10, 10 + atlasH);
        glEnd();

        // Dibujar el rectángulo de selección
        glDisable(GL_TEXTURE_2D);
        glColor4f(1, 0, 0, 1);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
            glVertex2f(10 + debugU * atlasW, 10 + debugV * atlasH);
            glVertex2f(10 + (debugU + debugW) * atlasW, 10 + debugV * atlasH);
            glVertex2f(10 + (debugU + debugW) * atlasW, 10 + (debugV + debugH) * atlasH);
            glVertex2f(10 + debugU * atlasW, 10 + (debugV + debugH) * atlasH);
        glEnd();

        // Dibujar el recorte ampliado (en la parte derecha)
        float zoom = 6.0f;
        float dispX = 400.0f;
        float dispY = 100.0f;
        
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glColor4f(1, 1, 1, 1);
        
        glBegin(GL_QUADS);
            glTexCoord2f(debugU, debugV); glVertex2f(dispX, dispY);
            glTexCoord2f(debugU + debugW, debugV); glVertex2f(dispX + debugW * atlasW * zoom, dispY);
            glTexCoord2f(debugU + debugW, debugV + debugH); glVertex2f(dispX + debugW * atlasW * zoom, dispY + debugH * atlasH * zoom);
            glTexCoord2f(debugU, debugV + debugH); glVertex2f(dispX, dispY + debugH * atlasH * zoom);
        glEnd();

        SDL_GL_SwapWindow(window);
    }

    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}