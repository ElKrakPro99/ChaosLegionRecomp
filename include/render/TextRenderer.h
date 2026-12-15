#pragma once
#include <GL/glew.h>
#include <SDL2/SDL.h>
#include <string>

/**
 * Renderizador de texto bitmap.
 * Encapsula la fuente CCFNT00.tga y las coordenadas UV de cada glifo.
 * Se usa tanto en el HUD como en los menús.
 */
class TextRenderer {
public:
    TextRenderer() = default;
    ~TextRenderer();

    // Carga la fuente (CCFNT00.tga). Devuelve false si falla.
    bool LoadFont(const char* path);
    void Shutdown();

    // Dibuja texto. `color` incluye alpha (0-255).
    // Si `centered`, `x` se interpreta como centro horizontal.
    void Draw(const std::string& text, float x, float y,
              SDL_Color color, bool centered = false);

    // Compatibilidad con el código actual (r, g, b)
    void Draw(const std::string& text, float x, float y,
              unsigned char r, unsigned char g, unsigned char b,
              bool centered = false);

    // Para HUD si lo necesita
    GLuint GetTexture() const { return fontTex_; }
    int GetAtlasW() const { return fontAtlasW_; }
    int GetAtlasH() const { return fontAtlasH_; }

private:
    GLuint fontTex_   = 0;
    int    fontAtlasW_ = 0;
    int    fontAtlasH_ = 0;

    static constexpr float CELL_W = 10.0f;
    static constexpr float GLYPH_H = 14.0f;
};