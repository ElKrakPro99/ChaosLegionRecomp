// VertexFormat.h
#pragma once
#include <glm/glm.hpp>
#include <cstdint>

struct Vertex {
    glm::vec3 pos;         // v0.xyz (siempre)
    float     posW;        // v0.w = 1.0

    glm::vec3 normal;      // v1.xyz (o v1 en skinned? ojo)
    float     _pad0;

    glm::vec4 color;       // v2 (o v1 según shader)

    glm::vec2 uv0;         // Base texture UV  (v2.xy / v4.xy / v6.xy según shader)
    glm::vec2 uv1;         // Lightmap UV / env UV

    glm::vec3 tangent;     // v3 (para tangent-space)
    float     _pad1;
    glm::vec3 bitangent;   // v4
    float     _pad2;
    glm::vec3 binormal;    // v5
    float     _pad3;

    // Skinning (solo en modelos skinned)
    glm::vec4 boneWeights; // v1.xyzw cuando skinned
    glm::vec4 boneIndices; // v2.xyzw cuando skinned (pre-multiplicado *3)
};
// 104 bytes = ~0x68 (cabe en 0x58 del CPC con padding)