#pragma once
#include <vector>
#include <SFML/Graphics.hpp>

class Projectile {
public:
    Projectile(sf::Vector2f position, sf::Vector2f velocity, float damage,
               float radius, bool fromPlayer);

    void update(float dt);
    void kill() { alive = false; }

    sf::Vector2f position;
    sf::Vector2f velocity;
    float damage;
    float radius;
    bool fromPlayer;
    bool alive = true;

    int shotId = 0;
    int pierceLeft = 0;
    int bouncesLeft = 0;
    bool crit = false;
    std::vector<int> hitEnemyIds;
};
