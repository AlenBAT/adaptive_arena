#include "Arena.h"
#include "Constants.h"
#include "Geometry.h"

void Arena::addWall(float x, float y, float w, float h) {
    wallList.push_back(sf::FloatRect(sf::Vector2f(x, y), sf::Vector2f(w, h)));
}

sf::Vector2f Arena::playerStart() const {
    return sf::Vector2f(ARENA_WIDTH / 2.f, ARENA_HEIGHT / 2.f);
}

void Arena::generate(int roundNumber, std::mt19937& rng) {
    wallList.clear();
    const float W = ARENA_WIDTH, H = ARENA_HEIGHT, T = 28.f;
    int layout = (roundNumber - 1) % 6;
    if (layout < 0) layout += 6;

    if (layout == 0) {
        layoutName = "Открытая арена";
    } else if (layout == 1) {
        layoutName = "Колонны";
        addWall(250.f, 190.f, 80.f, 80.f);
        addWall(W - 330.f, 190.f, 80.f, 80.f);
        addWall(250.f, H - 270.f, 80.f, 80.f);
        addWall(W - 330.f, H - 270.f, 80.f, 80.f);
    } else if (layout == 2) {
        layoutName = "Развалины";

        std::uniform_real_distribution<float> uni(0.f, 1.f);
        int tries = 0;
        while (wallList.size() < 6 && tries++ < 200) {
            float w = 50.f + uni(rng) * 90.f, h = 50.f + uni(rng) * 90.f;
            float x = 70.f + uni(rng) * (W - 140.f - w);
            float y = 70.f + uni(rng) * (H - 140.f - h);
            sf::FloatRect r(sf::Vector2f(x, y), sf::Vector2f(w, h));
            sf::Vector2f c = r.position + r.size / 2.f;
            if ((c - playerStart()).length() < 170.f) continue;
            bool overlaps = false;
            for (const sf::FloatRect& o : wallList) {
                if (inflateRect(o, 40.f).findIntersection(r)) overlaps = true;
            }
            if (!overlaps) wallList.push_back(r);
        }
    } else if (layout == 3) {
        layoutName = "Коридоры";

        addWall(120.f, 220.f, 300.f, T);
        addWall(W - 420.f, 220.f, 300.f, T);
        addWall(120.f, H - 248.f, 300.f, T);
        addWall(W - 420.f, H - 248.f, 300.f, T);
    } else if (layout == 4) {
        layoutName = "Лабиринт";

        addWall(270.f, 90.f, T, 440.f);
        addWall(W - 270.f - T, H - 530.f, T, 440.f);
        addWall(380.f, 250.f, 110.f, T);
        addWall(W - 490.f, H - 278.f, 110.f, T);
    } else {
        layoutName = "Крепость";

        float cx = W / 2.f, cy = H / 2.f, hw = 190.f, hh = 150.f, gap = 60.f;
        addWall(cx - hw, cy - hh, hw - gap, T);
        addWall(cx + gap, cy - hh, hw - gap, T);
        addWall(cx - hw, cy + hh - T, hw - gap, T);
        addWall(cx + gap, cy + hh - T, hw - gap, T);
        addWall(cx - hw, cy - hh, T, hh - gap);
        addWall(cx - hw, cy + gap, T, hh - gap);
        addWall(cx + hw - T, cy - hh, T, hh - gap);
        addWall(cx + hw - T, cy + gap, T, hh - gap);
    }
}

bool Arena::containsPoint(sf::Vector2f p, float margin) const {
    for (const sf::FloatRect& w : wallList) {
        if (inflateRect(w, margin).contains(p)) return true;
    }
    return false;
}

void Arena::resolveCircle(sf::Vector2f& pos, float radius) const {
    for (const sf::FloatRect& w : wallList) pushCircleOutOfRect(pos, radius, w);
}

void Arena::draw(sf::RenderTarget& target) const {
    for (const sf::FloatRect& w : wallList) {
        sf::RectangleShape box(w.size);
        box.setPosition(w.position);
        box.setFillColor(sf::Color(70, 74, 90));
        box.setOutlineColor(sf::Color(120, 126, 150));
        box.setOutlineThickness(2.f);
        target.draw(box);
    }
}
