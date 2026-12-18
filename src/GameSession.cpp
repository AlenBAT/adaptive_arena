#include "GameSession.h"
#include "Constants.h"
#include "Geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

static const float PI = 3.14159265f;
static const float TIME_SLOW_DURATION = 4.f;
static const float TIME_SLOW_COOLDOWN = 18.f;
static const float TIME_SLOW_FACTOR = 0.35f;
static const float BLADE_ORBIT = 58.f;
static const float BLADE_RADIUS = 11.f;

GameSession::GameSession() : rng(std::random_device{}()) {}

void GameSession::start(int roundNumber, const DifficultyParams& p, const PlayerModifiers& m) {
    params = p;
    mods = m;
    round = roundNumber;
    arena.generate(roundNumber, rng);
    player.applyModifiers(mods);
    player.reset();
    player.position = arena.playerStart();
    projectiles.clear();
    enemyShots.clear();
    pickups.clear();
    effects.clear();
    bladeCooldowns.clear();
    elapsed = 0.f;
    finished = false;
    won = false;
    shockCooldown = timeSlowCooldown = timeSlowTimer = frenzyTimer = 0.f;
    bladeAngle = 0.f;
    secondWindUsed = false;
    emptyTimer = 0.f;
    shotsFired = shotCounter = kills = pickupsCollected = 0;
    hitShotIds.clear();
    damageDealt = damageTaken = 0.0;
    lastKillTime = 0.f;
    enemyManager.startWave(params, round, rng);
}

static bool circlesOverlap(sf::Vector2f a, float ra, sf::Vector2f b, float rb) {
    float r = ra + rb;
    return (a - b).lengthSquared() < r * r;
}

void GameSession::requestDash(sf::Vector2f moveDir) {
    if (finished) return;
    if (player.startDash(moveDir)) {
        addEffect(player.position, 30.f, 0.25f, sf::Color(160, 200, 255));
    }
}

void GameSession::requestShockwave() {
    if (finished || !mods.shockwave || shockCooldown > 0.f) return;
    shockCooldown = SHOCKWAVE_COOLDOWN;
    for (Enemy& e : enemyManager.enemies()) {
        if (!e.isAlive()) continue;
        sf::Vector2f delta = e.position - player.position;
        float dist = delta.length();
        if (dist > SHOCKWAVE_RADIUS + e.radius) continue;
        sf::Vector2f dir = dist > 0.001f ? delta / dist : sf::Vector2f(1.f, 0.f);
        damageEnemy(e, SHOCKWAVE_DAMAGE * mods.damageMul, dir * 650.f);
    }
    for (Projectile& s : enemyShots) {
        if ((s.position - player.position).length() < SHOCKWAVE_RADIUS) s.kill();
    }
    addEffect(player.position, SHOCKWAVE_RADIUS, 0.4f, sf::Color(120, 220, 255));
}

void GameSession::requestTimeSlow() {
    if (finished || !mods.timeSlow || timeSlowCooldown > 0.f) return;
    timeSlowCooldown = TIME_SLOW_COOLDOWN;
    timeSlowTimer = TIME_SLOW_DURATION;
}

void GameSession::update(float dt, sf::Vector2f moveDir, sf::Vector2f aimPoint, bool shooting) {
    if (finished) return;
    elapsed += dt;
    if (shockCooldown > 0.f) shockCooldown -= dt;
    if (timeSlowCooldown > 0.f) timeSlowCooldown -= dt;

    float enemyDt = dt;
    if (timeSlowTimer > 0.f) {
        enemyDt = dt * TIME_SLOW_FACTOR;
        timeSlowTimer -= dt;
    }

    player.update(dt, moveDir);
    arena.resolveCircle(player.position, player.radius);
    sf::Vector2f toAim = aimPoint - player.position;
    if (toAim.length() > 1.f) player.aimDirection = toAim.normalized();

    if (frenzyTimer > 0.f) frenzyTimer -= dt;
    player.weapon.setRateBoost(frenzyTimer > 0.f ? 1.45f : 1.f);

    if (player.weapon.outOfAmmo()) {
        emptyTimer += dt;
        if (emptyTimer >= 1.5f) { player.weapon.addReserve(1); emptyTimer = 0.f; }
    } else {
        emptyTimer = 0.f;
    }

    if (shooting) {
        if (player.weapon.tryShoot()) {
            fireWeapon();
        } else if (player.weapon.magazine() == 0) {
            player.weapon.startReload();
        }
    }

    enemyManager.update(enemyDt, player.position, enemyShots, projectiles, arena.walls(), rng);
    updateProjectiles(dt, enemyDt);
    updateExplosions();
    updateBlades(dt);
    updateContacts();
    updatePickups(dt);
    updateEffects(dt);

    enemyManager.removeDead();
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
                                     [](const Projectile& p) { return !p.alive; }), projectiles.end());
    enemyShots.erase(std::remove_if(enemyShots.begin(), enemyShots.end(),
                                    [](const Projectile& p) { return !p.alive; }), enemyShots.end());
    checkEnd();
}

