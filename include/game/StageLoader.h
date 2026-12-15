#pragma once
#include <memory>
#include <string>

class Stage;
class GcsFile;
class PacFile;
class TextRenderer;
class Entity;

class StageLoader {
public:
    StageLoader();
    ~StageLoader();

    // Carga el stage completo: GCS + PAC + terreno + entidades.
    bool Load(int stageId, Stage& stage, TextRenderer* text = nullptr);

    const GcsFile* GetGcs() const { return gcs_.get(); }
    const PacFile* GetPac() const { return pac_.get(); }

private:
    bool LoadGcs(int stageId);
    bool LoadPac(int stageId);
    void InstantiateTerrain(Stage& stage);
    void ProcessClmObjects(Stage& stage);
    void ExecuteStgEvents(Stage& stage);

    std::unique_ptr<GcsFile> gcs_;
    std::unique_ptr<PacFile> pac_;
};