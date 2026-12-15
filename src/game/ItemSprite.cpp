#include "game/ItemSprite.h"

ItemSprite::ItemSprite(glm::vec3 pos, GLuint tex, bool temp)
    : position(pos), texture(tex), temporary(temp) {}

void ItemSprite::Update(float dt) {
    // Rotación (siempre, en Z para que el quad gire sobre su centro)
    rotation += dt * 2.0f;
    if (rotation > 1.0f) rotation -= 1.0f;

    if (temporary) {
        // Ítem dropeado: desvanecimiento con el tiempo
        if (life > 2.0f) {
            life -= dt * 100.0f;
            brightness = (1.0f - (life - 1.0f) * 0.000015259255f) * 0.98f + 0.01f;
        } else {
            brightness = 0.0f;
            active = false;
        }
    } else {
        // Ítem de escenario: siempre brillante
        brightness = 1.0f;
    }
}

void ItemSprite::Render() {
    if (!active) return;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Blend aditivo para el brillo
    glBindTexture(GL_TEXTURE_2D, texture);

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    // Rotación en Z (eje de la cámara) para que el sprite gire sobre sí mismo
    glRotatef(rotation * 360.0f, 0.0f, 0.0f, 1.0f);

    glColor4f(brightness, brightness, brightness, brightness);

    // UVs ajustadas para el atlas: si la gema ocupa una sub-región,
    // cambia los valores (0,0)-(1,1) por los correctos.
    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
    float size = 0.5f;

    glBegin(GL_QUADS);
        glTexCoord2f(u0, v1); glVertex3f(-size, -size, 0);
        glTexCoord2f(u1, v1); glVertex3f( size, -size, 0);
        glTexCoord2f(u1, v0); glVertex3f( size,  size, 0);
        glTexCoord2f(u0, v0); glVertex3f(-size,  size, 0);
    glEnd();

    glPopMatrix();
    glDisable(GL_BLEND);
}