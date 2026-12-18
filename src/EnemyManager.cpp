#include "EnemyManager.h"
#include "Constants.h"
#include "Geometry.h"
#include <algorithm>
#include <cmath>

static const float PI = 3.14159265f;

EnemyType EnemyManager::pickType(const DifficultyParams& params, std::mt19937& rng) const {
    std::uniform_real_distribution<double> uni(0.0, 1.0);
    std::vector<EnemyType> pool;
    if (uni(rng) < params.strongShare) {
        pool = {EnemyType::Tank, EnemyType::Ranged};
        if (params.eliteAllowed) pool.push_back(EnemyType::Elite);
        if (params.allowShielder) pool.push_back(EnemyType::Shielder);
        if (params.allowSniper) pool.push_back(EnemyType::Sniper);
        if (params.allowSplitter) pool.push_back(EnemyType::Splitter);
    } else {
        pool = {EnemyType::Basic, EnemyType::Basic, EnemyType::Basic, EnemyType::Fast, EnemyType::Fast};
        if (params.allowBomber) {
            pool.push_back(EnemyType::Bomber);
            pool.push_back(EnemyType::Bomber);
        }
    }
    return pool[static_cast<size_t>(uni(rng) * pool.size()) % pool.size()];
}

bool EnemyManager::specialRound(int roundNumber, EnemyType& type, std::string& name) {
    if (roundNumber % SPECIAL_EVERY != 0) return false;
    int k = (roundNumber / SPECIAL_EVERY - 1) % 5;
    if (k == 0) { type = EnemyType::Sniper;   name = "Снайперы"; }
    if (k == 1) { type = EnemyType::Elite;    name = "Элита-ловкачи"; }
    if (k == 2) { type = EnemyType::Bomber;   name = "Смертники"; }
    if (k == 3) { type = EnemyType::Shielder; name = "Щитовики"; }
    if (k == 4) { type = EnemyType::Splitter; name = "Делители"; }
    return true;
}

void EnemyManager::startWave(const DifficultyParams& params, int roundNumber, std::mt19937& rng) {
    waveParams = params;
    queue.clear();
    EnemyType special;
    std::string name;
    if (specialRound(roundNumber, special, name)) {

        int count = special == EnemyType::Bomber ? params.enemyCount : std::max(4, params.enemyCount / 2);
        for (int i = 0; i < count; i++) queue.push_back(special);
        if (special == EnemyType::Elite) waveParams.eliteDodge = std::max(waveParams.eliteDodge, 0.8);
    } else {
        for (int i = 0; i < params.enemyCount; i++) queue.push_back(pickType(params, rng));
    }
    nextToSpawn = 0;
    spawnTimer = 0.5f;
    nextId = 1;
    enemyList.clear();
    spawnRequests.clear();
    explosions.clear();
}

sf::Vector2f EnemyManager::randomEdgePosition(std::mt19937& rng) const {
    std::uniform_real_distribution<float> uni(0.f, 1.f);
    int edge = static_cast<int>(uni(rng) * 4.f) % 4;
    float m = 25.f;
    float x = m + uni(rng) * (ARENA_WIDTH - 2.f * m);
    float y = m + uni(rng) * (ARENA_HEIGHT - 2.f * m);
    if (edge == 0) return sf::Vector2f(x, m);
    if (edge == 1) return sf::Vector2f(x, ARENA_HEIGHT - m);
    if (edge == 2) return sf::Vector2f(m, y);
    return sf::Vector2f(ARENA_WIDTH - m, y);
}

void EnemyManager::requestSpawn(EnemyType type, sf::Vector2f position) {
    spawnRequests.push_back(SpawnRequest{type, position});
}

std::vector<Explosion> EnemyManager::takeExplosions() {
    std::vector<Explosion> result;
    result.swap(explosions);
    return result;
}

void EnemyManager::separateEnemies() {
    for (size_t i = 0; i < enemyList.size(); i++) {
        for (size_t j = i + 1; j < enemyList.size(); j++) {
            Enemy& a = enemyList[i];
            Enemy& b = enemyList[j];
            sf::Vector2f delta = b.position - a.position;
            float dist = delta.length();
            float minDist = a.radius + b.radius;
            if (dist >= minDist) continue;
            sf::Vector2f push = dist > 0.001f ? delta / dist : sf::Vector2f(1.f, 0.f);
            float half = (minDist - dist) * 0.5f;
            a.position -= push * half;
            b.position += push * half;
        }
    }
}

void EnemyManager::fireEnemy(const Enemy& e, std::vector<Projectile>& enemyShots,
                             sf::Vector2f playerPos, std::mt19937& rng) {
    if (e.type == EnemyType::Sniper) {
        enemyShots.push_back(Projectile(e.position, e.aimDir * 700.f, e.shotDamage, 6.f, false));
        return;
    }
    std::uniform_real_distribution<float> uni(-1.f, 1.f);
    sf::Vector2f toPlayer = playerPos - e.position;
    float angle = std::atan2(toPlayer.y, toPlayer.x) + uni(rng) * e.spreadDeg * PI / 180.f;
    float fan = e.burst == 2 ? 5.f : 9.f;
    for (int i = 0; i < e.burst; i++) {
        float offset = (i - (e.burst - 1) / 2.f) * fan * PI / 180.f;
        float a = angle + offset;
        sf::Vector2f vel(std::cos(a) * ENEMY_SHOT_SPEED, std::sin(a) * ENEMY_SHOT_SPEED);
        enemyShots.push_back(Projectile(e.position, vel, e.shotDamage, 5.f, false));
    }
}

void EnemyManager::update(float dt, sf::Vector2f playerPos, std::vector<Projectile>& enemyShots,
                          const std::vector<Projectile>& playerShots,
                          const std::vector<sf::FloatRect>& walls, std::mt19937& rng) {

    for (const SpawnRequest& r : spawnRequests) {
        enemyList.push_back(Enemy(nextId++, r.type, r.position, waveParams));
    }
    spawnRequests.clear();

    spawnTimer -= dt;
    if (nextToSpawn < queue.size() && spawnTimer <= 0.f) {
        enemyList.push_back(Enemy(nextId++, queue[nextToSpawn], randomEdgePosition(rng), waveParams));
        nextToSpawn++;
        spawnTimer = static_cast<float>(waveParams.spawnInterval);
    }

    grid.build(playerPos, walls);
    for (Enemy& e : enemyList) {
        EnemyAction action = e.update(dt, playerPos, playerShots, grid);
        if (action.shoot) fireEnemy(e, enemyShots, playerPos, rng);
        if (action.explode) explosions.push_back(Explosion{e.position, 75.f, e.shotDamage});
    }

    separateEnemies();

    for (Enemy& e : enemyList) {
        for (const sf::FloatRect& w : walls) pushCircleOutOfRect(e.position, e.radius, w);
    }
}

void EnemyManager::removeDead() {
    enemyList.erase(std::remove_if(enemyList.begin(), enemyList.end(),
                                   [](const Enemy& e) { return !e.isAlive(); }),
                    enemyList.end());
}

int EnemyManager::remaining() const {
    int alive = 0;
    for (const Enemy& e : enemyList) {
        if (e.isAlive()) alive++;
    }
    return alive + static_cast<int>(queue.size() - nextToSpawn) + static_cast<int>(spawnRequests.size());
}
