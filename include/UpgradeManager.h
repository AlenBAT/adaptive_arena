#pragma once
#include <random>
#include <string>
#include <vector>
#include "PlayerModifiers.h"

enum class UpgradeId {
    Speed, Damage, FireRate, MaxHp, Magazine, Reserve, Reload, Regen, Luck, Armor,
    DoubleShot, TripleShot, Pierce, Vampire, Dash, Shockwave, Crit, Explosive,
    SecondWind, Magnet, Slow, Ricochet, Blades, TimeSlow, Frenzy
};

struct UpgradeInfo {
    UpgradeId id;
    std::string key;
    std::string name;
    std::string description;
    bool isAbility;
    int maxLevel;
};

class UpgradeManager {
public:
    UpgradeManager();

    static const std::vector<UpgradeInfo>& all();
    static const UpgradeInfo& info(UpgradeId id);

    int level(UpgradeId id) const { return levels[static_cast<size_t>(id)]; }
    bool canTake(UpgradeId id) const;
    void take(UpgradeId id);
    void reset();
    int totalTaken() const;

    std::vector<UpgradeId> rollChoices(int finishedRound, std::mt19937& rng) const;

    PlayerModifiers modifiers() const;

    static int bulletsPerShot(bool doubleShot, bool tripleShot);
    static float bulletDamageFactor(int bullets);

    std::vector<std::string> ownedSummary() const;

    bool load(const std::string& path);
    bool save(const std::string& path) const;

private:
    std::vector<int> levels;
};
