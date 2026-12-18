#pragma once
#include <SFML/Graphics.hpp>

enum class PickupType { Health, Ammo };

class Pickup {
public:
    Pickup(PickupType type, sf::Vector2f position);

    void update(float dt);

    PickupType type;
    sf::Vector2f position;
    float radius = 10.f;
    float lifetime;
    bool alive = true;
};
