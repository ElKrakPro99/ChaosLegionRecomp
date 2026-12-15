#pragma once
#include <glm/glm.hpp>
#include <string>

class Door {
public:
    Door(const std::string& id, glm::vec3 pos);
    void Open();
    void Close();
    bool IsOpen() const { return open; }
    const std::string& GetID() const { return id; }
    glm::vec3 GetPosition() const { return position; }

private:
    std::string id;
    glm::vec3 position;
    bool open { false };
};
