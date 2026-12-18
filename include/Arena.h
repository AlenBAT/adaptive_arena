#pragma once
#include <random>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

class Arena {
public:
    void generate(int roundNumber, std::mt19937& rng);

    const std::vector<sf::FloatRect>& walls() const { return wallList; }
    const std::string& name() const { return layoutName; }
    sf::Vector2f playerStart() const;

    bool containsPoint(sf::Vector2f p, float margin) const;
    void resolveCircle(sf::Vector2f& pos, float radius) const;
    void draw(sf::RenderTarget& target) const;

private:
    void addWall(float x, float y, float w, float h);

    std::vector<sf::FloatRect> wallList;
    std::string layoutName;
};
