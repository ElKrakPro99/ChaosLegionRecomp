#pragma once
#include <cstdint>
#include <vector>
#include <string>

struct GcsHeader {
    char     magic[4];
    uint32_t version;
    uint32_t stgOffset;
    uint32_t stgOffset2;
    uint32_t tag1;
    float    cellSize[3];
    uint32_t tag2;
    uint32_t flags;
    float    scale[3];
    uint32_t tag3;
    float    worldW;
    float    worldH;
};

struct StgEvent {
    uint8_t  opcode;
    uint32_t offset;
    std::vector<uint8_t> params;
};

class Stage; // Forward declaration

class GcsFile {
public:
    GcsFile();
    ~GcsFile();

    bool Load(const std::string& path);
    void Unload();

    const GcsHeader* GetHeader() const { return header_; }
    const std::vector<StgEvent>& GetEvents() const { return events_; }

    // Simula la VM del STG y encola los spawns en el Stage
    void ExecuteSTG(Stage& stage);

    void DumpInfo() const;

private:
    void ParseStgEvents();

    std::vector<uint8_t> data_;
    GcsHeader* header_ = nullptr;
    std::vector<StgEvent> events_;
};