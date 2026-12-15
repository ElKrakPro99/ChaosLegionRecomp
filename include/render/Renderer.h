// include/render/Renderer.h
#pragma once
#include <glm/glm.hpp>
#include <GL/glew.h>     // ← NECESARIO para GLuint
#include "render/Shaders.h"

class Entity;

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool Init();
    void Shutdown();

    void BeginFrame(int w, int h);
    void RenderEntity(Entity& e, const glm::mat4& view, const glm::mat4& proj);
    void RenderEntityChrome(Entity& e, const glm::mat4& view, const glm::mat4& proj);

private:
    ShaderManager shaderMgr_;
    GLuint envCube_ = 0;
    GLuint envMap2D_ = 0; 
};