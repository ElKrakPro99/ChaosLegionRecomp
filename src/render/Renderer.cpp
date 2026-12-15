// src/render/Renderer.cpp

#include "render/Renderer.h"
#include "render/Shaders.h"
#include "render/RenderStates.h"
#include "entity/Entity.h"
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <cstdint>
#include <fstream>


// ═══════════════════════════════════════════════════════════════
// Renderer implementation
// ═══════════════════════════════════════════════════════════════

Renderer::Renderer() {}
Renderer::~Renderer() {}


    // ─── Helper: cubemap procedural (gris azulado, para test) ───
    // src/render/Renderer.cpp — reemplazar CreateProceduralCube por LoadEnvMapAsCube
    // Include extra: <fstream>, <vector>, <glm/glm.hpp>

static GLuint LoadEnvMapAsCube(const char* tgaPath, int faceSize = 64) {
    // ─── Cargar TGA (Tipo 1 = paleta) ───
    std::ifstream f(tgaPath, std::ios::binary);
    if (!f) { std::cerr << "[Env] No abrir: " << tgaPath << "\n"; return 0; }

    uint8_t hdr[18];
    f.read(reinterpret_cast<char*>(hdr), 18);
    if (!f) return 0;

    uint8_t  colorMapType = hdr[1];
    uint8_t  imageType    = hdr[2];
    uint16_t cmLength     = hdr[5] | (hdr[6] << 8);
    uint8_t  cmDepth      = hdr[7];
    uint16_t width        = hdr[12] | (hdr[13] << 8);
    uint16_t height       = hdr[14] | (hdr[15] << 8);
    uint8_t  bpp          = hdr[16];

    std::cout << "[Env] TGA: " << width << "x" << height
              << " bpp=" << (int)bpp
              << " type=" << (int)imageType
              << " pal=" << cmLength << "x" << (int)cmDepth << "bpp\n";

    // Paleta
    std::vector<uint8_t> pal;
    if (colorMapType == 1) {
        int pbd = (cmDepth + 7) / 8;
        pal.resize(cmLength * pbd);
        f.read(reinterpret_cast<char*>(pal.data()), pal.size());
    }

    // Datos de imagen (índices)
    std::vector<uint8_t> raw(width * height);
    f.read(reinterpret_cast<char*>(raw.data()), raw.size());
    if (!f) { std::cerr << "[Env] Read fail\n"; return 0; }

    // Convertir a RGBA
    std::vector<uint8_t> rgba(width * height * 4);
    int pbd = (cmDepth + 7) / 8;
    for (int i = 0; i < width * height; i++) {
        uint8_t idx = raw[i];
        if (idx >= cmLength) idx = 0;
        const uint8_t* p = &pal[idx * pbd];
        if (pbd == 4)      { rgba[i*4+0]=p[2]; rgba[i*4+1]=p[1]; rgba[i*4+2]=p[0]; rgba[i*4+3]=p[3]; }
        else if (pbd == 3) { rgba[i*4+0]=p[2]; rgba[i*4+1]=p[1]; rgba[i*4+2]=p[0]; rgba[i*4+3]=255; }
        else               { rgba[i*4+0]=rgba[i*4+1]=rgba[i*4+2]=0; rgba[i*4+3]=255; }
    }

    // ─── Crear cubemap 6 caras, proyectando sphere map → cubemap ───
    GLuint cubeTex;
    glGenTextures(1, &cubeTex);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubeTex);

    std::vector<uint8_t> faceData(faceSize * faceSize * 4);

    struct Face { glm::vec3 dir, right, up; };
    Face faces[6] = {
        { { 1, 0, 0}, { 0, 0,-1}, { 0,-1, 0} },  // +X
        { {-1, 0, 0}, { 0, 0, 1}, { 0,-1, 0} },  // -X
        { { 0, 1, 0}, { 1, 0, 0}, { 0, 0, 1} },  // +Y
        { { 0,-1, 0}, { 1, 0, 0}, { 0, 0,-1} },  // -Y
        { { 0, 0, 1}, { 1, 0, 0}, { 0,-1, 0} },  // +Z
        { { 0, 0,-1}, {-1, 0, 0}, { 0,-1, 0} },  // -Z
    };

    for (int fc = 0; fc < 6; fc++) {
        for (int y = 0; y < faceSize; y++) {
            for (int x = 0; x < faceSize; x++) {
                float u = (2.0f * (x + 0.5f) / faceSize) - 1.0f;
                float v = (2.0f * (y + 0.5f) / faceSize) - 1.0f;

                glm::vec3 d = faces[fc].dir + u * faces[fc].right + v * faces[fc].up;
                d = glm::normalize(d);

                // ─── Fórmula SPHERE MAP (dirección → UV) ───
                //   m = 2 * sqrt(d.x² + d.y² + (d.z+1)²)
                //   u_sm = 0.5 + d.x / m
                //   v_sm = 0.5 - d.y / m     // Y invertida (TGA bottom-up)
                float m = 2.0f * sqrtf(d.x*d.x + d.y*d.y + (d.z + 1.0f)*(d.z + 1.0f));
                if (m < 1e-6f) m = 1e-6f;
                float u_sm = 0.5f + d.x / m;
                float v_sm = 0.5f - d.y / m;

                // Clamp UV
                u_sm = glm::clamp(u_sm, 0.0f, 0.999f);
                v_sm = glm::clamp(v_sm, 0.0f, 0.999f);

                // Sample del TGA (TGA es bottom-up: row 0 = bottom)
                int tx = (int)(u_sm * width);
                int ty = (int)((1.0f - v_sm) * height);   // ← invertir Y para TGA bottom-up
                tx = glm::clamp(tx, 0, (int)width - 1);
                ty = glm::clamp(ty, 0, (int)height - 1);

                int src = (ty * width + tx) * 4;
                int dst = (y * faceSize + x) * 4;
                faceData[dst+0] = rgba[src+0];
                faceData[dst+1] = rgba[src+1];
                faceData[dst+2] = rgba[src+2];
                faceData[dst+3] = rgba[src+3];
            }
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + fc,
                     0, GL_RGBA, faceSize, faceSize, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, faceData.data());
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    std::cout << "[Env] Cubemap sphere→cube: " << cubeTex
              << " (" << faceSize << "x" << faceSize << " x6)\n";
    return cubeTex;
}

