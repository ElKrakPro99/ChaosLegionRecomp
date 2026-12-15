#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>
#include "render/Texture.h"

struct VertexUV { float u, v; };

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("UV Selector - Sieg",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1000, 600, SDL_WINDOW_OPENGL);
    SDL_GLContext ctx = SDL_GL_CreateContext(window);
    glewInit();

    GLuint tex = LoadTGA("extracted_tgas/p000.tga");
    if (!tex) return 1;

    std::ifstream file("model/cpc/p000.cpc", std::ios::binary);
    file.seekg(0, std::ios::end);
    long fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<uint8_t> data(fileSize);
    file.read(reinterpret_cast<char*>(data.data()), fileSize);

    uint32_t hdrSize = *reinterpret_cast<uint32_t*>(&data[0x10]);
    uint32_t b1Size  = *reinterpret_cast<uint32_t*>(&data[0x14]);
    uint32_t b2Size  = *reinterpret_cast<uint32_t*>(&data[0x18]);
    uint32_t b3Size  = *reinterpret_cast<uint32_t*>(&data[0x1C]);
    uint32_t b4Size  = *reinterpret_cast<uint32_t*>(&data[0x20]);
    uint32_t b5Start = hdrSize + b1Size + b2Size + b3Size + b4Size;

    const uint32_t VERTS_OFFSET = 0x367D4;
    const uint32_t VERTS_COUNT = 4092;
    const uint32_t VERTS_STRIDE = 0x58;
    const uint32_t IDX_OFFSET = 0x8E674;
    const uint32_t IDX_COUNT = 12978;

    std::vector<float> positions(VERTS_COUNT * 3);
    std::vector<VertexUV> uvs(VERTS_COUNT);
    for (uint32_t i = 0; i < VERTS_COUNT; i++) {
        size_t p = b5Start + VERTS_OFFSET + i * VERTS_STRIDE;
        if (p + 88 > data.size()) break;
        memcpy(&positions[i*3+0], &data[p + 0x00], 4);
        memcpy(&positions[i*3+1], &data[p + 0x04], 4);
        memcpy(&positions[i*3+2], &data[p + 0x08], 4);
        memcpy(&uvs[i].u, &data[p + 0x1C], 4);
        memcpy(&uvs[i].v, &data[p + 0x20], 4);
    }

    std::vector<uint16_t> indices;
    for (uint32_t i = 0; i < IDX_COUNT; i++) {
        size_t p = b5Start + IDX_OFFSET + i * 2;
        if (p + 2 > data.size()) break;
        uint16_t idx; memcpy(&idx, &data[p], 2);
        indices.push_back(idx);
    }

    // Región de selección
    float u0 = 0.0f, v0 = 0.0f, u1 = 0.2f, v1 = 0.2f;
    float step = 0.01f;
    int mode = 0;

    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (e.key.keysym.sym == SDLK_m) mode = (mode + 1) % 3;

                if (mode == 0 || mode == 1) {
                    if (e.key.keysym.sym == SDLK_LEFT)  { u0 -= step; u1 -= step; }
                    if (e.key.keysym.sym == SDLK_RIGHT) { u0 += step; u1 += step; }
                    if (e.key.keysym.sym == SDLK_UP)    { v0 -= step; v1 -= step; }
                    if (e.key.keysym.sym == SDLK_DOWN)  { v0 += step; v1 += step; }
                    if (e.key.keysym.sym == SDLK_w) u1 += step;
                    if (e.key.keysym.sym == SDLK_s) u1 -= step;
                    if (e.key.keysym.sym == SDLK_e) v1 += step;
                    if (e.key.keysym.sym == SDLK_d) v1 -= step;
                    if (u0 < 0) u0 = 0;
                    if (v0 < 0) v0 = 0;
                    if (u1 > 1) u1 = 1;
                    if (v1 > 1) v1 = 1;
                    if (u1 < u0+0.01f) u1 = u0+0.01f;
                    if (v1 < v0+0.01f) v1 = v0+0.01f;
                }
                std::cout << "Modo " << mode << " | Región U=["<<u0<<","<<u1<<"] V=["<<v0<<","<<v1<<"]\n";
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (mode == 0) {
            // MODE 0: textura + rectángulo
            glMatrixMode(GL_PROJECTION); glLoadIdentity();
            glOrtho(0, 1000, 600, 0, -1, 1);
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();
            glDisable(GL_DEPTH_TEST);

            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, tex);
            glColor4f(1,1,1,1);
            glBegin(GL_QUADS);
                glTexCoord2f(0,0); glVertex2f(0,0);
                glTexCoord2f(1,0); glVertex2f(512,0);
                glTexCoord2f(1,1); glVertex2f(512,512);
                glTexCoord2f(0,1); glVertex2f(0,512);
            glEnd();

            glDisable(GL_TEXTURE_2D);
            glColor4f(0,1,0,1);
            glLineWidth(2.0f);
            glBegin(GL_LINE_LOOP);
                glVertex2f(u0*512, v0*512);
                glVertex2f(u1*512, v0*512);
                glVertex2f(u1*512, v1*512);
                glVertex2f(u0*512, v1*512);
            glEnd();
        }
        else if (mode == 1) {
            // MODE 1: preview de la región
            glMatrixMode(GL_PROJECTION); glLoadIdentity();
            glOrtho(0, 1000, 600, 0, -1, 1);
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();
            glDisable(GL_DEPTH_TEST);

            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, tex);
            glColor4f(1,1,1,1);
            glBegin(GL_QUADS);
                glTexCoord2f(u0, v0); glVertex2f(100, 50);
                glTexCoord2f(u1, v0); glVertex2f(900, 50);
                glTexCoord2f(u1, v1); glVertex2f(900, 550);
                glTexCoord2f(u0, v1); glVertex2f(100, 550);
            glEnd();
        }
        else {
            // MODE 2: modelo 3D (solo vértices, sin textura)
            glMatrixMode(GL_PROJECTION); glLoadIdentity();
            glOrtho(-15, 15, -15, 15, -100, 100);
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();

            glTranslatef(0, 0, -50);
            glRotatef(180.0f, 0, 1, 0);
            glRotatef(180.0f, 1, 0, 0);

            static float cx = 0, cy = 0, cz = 0;
            static bool centroCalculado = false;
            if (!centroCalculado) {
                float sx = 0, sy = 0, sz = 0;
                for (int i = 0; i < VERTS_COUNT; i++) {
                    sx += positions[i*3+0];
                    sy += positions[i*3+1];
                    sz += positions[i*3+2];
                }
                cx = sx / VERTS_COUNT;
                cy = sy / VERTS_COUNT;
                cz = sz / VERTS_COUNT;
                centroCalculado = true;
                std::cout << "Centro del modelo: (" << cx << ", " << cy << ", " << cz << ")\n";
            }

            glEnable(GL_DEPTH_TEST);
            glDisable(GL_TEXTURE_2D);

            // 1. Dibujar el cuerpo en verde (puntos)
            glPointSize(2.0f);
            glColor4f(0.0f, 1.0f, 0.0f, 1);
            glBegin(GL_POINTS);
            for (uint32_t i = 0; i < VERTS_COUNT; i++) {
                glVertex3f(positions[i*3+0]-cx, positions[i*3+1]-cy, positions[i*3+2]-cz);
            }
            glEnd();

            // 2. Dibujar en rojo los vértices cuya UV está dentro de la región
            glPointSize(6.0f);
            glColor4f(1.0f, 0.0f, 0.0f, 1);
            glBegin(GL_POINTS);
            for (uint32_t i = 0; i < VERTS_COUNT; i++) {
                if (uvs[i].u >= u0 && uvs[i].u <= u1 && uvs[i].v >= v0 && uvs[i].v <= v1) {
                    glVertex3f(positions[i*3+0]-cx, positions[i*3+1]-cy, positions[i*3+2]-cz);
                }
            }
            glEnd();

            glDisable(GL_DEPTH_TEST);
        }

        SDL_GL_SwapWindow(window);
    }

    SDL_Quit();
    return 0;
}