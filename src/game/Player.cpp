#include "game/Player.h"
#include "game/Stage.h"
#include "game/Legion.h"
#include <iostream>
#include <cmath> // Para M_PI y atan2

Player::~Player() = default;

Player::Player() : Character("player") {
    model = std::make_unique<Entity>();
    model->shape = PlaceholderShape::CUBE;
}

void Player::OnSpawn(float x, float y, float z) {
    position = glm::vec3(x, y, z);
    if (model) model->position = position;
}

void Player::Update(float dt) {
    if (model) model->position = position;
}

void Player::Update(float dt, Stage* stage) {
    glm::vec3 velocity(0.0f);
    float speed = 5.0f;

    if (inputMask & 0x01) velocity.z -= speed;
    if (inputMask & 0x02) velocity.z += speed;
    if (inputMask & 0x04) velocity.x -= speed;
    if (inputMask & 0x08) velocity.x += speed;

    if (velocity.x != 0.0f || velocity.z != 0.0f) {
        rotation = atan2(velocity.x, velocity.z) * 180.0f / M_PI + 180.0f;
    }

    glm::vec3 newPos = position + velocity * dt;
    if (stage && stage->CheckCollision(newPos, 0.5f)) {
        // Colisión: no mover
    } else {
        position = newPos;
    }

    if (model) {
        model->position = position;
        model->rotation = rotation;
    }
}

void Player::Render() {
    if (model) model->Render();
}

void Player::OnDeath() { std::cout << "Player ha muerto.\n"; }

void Player::EquipLegion(int slot, std::unique_ptr<Legion> legion) {
    if (slot >= 0 && slot < 2) legions[slot] = std::move(legion);
}
Legion* Player::GetLegion(int slot) {
    if (slot >= 0 && slot < 2) return legions[slot].get();
    return nullptr;
}
void Player::SummonLegion(int slot) {
    if (slot >= 0 && slot < 2 && legions[slot]) {
        legionActive[slot] = true;
        legions[slot]->OnSpawn(position.x, position.y, position.z);
    }
}
void Player::DismissLegion(int slot) {
    if (slot >= 0 && slot < 2) legionActive[slot] = false;
}

int Player::GetAttack() const { return stats.baseAttack; }
int Player::GetDefense() const { return stats.baseDefense; }