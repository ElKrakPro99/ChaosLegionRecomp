#pragma once

class Stage;
class Player;

/**
 * Encapsula el setup de cámara 3D y los draws del gameplay.
 * Usado en RenderGameplay y (futuro) RenderStageIntro.
 */
class StageRenderer {
public:
    void BeginFrame();       // projection 3D + cámara + depth test
    void DrawStage(Stage* stage);
    void DrawPlayer(Player* player);
    void EndFrame();         // disable depth test

    // Configuración de cámara (puedes tocarla desde fuera si hace falta)
    void SetCamera(float eyeX, float eyeY, float eyeZ,
                   float lookX, float lookY, float lookZ,
                   float rotY = 90.0f);

private:
    float eyeX_   = 0.0f,  eyeY_   = 2.0f,  eyeZ_   = 6.0f;
    float lookX_  = 0.0f,  lookY_  = 1.0f,  lookZ_  = 0.0f;
    float rotY_   = 90.0f;
};