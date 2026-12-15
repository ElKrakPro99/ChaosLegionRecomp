#pragma once
#include "game/Character.h"
#include "entity/Entity.h"
#include <glm/glm.hpp>
#include <memory>

class Stage;
class Legion;

enum class PlayerState {
    SPAWN = 0,
    IDLE = 1,
    RUN = 2,
    ATTACK = 3,
    COMBO = 4,
    HURT = 5,
    DEAD = 6,
    WAIT = 7
};

class Player : public Character {
    public:
        Player();
        ~Player();

        void OnSpawn(float x, float y, float z) override;
        void Update(float dt) override;
        void Render() override;
        void OnDeath() override;

        void Update(float dt, Stage* stage);

        void EquipLegion(int slot, std::unique_ptr<Legion> legion);
        Legion* GetLegion(int slot);
        void SummonLegion(int slot);
        void DismissLegion(int slot);

        int GetAttack() const;
        int GetDefense() const;

        Entity* GetModel() { return model.get(); }

    private:
        std::unique_ptr<Entity> model;
        std::unique_ptr<Legion> legions[2];
        bool legionActive[2] { false, false };
        PlayerState playerState { PlayerState::SPAWN };
        int animFrame { 0 };
        int currentAnim { 0 };
        float speed { 5.0f };   
};