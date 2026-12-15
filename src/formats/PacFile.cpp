#include "formats/PacFile.h"
#include "formats/CpcFile.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <cstdio>
#include <algorithm>

PacFile::PacFile() {}
PacFile::~PacFile() { Unload(); }

void PacFile::Unload() {
    data_.clear();
    header_ = nullptr;
    clm_ = nullptr;
    assetTable_ = nullptr;
    assetCount_ = 0;
    clmObjects_.clear();
    assetCache_.clear();
    terrainGeometryFound_ = false;
    terrainVertsStart_ = terrainVertsEnd_ = 0;
    terrainIdxStart_ = terrainIdxEnd_ = 0;
    skyTgaStart_ = skyTgaSize_ = 0;
    terrainTgaStart_ = terrainTgaSize_ = 0;
}

bool PacFile::Load(const std::string& path) {
    Unload();

    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "[PacFile] No se pudo abrir: " << path << "\n";
        return false;
    }

    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);

    data_.resize(size);
    file.read(reinterpret_cast<char*>(data_.data()), size);
    if (!file) {
        std::cerr << "[PacFile] Error leyendo: " << path << "\n";
        return false;
    }

    std::cout << "[PacFile] " << path << ": " << size << " B\n";

    if (!ParseHeader()) return false;
    if (!ParseAssetTable()) return false;
    if (!ParseClm()) return false;
    if (!ParseTerrainGeometry()) {
        std::cerr << "[PacFile] No se pudo localizar la geometría del terreno\n";
    }

    return true;
}

bool PacFile::ParseHeader() {
    if (data_.size() < sizeof(PacHeader)) {
        std::cerr << "[PacFile] Archivo demasiado pequeño\n";
        return false;
    }

    header_ = reinterpret_cast<PacHeader*>(data_.data());

    std::cout << "[PacFile] Header: nAssets=" << header_->nAssets
              << " offset1=0x" << std::hex << header_->offset1
              << " offset2=0x" << header_->offset2 << std::dec << "\n";

    if (header_->offset1 >= data_.size() || header_->offset2 >= data_.size()) {
        std::cerr << "[PacFile] Offsets fuera de rango\n";
        return false;
    }

    return true;
}

bool PacFile::ParseAssetTable() {
    size_t tableOffset = header_->offset1 + 4;
    if (tableOffset + 256 > data_.size()) {
        std::cerr << "[PacFile] Tabla 16x16 fuera de rango\n";
        return false;
    }

    assetTable_ = data_.data() + tableOffset;
    assetCount_ = header_->nAssets;

    std::cout << "[PacFile] Tabla 16x16 en 0x" << std::hex << tableOffset << std::dec
              << " (nAssets=" << assetCount_ << ")\n";

    return true;
}

uint8_t PacFile::GetCell(int x, int y) const {
    if (!assetTable_ || x < 0 || x >= 16 || y < 0 || y >= 16) return 0xFF;
    return assetTable_[(15 - y) * 16 + x];
}

bool PacFile::ParseClm() {
    size_t clmOffset = header_->offset2;
    if (clmOffset + sizeof(ClmHeader) > data_.size()) {
        std::cerr << "[PacFile] Bloque CLM fuera de rango\n";
        return false;
    }

    clm_ = reinterpret_cast<ClmHeader*>(data_.data() + clmOffset);
    if (std::memcmp(clm_->magic, "clm\x1a", 4) != 0) {
        std::cerr << "[PacFile] Magic CLM incorrecto\n";
        return false;
    }

    std::cout << "[PacFile] CLM: nObjects=" << clm_->nObjects
              << " nVertices=" << clm_->nVertices
              << " nIndices=" << clm_->nIndices << "\n";
    std::cout << "[PacFile] CLM bboxMin: (" << clm_->bboxMin[0] << ", "
              << clm_->bboxMin[1] << ", " << clm_->bboxMin[2] << ")\n";
    std::cout << "[PacFile] CLM bboxMax: (" << clm_->bboxMax[0] << ", "
              << clm_->bboxMax[1] << ", " << clm_->bboxMax[2] << ")\n";

    // Parsear objetos (lista enlazada)
    clmObjects_.clear();
    uint32_t listOff = clm_->offsetLists;
    if (listOff > 0 && listOff < data_.size() - clmOffset) {
        const uint8_t* objPtr = data_.data() + clmOffset + listOff;

        for (int i = 0; i < clm_->nObjects; i++) {
            if (objPtr + 32 > data_.data() + data_.size()) break;

            ClmObject obj;
            std::memcpy(&obj.nextOffset, objPtr + 0x0C, 4);
            std::memcpy(&obj.data1Offset, objPtr + 0x14, 4);
            std::memcpy(&obj.data2Offset, objPtr + 0x18, 4);
            std::memcpy(&obj.data3Offset, objPtr + 0x1C, 4);
            obj.position = glm::vec3(0.0f);
            clmObjects_.push_back(obj);

            if (obj.nextOffset == 0) break;
            objPtr = data_.data() + clmOffset + obj.nextOffset;
        }
    }

    std::cout << "[PacFile] CLM objects: " << clmObjects_.size() << "\n";
    return true;
}