void GameSession::fireWeapon() {
    shotsFired++;
    shotCounter++;
    std::uniform_real_distribution<float> uni(0.f, 1.f);
    bool isCrit = mods.crit && uni(rng) < 0.2f;
    float damage = player.weapon.damage * mods.bulletDamageMul * (isCrit ? 2.f : 1.f);

    std::vector<float> lateral = mods.doubleShot ? std::vector<float>{-6.f, 6.f} : std::vector<float>{0.f};
    std::vector<float> angles = mods.tripleShot ? std::vector<float>{-10.f, 0.f, 10.f} : std::vector<float>{0.f};

    sf::Vector2f aim = player.aimDirection;
    sf::Vector2f perp(-aim.y, aim.x);
    for (float side : lateral) {
        for (float deg : angles) {
            float rad = deg * PI / 180.f;

            sf::Vector2f dir(aim.x * std::cos(rad) - aim.y * std::sin(rad),
                             aim.x * std::sin(rad) + aim.y * std::cos(rad));
            sf::Vector2f start = player.position + aim * player.radius + perp * side;
            Projectile p(start, dir * player.weapon.projectileSpeed, damage, 4.f, true);
            p.shotId = shotCounter;
            p.pierceLeft = mods.pierce ? 2 : 0;
            p.bouncesLeft = mods.ricochet ? 2 : 0;
            p.crit = isCrit;
            projectiles.push_back(p);
        }
    }
}

void GameSession::damageEnemy(Enemy& e, float damage, sf::Vector2f knockback) {
    if (!e.isAlive()) return;
    damageDealt += e.takeDamage(damage);
    e.applyKnockback(knockback);
    if (e.isAlive()) return;

    kills++;
    lastKillTime = elapsed;
    if (e.type != EnemyType::Swarmling) dropPickup(e.position);
    if (mods.vampire) player.heal(2.f);
    if (mods.frenzy) frenzyTimer = 2.5f;
    if (e.type == EnemyType::Splitter) {

        enemyManager.requestSpawn(EnemyType::Swarmling, e.position + sf::Vector2f(-14.f, 0.f));
        enemyManager.requestSpawn(EnemyType::Swarmling, e.position + sf::Vector2f(14.f, 0.f));
    }
}

void GameSession::explode(sf::Vector2f center, float damage, int exceptEnemyId) {
    const float radius = 55.f;
    for (Enemy& e : enemyManager.enemies()) {
        if (!e.isAlive() || e.id == exceptEnemyId) continue;
        sf::Vector2f delta = e.position - center;
        if (delta.length() > radius + e.radius) continue;
        sf::Vector2f dir = delta.length() > 0.001f ? delta.normalized() : sf::Vector2f(1.f, 0.f);
        damageEnemy(e, damage, dir * (HIT_KNOCKBACK * 0.5f));
    }
    addEffect(center, radius, 0.25f, sf::Color(255, 160, 60));
}

void GameSession::bounceOffWall(Projectile& p, float dt, const sf::FloatRect& wall) {
    sf::FloatRect big = inflateRect(wall, p.radius);
    sf::Vector2f old = p.position - p.velocity * dt;
    if (big.contains(sf::Vector2f(p.position.x, old.y))) p.velocity.x = -p.velocity.x;
    else if (big.contains(sf::Vector2f(old.x, p.position.y))) p.velocity.y = -p.velocity.y;
    else p.velocity = -p.velocity;
    p.position = old;
    p.bouncesLeft--;
}

