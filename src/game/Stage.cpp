#include "game/Stage.h"
#include "entity/Entity.h"
#include <iostream>

Stage::Stage(const std::string& id) : id(id) {}
Stage::~Stage() { Unload(); }

void Stage::Load() {
    std::cout << "[Stage] Cargando: " << id << "\n";
}

void Stage::Update(float dt) {
    // 1. Procesar spawns
    ProcessSpawnQueue();

    // 2. Actualizar enemigos
    for (auto& e : enemies) {
        if (e) e->Update(dt);
    }

    // 3. Comprobar si todos muertos
    bool allDead = true;
    for (auto& e : enemies) {
        if (e && e->IsAlive()) { allDead = false; break; }
    }

    if (allDead && !enemies.empty() && !doorOpened_) {
        std::cout << "[Stage] Todos los enemigos muertos. Abriendo puerta.\n";
        doorOpened_ = true;
    }
}

void Stage::Render() {
    for (auto& e : staticMeshes_) if (e) e->Render();
    for (auto& e : enemies) if (e) e->Render();
}

void Stage::Unload() {
    staticMeshes_.clear();
    enemies.clear();
    doors.clear();
    colliders.clear();
    spawnQueue_.clear();
}

void Stage::AddEnemy(std::unique_ptr<Enemy> e) {
    enemies.push_back(std::move(e));
}

void Stage::AddDoor(std::unique_ptr<Door> d) { doors.push_back(std::move(d)); }

void Stage::QueueSpawn(uint8_t slot, float x, float z) {
    spawnQueue_.push_back({slot, x, z});
}

void Stage::ProcessSpawnQueue() {
    for (auto& req : spawnQueue_) {
        // Asumimos que todos son NormalEnemy por ahora
        auto enemy = std::make_unique<NormalEnemy>();
        enemy->OnSpawn(req.x, 0.0f, req.z);
        AddEnemy(std::move(enemy));
    }
    spawnQueue_.clear();
}

// En Stage::CheckCollision, ignorar cajas que estén por debajo del player
bool Stage::CheckCollision(glm::vec3 position, float radius) {
    for (const auto& box : colliders) {
        // Ignorar si la caja está mayormente debajo del player (suelo)
        if (box.max.y < position.y - 0.1f) continue;

        if (position.x + radius > box.min.x && position.x - radius < box.max.x &&
            position.y + radius > box.min.y && position.y - radius < box.max.y &&
            position.z + radius > box.min.z && position.z - radius < box.max.z) {
            return true;
        }
    }
    return false;
}