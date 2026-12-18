#pragma once
#include <SFML/Graphics.hpp>
#include "PlayerModifiers.h"
#include "Weapon.h"

class Player {
public:
    Player();

    void applyModifiers(const PlayerModifiers& mods);
    void reset();
    void update(float dt, sf::Vector2f moveDir);
    bool startDash(sf::Vector2f dir);
    float takeDamage(float amount);
    void heal(float amount);
    void grantInvulnerability(float seconds);

    bool isDead() const { return hp <= 0.f; }
    bool isInvulnerable() const { return invulnTimer > 0.f; }
    bool isDashing() const { return dashTimer > 0.f; }
    float dashCooldownLeft() const { return dashCooldown; }

    sf::Vector2f position;
    sf::Vector2f aimDirection{1.f, 0.f};
    float radius;
    float hp;
    float maxHp;
    float speed;
    Weapon weapon;

private:
    PlayerModifiers mods;
    float invulnTimer = 0.f;
    float dashTimer = 0.f;
    float dashCooldown = 0.f;
    sf::Vector2f dashDir{1.f, 0.f};
};
