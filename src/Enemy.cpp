#include "Enemy.h"
#include "Constants.h"
#include "Geometry.h"
#include <algorithm>
#include <cmath>

Enemy::Enemy(int enemyId, EnemyType t, sf::Vector2f pos, const DifficultyParams& p)
    : id(enemyId), type(t), position(pos) {
    float baseHp = 40.f, baseSpeed = 90.f, baseDamage = 8.f;
    radius = 14.f;
    switch (type) {
        case EnemyType::Basic:     baseHp = 40.f;  baseSpeed = 90.f;  baseDamage = 8.f;  radius = 14.f; break;
        case EnemyType::Fast:      baseHp = 25.f;  baseSpeed = 170.f; baseDamage = 6.f;  radius = 11.f; break;
        case EnemyType::Tank:      baseHp = 120.f; baseSpeed = 60.f;  baseDamage = 14.f; radius = 22.f; break;
        case EnemyType::Ranged:    baseHp = 30.f;  baseSpeed = 70.f;  baseDamage = 0.f;  radius = 13.f; break;
        case EnemyType::Elite:     baseHp = 150.f; baseSpeed = 110.f; baseDamage = 15.f; radius = 18.f; break;
        case EnemyType::Bomber:    baseHp = 30.f;  baseSpeed = 125.f; baseDamage = 0.f;  radius = 12.f; break;
        case EnemyType::Splitter:  baseHp = 70.f;  baseSpeed = 85.f;  baseDamage = 8.f;  radius = 17.f; break;
        case EnemyType::Shielder:  baseHp = 90.f;  baseSpeed = 75.f;  baseDamage = 10.f; radius = 17.f; break;
        case EnemyType::Sniper:    baseHp = 35.f;  baseSpeed = 55.f;  baseDamage = 0.f;  radius = 12.f; break;
        case EnemyType::Swarmling: baseHp = 14.f;  baseSpeed = 140.f; baseDamage = 4.f;  radius = 8.f;  break;
    }
    maxHp = baseHp * static_cast<float>(p.enemyHpMul);
    hp = maxHp;

    speed = std::min(baseSpeed * static_cast<float>(p.enemySpeedMul), ENEMY_MAX_SPEED);
    float dmgMul = static_cast<float>(p.enemyDamageMul);
    contactDamage = baseDamage * dmgMul;
    if (type == EnemyType::Ranged) {
        shotDamage = 9.f * dmgMul;
        spreadDeg = static_cast<float>(p.rangedSpreadDeg);
        burst = p.rangedBurst;
    }
    if (type == EnemyType::Sniper) shotDamage = 26.f * dmgMul;
    if (type == EnemyType::Bomber) shotDamage = 28.f * dmgMul;
    if (type == EnemyType::Elite) dodge = static_cast<float>(p.eliteDodge);
}

