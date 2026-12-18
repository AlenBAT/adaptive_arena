#pragma once
#include <vector>
#include <SFML/Graphics.hpp>
#include "DifficultyManager.h"
#include "Geometry.h"
#include "Projectile.h"

enum class EnemyType { Basic, Fast, Tank, Ranged, Elite, Bomber, Splitter, Shielder, Sniper, Swarmling };

enum class RangedState { Approach, Retreat, Shoot };

struct EnemyAction {
    bool shoot = false;
    bool explode = false;
};

class Enemy {
public:
    Enemy(int id, EnemyType type, sf::Vector2f position, const DifficultyParams& params);

    EnemyAction update(float dt, sf::Vector2f playerPos, const std::vector<Projectile>& playerShots,
                       const PathGrid& paths);
    float takeDamage(float amount);

    void applyKnockback(sf::Vector2f impulse);
    void applySlow(float seconds);
    void startRecoil();

    bool shieldBlocks(sf::Vector2f projectileVelocity, sf::Vector2f playerPos) const;

    bool isAlive() const { return hp > 0.f; }
    bool isSlowed() const { return slowTimer > 0.f; }
    bool isFusing() const { return fuseTimer >= 0.f; }
    bool isAiming() const { return aimTimer > 0.f; }
    sf::Color color() const;

    int id;
    EnemyType type;
    sf::Vector2f position;
    float radius;
    float hp;
    float maxHp;
    float speed;
    float contactDamage;
    float contactTimer = 0.f;
    float shotDamage = 0.f;
    float spreadDeg = 0.f;
    int burst = 1;
    sf::Vector2f aimDir{1.f, 0.f};
    RangedState rangedState = RangedState::Approach;

private:
    bool bulletAimedAtMe(const std::vector<Projectile>& playerShots) const;
    float shootTimer = 1.0f;
    float aimTimer = 0.f;
    float fuseTimer = -1.f;
    float dodge = 0.f;
    float dashCooldown = 2.0f;
    float dashTimer = 0.f;
    float dashSide = 1.f;
    sf::Vector2f dashVec{0.f, 0.f};
    float slowTimer = 0.f;
    float recoilTimer = 0.f;
    sf::Vector2f knockVelocity{0.f, 0.f};
};