bool Renderer::Init() {
    if (!shaderMgr_.Init("glsl")) {
        std::cerr << "[Renderer] ShaderManager init failed\n";
        return false;
    }

    envCube_ = LoadEnvMapAsCube("ENV_ST01.tga", 64);   // ← NUEVO
    if (!envCube_) {
        std::cerr << "[Renderer] Fallback a cubemap procedural\n";
            return false;
    }
    std::cout << "[Renderer] Env cubemap: " << envCube_ << "\n";
    return true;

}

void Renderer::Shutdown() {
    if (envCube_)   { glDeleteTextures(1, &envCube_);   envCube_ = 0; }
    if (envMap2D_)  { glDeleteTextures(1, &envMap2D_);  envMap2D_ = 0; }
    shaderMgr_.Shutdown();
}

void Renderer::BeginFrame(int w, int h) {
    glViewport(0, 0, w, h);
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
}

void Renderer::RenderEntity(Entity& e, const glm::mat4& view, const glm::mat4& proj) {
    if (!e.gpuBuilt || e.VAOmodern == 0 || e.numIndices == 0) {
        std::cerr << "[Renderer] Entity sin GPU resources. "
                  << "Llamá a e.BuildGPUResources() después de LoadModel.\n";
        return;
    }

    shaderMgr_.Use(VS_M4X4_FOG_COLOR_UV0);   // vs_00 + ps_basic

    // Model matrix: pos + rotación Y (input) + 2 rotaciones fijas del CPC
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, e.position);
    model = glm::rotate(model, glm::radians(e.rotation), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(180.0f), glm::vec3(1, 0, 0));

    glm::mat4 mvp = proj * view * model;

    shaderMgr_.SetUniform("uMVProj", mvp);
    shaderMgr_.SetUniform("uFogParams", glm::vec4(0, 0, 0, 1));
    shaderMgr_.SetUniform("uColor", glm::vec4(1, 1, 1, 1));

    if (e.textureID) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, e.textureID);
        shaderMgr_.SetUniformSampler("uTex0", 0);
    }

    glBindVertexArray(e.VAOmodern);
    glDrawElements(GL_TRIANGLES, e.numIndices, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}



// ─── Método RenderEntityChrome ───
void Renderer::RenderEntityChrome(Entity& e, const glm::mat4& view, const glm::mat4& proj) {
    if (!e.gpuBuilt || e.VAOmodern == 0 || e.numIndices == 0) return;

    shaderMgr_.Use(VS_M4X4_ENV_OBJ);

    // Model matrix
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, e.position);
    model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(180.0f), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(e.rotation), glm::vec3(0, 1, 0));

    glm::mat4 mvp = proj * view * model;

    // Uniforms
    shaderMgr_.SetUniform("uMVProj",    mvp);
    shaderMgr_.SetUniform("uColor",     glm::vec4(1.0f, 0.9f, 0.8f, 1.0f));
    shaderMgr_.SetUniform("uLightColor", glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    glm::vec3 lightDir = glm::normalize(glm::vec3(0.5f, 1.0f, 0.5f));
    shaderMgr_.SetUniform("uLightDir", glm::vec4(lightDir, 0.0f));

    // Textura base → unit 0
    if (e.textureID) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, e.textureID);
        shaderMgr_.SetUniformSampler("uTex0", 0);
    }

    // Env map 2D → unit 1
    if (envMap2D_) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, envMap2D_);
        shaderMgr_.SetUniformSampler("uEnvMap", 1);
    }

    glBindVertexArray(e.VAOmodern);
    glDrawElements(GL_TRIANGLES, e.numIndices, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}