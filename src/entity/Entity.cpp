// src/entity/Entity.cpp
#include "entity/Entity.h"
#include "formats/CpcFile.h"
#include "render/Texture.h"
#include <GL/glew.h>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <cmath>

Entity::Entity() {
    state = 0;
    input_flags = 0;
    current_anim = 0;
    rotation = 0.0f;
    position = glm::vec3(0.0f, 0.0f, 0.0f);
    VAO = 0;
    VBO = 0;
    VAOmodern = 0;
    VBOmodern = 0;
    EBOmodern = 0;
    gpuBuilt = false;
    numVertices = 0;
    numIndices  = 0;
    modelCenter = glm::vec3(0.0f);
    modelScale = 1.0f;
    textureID = 0;
}

Entity::~Entity() {
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (VAOmodern) glDeleteVertexArrays(1, &VAOmodern);
    if (VBOmodern) glDeleteBuffers(1, &VBOmodern);
    if (EBOmodern) glDeleteBuffers(1, &EBOmodern);
    if (textureID) glDeleteTextures(1, &textureID);
}

void Entity::Update(float deltaTime) {
    if (state == 1) {
        float speed = 50.0f;
        if (input_flags & 0x01) position.y += speed * deltaTime;
        if (input_flags & 0x02) position.y -= speed * deltaTime;
        if (input_flags & 0x04) position.x -= speed * deltaTime;
        if (input_flags & 0x08) position.x += speed * deltaTime;
    }
}

void Entity::LoadModel(const char* filename, int forceBlock) {
    (void)forceBlock;

    CpcFile cpc;
    if (!cpc.Load(filename)) {
        std::cerr << "[Entity] No se pudo cargar: " << filename << "\n";
        return;
    }

    normalsData = cpc.GetNormals();   // ← NUEVO

    verticesData = cpc.GetVertices();
    uvsData      = cpc.GetUVs();
    indicesData  = cpc.GetIndices();
    numVertices  = cpc.GetVertexCount();
    numIndices   = (int)indicesData.size();

    // ─── Solo restar el centro (SIN normalizar) ───
    if (numVertices > 0) {
        float xmin = verticesData[0], xmax = verticesData[0];
        float ymin = verticesData[1], ymax = verticesData[1];
        float zmin = verticesData[2], zmax = verticesData[2];

        for (int i = 1; i < numVertices; i++) {
            xmin = std::min(xmin, verticesData[i*3+0]);
            xmax = std::max(xmax, verticesData[i*3+0]);
            ymin = std::min(ymin, verticesData[i*3+1]);
            ymax = std::max(ymax, verticesData[i*3+1]);
            zmin = std::min(zmin, verticesData[i*3+2]);
            zmax = std::max(zmax, verticesData[i*3+2]);
        }

        glm::vec3 center((xmin + xmax) * 0.5f,
                         (ymin + ymax) * 0.5f,
                         (zmin + zmax) * 0.5f);
        modelCenter = center;
        modelScale  = 1.0f;

        for (int i = 0; i < numVertices; i++) {
            verticesData[i*3+0] -= center.x;
            verticesData[i*3+1] -= center.y;
            verticesData[i*3+2] -= center.z;
        }

        std::cout << "[Entity] Centro: (" << center.x << ", " << center.y
                  << ", " << center.z << ")\n";
    }

    // ─── Textura embebida ───
    size_t tgaSize = 0;
    const uint8_t* tgaData = cpc.GetEmbeddedTGA(&tgaSize);
    if (tgaData && tgaSize > 0) {
        textureID = LoadTGAFromMemory(tgaData, tgaSize);
        std::cout << "[Entity] Textura: " << tgaSize
                  << " B -> GL " << textureID << "\n";
    }

    std::cout << "[Entity] " << filename << ": "
              << numVertices << " verts, "
              << (numIndices / 3) << " tris, "
              << "tex=" << textureID << "\n";

    // NO llamamos a BuildGPUResources() acá porque puede no haber
    // contexto GL todavía. Se llama explícitamente después.
}

