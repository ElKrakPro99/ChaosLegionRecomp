// src/formats/CpcFile.cpp
#include "formats/CpcFile.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <cmath>
#include <algorithm>

struct CPCHeader {
    uint32_t magic;          // 0x00
    uint32_t nMesh;          // 0x04
    uint32_t nMat;           // 0x08
    uint32_t nBoneRoot;      // 0x0C
    uint32_t hdrSize;        // 0x10
    uint32_t b1Size;         // 0x14
    uint32_t b2Size;         // 0x18
    uint32_t b3Size;         // 0x1C
    uint32_t b4Size;         // 0x20
    uint32_t b5Size;         // 0x24
    uint32_t animOff[2];     // 0x28, 0x2C
};

static constexpr uint32_t kVertOffset = 0x367D4;
static constexpr uint32_t kVertCount  = 4092;
static constexpr uint32_t kVertStride = 0x58;
static constexpr uint32_t kIdxOffset  = 0x8E674;
static constexpr uint32_t kIdxCount   = 12978;

bool CpcFile::Load(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "[CpcFile] No se pudo abrir: " << path << "\n";
        return false;
    }

    CPCHeader h;
    file.read(reinterpret_cast<char*>(&h), sizeof(h));
    if (!file) return false;

    nMesh_ = h.nMesh;
    nMat_  = h.nMat;

    uint32_t b3Start = h.hdrSize + h.b1Size + h.b2Size;
    uint32_t b4Start = b3Start + h.b3Size;
    uint32_t b5Start = b4Start + h.b4Size;
    b5Offset_ = b5Start;
    b5Size_   = h.b5Size;

    std::vector<uint8_t> b5Data(h.b5Size);
    file.seekg(b5Start, std::ios::beg);
    file.read(reinterpret_cast<char*>(b5Data.data()), h.b5Size);
    if (!file) return false;

    if (!ParseB5(b5Data.data(), b5Data.size())) return false;

    std::cout << "[CpcFile] Normals[0..4]: ";
for (int i = 0; i < 5; i++) {
    std::cout << "(" << normals_[i*3+0] << "," << normals_[i*3+1] << "," << normals_[i*3+2] << ") ";
}
std::cout << "\n";

    // ─── TGA embebida ───
    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();

    const uint32_t kTgaOffset = 0x15F940;
    const uint32_t kTgaWidth  = 256;
    const uint32_t kTgaHeight = 512;
    const uint32_t kTgaBpp    = 32;
    const uint32_t kTgaSize   = 18 + (kTgaWidth * kTgaHeight * (kTgaBpp / 8)) + 26;

    if (kTgaOffset + kTgaSize <= fileSize) {
        embeddedTGA_.resize(kTgaSize);
        file.seekg(kTgaOffset, std::ios::beg);
        file.read(reinterpret_cast<char*>(embeddedTGA_.data()), kTgaSize);
        std::cout << "[CpcFile] TGA embebida: " << kTgaSize << " B en 0x"
                  << std::hex << kTgaOffset << std::dec
                  << " (" << kTgaWidth << "x" << kTgaHeight << " " << kTgaBpp << "bpp)\n";
    } else {
        std::cerr << "[CpcFile] Offset TGA fuera de rango\n";
        embeddedTGA_.clear();
    }

    return true;
}

bool CpcFile::LoadFromMemory(const uint8_t* data, size_t size) {
    (void)data; (void)size;
    std::cerr << "[CpcFile] LoadFromMemory no implementado aún\n";
    return false;
}

bool CpcFile::ParseB5(const uint8_t* b5Data, size_t b5Size) {
    vertices_.resize(kVertCount * 3);
    uvs_.resize(kVertCount * 2);
    normals_.resize(kVertCount * 3);   // ← asegurate de tener esta línea

    for (uint32_t i = 0; i < kVertCount; i++) {
        size_t p = kVertOffset + i * kVertStride;
        if (p + 88 > b5Size) break;

        // Posición (offset 0x00)
        std::memcpy(&vertices_[i*3+0], b5Data + p + 0x00, 4);
        std::memcpy(&vertices_[i*3+1], b5Data + p + 0x04, 4);
        std::memcpy(&vertices_[i*3+2], b5Data + p + 0x08, 4);

        // ─── NORMAL: offset 0x40 (NO 0x10) ───
        std::memcpy(&normals_[i*3+0], b5Data + p + 0x40, 4);
        std::memcpy(&normals_[i*3+1], b5Data + p + 0x44, 4);
        std::memcpy(&normals_[i*3+2], b5Data + p + 0x48, 4);

        // UVs (offset 0x1C y 0x20)
        std::memcpy(&uvs_[i*2+0], b5Data + p + 0x1C, 4);
        std::memcpy(&uvs_[i*2+1], b5Data + p + 0x20, 4);
    }

    indices_.clear();
    for (uint32_t i = 0; i < kIdxCount; i++) {
        size_t p = kIdxOffset + i * 2;
        if (p + 2 > b5Size) break;
        uint16_t idx;
        std::memcpy(&idx, b5Data + p, 2);
        indices_.push_back(idx < kVertCount ? idx : 0);
    }
    while (indices_.size() % 3 != 0) indices_.pop_back();

    // ─── DEBUG: verificar que las normales son válidas ───
    std::cout << "[CpcFile] Normals[0..4]: ";
    for (int i = 0; i < 5; i++) {
        std::cout << "(" << normals_[i*3+0] << ","
                  << normals_[i*3+1] << ","
                  << normals_[i*3+2] << ") ";
    }
    std::cout << "\n";

    return true;
}

const uint8_t* CpcFile::GetEmbeddedTGA(size_t* outSize) const {
    if (outSize) *outSize = embeddedTGA_.size();
    return embeddedTGA_.empty() ? nullptr : embeddedTGA_.data();
}

void CpcFile::DumpInfo() const {
    std::cout << "[CpcFile] Verts: " << GetVertexCount()
              << " / Tris: " << GetTriangleCount()
              << " / TGA: " << embeddedTGA_.size() << " B\n";
}