void GameSession::updateProjectiles(float dt, float enemyDt) {

    for (Projectile& p : projectiles) {
        p.update(dt);
        if (!p.alive) continue;

        for (const sf::FloatRect& w : arena.walls()) {
            if (!inflateRect(w, p.radius).contains(p.position)) continue;
            if (p.bouncesLeft > 0) bounceOffWall(p, dt, w);
            else p.kill();
            break;
        }
        if (!p.alive) continue;

        for (Enemy& e : enemyManager.enemies()) {
            if (!e.isAlive()) continue;
            if (std::find(p.hitEnemyIds.begin(), p.hitEnemyIds.end(), e.id) != p.hitEnemyIds.end()) continue;
            if (!circlesOverlap(p.position, p.radius, e.position, e.radius)) continue;

            p.hitEnemyIds.push_back(e.id);
            hitShotIds.insert(p.shotId);
            sf::Vector2f dir = p.velocity.normalized();

            if (e.shieldBlocks(p.velocity, player.position)) {
                damageEnemy(e, p.damage * 0.2f, dir * (HIT_KNOCKBACK * 0.3f));
                addEffect(p.position, 16.f, 0.15f, sf::Color(170, 210, 255));
                p.kill();
                break;
            }

            damageEnemy(e, p.damage, dir * HIT_KNOCKBACK);
            if (mods.slow) e.applySlow(1.5f);
            if (mods.explosive) explode(e.position, p.damage * 0.5f, e.id);

            if (p.pierceLeft > 0) p.pierceLeft--;
            else { p.kill(); break; }
        }
    }

    for (Projectile& p : enemyShots) {
        p.update(enemyDt);
        if (!p.alive) continue;
        if (arena.containsPoint(p.position, p.radius)) { p.kill(); continue; }
        if (circlesOverlap(p.position, p.radius, player.position, player.radius)) {
            p.kill();
            damageTaken += player.takeDamage(p.damage);
        }
    }
}

void GameSession::updateExplosions() {
    for (const Explosion& ex : enemyManager.takeExplosions()) {
        addEffect(ex.position, ex.radius, 0.35f, sf::Color(255, 90, 90));
        if (circlesOverlap(ex.position, ex.radius, player.position, player.radius)) {
            damageTaken += player.takeDamage(ex.damage);
        }
    }
}

void GameSession::updateBlades(float dt) {
    for (auto it = bladeCooldowns.begin(); it != bladeCooldowns.end();) {
        it->second -= dt;
        if (it->second <= 0.f) it = bladeCooldowns.erase(it);
        else ++it;
    }
    if (!mods.blades) return;
    bladeAngle += 3.2f * dt;
    for (int k = 0; k < 2; k++) {
        float a = bladeAngle + k * PI;
        sf::Vector2f pos = player.position + sf::Vector2f(std::cos(a), std::sin(a)) * BLADE_ORBIT;
        for (Enemy& e : enemyManager.enemies()) {
            if (!e.isAlive() || bladeCooldowns.count(e.id)) continue;
            if (!circlesOverlap(pos, BLADE_RADIUS, e.position, e.radius)) continue;
            bladeCooldowns[e.id] = 0.45f;
            sf::Vector2f delta = e.position - player.position;
            sf::Vector2f dir = delta.length() > 0.001f ? delta.normalized() : sf::Vector2f(1.f, 0.f);
            damageEnemy(e, 14.f * mods.damageMul, dir * (HIT_KNOCKBACK * 0.6f));
        }
        for (Projectile& s : enemyShots) {
            if (circlesOverlap(pos, BLADE_RADIUS, s.position, s.radius)) s.kill();
        }
    }
}

void GameSession::updateContacts() {
    for (Enemy& e : enemyManager.enemies()) {
        if (!e.isAlive() || e.contactDamage <= 0.f || e.contactTimer > 0.f) continue;
        if (circlesOverlap(e.position, e.radius, player.position, player.radius)) {
            float applied = player.takeDamage(e.contactDamage);
            if (applied > 0.f) {
                damageTaken += applied;
                e.contactTimer = CONTACT_COOLDOWN;
                e.startRecoil();
            }
        }
    }
}

void GameSession::updatePickups(float dt) {
    for (Pickup& pk : pickups) {
        pk.update(dt);
        if (!pk.alive) continue;
        if (mods.magnet) {

            sf::Vector2f delta = player.position - pk.position;
            float dist = delta.length();
            if (dist < 200.f && dist > 1.f) pk.position += delta / dist * 320.f * dt;
        }
        if (circlesOverlap(pk.position, pk.radius, player.position, player.radius)) {
            if (pk.type == PickupType::Health) player.heal(HEALTH_PICKUP_AMOUNT);
            else player.weapon.addReserve(AMMO_PICKUP_AMOUNT);
            pk.alive = false;
            pickupsCollected++;
        }
    }
    pickups.erase(std::remove_if(pickups.begin(), pickups.end(),
                                 [](const Pickup& p) { return !p.alive; }), pickups.end());
}

