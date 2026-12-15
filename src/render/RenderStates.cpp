// src/render/RenderStates.cpp
#include "render/RenderStates.h"
#include <GL/glew.h>
#include <cstdio>

// Tabla de estados extraída del decompilado FUN_00432bf0
const RenderStatePair kResetStates[] = {
    { 7, 1 },    // D3DRS_ZENABLE = TRUE
    { 14, 1 },   // D3DRS_ZWRITEENABLE = TRUE
    { 16, 1 },   // D3DRS_SPECULARENABLE
    { 22, 1 },   // D3DRS_CULLMODE
    { 27, 1 },   // D3DRS_ALPHABLENDENABLE
    { 28, 1 },   // D3DRS_SRCBLEND
    { 29, 1 },   // D3DRS_DESTBLEND
    { 137, 0 },  // D3DRS_LIGHTING = FALSE
};

const RenderStatePair kSceneStates[] = {
    { 7, 1 }, { 14, 1 }, { 15, 0 }, { 16, 1 }, { 19, 2 }, { 20, 1 },
    { 22, 1 }, { 23, 4 }, { 25, 8 }, { 26, 1 }, { 27, 0 }, { 28, 0 },
    { 29, 0 }, { 34, 0 }, { 40, 0 }, { 47, 0 }, { 48, 0 }, { 52, 0 },
    { 53, 1 },
    // fin de secuencia
};

const RenderStatePair kHudStates[] = {
    { 7, 1 }, { 14, 1 }, { 15, 0 }, { 27, 1 }, { 19, 2 }, { 20, 4 },
    { 9, 1 }, { 9, 2 },
};

// ─── Traducción D3D8 → OpenGL ───
// Nota: la tabla de kResetStates/kSceneStates/kHudStates es solo
// informativa. Cada shader (GLSL) recibe uniforms por separado.
// Esta función se usa si querés replay de render states genérico.

void ApplyRenderState(uint32_t state, uint32_t value) {
    switch (state) {
        case 7:  // D3DRS_ZENABLE
            if (value) glEnable(GL_DEPTH_TEST);
            else       glDisable(GL_DEPTH_TEST);
            break;

        case 14: // D3DRS_ZWRITEENABLE
            glDepthMask(value ? GL_TRUE : GL_FALSE);
            break;

        case 19: // D3DRS_CULLMODE (on some wrappers)
        case 22: // D3DRS_CULLMODE
            if (value == 1) {
                glEnable(GL_CULL_FACE);
                glCullFace(GL_BACK);
            } else if (value == 2) {
                glEnable(GL_CULL_FACE);
                glCullFace(GL_FRONT);
            } else {
                glDisable(GL_CULL_FACE);
            }
            break;

        case 27: // D3DRS_ALPHABLENDENABLE
            if (value) glEnable(GL_BLEND);
            else       glDisable(GL_BLEND);
            break;

        case 28: // D3DRS_SRCBLEND  (D3DBLEND enum)
            // D3DBLEND: 1=ZERO, 2=ONE, 5=SRCALPHA, 6=INVSRCALPHA, 10=INVDESTCOLOR
            switch (value) {
                case 1:  glBlendFunc(GL_ZERO, GL_ZERO); break; // will be paired
                case 2:  glBlendFunc(GL_ONE, GL_ONE); break;
                case 5:  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); break;
                case 6:  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); break;
                default: break;
            }
            break;

        case 137: // D3DRS_LIGHTING
            // OpenGL core: lighting is shader-driven. Nothing to do.
            break;

        case 139: // D3DRS_AMBIENT
            // Ambient color: applied to the current shader uniform externally.
            break;

        case 153: // D3DRS_PIXELSHADER
            // OpenGL core: pixel shader is always active via glUseProgram.
            break;

        default:
            // Unhandled state: ignore silently (many states are legacy).
            break;
    }
}