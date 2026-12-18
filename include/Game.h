#pragma once
#include <random>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "ConfigManager.h"
#include "DifficultyManager.h"
#include "GameSession.h"
#include "HUD.h"
#include "SaveManager.h"
#include "StatisticsManager.h"
#include "UpgradeManager.h"

enum class GameState { Menu, Playing, Paused, RoundResult, UpgradeSelect, Stats, About };

class Game {
public:
    Game();
    void run();

private:
    void handleEvents();
    void update(float dt);
    void draw();

    void startRound();
    void finishRound();
    void beginNextRound();
    void chooseUpgrade(size_t index);
    std::string upgradesPath() const;
    sf::Vector2f currentMoveDir() const;
    sf::Vector2f mousePos() const;
    void applyView();
    void toggleFullscreen();

    void handleKey(sf::Keyboard::Key key);
    void handleClick(sf::Vector2f mouse);

    void drawMenu();
    void drawPaused();
    void drawRoundResult();
    void drawUpgradeSelect();
    void drawStats();
    void drawAbout();
    void drawRow(const std::vector<std::string>& cells, const std::vector<float>& xs,
                 float y, unsigned size, sf::Color color);

    sf::RenderWindow window;
    HUD hud;
    ConfigManager config;
    StatisticsManager stats;
    DifficultyManager dda;
    SaveManager saver;
    UpgradeManager upgrades;
    GameSession session;
    std::mt19937 rng;

    bool fullscreen = false;
    int currentRound = 1;
    GameState state = GameState::Menu;
    RoundStats lastResult;
    std::vector<sf::FloatRect> menuButtons;
    std::vector<sf::FloatRect> cardRects;
    std::vector<UpgradeId> pendingChoices;
};
