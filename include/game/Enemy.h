#pragma once
#include "game/Character.h"
#include <functional>
#include <string>

enum class EnemyType { NORMAL, SPAWNER, TARGET, BOSS };

class Enemy : public Character {
public:
    Enemy(EnemyType type) : Character("enemy"), type(type) {}

    void OnSpawn(float x, float y, float z) override = 0;
    void Update(float dt) override = 0;
    void Render() override = 0;
    void OnDeath() override = 0;

    virtual void Attack() = 0;
    virtual void OnTargetDestroyed() {}

    EnemyType GetType() const { return type; }

protected:
    EnemyType type;
    float attackCooldown { 0.0f };
};

class NormalEnemy : public Enemy {
public:
    NormalEnemy();
    void OnSpawn(float x, float y, float z) override;
    void Update(float dt) override;
    void Render() override;
    void OnDeath() override;
    void Attack() override;
};

class SpawnerEnemy : public Enemy {
public:
    SpawnerEnemy();
    void OnSpawn(float x, float y, float z) override;
    void Update(float dt) override;
    void Render() override;
    void OnDeath() override;
    void Attack() override;

    std::function<void()> OnSpawnWave;

private:
    float spawnTimer { 0.0f };
    float spawnInterval { 5.0f };
    int spawnedCount { 0 };
};

class TargetEnemy : public Enemy {
public:
    explicit TargetEnemy(const std::string& targetID);
    void OnSpawn(float x, float y, float z) override;
    void Update(float dt) override;
    void Render() override;
    void OnDeath() override;
    void Attack() override;

    const std::string& GetTargetID() const { return targetID; }

private:
    std::string targetID;
    bool triggered { false };
};

class Boss : public Enemy {
public:
    Boss();
    void OnSpawn(float x, float y, float z) override;
    void Update(float dt) override;
    void Render() override;
    void OnDeath() override;
    void Attack() override;

private:
    int phase { 1 };
};