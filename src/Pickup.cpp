#include "Pickup.h"
#include "Constants.h"

Pickup::Pickup(PickupType t, sf::Vector2f pos) : type(t), position(pos), lifetime(PICKUP_LIFETIME) {}

void Pickup::update(float dt) {
    lifetime -= dt;
    if (lifetime <= 0.f) alive = false;
}
