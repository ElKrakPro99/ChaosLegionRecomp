#include "game/Legion.h"

// Thanatos
Thanatos::Thanatos() : Legion(LegionType::THANATOS) { id = "thanatos"; }
void Thanatos::OnSpawn(float x, float y, float z) { position = glm::vec3(x, y, z); }
void Thanatos::Update(float dt) {}
void Thanatos::Render() {}
void Thanatos::OnDeath() {}
void Thanatos::Attack() {}
void Thanatos::Follow(float px, float py, float pz) {}
LegionBonus Thanatos::GetBonus() const { LegionBonus b; b.attackBonus = 20; return b; }

// Byakhee
Byakhee::Byakhee() : Legion(LegionType::BYAKHEE) { id = "byakhee"; }
void Byakhee::OnSpawn(float x, float y, float z) { position = glm::vec3(x, y, z); }
void Byakhee::Update(float dt) {}
void Byakhee::Render() {}
void Byakhee::OnDeath() {}
void Byakhee::Attack() {}
void Byakhee::Follow(float px, float py, float pz) {}
LegionBonus Byakhee::GetBonus() const { LegionBonus b; b.speedBonus = 20; return b; }
