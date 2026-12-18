#include "Player.h"
#include "Constants.h"
#include <algorithm>

Player::Player() {
    radius = PLAYER_RADIUS;
    applyModifiers(PlayerModifiers());
    reset();
}

void Player::applyModifiers(const PlayerModifiers& m) {
    mods = m;
    maxHp = PLAYER_MAX_HP + m.maxHpBonus;
    speed = PLAYER_SPEED * m.speedMul;
    weapon.configure(m);
}

void Player::reset() {
    position = sf::Vector2f(ARENA_WIDTH / 2.f, ARENA_HEIGHT / 2.f);
    hp = maxHp;
    weapon.reset();
    invulnTimer = 0.f;
    dashTimer = 0.f;
    dashCooldown = 0.f;
}

void Player::update(float dt, sf::Vector2f moveDir) {
    if (invulnTimer > 0.f) invulnTimer -= dt;
    if (dashCooldown > 0.f) dashCooldown -= dt;

    if (dashTimer > 0.f) {

        dashTimer -= dt;
        position += dashDir * DASH_SPEED * dt;
    } else {

        float len = moveDir.length();
        if (len > 0.f) position += moveDir / len * speed * dt;
    }

    position.x = std::min(ARENA_WIDTH - radius, std::max(radius, position.x));
    position.y = std::min(ARENA_HEIGHT - radius, std::max(radius, position.y));

    if (mods.regenPerSecond > 0.f && hp > 0.f) heal(mods.regenPerSecond * dt);
    weapon.update(dt);
}

bool Player::startDash(sf::Vector2f dir) {
    if (!mods.dash || dashCooldown > 0.f || dashTimer > 0.f) return false;

    dashDir = dir.length() > 0.f ? dir.normalized() : aimDirection;
    dashTimer = DASH_TIME;
    dashCooldown = DASH_COOLDOWN;
    invulnTimer = std::max(invulnTimer, DASH_TIME + 0.1f);
    return true;
}

float Player::takeDamage(float amount) {
    if (invulnTimer > 0.f || amount <= 0.f) return 0.f;
    float applied = std::min(amount * mods.damageTakenMul, hp);
    hp -= applied;
    invulnTimer = PLAYER_HIT_INVULN;
    return applied;
}

void Player::heal(float amount) {
    hp = std::min(maxHp, hp + amount);
}

void Player::grantInvulnerability(float seconds) {
    invulnTimer = std::max(invulnTimer, seconds);
}
