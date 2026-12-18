#pragma once
#include "PlayerModifiers.h"

class Weapon {
public:
    Weapon();

    void configure(const PlayerModifiers& mods);
    void reset();
    void update(float dt);
    bool tryShoot();
    void startReload();
    void addReserve(int rounds) { reserveAmmo += rounds; }
    void setRateBoost(float boost) { rateBoost = boost; }

    bool isReloading() const { return reloading; }
    int magazine() const { return ammoInMagazine; }
    int reserve() const { return reserveAmmo; }
    bool outOfAmmo() const { return ammoInMagazine == 0 && reserveAmmo == 0; }

    float damage;
    float projectileSpeed;

private:
    float fireInterval;
    float rateBoost = 1.f;
    float cooldown = 0.f;
    int magazineSize;
    int startReserve;
    int ammoInMagazine;
    int reserveAmmo;
    float reloadTime;
    float reloadTimer = 0.f;
    bool reloading = false;
};
