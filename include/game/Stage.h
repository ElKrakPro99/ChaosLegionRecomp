#pragma once
#include <string>
#include <vector>
#include <memory>
#include <glm/glm.hpp>
#include "game/Enemy.h"
#include "game/Door.h"
#include "entity/Entity.h"

struct CollisionBox {
    glm::vec3 min;
    glm::vec3 max;
};

struct SpawnRequest {
    uint8_t slot;
    float   x, z;
};

class Stage {
public:
    Stage(const std::string& id);
    ~Stage();

    void Load();
    void Update(float dt);
    void Render();
    void Unload();

    void AddEnemy(std::unique_ptr<Enemy> e);
    void AddDoor(std::unique_ptr<Door> d);
    void AddStaticMesh(std::unique_ptr<Entity> e) { staticMeshes_.push_back(std::move(e)); }
    void AddCollider(const CollisionBox& box) { colliders.push_back(box); }

    // Cola de spawn (STG)
    void QueueSpawn(uint8_t slot, float x, float z);
    void ProcessSpawnQueue();

    bool CheckCollision(glm::vec3 position, float radius);
    const std::string& GetId() const { return id; }
    void SetStageIndex(int i) { stageIndex_ = i; }

private:
    std::string id;
    int stageIndex_ = 0;
    bool doorOpened_ = false;

    std::vector<std::unique_ptr<Entity>> staticMeshes_;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<std::unique_ptr<Door>> doors;
    std::vector<CollisionBox> colliders;

    std::vector<SpawnRequest> spawnQueue_;
};