EnemyAction Enemy::update(float dt, sf::Vector2f playerPos, const std::vector<Projectile>& playerShots,
                          const PathGrid& paths) {
    EnemyAction action;
    if (contactTimer > 0.f) contactTimer -= dt;
    if (slowTimer > 0.f) slowTimer -= dt;
    float moveSpeed = speed * (slowTimer > 0.f ? 0.6f : 1.f);

    sf::Vector2f toPlayer = playerPos - position;
    float dist = toPlayer.length();
    sf::Vector2f dir = dist > 0.001f ? toPlayer / dist : sf::Vector2f(0.f, 0.f);

    sf::Vector2f goal = paths.steer(position, playerPos, radius);
    sf::Vector2f toGoal = goal - position;
    float goalLen = toGoal.length();
    sf::Vector2f moveDir = goalLen > 0.001f ? toGoal / goalLen : sf::Vector2f(0.f, 0.f);
    float touchDist = radius + PLAYER_RADIUS - 2.f;

    if (type == EnemyType::Ranged) {

        if (dist > 320.f) rangedState = RangedState::Approach;
        else if (dist < 220.f) rangedState = RangedState::Retreat;
        else rangedState = RangedState::Shoot;

        if (rangedState == RangedState::Approach) position += moveDir * moveSpeed * dt;
        if (rangedState == RangedState::Retreat) position -= dir * moveSpeed * dt;

        shootTimer -= dt;
        if (rangedState == RangedState::Shoot && shootTimer <= 0.f) {
            shootTimer = 1.6f;
            action.shoot = true;
        }
    } else if (type == EnemyType::Sniper) {
        if (aimTimer > 0.f) {

            aimTimer -= dt;
            if (aimTimer > 0.4f) aimDir = dir;
            if (aimTimer <= 0.f) {
                action.shoot = true;
                shootTimer = 3.2f;
            }
        } else {
            shootTimer -= dt;
            if (dist > 520.f) position += moveDir * moveSpeed * dt;
            else if (dist < 380.f) position -= dir * moveSpeed * dt;
            if (shootTimer <= 0.f && dist < 650.f) {
                aimTimer = 1.3f;
                aimDir = dir;
            }
        }
    } else if (type == EnemyType::Bomber) {
        if (fuseTimer >= 0.f) {

            fuseTimer -= dt;
            if (fuseTimer <= 0.f) {
                action.explode = true;
                hp = 0.f;
            }
        } else {
            position += moveDir * moveSpeed * dt;
            if (dist < 75.f) fuseTimer = 0.6f;
        }
    } else if (recoilTimer > 0.f) {

        recoilTimer -= dt;
        position -= dir * moveSpeed * 0.8f * dt;
    } else if (type == EnemyType::Elite) {

        dashCooldown -= dt;
        if (dashTimer > 0.f) {
            dashTimer -= dt;
            position += dashVec * moveSpeed * 3.f * dt;
        } else {
            bool bulletComing = dodge > 0.01f && bulletAimedAtMe(playerShots);
            if (bulletComing || dashCooldown <= 0.f) {
                dashSide = -dashSide;
                dashVec = sf::Vector2f(-dir.y * dashSide, dir.x * dashSide);
                dashTimer = 0.25f;
                dashCooldown = 2.6f - 1.6f * dodge;
            }
            if (dist > touchDist) position += moveDir * moveSpeed * dt;
        }
    } else {

        if (dist > touchDist) position += moveDir * moveSpeed * dt;
    }

    position += knockVelocity * dt;
    knockVelocity *= std::max(0.f, 1.f - 7.f * dt);

    position.x = std::min(ARENA_WIDTH - radius, std::max(radius, position.x));
    position.y = std::min(ARENA_HEIGHT - radius, std::max(radius, position.y));
    return action;
}

float Enemy::takeDamage(float amount) {
    float applied = std::min(amount, hp);
    hp -= applied;
    return applied;
}

void Enemy::applyKnockback(sf::Vector2f impulse) {

    bool heavy = type == EnemyType::Tank || type == EnemyType::Shielder;
    knockVelocity += heavy ? impulse * 0.3f : impulse;
}

void Enemy::applySlow(float seconds) {
    slowTimer = std::max(slowTimer, seconds);
}

void Enemy::startRecoil() {
    recoilTimer = CONTACT_RECOIL;
}

bool Enemy::shieldBlocks(sf::Vector2f projectileVelocity, sf::Vector2f playerPos) const {
    if (type != EnemyType::Shielder) return false;
    float vLen = projectileVelocity.length();
    sf::Vector2f toPlayer = playerPos - position;
    float pLen = toPlayer.length();
    if (vLen < 1.f || pLen < 1.f) return false;
    sf::Vector2f facing = toPlayer / pLen;
    sf::Vector2f incoming = projectileVelocity / -vLen;
    return facing.x * incoming.x + facing.y * incoming.y > 0.5f;
}

sf::Color Enemy::color() const {
    switch (type) {
        case EnemyType::Basic:     return sf::Color(210, 70, 70);
        case EnemyType::Fast:      return sf::Color(240, 150, 40);
        case EnemyType::Tank:      return sf::Color(130, 60, 160);
        case EnemyType::Ranged:    return sf::Color(60, 170, 220);
        case EnemyType::Elite:     return sf::Color(240, 210, 50);
        case EnemyType::Bomber:

            return (isFusing() && static_cast<int>(fuseTimer * 14.f) % 2 == 0) ? sf::Color(255, 255, 255)
                                                                                  : sf::Color(255, 90, 170);
        case EnemyType::Splitter:  return sf::Color(110, 200, 90);
        case EnemyType::Shielder:  return sf::Color(150, 155, 185);
        case EnemyType::Sniper:    return sf::Color(30, 130, 130);
        case EnemyType::Swarmling: return sf::Color(170, 230, 120);
    }
    return sf::Color::White;
}

bool Enemy::bulletAimedAtMe(const std::vector<Projectile>& playerShots) const {
    for (const Projectile& p : playerShots) {
        float speedLen = p.velocity.length();
        if (!p.alive || speedLen < 1.f) continue;
        sf::Vector2f pd = p.velocity / speedLen;
        sf::Vector2f rel = position - p.position;
        float along = rel.x * pd.x + rel.y * pd.y;
        float cross = rel.x * pd.y - rel.y * pd.x;
        if (along > 0.f && along < 140.f && std::fabs(cross) < radius + 8.f) return true;
    }
    return false;
}
