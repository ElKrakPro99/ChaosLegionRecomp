#include "formats/GcsFile.h"
#include "game/Stage.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <cstdio>

GcsFile::GcsFile() {}
GcsFile::~GcsFile() { Unload(); }

void GcsFile::Unload() {
    data_.clear();
    header_ = nullptr;
    events_.clear();
}

bool GcsFile::Load(const std::string& path) {
    Unload();

    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "[GcsFile] No se pudo abrir: " << path << "\n";
        return false;
    }

    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);
    data_.resize(size);
    file.read(reinterpret_cast<char*>(data_.data()), size);
    if (!file) return false;

    if (size < sizeof(GcsHeader)) return false;

    header_ = reinterpret_cast<GcsHeader*>(data_.data());
    if (std::memcmp(header_->magic, "GCS\x1a", 4) != 0) {
        std::cerr << "[GcsFile] Magic incorrecto\n";
        return false;
    }

    std::cout << "[GcsFile] " << path << ": " << size << " B, stgOffset=0x"
              << std::hex << header_->stgOffset << std::dec << "\n";

    ParseStgEvents();
    return true;
}

void GcsFile::ParseStgEvents() {
    events_.clear();
    size_t pos = header_->stgOffset;
    if (pos + 32 > data_.size()) return;

    // Header STG (32 bytes)
    pos += 32;

    // Tamaños de opcodes (basado en la VM extraída)
    static const uint8_t kOpcodeSize[0x44] = {
        4, 4, 4, 4, 4, 4, 4, 4,   // 0x00-0x07
        8, 8, 1, 4, 4, 4, 4, 4,   // 0x08-0x0F
        4, 4, 4, 4, 4, 4, 4, 4,   // 0x10-0x17
        4, 4, 4, 4, 4, 4, 4, 4,   // 0x18-0x1F
        12, 4, 8, 4, 4, 4, 4, 4,  // 0x20-0x27
        4, 4, 4, 4, 4, 4, 4, 4,   // 0x28-0x2F
        4, 4, 4, 4, 4, 4, 4, 4,   // 0x30-0x37
        4, 4, 4, 4, 4, 4, 4, 4    // 0x38-0x3F
    };

    while (pos < data_.size()) {
        uint8_t opcode = data_[pos];

        // Fin del bytecode (4 bytes de ceros)
        if (opcode == 0x00 && pos + 4 <= data_.size()) {
            uint32_t val = *(uint32_t*)(data_.data() + pos);
            if (val == 0) break;
        }

        if (opcode == 0x0A) { // END
            break;
        }

        uint8_t size = (opcode < 0x44) ? kOpcodeSize[opcode] : 4;
        if (size == 0) size = 4;
        if (pos + size > data_.size()) break;

        StgEvent ev;
        ev.opcode = opcode;
        ev.offset = (uint32_t)(pos - header_->stgOffset);
        ev.params.assign(data_.begin() + pos + 1, data_.begin() + pos + size);
        events_.push_back(ev);

        pos += size;
    }
    std::cout << "[GcsFile] STG events parseados: " << events_.size() << "\n";
}

void GcsFile::ExecuteSTG(Stage& stage) {
    size_t pc = header_->stgOffset + 32; // Inicio del bytecode
    int iterations = 0;
    const int kMaxIterations = 10000;

    while (pc < data_.size() && iterations < kMaxIterations) {
        iterations++;
        uint8_t opcode = data_[pc];

        switch (opcode) {
            case 0x00: case 0x03: case 0x0C: case 0x0D:
            case 0x0E: case 0x0F: case 0x16: case 0x30:
                pc += 4; // NOP
                break;

            case 0x06: // SET_VAR
                pc += 4;
                break;
            case 0x07: // ADD_VAR
                pc += 4;
                break;

            case 0x08: // IF (Saltos)
            case 0x09: // IF_VAR
            case 0x12: // IF (2)
            case 0x22: // IF (3)
                // Por ahora, solo avanzamos. (La lógica de salto compleja se implementa después)
                pc += 8;
                break;

            case 0x0A: // END
                return;

            case 0x20: { // SPAWN
                uint8_t slot = data_[pc + 1];
                float x = *(float*)(data_.data() + pc + 4);
                float z = *(float*)(data_.data() + pc + 8);
                std::cout << "[STG] Spawn slot=" << (int)slot << " pos=(" << x << ", " << z << ")\n";
                stage.QueueSpawn(slot, x, z);
                pc += 12;
                break;
            }

            case 0x36: // CALL_NORETURN (Transición de estado)
                std::cout << "[STG] CALL_NORETURN (cinemática)\n";
                return; // Detiene la VM en esta transición

            case 0x3E: { // SPAWN_GROUP (Cámara)
                pc += 8;
                break;
            }

            default:
                // Opcodes no implementados (asumimos 4 bytes)
                pc += 4;
                break;
        }
    }
}

void GcsFile::DumpInfo() const {
    if (!header_) return;
    std::cout << "\n=== GcsFile ===\n";
    std::cout << "world: " << header_->worldW << " x " << header_->worldH << "\n";
    std::cout << "events: " << events_.size() << "\n";
}