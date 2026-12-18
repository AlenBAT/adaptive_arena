#pragma once

struct PlayerModifiers {

    float speedMul = 1.f;
    float damageMul = 1.f;
    float fireRateMul = 1.f;
    float reloadTimeMul = 1.f;
    float damageTakenMul = 1.f;
    float maxHpBonus = 0.f;
    int magazineBonus = 0;
    int reserveBonus = 0;
    float regenPerSecond = 0.f;
    float dropChanceBonus = 0.f;

    bool doubleShot = false;
    bool tripleShot = false;
    bool pierce = false;
    bool vampire = false;
    bool dash = false;
    bool shockwave = false;
    bool crit = false;
    bool explosive = false;
    bool secondWind = false;
    bool magnet = false;
    bool slow = false;
    bool ricochet = false;
    bool blades = false;
    bool timeSlow = false;
    bool frenzy = false;

    float bulletDamageMul = 1.f;
};
