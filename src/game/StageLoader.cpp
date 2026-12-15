#include "game/StageLoader.h"
#include "formats/GcsFile.h"
#include "formats/PacFile.h"
#include "game/Stage.h"
#include "entity/Entity.h"
#include "render/Texture.h"
#include <cstdio>
#include <iostream>
#include <GL/glew.h>

StageLoader::StageLoader() {}
StageLoader::~StageLoader() {}

bool StageLoader::Load(int stageId, Stage& stage, TextRenderer* text) {
    (void)text;

    // 1. Cargar GCS
    char gcsPath[256];
    snprintf(gcsPath, sizeof(gcsPath), "BG/G%02d.GCS", stageId);
    gcs_ = std::make_unique<GcsFile>();
    if (!gcs_->Load(gcsPath)) return false;

    // 2. Cargar PAC
    char pacPath[256];
    snprintf(pacPath, sizeof(pacPath), "BG/st%02d.pac", stageId + 1);
    pac_ = std::make_unique<PacFile>();
    if (!pac_->Load(pacPath)) return false;

    // 3. Terreno
    InstantiateTerrain(stage);

    // 4. Ejecutar VM del STG
    gcs_->ExecuteSTG(stage);

    return true;
}

void StageLoader::InstantiateTerrain(Stage& stage) {
    TerrainMesh tile;
    if (!pac_->GetTerrainMesh(tile)) return;

    size_t tgaSize = 0;
    const uint8_t* tgaData = pac_->GetTerrainTGA(&tgaSize);
    GLuint terrainTexID = 0;
    if (tgaData) terrainTexID = LoadTGAFromMemory(tgaData, tgaSize);

    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            if (pac_->GetCell(x, y) == 0xFF) continue;

            auto entity = std::make_unique<Entity>();
            entity->verticesData = tile.vertices;
            entity->uvsData      = tile.uvs;
            entity->indicesData.assign(tile.indices.begin(), tile.indices.end());
            entity->numVertices  = tile.GetVertexCount();
            entity->textureID    = terrainTexID;
            entity->isTerrain    = true;
            entity->position = glm::vec3(
                x * 128.0f - 1024.0f,
                0.0f,
                y * 128.0f - 1024.0f
            );
            stage.AddStaticMesh(std::move(entity));
        }
    }
}