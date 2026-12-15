#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <iostream>
#include <fstream>
#include <map>
#include "render/Texture.h"

std::map<char, std::pair<float, float>> letterMap;
char currentChar = 'A';
float debugU = 0.0f;
float debugV = 0.0f;
float debugW = 8.0f;
float debugH = 16.0f;
int atlasW = 0;
int atlasH = 0;
GLuint fontTex = 0;

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("UV Debugger - Mapeador de Letras",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 700, SDL_WINDOW_OPENGL);
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    glewExperimental = GL_TRUE;
    glewInit();

    fontTex = LoadTGAEx("TIM/COCK/CCFNT00.tga", &atlasW, &atlasH);
    if (!fontTex) return 1;

    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                float step = 1.0f;
                if (e.key.keysym.sym == SDLK_ESCAPE) running = false;
                
                // Mover recorte
                if (e.key.keysym.sym == SDLK_LEFT)  debugU -= step;
                if (e.key.keysym.sym == SDLK_RIGHT) debugU += step;
                if (e.key.keysym.sym == SDLK_UP)    debugV -= step;
                if (e.key.keysym.sym == SDLK_DOWN)  debugV += step;
                
                // Cambiar de letra
                if (e.key.keysym.sym == SDLK_n) { currentChar++; if (currentChar > 'Z') currentChar = 'A'; }
                if (e.key.keysym.sym == SDLK_p) { currentChar--; if (currentChar < 'A') currentChar = 'Z'; }

                // Guardar coordenada
                if (e.key.keysym.sym == SDLK_RETURN) {
                    letterMap[currentChar] = {debugU, debugV};
                    std::cout << "Guardado: " << currentChar << " -> U=" << debugU << " V=" << debugV << "\n";
                    
                    // Volcar a archivo
                    std::ofstream out("font_map.txt");
                    for (auto& pair : letterMap) {
                        out << pair.first << " " << pair.second.first << " " << pair.second.second << "\n";
                    }
                    out.close();
                }

                if (debugU < 0) debugU = 0;
                if (debugV < 0) debugV = 0;
            }
        }

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, 800, 700, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // Dibujar textura completa
        glBindTexture(GL_TEXTURE_2D, fontTex);
        glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(10, 10);
            glTexCoord2f(1, 0); glVertex2f(10 + atlasW, 10);
            glTexCoord2f(1, 1); glVertex2f(10 + atlasW, 10 + atlasH);
            glTexCoord2f(0, 1); glVertex2f(10, 10 + atlasH);
        glEnd();

        // Recuadro de selección
        glDisable(GL_TEXTURE_2D);
        glColor4f(1, 0, 0, 1);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
            glVertex2f(10 + debugU, 10 + debugV);
            glVertex2f(10 + debugU + debugW, 10 + debugV);
            glVertex2f(10 + debugU + debugW, 10 + debugV + debugH);
            glVertex2f(10 + debugU, 10 + debugV + debugH);
        glEnd();

        // Recorte ampliado
        float zoom = 6.0f;
        float dispX = 400.0f;
        float dispY = 100.0f;
        
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, fontTex);
        glColor4f(1, 1, 1, 1);
        
        float u1 = debugU / atlasW;
        float v1 = debugV / atlasH;
        float u2 = (debugU + debugW) / atlasW;
        float v2 = (debugV + debugH) / atlasH;

        glBegin(GL_QUADS);
            glTexCoord2f(u1, v1); glVertex2f(dispX, dispY);
            glTexCoord2f(u2, v1); glVertex2f(dispX + debugW * zoom, dispY);
            glTexCoord2f(u2, v2); glVertex2f(dispX + debugW * zoom, dispY + debugH * zoom);
            glTexCoord2f(u1, v2); glVertex2f(dispX, dispY + debugH * zoom);
        glEnd();

        // Instrucciones en pantalla (consola es suficiente por ahora)
        std::cout << "\rLetra actual: " << currentChar 
                  << " | U=" << debugU << " V=" << debugV 
                  << " | [N]ext [P]rev [ENTER]Guardar" << std::flush;

        SDL_GL_SwapWindow(window);
    }

    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}