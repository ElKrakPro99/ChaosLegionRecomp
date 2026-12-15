#include "render/TextRenderer.h"
#include "render/Texture.h"
#include <cstring>
#include <iostream>

// Coordenadas UV de A-Z extraídas manualmente con DebugUV
// (hardcodeadas, como en el original)
static const struct { float u, v; } kLetterCoords[26] = {
    {12, 63}, {22, 63}, {32, 63}, {42, 63}, {52, 63}, {62, 63},
    {72, 64}, {82, 64}, {92, 64}, {101, 64}, {112, 63}, {122, 63},
    {132, 63}, {142, 63}, {152, 63}, {2, 79}, {12, 79}, {22, 79},
    {32, 79}, {42, 79}, {52, 79}, {62, 79}, {72, 80}, {82, 80},
    {92, 80}, {102, 80}
};

TextRenderer::~TextRenderer() { Shutdown(); }

bool TextRenderer::LoadFont(const char* path) {
    Shutdown();
    fontTex_ = LoadTGAEx(path, &fontAtlasW_, &fontAtlasH_);
    if (!fontTex_) {
        std::cerr << "[TextRenderer] No se pudo cargar fuente: " << path << "\n";
        return false;
    }
    std::cout << "[TextRenderer] Fuente cargada: " << fontAtlasW_ << "x" << fontAtlasH_ << "\n";
    return true;
}

void TextRenderer::Shutdown() {
    if (fontTex_) { glDeleteTextures(1, &fontTex_); fontTex_ = 0; }
}

void TextRenderer::Draw(const std::string& text, float x, float y,
                        unsigned char r, unsigned char g, unsigned char b,
                        bool centered) {
    SDL_Color c = {r, g, b, 255};
    Draw(text, x, y, c, centered);
}

void TextRenderer::Draw(const std::string& text, float x, float y,
                        SDL_Color color, bool centered) {
    if (!fontTex_ || fontAtlasW_ == 0) return;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fontTex_);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f);

    const float texelW = 1.0f / (float)fontAtlasW_;
    const float texelH = 1.0f / (float)fontAtlasH_;

    // Ancho total si va centrado
    if (centered) {
        float totalW = 0.0f;
        for (char c : text) {
            totalW += (c == ' ') ? CELL_W * 0.5f : CELL_W;
        }
        x -= totalW * 0.5f;
    }

    for (char c : text) {
        if (c == ' ') { x += CELL_W * 0.5f; continue; }

        float u, v;
        if (c >= 'A' && c <= 'Z') {
            u = kLetterCoords[c - 'A'].u;
            v = kLetterCoords[c - 'A'].v;
        } else if (c >= '0' && c <= '9') {
            u = 12 + (c - '0') * 10;
            v = 47;
        } else {
            u = 12 + (c % 15) * 10;
            v = 47 + (c / 15) * 16;
        }

        float tx = u * texelW;
        float ty = v * texelH;
        float tw = CELL_W * texelW;
        float th = GLYPH_H * texelH;

        glBegin(GL_QUADS);
            glTexCoord2f(tx, ty);           glVertex2f(x, y);
            glTexCoord2f(tx + tw, ty);      glVertex2f(x + CELL_W, y);
            glTexCoord2f(tx + tw, ty + th); glVertex2f(x + CELL_W, y + GLYPH_H);
            glTexCoord2f(tx, ty + th);      glVertex2f(x, y + GLYPH_H);
        glEnd();

        x += CELL_W;
    }
}