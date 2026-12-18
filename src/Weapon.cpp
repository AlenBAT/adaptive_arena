#include "Weapon.h"
#include "Constants.h"
#include <algorithm>

Weapon::Weapon() {
    configure(PlayerModifiers());
    reset();
}

void Weapon::configure(const PlayerModifiers& mods) {
    damage = WEAPON_DAMAGE * mods.damageMul;
    projectileSpeed = PROJECTILE_SPEED;
    fireInterval = 1.f / (WEAPON_FIRE_RATE * mods.fireRateMul);
    magazineSize = WEAPON_MAGAZINE + mods.magazineBonus;
    startReserve = WEAPON_START_RESERVE + mods.reserveBonus;

    reloadTime = WEAPON_RELOAD_TIME * std::max(0.4f, mods.reloadTimeMul);
}

void Weapon::reset() {
    ammoInMagazine = magazineSize;
    reserveAmmo = startReserve;
    cooldown = 0.f;
    reloadTimer = 0.f;
    reloading = false;
}

void Weapon::update(float dt) {
    if (cooldown > 0.f) cooldown -= dt;

    if (reloading) {
        reloadTimer -= dt;
        if (reloadTimer <= 0.f) {

            int need = magazineSize - ammoInMagazine;
            int taken = std::min(need, reserveAmmo);
            ammoInMagazine += taken;
            reserveAmmo -= taken;
            reloading = false;
        }
    }
}

bool Weapon::tryShoot() {
    if (reloading || cooldown > 0.f || ammoInMagazine <= 0) return false;
    ammoInMagazine--;
    cooldown = fireInterval / rateBoost;
    return true;
}

void Weapon::startReload() {
    if (reloading) return;
    if (ammoInMagazine >= magazineSize || reserveAmmo <= 0) return;
    reloading = true;
    reloadTimer = reloadTime;
}
