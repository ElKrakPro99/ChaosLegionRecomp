#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

enum class PlaceholderShape {
    NONE,
    CUBE,
    SPHERE,
    TRIANGLE,
    CAPSULE
};

class Entity {
public:
    Entity();
    ~Entity();

    void LoadModel(const char* filename, int forceBlock = -1);
    void Update(float deltaTime);
    void Render();          // ← sigue usando OpenGL legacy (glBegin/glEnd)
    void ExportToOBJ(const char* filename);

    // ─── NUEVO: construye VAO/VBO/EBO moderno (para el Renderer) ───
    // Llamalo UNA vez después de LoadModel, cuando tengas contexto GL.
    void BuildGPUResources();

    PlaceholderShape shape = PlaceholderShape::NONE;

    glm::vec3 position { 0.0f };
    float rotation { 0.0f };
    int state { 0 };
    int input_flags { 0 };
    int current_anim { 0 };

    std::vector<float>        verticesData;   // 3N floats
    std::vector<float>        uvsData;        // 2N floats
    std::vector<unsigned int> indicesData;    // M uint32
    int numVertices { 0 };
    int numIndices  { 0 };                    // ← NUEVO

    // Legacy (OpenGL 1.x) — sigue igual
    GLuint VAO { 0 };
    GLuint VBO { 0 };

    // Moderno (OpenGL 3.3) — nuevos
    GLuint VAOmodern { 0 };                   // ← NUEVO
    GLuint VBOmodern { 0 };                   // ← NUEVO
    GLuint EBOmodern { 0 };                   // ← NUEVO
    bool   gpuBuilt  { false };               // ← NUEVO

    glm::vec3 modelCenter { 0.0f };
    float modelScale { 1.0f };

    GLuint textureID { 0 };

    bool isTerrain = false;
    std::vector<float> normalsData;   // ← NUEVO
};