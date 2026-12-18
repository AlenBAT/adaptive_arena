#pragma once
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "GameSession.h"

struct ChartSeries {
    std::string name;
    std::vector<double> values;
    sf::Color color;
};

class HUD {
public:
    HUD();

    void drawText(sf::RenderTarget& target, const std::string& text, float x, float y,
                  unsigned size = 18, sf::Color color = sf::Color::White, bool centered = false) const;
    void drawBar(sf::RenderTarget& target, float x, float y, float w, float h,
                 float fraction, sf::Color fill) const;
    void drawButton(sf::RenderTarget& target, const sf::FloatRect& rect,
                    const std::string& label, bool hovered) const;
    void drawUpgradeCard(sf::RenderTarget& target, const sf::FloatRect& rect, const std::string& title,
                         const std::string& description, const std::string& levelText,
                         bool isAbility, bool hovered) const;

    void drawLineChart(sf::RenderTarget& target, const sf::FloatRect& area, const std::string& title,
                       const std::vector<ChartSeries>& series, double yMin, double yMax) const;

    void drawPlaying(sf::RenderTarget& target, const GameSession& session,
                     double skill, double difficulty) const;

    static std::string num(double value, int decimals = 0);

private:
    sf::Font font;
};
