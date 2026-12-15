#pragma once
#include <string>
#include <glm/glm.hpp>
#include "game/Stats.h"

class Character {
public:
    Character(const std::string& id) : id(id) {}
    virtual ~Character() = default;

    virtual void OnSpawn(float x, float y, float z) = 0;
    virtual void Update(float dt) = 0;
    virtual void Render() = 0;
    virtual void OnDeath() = 0;

    // ─── Getters y Setters de HP ───
    int GetHP() const { return hpActual; }
    int GetHPMax() const { return hpMaximo; }
    void SetHP(int v) { hpActual = v; }
    void SetHPMax(int v) { hpMaximo = v; }
    void Damage(int amount) { hpActual -= amount; if (hpActual < 0) hpActual = 0; }
    void Heal(int amount) { hpActual += amount; if (hpActual > hpMaximo) hpActual = hpMaximo; }
    bool IsAlive() const { return hpActual > 0; }

    // ─── Getters y Setters de Alma ───
    int GetSoul() const { return almaActual; }
    int GetSoulMax() const { return almaMaxima; }
    void SetSoul(int v) { almaActual = v; }
    void SetSoulMax(int v) { almaMaxima = v; }
    void UseSoul(int amount) { almaActual -= amount; if (almaActual < 0) almaActual = 0; }
    void RestoreSoul(int amount) { almaActual += amount; if (almaActual > almaMaxima) almaActual = almaMaxima; }

    // ─── Getters y Setters de Stats adicionales ───
    int GetStat1() const { return stat1Actual; }
    int GetStat1Max() const { return stat1Maximo; }
    void SetStat1(int v) { stat1Actual = v; }
    void SetStat1Max(int v) { stat1Maximo = v; }

    int GetStat2() const { return stat2Actual; }
    int GetStat2Max() const { return stat2Maximo; }
    void SetStat2(int v) { stat2Actual = v; }
    void SetStat2Max(int v) { stat2Maximo = v; }

    // ─── Posición y rotación ───
    const std::string& GetID() const { return id; }
    glm::vec3 GetPosition() const { return position; }
    void SetPosition(glm::vec3 p) { position = p; }
    float GetRotation() const { return rotation; }
    void SetRotation(float r) { rotation = r; }

    // ─── Stats (para el sistema de combate) ───
    Stats& GetStats() { return stats; }
    const Stats& GetStats() const { return stats; }

    // Input mask
    unsigned int inputMask { 0 };

protected:
    std::string id;
    int hpActual { 1000 };
    int hpMaximo { 1000 };
    int almaActual { 1500 };
    int almaMaxima { 1500 };
    int stat1Actual { 500 };
    int stat1Maximo { 500 };
    int stat2Actual { 500 };
    int stat2Maximo { 500 };
    glm::vec3 position { 0.0f };
    float rotation { 0.0f };
    Stats stats;
};