// ─── Geometría del terreno ───
// Basado en el reversing:
//   - Vértices: 0x2264, stride 32 B (pos 12 + nrm 12 + uv 8)
//   - Índices:  0x8000, uint16
//   - Fin vértices: 0x8000 (inicio índices)
//   - Fin índices: 0x8A10 (inicio TGA sky)
bool PacFile::ParseTerrainGeometry() {
    if (data_.size() < 0x8A10) {
        std::cerr << "[PacFile] Archivo demasiado pequeño para terreno\n";
        return false;
    }

    terrainVertsStart_ = 0x2264;
    terrainVertsEnd_   = 0x8000;
    terrainIdxStart_   = 0x8000;
    terrainIdxEnd_     = 0x8A10;

    // Validar que los datos son coherentes (no todo ceros)
    bool hasData = false;
    for (uint32_t i = terrainVertsStart_; i < terrainVertsStart_ + 64; i++) {
        if (data_[i] != 0) { hasData = true; break; }
    }
    if (!hasData) {
        std::cerr << "[PacFile] Vértices del terreno parecen vacíos\n";
        return false;
    }

    terrainGeometryFound_ = true;

    uint32_t nVerts = (terrainVertsEnd_ - terrainVertsStart_) / 32;
    uint32_t nIdx   = (terrainIdxEnd_ - terrainIdxStart_) / 2;

    std::cout << "[PacFile] Terreno: " << nVerts << " vértices, "
              << nIdx << " índices (" << (nIdx / 3) << " triángulos)\n";

    return true;
}

bool PacFile::GetTerrainMesh(TerrainMesh& out) const {
    if (!terrainGeometryFound_) {
        std::cerr << "[PacFile] Geometría del terreno no encontrada\n";
        return false;
    }

    uint32_t nVerts = (terrainVertsEnd_ - terrainVertsStart_) / 32;
    uint32_t nIdx   = (terrainIdxEnd_ - terrainIdxStart_) / 2;

    out.vertices.resize(nVerts * 3);
    out.normals.resize(nVerts * 3);
    out.uvs.resize(nVerts * 2);
    out.indices.resize(nIdx);

    // Tamaño de la textura del terreno (map.tga = 256x128)
    const float texWidth  = 256.0f;
    const float texHeight = 128.0f;

    for (uint32_t i = 0; i < nVerts; i++) {
        uint32_t p = terrainVertsStart_ + i * 32;
        std::memcpy(&out.vertices[i*3+0], data_.data() + p + 0x00, 4);
        std::memcpy(&out.vertices[i*3+1], data_.data() + p + 0x04, 4);
        std::memcpy(&out.vertices[i*3+2], data_.data() + p + 0x08, 4);
        std::memcpy(&out.normals[i*3+0], data_.data() + p + 0x0C, 4);
        std::memcpy(&out.normals[i*3+1], data_.data() + p + 0x10, 4);
        std::memcpy(&out.normals[i*3+2], data_.data() + p + 0x14, 4);
        std::memcpy(&out.uvs[i*2+0], data_.data() + p + 0x18, 4);
        std::memcpy(&out.uvs[i*2+1], data_.data() + p + 0x1C, 4);

        // Normalizar UVs (de píxeles a [0,1])
        out.uvs[i*2+0] /= texWidth;
        out.uvs[i*2+1] /= texHeight;
    }

    for (uint32_t i = 0; i < nIdx; i++) {
        std::memcpy(&out.indices[i], data_.data() + terrainIdxStart_ + i * 2, 2);
    }

    return true;
}