void GameSession::updateEffects(float dt) {
    for (Effect& e : effects) e.life -= dt;
    effects.erase(std::remove_if(effects.begin(), effects.end(),
                                 [](const Effect& e) { return e.life <= 0.f; }), effects.end());
}

void GameSession::addEffect(sf::Vector2f position, float radius, float life, sf::Color color) {
    effects.push_back(Effect{position, radius, life, life, color});
}

void GameSession::dropPickup(sf::Vector2f position) {
    std::uniform_real_distribution<double> uni(0.0, 1.0);
    double chance = std::min(0.6, params.pickupDropChance + mods.dropChanceBonus);
    if (uni(rng) >= chance) return;
    PickupType type = uni(rng) < 0.55 ? PickupType::Ammo : PickupType::Health;
    pickups.push_back(Pickup(type, position));
}

void GameSession::checkEnd() {
    if (player.isDead() && mods.secondWind && !secondWindUsed) {
        secondWindUsed = true;
        player.hp = player.maxHp * 0.5f;
        player.grantInvulnerability(2.f);
        for (Enemy& e : enemyManager.enemies()) {
            sf::Vector2f delta = e.position - player.position;
            if (delta.length() < 220.f && delta.length() > 0.001f) e.applyKnockback(delta.normalized() * 600.f);
        }
        enemyShots.clear();
        addEffect(player.position, 220.f, 0.6f, sf::Color(120, 255, 140));
    }

    if (player.isDead()) {
        finished = true;
        won = false;
    } else if (enemyManager.remaining() == 0) {
        finished = true;
        won = true;
    } else if (elapsed >= params.timeLimit) {
        finished = true;
        won = false;
        elapsed = static_cast<float>(params.timeLimit);
    }
}

RoundStats GameSession::makeStats() const {
    RoundStats s;
    s.roundNumber = round;
    s.shotsFired = shotsFired;
    s.shotsHit = static_cast<int>(hitShotIds.size());
    s.accuracy = shotsFired > 0 ? static_cast<double>(s.shotsHit) / shotsFired : 0.0;
    s.kills = kills;
    s.damageDealt = damageDealt;
    s.damageTaken = damageTaken;
    s.roundTime = elapsed;
    s.timeLimit = params.timeLimit;

    s.avgKillInterval = kills > 0 ? lastKillTime / kills : params.timeLimit;
    s.ammoUsed = shotsFired;
    s.pickups = pickupsCollected;
    s.won = won;
    s.hpFraction = std::max(0.f, player.hp) / player.maxHp;
    return s;
}

