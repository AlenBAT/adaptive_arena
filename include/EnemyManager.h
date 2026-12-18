#pragma once
#include <random>
#include <string>
#include <vector>
#include "Enemy.h"
#include "Geometry.h"
#include "Projectile.h"

struct Explosion {
    sf::Vector2f position;
    float radius;
    float damage;
};

class EnemyManager {
public:
    void startWave(const DifficultyParams& params, int roundNumber, std::mt19937& rng);

    static bool specialRound(int roundNumber, EnemyType& type, std::string& name);

    void update(float dt, sf::Vector2f playerPos, std::vector<Projectile>& enemyShots,
                const std::vector<Projectile>& playerShots, const std::vector<sf::FloatRect>& walls,
                std::mt19937& rng);

    void requestSpawn(EnemyType type, sf::Vector2f position);
    std::vector<Explosion> takeExplosions();

    void removeDead();
    int remaining() const;
    std::vector<Enemy>& enemies() { return enemyList; }
    const std::vector<Enemy>& enemies() const { return enemyList; }

private:
    EnemyType pickType(const DifficultyParams& params, std::mt19937& rng) const;
    sf::Vector2f randomEdgePosition(std::mt19937& rng) const;
    void separateEnemies();
    void fireEnemy(const Enemy& e, std::vector<Projectile>& enemyShots, sf::Vector2f playerPos,
                   std::mt19937& rng);

    struct SpawnRequest {
        EnemyType type;
        sf::Vector2f position;
    };

    DifficultyParams waveParams;
    std::vector<EnemyType> queue;
    size_t nextToSpawn = 0;
    float spawnTimer = 0.f;
    int nextId = 1;
    std::vector<Enemy> enemyList;
    std::vector<SpawnRequest> spawnRequests;
    std::vector<Explosion> explosions;
    PathGrid grid;
};
