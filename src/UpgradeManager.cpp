#include "UpgradeManager.h"
#include "ConfigManager.h"
#include "Constants.h"
#include <algorithm>
#include <fstream>

const std::vector<UpgradeInfo>& UpgradeManager::all() {
    static const std::vector<UpgradeInfo> table = {
        {UpgradeId::Speed,    "speed",    "Быстрые ноги",     "+8% к скорости движения",            false, 5},
        {UpgradeId::Damage,   "damage",   "Усиленные патроны", "+15% к урону",                       false, 5},
        {UpgradeId::FireRate, "firerate", "Скорострельность", "+12% к темпу стрельбы",               false, 5},
        {UpgradeId::MaxHp,    "maxhp",    "Крепкое тело",     "+20 к максимуму HP (и лечение)",      false, 5},
        {UpgradeId::Magazine, "magazine", "Большой магазин",  "+3 патрона в магазине",               false, 5},
        {UpgradeId::Reserve,  "reserve",  "Рюкзак",           "+20 патронов в запасе",               false, 5},
        {UpgradeId::Reload,   "reload",   "Быстрые руки",     "Перезарядка быстрее на 12%",          false, 5},
        {UpgradeId::Regen,    "regen",    "Регенерация",      "+0.4 HP в секунду",                   false, 5},
        {UpgradeId::Luck,     "luck",     "Удача",            "+4% к шансу выпадения предметов",     false, 5},
        {UpgradeId::Armor,    "armor",    "Броня",            "-7% получаемого урона",               false, 5},

        {UpgradeId::DoubleShot, "doubleshot", "Двойной выстрел", "Два параллельных снаряда за один патрон (по 70% урона)", true, 1},
        {UpgradeId::TripleShot, "tripleshot", "Веер",            "Три снаряда веером за один патрон (по 55% урона)",       true, 1},
        {UpgradeId::Pierce,     "pierce",     "Пробивание",      "Снаряд пробивает ещё 2 врагов",           true, 1},
        {UpgradeId::Vampire,    "vampire",    "Вампиризм",       "+2 HP за каждое убийство",                true, 1},
        {UpgradeId::Dash,       "dash",       "Рывок",           "Пробел: быстрый рывок и неуязвимость (3 с)", true, 1},
        {UpgradeId::Shockwave,  "shockwave",  "Ударная волна",   "E: отбрасывает и ранит врагов вокруг (10 с)", true, 1},
        {UpgradeId::Crit,       "crit",       "Критический удар", "20% шанс нанести двойной урон",          true, 1},
        {UpgradeId::Explosive,  "explosive",  "Взрывные пули",   "Попадание бьёт и врагов рядом",           true, 1},
        {UpgradeId::SecondWind, "secondwind", "Второе дыхание",  "Один раз за раунд воскресает с 50% HP",   true, 1},
        {UpgradeId::Magnet,     "magnet",     "Магнит",          "Предметы сами летят к вам",               true, 1},
        {UpgradeId::Slow,       "slow",       "Холодные пули",   "Попадание замедляет врага на 40%",        true, 1},
        {UpgradeId::Ricochet,   "ricochet",   "Рикошет",         "Снаряды отскакивают от стен и краёв арены 2 раза", true, 1},
        {UpgradeId::Blades,     "blades",     "Клинки",          "Два клинка вращаются вокруг вас, режут врагов и сбивают пули", true, 1},
        {UpgradeId::TimeSlow,   "timeslow",   "Замедление времени", "Q: враги и их пули на 4 с становятся втрое медленнее (18 с)", true, 1},
        {UpgradeId::Frenzy,     "frenzy",     "Азарт",           "После убийства на 2.5 с темп стрельбы +45%", true, 1},
    };
    return table;
}

const UpgradeInfo& UpgradeManager::info(UpgradeId id) {
    return all()[static_cast<size_t>(id)];
}

UpgradeManager::UpgradeManager() : levels(all().size(), 0) {}

bool UpgradeManager::canTake(UpgradeId id) const {
    return level(id) < info(id).maxLevel;
}

void UpgradeManager::take(UpgradeId id) {
    if (canTake(id)) levels[static_cast<size_t>(id)]++;
}

void UpgradeManager::reset() {
    std::fill(levels.begin(), levels.end(), 0);
}

