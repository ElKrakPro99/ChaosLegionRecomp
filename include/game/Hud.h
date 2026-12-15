#pragma once
#include <GL/glew.h>
#include <string>

class TextRenderer;

class Hud {
public:
    Hud();
    ~Hud();

    bool Load();
    void Render(float hpPercent, float soulPercent, int legionId, bool legionActive,
                int exp, int hitCount, TextRenderer& text);
    void Shutdown();


private:
    GLuint bgLeftTex { 0 };
    GLuint bgBarsTex { 0 };
    GLuint legionIconTex[8] { 0 };

    float ghostHpPercent { 1.0f };
    float ghostSoulPercent { 1.0f };
    float ghostHpDelay { 1.0f };
    float ghostSoulDelay { 1.0f };
    float timer { 0.0f };

    const float HUD_SCALE = 0.8f;
};