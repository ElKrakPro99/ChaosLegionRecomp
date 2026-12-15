// include/formats/CpcFile.h
#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>
#include <string>

class CpcFile {
public:
    bool Load(const std::string& path);
    bool LoadFromMemory(const uint8_t* data, size_t size);

    const std::vector<float>&    GetVertices() const { return vertices_; }
    const std::vector<float>&    GetUVs()      const { return uvs_; }
    const std::vector<uint32_t>& GetIndices()  const { return indices_; }
    const std::vector<float>&    GetNormals()  const { return normals_; }

    // TGA embebida (RGB/RGBA en memoria, sin cabecera TGA)
    const uint8_t* GetEmbeddedTGA(size_t* outSize) const;
    bool HasEmbeddedTGA() const { return !embeddedTGA_.empty(); }

    int GetVertexCount()   const { return (int)vertices_.size() / 3; }
    int GetTriangleCount() const { return (int)indices_.size() / 3; }

    // Debug
    void DumpInfo() const;

private:
    bool ParseB5(const uint8_t* b5Data, size_t b5Size);
    void NormalizeModel();

    // Datos del modelo
    std::vector<float>    vertices_;   // 3N floats (x,y,z)
    std::vector<float>    uvs_;        // 2N floats (u,v)
    std::vector<float>    normals_;    // 3N floats (nx,ny,nz) — por ahora vacío
    std::vector<uint32_t> indices_;    // N*3 uint32

    // TGA embebida (bytes crudos del TGA completo, con cabecera)
    std::vector<uint8_t>  embeddedTGA_;

    // Metadata de debug
    uint32_t nMesh_ = 0;
    uint32_t nMat_  = 0;
    uint32_t b5Offset_ = 0;
    uint32_t b5Size_   = 0;
};