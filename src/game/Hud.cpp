//src/game/Hud.cpp

#include "game/Hud.h"
#include "render/Texture.h"
#include "render/TextRenderer.h"
#include <GL/glew.h>
#include <iostream>
#include <cstdio>
#include <cmath>
#include <algorithm>

Hud::Hud() {}
Hud::~Hud() { Shutdown(); }

bool Hud::Load() {
    bgLeftTex = LoadTGA("TIM/COCK/CC00_08.tga");
    bgBarsTex = LoadTGA("TIM/COCK/CCCM_08.tga");
    
    for (int i = 1; i <= 7; i++) {
        char path[64];
        snprintf(path, sizeof(path), "TIM/COCK/CCL%d_08.tga", i);
        legionIconTex[i] = LoadTGA(path);
    }
    return bgLeftTex != 0 && bgBarsTex != 0;
}

void Hud::Shutdown() {
    if (bgLeftTex) glDeleteTextures(1, &bgLeftTex);
    if (bgBarsTex) glDeleteTextures(1, &bgBarsTex);
    for (int i = 1; i <= 7; i++) {
        if (legionIconTex[i]) glDeleteTextures(1, &legionIconTex[i]);
    }
}

void Hud::Render(float hpPercent, float soulPercent, int legionId, bool legionActive,
                 int exp, int hitCount, TextRenderer& text) {
    
    // ─── 1. Actualizar barra fantasma con retraso (1 segundo) ───
    if (hpPercent < ghostHpPercent) {
        if (ghostHpDelay > 0.0f) {
            ghostHpDelay -= 0.016f;
        } else {
            ghostHpPercent = std::max(ghostHpPercent - 0.005f, hpPercent);
        }
    } else {
        ghostHpPercent = hpPercent;
        ghostHpDelay = 1.0f;
    }

    if (soulPercent < ghostSoulPercent) {
        if (ghostSoulDelay > 0.0f) {
            ghostSoulDelay -= 0.016f;
        } else {
            ghostSoulPercent = std::max(ghostSoulPercent - 0.005f, soulPercent);
        }
    } else {
        ghostSoulPercent = soulPercent;
        ghostSoulDelay = 1.0f;
    }

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 800, 600, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);

    float hudX = 10.0f;
    float hudY = 10.0f;
    float hudW = 256.0f * HUD_SCALE;
    float hudH = 128.0f * HUD_SCALE;

    // Fondo negro (tapa el marco original)
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
    glBegin(GL_QUADS);
        glVertex2f(hudX, hudY);
        glVertex2f(hudX + hudW, hudY);
        glVertex2f(hudX + hudW, hudY + hudH);
        glVertex2f(hudX, hudY + hudH);
    glEnd();

    // Coordenadas de las barras (ajustadas)
    float barX = hudX + (74.0f * HUD_SCALE);
    float barW = 154.0f * HUD_SCALE;
    float barH = 6.0f;

    float lifeY = hudY + (31.0f * HUD_SCALE);
    float soulY = hudY + (45.0f * HUD_SCALE);

    // ─── 3. Barra de Vida ───
    // Fondo oscuro
    glColor4f(0.1f, 0.1f, 0.1f, 1.0f);
    glBegin(GL_QUADS);
        glVertex2f(barX, lifeY);
        glVertex2f(barX + barW, lifeY);
        glVertex2f(barX + barW, lifeY + barH);
        glVertex2f(barX, lifeY + barH);
    glEnd();

    // Barra fantasma
    glColor4f(1.0f, 1.0f, 1.0f, 0.8f);
    glBegin(GL_QUADS);
        glVertex2f(barX + (barW * hpPercent), lifeY);
        glVertex2f(barX + (barW * ghostHpPercent), lifeY);
        glVertex2f(barX + (barW * ghostHpPercent), lifeY + barH);
        glVertex2f(barX + (barW * hpPercent), lifeY + barH);
    glEnd();

    // Barra de vida real (trocito de la franja estirado)
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, bgBarsTex);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    // Coordenadas del trocito según el porcentaje de vida
    float vida_u_start = hpPercent * 0.5f;  // 0.0 (rojo) a 0.5 (cian)
    float vida_u_end = vida_u_start + 0.01f; // Trocito de 1-2 píxeles
    float vida_v_start = 0.02f;              // V inicial de la franja
    float vida_v_end = 0.02f + 0.091f;       // V final de la franja

    glBegin(GL_QUADS);
        glTexCoord2f(vida_u_start, vida_v_start); 
        glVertex2f(barX, lifeY);
        glTexCoord2f(vida_u_start, vida_v_end); 
        glVertex2f(barX, lifeY + barH);
        glTexCoord2f(vida_u_end, vida_v_end); 
        glVertex2f(barX + (barW * hpPercent), lifeY + barH);
        glTexCoord2f(vida_u_end, vida_v_start); 
        glVertex2f(barX + (barW * hpPercent), lifeY);
    glEnd();

    // ─── 4. Barra de Alma ───
    // Fondo oscuro
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.1f, 0.1f, 0.1f, 1.0f);
    glBegin(GL_QUADS);
        glVertex2f(barX, soulY);
        glVertex2f(barX + barW, soulY);
        glVertex2f(barX + barW, soulY + barH);
        glVertex2f(barX, soulY + barH);
    glEnd();

    // Barra fantasma
    glColor4f(1.0f, 1.0f, 1.0f, 0.8f);
    glBegin(GL_QUADS);
        glVertex2f(barX + (barW * soulPercent), soulY);
        glVertex2f(barX + (barW * ghostSoulPercent), soulY);
        glVertex2f(barX + (barW * ghostSoulPercent), soulY + barH);
        glVertex2f(barX + (barW * soulPercent), soulY + barH);
    glEnd();

    // Barra de alma real (trocito de la franja inferior)
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, bgBarsTex);

    float soul_u_start = soulPercent * 0.5f;
    float soul_u_end = soul_u_start + 0.01f;
    // Para el alma, usamos la parte baja de la franja (V = 0.25 a 0.25+0.091)
    float soul_v_start = 0.25f; 
    float soul_v_end = 0.25f + 0.091f;

    if (legionActive) glColor4f(0.5f, 0.7f, 1.0f, 1.0f);
    else              glColor4f(1.0f, 0.5f, 0.5f, 1.0f);

    glBegin(GL_QUADS);
        glTexCoord2f(soul_u_start, soul_v_start); 
        glVertex2f(barX, soulY);
        glTexCoord2f(soul_u_start, soul_v_end); 
        glVertex2f(barX, soulY + barH);
        glTexCoord2f(soul_u_end, soul_v_end); 
        glVertex2f(barX + (barW * soulPercent), soulY + barH);
        glTexCoord2f(soul_u_end, soul_v_start); 
        glVertex2f(barX + (barW * soulPercent), soulY);
    glEnd();

    // 5. Icono de la legión
    if (legionId > 0 && legionId <= 7 && legionIconTex[legionId]) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, legionIconTex[legionId]);
        glColor4f(1, 1, 1, 1);
        
        float iconX = hudX + (8.0f * HUD_SCALE);
        float iconY = hudY + (26.0f * HUD_SCALE);
        float iconSize = 32.0f * HUD_SCALE;
        
        glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(iconX, iconY);
            glTexCoord2f(1, 0); glVertex2f(iconX + iconSize, iconY);
            glTexCoord2f(1, 1); glVertex2f(iconX + iconSize, iconY + iconSize);
            glTexCoord2f(0, 1); glVertex2f(iconX, iconY + iconSize);
        glEnd();
    }

    // 6. Textos
    glEnable(GL_TEXTURE_2D);
    char buffer[64];
    
    snprintf(buffer, sizeof(buffer), "EXP %d", exp);
    text.Draw(buffer, hudX + 5, hudY + hudH + 2, 200, 200, 255);

    if (hitCount > 0) {
        snprintf(buffer, sizeof(buffer), "%d SMASH", hitCount);
        text.Draw(buffer, hudX + 5, hudY + hudH + 20, 255, 100, 100);
    }

    timer += 0.016f;
}