int UpgradeManager::totalTaken() const {
    int sum = 0;
    for (int l : levels) sum += l;
    return sum;
}

std::vector<UpgradeId> UpgradeManager::rollChoices(int finishedRound, std::mt19937& rng) const {
    bool wantAbility = finishedRound > 0 && finishedRound % ABILITY_EVERY == 0;
    std::vector<UpgradeId> pool;
    for (const UpgradeInfo& u : all()) {
        if (u.isAbility == wantAbility && canTake(u.id)) pool.push_back(u.id);
    }

    if (pool.empty()) {
        for (const UpgradeInfo& u : all()) {
            if (canTake(u.id)) pool.push_back(u.id);
        }
    }
    std::shuffle(pool.begin(), pool.end(), rng);
    if (pool.size() > 3) pool.resize(3);
    return pool;
}

PlayerModifiers UpgradeManager::modifiers() const {
    PlayerModifiers m;
    m.speedMul       = 1.f + 0.08f * level(UpgradeId::Speed);
    m.damageMul      = 1.f + 0.15f * level(UpgradeId::Damage);
    m.fireRateMul    = 1.f + 0.12f * level(UpgradeId::FireRate);
    m.maxHpBonus     = 20.f * level(UpgradeId::MaxHp);
    m.magazineBonus  = 3 * level(UpgradeId::Magazine);
    m.reserveBonus   = 20 * level(UpgradeId::Reserve);
    m.reloadTimeMul  = 1.f - 0.12f * level(UpgradeId::Reload);
    m.regenPerSecond = 0.4f * level(UpgradeId::Regen);
    m.dropChanceBonus = 0.04f * level(UpgradeId::Luck);
    m.damageTakenMul = 1.f - 0.07f * level(UpgradeId::Armor);

    m.doubleShot = level(UpgradeId::DoubleShot) > 0;
    m.tripleShot = level(UpgradeId::TripleShot) > 0;
    m.pierce     = level(UpgradeId::Pierce) > 0;
    m.vampire    = level(UpgradeId::Vampire) > 0;
    m.dash       = level(UpgradeId::Dash) > 0;
    m.shockwave  = level(UpgradeId::Shockwave) > 0;
    m.crit       = level(UpgradeId::Crit) > 0;
    m.explosive  = level(UpgradeId::Explosive) > 0;
    m.secondWind = level(UpgradeId::SecondWind) > 0;
    m.magnet     = level(UpgradeId::Magnet) > 0;
    m.slow       = level(UpgradeId::Slow) > 0;
    m.ricochet   = level(UpgradeId::Ricochet) > 0;
    m.blades     = level(UpgradeId::Blades) > 0;
    m.timeSlow   = level(UpgradeId::TimeSlow) > 0;
    m.frenzy     = level(UpgradeId::Frenzy) > 0;

    m.bulletDamageMul = bulletDamageFactor(bulletsPerShot(m.doubleShot, m.tripleShot));
    return m;
}

int UpgradeManager::bulletsPerShot(bool doubleShot, bool tripleShot) {
    return (doubleShot ? 2 : 1) * (tripleShot ? 3 : 1);
}

float UpgradeManager::bulletDamageFactor(int bullets) {
    if (bullets <= 1) return 1.f;
    if (bullets == 2) return 0.7f;
    if (bullets == 3) return 0.55f;
    return 0.4f;
}

std::vector<std::string> UpgradeManager::ownedSummary() const {
    std::vector<std::string> lines;
    for (const UpgradeInfo& u : all()) {
        int l = level(u.id);
        if (l == 0) continue;
        lines.push_back(u.isAbility ? u.name : u.name + " ур." + std::to_string(l));
    }
    return lines;
}

bool UpgradeManager::load(const std::string& path) {
    ConfigManager file;
    if (!file.load(path)) return false;
    for (const UpgradeInfo& u : all()) {
        int l = file.getInt(u.key, 0);
        levels[static_cast<size_t>(u.id)] = std::min(std::max(l, 0), u.maxLevel);
    }
    return true;
}

bool UpgradeManager::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out.is_open()) return false;
    for (const UpgradeInfo& u : all()) {
        out << u.key << "=" << level(u.id) << "\n";
    }
    return true;
}
