#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>

class ItemSprite {
public:
    // temporal = false -> ítem de escenario (permanente)
    // temporal = true  -> ítem dropeado (desaparece con el tiempo)
    ItemSprite(glm::vec3 pos, GLuint texture, bool temporary = false);
    void Update(float dt);
    void Render();
    
    glm::vec3 GetPosition() const { return position; }
    float GetRadius() const { return radius; }
    bool IsActive() const { return active; }
    void SetActive(bool v) { active = v; }

private:
    glm::vec3 position;
    float rotation { 0.0f };
    float brightness { 1.0f };
    float life { 10000.0f };   // vida larga para los permanentes
    float radius { 0.5f };
    GLuint texture;
    bool active { true };
    bool temporary { false };
};