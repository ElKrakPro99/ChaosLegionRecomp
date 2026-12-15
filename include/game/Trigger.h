// Trigger.h
#pragma once
#include <glm/glm.hpp>
#include <functional>
#include <string>

struct Trigger {
    enum class Kind {
        ON_STAGE_LOAD,
        ON_TARGET_DESTROYED,
        ON_PLAYER_ENTER_ZONE,
        ON_ENEMY_DEFEATED_COUNT,
        ON_TIMER
    };

    Kind                  kind;
    std::function<void()> action;
    std::string           targetID;    // para ON_TARGET_DESTROYED
    glm::vec3             zoneCenter { 0.0f };
    float                 zoneRadius { 5.0f };
    int                   killCount  { 0 };
    float                 timer      { 0.0f };
    bool                  fired      { false };
};