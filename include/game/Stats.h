#pragma once
#include <algorithm>

struct DamageProfile {
    float organicFactor = 1.0f;
    float metalFactor   = 1.0f;
};

struct VulnerabilityProfile {
    float organicVuln = 1.0f;
    float metalVuln   = 1.0f;
};

struct Stats {
    int baseAttack = 10;
    int baseDefense = 5;
    int maxHP = 100;
    int maxMP = 50;

    DamageProfile attackProfile;
    VulnerabilityProfile vulnerability;

    int CalculateDamage(int attackPower, const DamageProfile& dmg,
                        const VulnerabilityProfile& targetVuln) const {
        float raw = attackPower * (dmg.organicFactor * targetVuln.organicVuln +
                                   dmg.metalFactor   * targetVuln.metalVuln);
        float mitigated = raw - baseDefense * 0.5f;
        return (int)std::max(0.0f, mitigated);
    }
};