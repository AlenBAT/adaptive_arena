#pragma once
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "Arena.h"
#include "DifficultyManager.h"
#include "EnemyManager.h"
#include "Pickup.h"
#include "Player.h"
#include "PlayerModifiers.h"
#include "Projectile.h"
#include "StatisticsManager.h"

struct Effect {
    sf::Vector2f position;
    float radius;
    float life;
    float maxLife;
    sf::Color color;
};

class GameSession {
public:
    GameSession();

    void start(int roundNumber, const DifficultyParams& params, const PlayerModifiers& mods);
    void requestReload() { player.weapon.startReload(); }
    void requestDash(sf::Vector2f moveDir);
    void requestShockwave();
    void requestTimeSlow();
    void update(float dt, sf::Vector2f moveDir, sf::Vector2f aimPoint, bool shooting);
    void draw(sf::RenderTarget& target) const;

    bool isFinished() const { return finished; }
    bool isWon() const { return won; }
    RoundStats makeStats() const;

    const Player& getPlayer() const { return player; }
    const EnemyManager& getEnemyManager() const { return enemyManager; }
    const Arena& getArena() const { return arena; }
    const PlayerModifiers& modifiers() const { return mods; }
    int roundNumber() const { return round; }
    int enemiesRemaining() const { return enemyManager.remaining(); }
    float timeLeft() const { return static_cast<float>(params.timeLimit) - elapsed; }
    float shockwaveCooldownLeft() const { return shockCooldown; }
    float timeSlowCooldownLeft() const { return timeSlowCooldown; }

private:
    void fireWeapon();
    void updateProjectiles(float dt, float enemyDt);
    void updateExplosions();
    void updateBlades(float dt);
    void updateContacts();
    void updatePickups(float dt);
    void updateEffects(float dt);
    void damageEnemy(Enemy& enemy, float damage, sf::Vector2f knockback);
    void explode(sf::Vector2f center, float damage, int exceptEnemyId);
    void bounceOffWall(Projectile& p, float dt, const sf::FloatRect& wall);
    void dropPickup(sf::Vector2f position);
    void addEffect(sf::Vector2f position, float radius, float life, sf::Color color);
    void checkEnd();

    Arena arena;
    Player player;
    EnemyManager enemyManager;
    std::vector<Projectile> projectiles;
    std::vector<Projectile> enemyShots;
    std::vector<Pickup> pickups;
    std::vector<Effect> effects;
    DifficultyParams params;
    PlayerModifiers mods;
    std::mt19937 rng;

    int round = 0;
    float elapsed = 0.f;
    bool finished = false;
    bool won = false;
    float shockCooldown = 0.f;
    float timeSlowCooldown = 0.f;
    float timeSlowTimer = 0.f;
    float frenzyTimer = 0.f;
    float bladeAngle = 0.f;
    float emptyTimer = 0.f;
    std::map<int, float> bladeCooldowns;
    bool secondWindUsed = false;

    int shotsFired = 0;
    int shotCounter = 0;
    std::set<int> hitShotIds;
    int kills = 0;
    double damageDealt = 0.0;
    double damageTaken = 0.0;
    float lastKillTime = 0.f;
    int pickupsCollected = 0;
};
