#include "game/Enemy.h"

NormalEnemy::NormalEnemy() : Enemy(EnemyType::NORMAL) { id = "normal"; }
void NormalEnemy::OnSpawn(float x, float y, float z) { position = glm::vec3(x, y, z); }
void NormalEnemy::Update(float dt) {}
void NormalEnemy::Render() {}
void NormalEnemy::OnDeath() {}
void NormalEnemy::Attack() {}

SpawnerEnemy::SpawnerEnemy() : Enemy(EnemyType::SPAWNER) { id = "spawner"; }
void SpawnerEnemy::OnSpawn(float x, float y, float z) { position = glm::vec3(x, y, z); }
void SpawnerEnemy::Update(float dt) {}
void SpawnerEnemy::Render() {}
void SpawnerEnemy::OnDeath() {}
void SpawnerEnemy::Attack() {}

TargetEnemy::TargetEnemy(const std::string& tid) : Enemy(EnemyType::TARGET), targetID(tid) { id = "target"; }
void TargetEnemy::OnSpawn(float x, float y, float z) { position = glm::vec3(x, y, z); }
void TargetEnemy::Update(float dt) {}
void TargetEnemy::Render() {}
void TargetEnemy::OnDeath() {}
void TargetEnemy::Attack() {}

Boss::Boss() : Enemy(EnemyType::BOSS) { id = "boss"; }
void Boss::OnSpawn(float x, float y, float z) { position = glm::vec3(x, y, z); }
void Boss::Update(float dt) {}
void Boss::Render() {}
void Boss::OnDeath() {}
void Boss::Attack() {}