// ─── Texturas ───
// Busca el final del TGA desde un offset dado.
// Los TGAs tienen un footer de 26 B: "TRUEVISION-XFILE\0" + 8 B de extensión.

static const uint8_t* FindTGAEnd(const std::vector<uint8_t>& data,
                                  uint32_t start, size_t* outSize) {
    if (start == 0 || start >= data.size()) return nullptr;

    const char kFooter[] = "TRUEVISION-XFILE";
    const size_t kFooterLen = sizeof(kFooter) - 1;

    for (size_t i = start; i + kFooterLen < data.size(); i++) {
        if (std::memcmp(data.data() + i, kFooter, kFooterLen) == 0) {
            size_t tgaEnd = i + kFooterLen + 1 + 8;
            if (tgaEnd > data.size()) tgaEnd = data.size();
            if (outSize) *outSize = tgaEnd - start;
            return data.data() + start;
        }
    }
    return nullptr;
}

const uint8_t* PacFile::GetSkyTGA(size_t* outSize) const {
    if (!header_ || header_->geomOffsets[0] == 0) return nullptr;
    return FindTGAEnd(data_, header_->geomOffsets[0], outSize);
}

const uint8_t* PacFile::GetTerrainTGA(size_t* outSize) const {
    if (!header_ || header_->geomOffsets[1] == 0) return nullptr;
    return FindTGAEnd(data_, header_->geomOffsets[1], outSize);
}

std::shared_ptr<CpcFile> PacFile::GetAsset(int index) {
    if (index < 0 || index >= assetCount_) return nullptr;

    if (index < (int)assetCache_.size() && assetCache_[index]) {
        return assetCache_[index];
    }

    std::cerr << "[PacFile] GetAsset(" << index << ") no implementado aún\n";
    return nullptr;
}

void PacFile::DumpInfo() const {
    if (!header_) {
        std::cout << "[PacFile] No cargado\n";
        return;
    }

    std::cout << "\n=== PacFile ===\n";
    std::cout << "nAssets: " << header_->nAssets << "\n";
    std::cout << "offset1: 0x" << std::hex << header_->offset1 << std::dec << "\n";
    std::cout << "offset2: 0x" << std::hex << header_->offset2 << std::dec << "\n";

    std::cout << "geomOffsets: ";
    for (int i = 0; i < 8; i++) {
        std::cout << "0x" << std::hex << header_->geomOffsets[i] << std::dec << " ";
    }
    std::cout << "\n";

    // Tabla 16x16
    std::cout << "\nTabla 16x16:\n";
    int nonEmpty = 0;
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            if (GetCell(x, y) != 0xFF) nonEmpty++;
        }
    }
    std::cout << "  Celdas no vacías: " << nonEmpty << " / 256\n";

    std::cout << "\n  Grid (Y invertida, fila 15 arriba):\n";
    for (int y = 15; y >= 0; y--) {
        std::cout << "  y=" << (y < 10 ? " " : "") << y << ": ";
        for (int x = 0; x < 16; x++) {
            uint8_t cell = GetCell(x, y);
            if (cell == 0xFF) std::cout << " . ";
            else std::printf(" %02X ", cell);
        }
        std::cout << "\n";
    }

    // Terreno
    if (terrainGeometryFound_) {
        uint32_t nVerts = (terrainVertsEnd_ - terrainVertsStart_) / 32;
        uint32_t nIdx   = (terrainIdxEnd_ - terrainIdxStart_) / 2;
        std::cout << "\nTerreno:\n";
        std::cout << "  Vértices: " << nVerts << " (offset 0x"
                  << std::hex << terrainVertsStart_ << std::dec << ")\n";
        std::cout << "  Índices:  " << nIdx << " (" << (nIdx / 3)
                  << " triángulos)\n";
    }

    // CLM
    if (clm_) {
        std::cout << "\nCLM: nObjects=" << clm_->nObjects
                  << " nVertices=" << clm_->nVertices
                  << " nIndices=" << clm_->nIndices << "\n";
        std::cout << "  bboxMin: (" << clm_->bboxMin[0] << ", "
                  << clm_->bboxMin[1] << ", " << clm_->bboxMin[2] << ")\n";
        std::cout << "  bboxMax: (" << clm_->bboxMax[0] << ", "
                  << clm_->bboxMax[1] << ", " << clm_->bboxMax[2] << ")\n";
        std::cout << "  ClmObjects: " << clmObjects_.size() << "\n";
    }
}