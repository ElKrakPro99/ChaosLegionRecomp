// include/render/RenderStates.h
#pragma once
#include <cstdint>

// Mapeo de D3D8 RenderState → OpenGL.
// El wrapper del motor (DAT_00b50d90) usa +0xC8 = SetRenderState.
// Los states coinciden con D3DRENDERSTATETYPE de DirectX 8.
void ApplyRenderState(uint32_t state, uint32_t value);

// Secuencias de render state extraídas del decompilado
// (de set_render_state_sequences.json).
struct RenderStatePair {
    uint32_t state;
    uint32_t value;
};

// FUN_00432bf0 - ResetRenderState (base del frame)
extern const RenderStatePair kResetStates[];

// FUN_0055b220 - Scene/skybox (70 estados)
extern const RenderStatePair kSceneStates[];

// FUN_0055ab80 - HUD 2D
extern const RenderStatePair kHudStates[];