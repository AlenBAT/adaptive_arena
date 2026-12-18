#include "Projectile.h"
#include "Constants.h"
#include <algorithm>

Projectile::Projectile(sf::Vector2f pos, sf::Vector2f vel, float dmg, float r, bool player)
    : position(pos), velocity(vel), damage(dmg), radius(r), fromPlayer(player) {}

void Projectile::update(float dt) {
    position += velocity * dt;

    if (bouncesLeft > 0) {
        bool bounced = false;
        if (position.x < 0.f || position.x > ARENA_WIDTH) { velocity.x = -velocity.x; bounced = true; }
        if (position.y < 0.f || position.y > ARENA_HEIGHT) { velocity.y = -velocity.y; bounced = true; }
        if (bounced) {
            bouncesLeft--;
            position.x = std::min(ARENA_WIDTH, std::max(0.f, position.x));
            position.y = std::min(ARENA_HEIGHT, std::max(0.f, position.y));
        }
    }

    if (position.x < -20.f || position.x > ARENA_WIDTH + 20.f ||
        position.y < -20.f || position.y > ARENA_HEIGHT + 20.f) {
        alive = false;
    }
}
