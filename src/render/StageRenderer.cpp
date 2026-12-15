#include "render/StageRenderer.h"
#include "game/Stage.h"
#include "game/Player.h"
#include <GL/glew.h>
#include <GL/glu.h>

void StageRenderer::SetCamera(float eyeX, float eyeY, float eyeZ,
                              float lookX, float lookY, float lookZ,
                              float rotY) {
    eyeX_ = eyeX; eyeY_ = eyeY; eyeZ_ = eyeZ;
    lookX_ = lookX; lookY_ = lookY; lookZ_ = lookZ;
    rotY_ = rotY;
}

void StageRenderer::BeginFrame() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, 800.0f / 600.0f, 0.1f, 5000.0f);  // far plane 5000

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0, 1500, 1500,    // eye elevada
              0, 0, 0,          // target centro
              0, 1, 0);         // up
    // SIN glRotatef (el terreno no necesita el hack de 90°)

    glEnable(GL_DEPTH_TEST);
}

void StageRenderer::DrawStage(Stage* stage) {
    if (stage) stage->Render();
}

void StageRenderer::DrawPlayer(Player* player) {
    if (player) player->Render();
}

void StageRenderer::EndFrame() {
    glDisable(GL_DEPTH_TEST);
}