void GameSession::draw(sf::RenderTarget& target) const {

    sf::RectangleShape floor(sf::Vector2f(ARENA_WIDTH, ARENA_HEIGHT));
    floor.setFillColor(sf::Color(28, 30, 36));
    target.draw(floor);
    arena.draw(target);

    sf::CircleShape circle;

    for (const Enemy& e : enemyManager.enemies()) {
        if (e.type != EnemyType::Sniper || !e.isAiming()) continue;
        float length = 0.f;
        while (length < 1100.f) {
            sf::Vector2f p = e.position + e.aimDir * length;
            if (p.x < 0.f || p.x > ARENA_WIDTH || p.y < 0.f || p.y > ARENA_HEIGHT || arena.containsPoint(p, 0.f)) break;
            length += 8.f;
        }
        sf::RectangleShape laser(sf::Vector2f(length, 2.f));
        laser.setOrigin(sf::Vector2f(0.f, 1.f));
        laser.setPosition(e.position);
        laser.setRotation(sf::radians(std::atan2(e.aimDir.y, e.aimDir.x)));
        laser.setFillColor(sf::Color(255, 70, 70, 190));
        target.draw(laser);
    }

    for (const Pickup& pk : pickups) {
        circle.setRadius(pk.radius);
        circle.setOrigin(sf::Vector2f(pk.radius, pk.radius));
        circle.setPosition(pk.position);
        circle.setFillColor(pk.type == PickupType::Health ? sf::Color(80, 220, 100) : sf::Color(230, 200, 80));
        target.draw(circle);
    }

    for (const Enemy& e : enemyManager.enemies()) {
        circle.setRadius(e.radius);
        circle.setOrigin(sf::Vector2f(e.radius, e.radius));
        circle.setPosition(e.position);
        circle.setFillColor(e.color());
        circle.setOutlineThickness(e.isSlowed() ? 3.f : 0.f);
        circle.setOutlineColor(sf::Color(130, 220, 255));
        target.draw(circle);
        circle.setOutlineThickness(0.f);

        if (e.type == EnemyType::Shielder) {
            sf::Vector2f toPlayer = player.position - e.position;
            float ang = std::atan2(toPlayer.y, toPlayer.x);
            sf::RectangleShape shield(sf::Vector2f(7.f, e.radius * 2.2f));
            shield.setOrigin(sf::Vector2f(-e.radius - 2.f, e.radius * 1.1f));
            shield.setPosition(e.position);
            shield.setRotation(sf::radians(ang));
            shield.setFillColor(sf::Color(190, 225, 255));
            target.draw(shield);
        }

        float barW = e.radius * 2.f;
        sf::RectangleShape back(sf::Vector2f(barW, 3.f));
        back.setPosition(sf::Vector2f(e.position.x - e.radius, e.position.y - e.radius - 7.f));
        back.setFillColor(sf::Color(60, 60, 60));
        target.draw(back);
        sf::RectangleShape front(sf::Vector2f(barW * std::max(0.f, e.hp / e.maxHp), 3.f));
        front.setPosition(back.getPosition());
        front.setFillColor(sf::Color(220, 60, 60));
        target.draw(front);
    }

    for (const Projectile& p : projectiles) {
        circle.setRadius(p.radius);
        circle.setOrigin(sf::Vector2f(p.radius, p.radius));
        circle.setPosition(p.position);
        circle.setFillColor(p.crit ? sf::Color(255, 170, 60) : sf::Color(255, 255, 160));
        target.draw(circle);
    }
    for (const Projectile& p : enemyShots) {
        circle.setRadius(p.radius);
        circle.setOrigin(sf::Vector2f(p.radius, p.radius));
        circle.setPosition(p.position);
        circle.setFillColor(sf::Color(255, 120, 80));
        target.draw(circle);
    }

    if (mods.blades) {
        for (int k = 0; k < 2; k++) {
            float a = bladeAngle + k * PI;
            circle.setRadius(BLADE_RADIUS);
            circle.setOrigin(sf::Vector2f(BLADE_RADIUS, BLADE_RADIUS));
            circle.setPosition(player.position + sf::Vector2f(std::cos(a), std::sin(a)) * BLADE_ORBIT);
            circle.setFillColor(sf::Color(210, 235, 255));
            target.draw(circle);
        }
    }

    for (const Effect& ef : effects) {
        float t = 1.f - ef.life / ef.maxLife;
        float r = ef.radius * (0.35f + 0.65f * t);
        sf::CircleShape ring(r);
        ring.setOrigin(sf::Vector2f(r, r));
        ring.setPosition(ef.position);
        ring.setFillColor(sf::Color::Transparent);
        sf::Color c = ef.color;
        c.a = static_cast<std::uint8_t>(255.f * (1.f - t));
        ring.setOutlineColor(c);
        ring.setOutlineThickness(4.f);
        target.draw(ring);
    }

    sf::RectangleShape aim(sf::Vector2f(player.radius + 14.f, 4.f));
    aim.setOrigin(sf::Vector2f(0.f, 2.f));
    aim.setPosition(player.position);
    aim.setRotation(sf::radians(std::atan2(player.aimDirection.y, player.aimDirection.x)));
    aim.setFillColor(sf::Color(200, 200, 200));
    target.draw(aim);

    circle.setRadius(player.radius);
    circle.setOrigin(sf::Vector2f(player.radius, player.radius));
    circle.setPosition(player.position);
    bool blink = player.isInvulnerable() && static_cast<int>(elapsed * 20.f) % 2 == 0;
    circle.setFillColor(blink ? sf::Color(200, 225, 255) : sf::Color(70, 140, 240));
    target.draw(circle);

    if (timeSlowTimer > 0.f) {
        sf::RectangleShape tint(sf::Vector2f(ARENA_WIDTH, ARENA_HEIGHT));
        tint.setFillColor(sf::Color(80, 120, 255, 40));
        target.draw(tint);
    }
}
