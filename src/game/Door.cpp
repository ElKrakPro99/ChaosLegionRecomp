#include "game/Door.h"

Door::Door(const std::string& id, glm::vec3 pos) : id(id), position(pos) {}
void Door::Open() { open = true; }
void Door::Close() { open = false; }