// ─── NUEVO: sube VBO/EBO a GPU y crea el VAO moderno ───
void Entity::BuildGPUResources() {
    if (gpuBuilt) return;
    if (numVertices == 0 || numIndices == 0) return;

    // Interleaved: pos(3) + normal(3) + uv(2) = 8 floats/vértice
    std::vector<float> interleaved(numVertices * 8);
    for (int i = 0; i < numVertices; i++) {
        interleaved[i*8 + 0] = verticesData[i*3 + 0];
        interleaved[i*8 + 1] = verticesData[i*3 + 1];
        interleaved[i*8 + 2] = verticesData[i*3 + 2];

        if (i*3 + 2 < (int)normalsData.size()) {
            interleaved[i*8 + 3] = normalsData[i*3 + 0];
            interleaved[i*8 + 4] = normalsData[i*3 + 1];
            interleaved[i*8 + 5] = normalsData[i*3 + 2];
        } else {
            interleaved[i*8 + 3] = 0.0f;
            interleaved[i*8 + 4] = 1.0f;
            interleaved[i*8 + 5] = 0.0f;
        }

        interleaved[i*8 + 6] = (i*2 + 0 < (int)uvsData.size()) ? uvsData[i*2 + 0] : 0.0f;
        interleaved[i*8 + 7] = (i*2 + 1 < (int)uvsData.size()) ? uvsData[i*2 + 1] : 0.0f;
    }

    glGenVertexArrays(1, &VAOmodern);
    glGenBuffers(1, &VBOmodern);
    glGenBuffers(1, &EBOmodern);

    glBindVertexArray(VAOmodern);
    glBindBuffer(GL_ARRAY_BUFFER, VBOmodern);
    glBufferData(GL_ARRAY_BUFFER,
                 (GLsizeiptr)(interleaved.size() * sizeof(float)),
                 interleaved.data(), GL_STATIC_DRAW);

    // location 0 → aPos (vec3)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          8 * sizeof(float), (void*)0);
    // location 1 → aNormal (vec3)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          8 * sizeof(float), (void*)(3 * sizeof(float)));
    // location 2 → aUV0 (vec2)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                          8 * sizeof(float), (void*)(6 * sizeof(float)));

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBOmodern);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 (GLsizeiptr)(indicesData.size() * sizeof(uint32_t)),
                 indicesData.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);
    gpuBuilt = true;

    std::cout << "[Entity] GPU built: VAO=" << VAOmodern
              << " VBO=" << VBOmodern << " EBO=" << EBOmodern
              << " (" << numVertices << " v, " << numIndices << " i)\n";
}

// ─── Render LEGACY (OpenGL 1.x) — se queda como estaba ───
// Lo usa main_model_debugger.cpp viejo y el gameplay actual.
// NO lo toques.
void Entity::Render() {
    if (numVertices == 0 || indicesData.empty()) return;

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    if (!isTerrain) {
        glRotatef(180.0f, 0, 1, 0);
        glRotatef(180.0f, 1, 0, 0);
    }
    glRotatef(rotation, 0, 1, 0);

    if (textureID) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glColor4f(1, 1, 1, 1);
    } else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.0f, 1.0f, 0.0f);
    }

    if (isTerrain) {
        glBegin(GL_QUADS);
        for (size_t i = 0; i + 5 < indicesData.size(); i += 6) {
            unsigned int i0 = indicesData[i];
            unsigned int i1 = indicesData[i+1];
            unsigned int i2 = indicesData[i+2];
            unsigned int i3 = indicesData[i+3];
            if (i0 < (unsigned)numVertices && i1 < (unsigned)numVertices &&
                i2 < (unsigned)numVertices && i3 < (unsigned)numVertices) {
                glTexCoord2f(uvsData[i0*2+0], uvsData[i0*2+1]);
                glVertex3f(verticesData[i0*3+0], verticesData[i0*3+1], verticesData[i0*3+2]);
                glTexCoord2f(uvsData[i1*2+0], uvsData[i1*2+1]);
                glVertex3f(verticesData[i1*3+0], verticesData[i1*3+1], verticesData[i1*3+2]);
                glTexCoord2f(uvsData[i2*2+0], uvsData[i2*2+1]);
                glVertex3f(verticesData[i2*3+0], verticesData[i2*3+1], verticesData[i2*3+2]);
                glTexCoord2f(uvsData[i3*2+0], uvsData[i3*2+1]);
                glVertex3f(verticesData[i3*3+0], verticesData[i3*3+1], verticesData[i3*3+2]);
            }
        }
        glEnd();
    } else {
        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i + 2 < indicesData.size(); i += 3) {
            unsigned int i0 = indicesData[i];
            unsigned int i1 = indicesData[i+1];
            unsigned int i2 = indicesData[i+2];
            if (i0 < (unsigned)numVertices && i1 < (unsigned)numVertices &&
                i2 < (unsigned)numVertices) {
                glTexCoord2f(uvsData[i0*2+0], uvsData[i0*2+1]);
                glVertex3f(verticesData[i0*3+0], verticesData[i0*3+1], verticesData[i0*3+2]);
                glTexCoord2f(uvsData[i1*2+0], uvsData[i1*2+1]);
                glVertex3f(verticesData[i1*3+0], verticesData[i1*3+1], verticesData[i1*3+2]);
                glTexCoord2f(uvsData[i2*2+0], uvsData[i2*2+1]);
                glVertex3f(verticesData[i2*3+0], verticesData[i2*3+1], verticesData[i2*3+2]);
            }
        }
        glEnd();
    }

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void Entity::ExportToOBJ(const char* filename) {
    std::ofstream out(filename);
    if (!out) { std::cerr << "[OBJ] No se pudo crear " << filename << "\n"; return; }

    for (int i = 0; i < numVertices; i++) {
        out << "v " << verticesData[i*3+0] << " "
            << verticesData[i*3+1] << " "
            << verticesData[i*3+2] << "\n";
    }
    for (size_t i = 0; i + 2 < indicesData.size(); i += 3) {
        out << "f " << (indicesData[i] + 1) << " "
            << (indicesData[i+1] + 1) << " "
            << (indicesData[i+2] + 1) << "\n";
    }
}