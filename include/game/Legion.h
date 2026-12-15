#pragma once
#include "game/Character.h"

enum class LegionType { THANATOS, BYAKHEE };

struct LegionBonus {
    int attackBonus  { 0 };
    int defenseBonus { 0 };
    int speedBonus   { 0 };
};

class Legion : public Character {
public:
    Legion(LegionType type) : Character("legion"), type(type) {}

    void OnSpawn(float x, float y, float z) override = 0;
    void Update(float dt) override = 0;
    void Render() override = 0;
    void OnDeath() override = 0;

    virtual void Attack() = 0;
    virtual void Follow(float px, float py, float pz) = 0;
    virtual LegionBonus GetBonus() const = 0;

    LegionType GetType() const { return type; }
    float GetSummonTimeLeft() const { return summonDuration; }

protected:
    LegionType type;
    float summonDuration { 30.0f };
    float summonTimer { 0.0f };
};

class Thanatos : public Legion {
public:
    Thanatos();
    void OnSpawn(float x, float y, float z) override;
    void Update(float dt) override;
    void Render() override;
    void OnDeath() override;
    void Attack() override;
    void Follow(float px, float py, float pz) override;
    LegionBonus GetBonus() const override;
};

class Byakhee : public Legion {
public:
    Byakhee();
    void OnSpawn(float x, float y, float z) override;
    void Update(float dt) override;
    void Render() override;
    void OnDeath() override;
    void Attack() override;
    void Follow(float px, float py, float pz) override;
    LegionBonus GetBonus() const override;
};
