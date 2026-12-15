#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>
#include <string>
#include <memory>
#include <glm/glm.hpp>

class CpcFile;

// ─── Header del .PAC (48 bytes) ───
struct PacHeader {
    uint32_t nAssets;          // 0x00
    uint32_t offset1;          // 0x04: tabla 16x16 + materiales
    uint32_t offset2;          // 0x08: bloque clm (colisión)
    uint32_t reserved;         // 0x0C
    uint8_t  pad[0x20];        // 0x10-0x2F
    uint32_t geomOffsets[8];   // 0x30-0x4F: offsets a texturas/geometrías
};

// ─── Bloque CLM (Collision Model) ───
struct ClmHeader {
    char     magic[4];         // "clm\x1a"
    uint16_t version;          // 0x04
    uint16_t nObjects;         // 0x06
    uint16_t nVertices;        // 0x08
    uint16_t nIndices;         // 0x0A
    uint16_t offsets[4];       // 0x0C-0x13
    uint32_t reserved1;        // 0x14
    uint32_t offsetLists;      // 0x18
    uint32_t offsetEnd;        // 0x1C
    float    bboxMin[3];       // 0x20-0x2B
    float    bboxMax[3];       // 0x2C-0x37
    uint32_t nVertices2;       // 0x38
    uint32_t reserved2;        // 0x3C
};

// ─── Objeto del CLM (entidad del stage) ───
struct ClmObject {
    uint32_t nextOffset;
    uint32_t data1Offset;
    uint32_t data2Offset;
    uint32_t data3Offset;
    glm::vec3 position;
};

// ─── Mesh del terreno (un tile) ───
struct TerrainMesh {
    std::vector<float>    vertices;   // 3N floats (x,y,z)
    std::vector<float>    normals;    // 3N floats (nx,ny,nz)
    std::vector<float>    uvs;        // 2N floats (u,v)
    std::vector<uint16_t> indices;    // índices de triángulos

    int GetVertexCount()   const { return (int)vertices.size() / 3; }
    int GetTriangleCount() const { return (int)indices.size() / 3; }
};

class PacFile {
public:
    PacFile();
    ~PacFile();

    bool Load(const std::string& path);
    void Unload();

    // ─── Header ───
    const PacHeader* GetHeader() const { return header_; }
    int GetAssetCount() const { return assetCount_; }

    // ─── Tabla 16x16 (Y invertida) ───
    // 0xFF = celda vacía
    uint8_t GetCell(int x, int y) const;

    // ─── Assets (cada uno es un CPC embebido) ───
    std::shared_ptr<CpcFile> GetAsset(int index);

    // ─── Terreno (tile base + instancias) ───
    // Extrae el mesh del terreno (un tile) del bloque de geometría.
    bool GetTerrainMesh(TerrainMesh& out) const;

    // ─── Texturas ───
    // Devuelve los bytes del TGA del terreno (map.tga) o del sky (sky.tga).
    const uint8_t* GetTerrainTGA(size_t* outSize) const;
    const uint8_t* GetSkyTGA(size_t* outSize) const;

    // ─── CLM ───
    const ClmHeader* GetClm() const { return clm_; }
    const std::vector<ClmObject>& GetClmObjects() const { return clmObjects_; }

    // ─── Debug ───
    void DumpInfo() const;

private:
    bool ParseHeader();
    bool ParseAssetTable();
    bool ParseClm();
    bool ParseTerrainGeometry();

    std::vector<uint8_t> data_;
    PacHeader* header_ = nullptr;
    ClmHeader* clm_ = nullptr;

    const uint8_t* assetTable_ = nullptr;
    int assetCount_ = 0;

    std::vector<ClmObject> clmObjects_;
    std::vector<std::shared_ptr<CpcFile>> assetCache_;

    // Offsets de geometría del terreno (descubiertos por reversing)
    uint32_t terrainVertsStart_ = 0;
    uint32_t terrainVertsEnd_   = 0;
    uint32_t terrainIdxStart_   = 0;
    uint32_t terrainIdxEnd_     = 0;
    bool     terrainGeometryFound_ = false;

    // Offsets de las TGAs (descubiertos por reversing)
    uint32_t skyTgaStart_     = 0;
    uint32_t skyTgaSize_      = 0;
    uint32_t terrainTgaStart_ = 0;
    uint32_t terrainTgaSize_  = 0;
};