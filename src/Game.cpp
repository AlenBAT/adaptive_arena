#include "Game.h"
#include "AppPaths.h"
#include "Constants.h"
#include <algorithm>

static const sf::Color COLOR_TITLE(255, 255, 255);
static const sf::Color COLOR_TEXT(210, 210, 220);
static const sf::Color COLOR_HINT(140, 150, 170);
static const sf::Color COLOR_SKILL(120, 220, 140);
static const sf::Color COLOR_DIFF(240, 190, 100);
static const sf::Color COLOR_GOLD(240, 200, 80);

static sf::String windowTitle() {
    std::string title = "Адаптивная арена";
    return sf::String::fromUtf8(title.begin(), title.end());
}

static sf::VideoMode defaultWindowMode() {
    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    unsigned h = static_cast<unsigned>(desktop.size.y * 0.85f);
    unsigned w = h * 4 / 3;
    if (h < 768) { h = 768; w = 1024; }
    return sf::VideoMode({w, h});
}

Game::Game()
    : window(defaultWindowMode(), windowTitle(), sf::Style::Default),
      rng(std::random_device{}()) {
    window.setFramerateLimit(60);
    applyView();

    config.load(AppPaths::configFile().string());
    dda.loadConfig(config);
    stats.setWindowSize(dda.windowSize());

    std::vector<RoundStats> history = saver.loadHistory();
    for (const RoundStats& r : history) stats.addRound(r);

    if (!history.empty()) {
        if (history.back().won) currentRound = history.back().roundNumber + 1;
        double d = history.back().difficultyAfter;
        if (!history.back().won) d = std::min(d, 100.0);
        dda.setState(history.back().skillAfter, d);
    }
    upgrades.load(upgradesPath());

    for (int i = 0; i < 4; i++) {
        menuButtons.push_back(sf::FloatRect(sf::Vector2f(372.f, 215.f + 68.f * i), sf::Vector2f(280.f, 56.f)));
    }
    for (int i = 0; i < 3; i++) {
        cardRects.push_back(sf::FloatRect(sf::Vector2f(62.f + 320.f * i, 210.f), sf::Vector2f(300.f, 320.f)));
    }
}

std::string Game::upgradesPath() const {
    return (AppPaths::dataDir() / "upgrades.txt").string();
}

void Game::applyView() {
    sf::Vector2u size = window.getSize();
    if (size.x == 0 || size.y == 0) return;
    float windowRatio = static_cast<float>(size.x) / size.y;
    float gameRatio = ARENA_WIDTH / ARENA_HEIGHT;
    sf::FloatRect viewport(sf::Vector2f(0.f, 0.f), sf::Vector2f(1.f, 1.f));
    if (windowRatio > gameRatio) {
        viewport.size.x = gameRatio / windowRatio;
        viewport.position.x = (1.f - viewport.size.x) / 2.f;
    } else {
        viewport.size.y = windowRatio / gameRatio;
        viewport.position.y = (1.f - viewport.size.y) / 2.f;
    }
    sf::View view(sf::FloatRect(sf::Vector2f(0.f, 0.f), sf::Vector2f(ARENA_WIDTH, ARENA_HEIGHT)));
    view.setViewport(viewport);
    window.setView(view);
}

void Game::toggleFullscreen() {
    fullscreen = !fullscreen;
    if (fullscreen) window.create(sf::VideoMode::getDesktopMode(), windowTitle(), sf::Style::None, sf::State::Fullscreen);
    else window.create(defaultWindowMode(), windowTitle(), sf::Style::Default);
    window.setFramerateLimit(60);
    applyView();
}

sf::Vector2f Game::mousePos() const {
    return window.mapPixelToCoords(sf::Mouse::getPosition(window));
}

void Game::run() {
    sf::Clock clock;
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;
        handleEvents();
        update(dt);
        draw();
    }
}

void Game::handleEvents() {
    while (const std::optional<sf::Event> event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::F11) toggleFullscreen();
            else handleKey(key->code);
        } else if (event->is<sf::Event::Resized>()) {
            applyView();
        } else if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (click->button == sf::Mouse::Button::Left) {
                handleClick(window.mapPixelToCoords(click->position));
            }
        } else if (event->is<sf::Event::FocusLost>()) {
            if (state == GameState::Playing) state = GameState::Paused;
        }
    }
}

void Game::handleKey(sf::Keyboard::Key key) {
    using Key = sf::Keyboard::Key;
    switch (state) {
        case GameState::Menu:
            if (key == Key::Num1 || key == Key::Enter) beginNextRound();
            if (key == Key::Num2) state = GameState::Stats;
            if (key == Key::Num3) state = GameState::About;
            if (key == Key::Num4 || key == Key::Escape) window.close();
            break;
        case GameState::Playing:
            if (key == Key::Escape) state = GameState::Paused;
            if (key == Key::R) session.requestReload();
            if (key == Key::Space) session.requestDash(currentMoveDir());
            if (key == Key::E) session.requestShockwave();
            if (key == Key::Q) session.requestTimeSlow();
            break;
        case GameState::Paused:
            if (key == Key::Escape) state = GameState::Playing;
            if (key == Key::Q) state = GameState::Menu;
            break;
        case GameState::RoundResult:
            if (key == Key::Enter || key == Key::Space) beginNextRound();
            if (key == Key::Escape) state = GameState::Menu;
            if (key == Key::S) state = GameState::Stats;
            break;
        case GameState::UpgradeSelect:
            if (key == Key::Num1) chooseUpgrade(0);
            if (key == Key::Num2) chooseUpgrade(1);
            if (key == Key::Num3) chooseUpgrade(2);
            if (key == Key::Escape) state = GameState::Menu;
            break;
        case GameState::Stats:
            if (key == Key::Escape) state = GameState::Menu;
            if (key == Key::Delete) {

                saver.clearHistory();
                stats.clear();
                dda.reset();
                upgrades.reset();
                upgrades.save(upgradesPath());
                pendingChoices.clear();
                currentRound = 1;
            }
            break;
        case GameState::About:
            if (key == Key::Escape || key == Key::Enter) state = GameState::Menu;
            break;
    }
}

void Game::handleClick(sf::Vector2f mouse) {
    if (state == GameState::Menu) {
        if (menuButtons[0].contains(mouse)) beginNextRound();
        else if (menuButtons[1].contains(mouse)) state = GameState::Stats;
        else if (menuButtons[2].contains(mouse)) state = GameState::About;
        else if (menuButtons[3].contains(mouse)) window.close();
    } else if (state == GameState::UpgradeSelect) {
        for (size_t i = 0; i < pendingChoices.size() && i < cardRects.size(); i++) {
            if (cardRects[i].contains(mouse)) chooseUpgrade(i);
        }
    }
}

sf::Vector2f Game::currentMoveDir() const {
    sf::Vector2f move(0.f, 0.f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) move.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) move.y += 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) move.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) move.x += 1.f;
    return move;
}

void Game::startRound() {
    session.start(currentRound, dda.currentParams(), upgrades.modifiers());
    state = GameState::Playing;
}

void Game::beginNextRound() {
    if (!pendingChoices.empty()) state = GameState::UpgradeSelect;
    else startRound();
}

void Game::chooseUpgrade(size_t index) {
    if (index >= pendingChoices.size()) return;
    upgrades.take(pendingChoices[index]);
    upgrades.save(upgradesPath());
    pendingChoices.clear();
    startRound();
}

void Game::finishRound() {
    RoundStats result = session.makeStats();
    double skillBefore = dda.skill();
    double diffBefore = dda.difficultyScore();

    stats.addRound(result);
    dda.updateAfterRound(stats);
    stats.updateLastRound(skillBefore, dda.skill(), diffBefore, dda.difficultyScore());

    lastResult = stats.history().back();
    saver.appendRound(lastResult);

    if (lastResult.won) {

        pendingChoices = upgrades.rollChoices(lastResult.roundNumber, rng);
        currentRound++;
    } else {

        upgrades.reset();
        upgrades.save(upgradesPath());
        dda.setState(dda.skill(), std::min(dda.difficultyScore(), 100.0));
        pendingChoices.clear();
        currentRound = 1;
    }
    state = GameState::RoundResult;
}

void Game::update(float dt) {
    if (state != GameState::Playing) return;

    bool shooting = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);

    session.update(dt, currentMoveDir(), mousePos(), shooting);
    if (session.isFinished()) finishRound();
}

void Game::draw() {
    window.clear(sf::Color(18, 20, 26));
    switch (state) {
        case GameState::Menu:             drawMenu(); break;
        case GameState::Playing:
            session.draw(window);
            hud.drawPlaying(window, session, dda.skill(), dda.difficultyScore());
            break;
        case GameState::Paused:           drawPaused(); break;
        case GameState::RoundResult:      drawRoundResult(); break;
        case GameState::UpgradeSelect:    drawUpgradeSelect(); break;
        case GameState::Stats:            drawStats(); break;
        case GameState::About:            drawAbout(); break;
    }
    window.display();
}

void Game::drawRow(const std::vector<std::string>& cells, const std::vector<float>& xs,
                   float y, unsigned size, sf::Color color) {
    for (size_t i = 0; i < cells.size() && i < xs.size(); i++) {
        hud.drawText(window, cells[i], xs[i], y, size, color);
    }
}

void Game::drawMenu() {
    hud.drawText(window, "Адаптивная арена", ARENA_WIDTH / 2.f, 90.f, 54, COLOR_TITLE, true);
    hud.drawText(window, "Динамическая адаптация сложности по поведению игрока",
                 ARENA_WIDTH / 2.f, 160.f, 22, COLOR_HINT, true);

    const char* labels[] = {"Играть", "Статистика", "О нас", "Выход"};
    sf::Vector2f mouse = mousePos();
    for (int i = 0; i < 4; i++) {
        hud.drawButton(window, menuButtons[i], labels[i], menuButtons[i].contains(mouse));
    }

    hud.drawText(window, "Раундов сыграно: " + std::to_string(stats.roundsPlayed()) +
                 "    Skill: " + HUD::num(dda.skill(), 1) + "    Difficulty: " + HUD::num(dda.difficultyScore(), 1) +
                 "    Улучшений: " + std::to_string(upgrades.totalTaken()),
                 ARENA_WIDTH / 2.f, 575.f, 18, COLOR_TEXT, true);
    hud.drawText(window, "WASD - движение, мышь - прицел, ЛКМ - огонь, R - перезарядка, Esc - пауза, F11 - во весь экран",
                 ARENA_WIDTH / 2.f, 680.f, 16, COLOR_HINT, true);
    hud.drawText(window, "Способности: Пробел - рывок, E - ударная волна, Q - замедление времени (если открыты)",
                 ARENA_WIDTH / 2.f, 706.f, 16, COLOR_HINT, true);
}

void Game::drawPaused() {
    session.draw(window);
    hud.drawPlaying(window, session, dda.skill(), dda.difficultyScore());
    sf::RectangleShape shade(sf::Vector2f(ARENA_WIDTH, ARENA_HEIGHT));
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(shade);
    hud.drawText(window, "Пауза", ARENA_WIDTH / 2.f, 120.f, 48, COLOR_TITLE, true);
    hud.drawText(window, "Esc - продолжить, Q - в меню (раунд не засчитывается)",
                 ARENA_WIDTH / 2.f, 190.f, 20, COLOR_TEXT, true);

    hud.drawText(window, "Ваши улучшения", ARENA_WIDTH / 2.f, 250.f, 22, COLOR_GOLD, true);
    std::vector<std::string> owned = upgrades.ownedSummary();
    if (owned.empty()) hud.drawText(window, "пока нет", ARENA_WIDTH / 2.f, 290.f, 18, COLOR_HINT, true);
    for (size_t i = 0; i < owned.size(); i++) {
        float x = 300.f + 230.f * static_cast<float>(i % 2);
        hud.drawText(window, owned[i], x, 290.f + 26.f * static_cast<float>(i / 2), 18, COLOR_TEXT);
    }
}

void Game::drawRoundResult() {
    const RoundStats& r = lastResult;
    sf::Color head = r.won ? sf::Color(110, 230, 130) : sf::Color(240, 100, 100);
    hud.drawText(window, std::string("Раунд ") + std::to_string(r.roundNumber) + (r.won ? ": ПОБЕДА" : ": ПОРАЖЕНИЕ"),
                 ARENA_WIDTH / 2.f, 40.f, 44, head, true);

    float x1 = 120.f, x2 = 560.f, y = 130.f, step = 32.f;
    hud.drawText(window, "Метрики раунда", x1, y - 36.f, 24, COLOR_TITLE);
    std::vector<std::string> left = {
        "Выстрелов: " + std::to_string(r.shotsFired) + ", попаданий: " + std::to_string(r.shotsHit),
        "Точность: " + HUD::num(r.accuracy * 100.0, 1) + " %",
        "Убийств: " + std::to_string(r.kills),
        "Нанесено урона: " + HUD::num(r.damageDealt, 0),
        "Получено урона: " + HUD::num(r.damageTaken, 0),
        "Время: " + HUD::num(r.roundTime, 1) + " с из " + HUD::num(r.timeLimit, 0) + " с",
        "Среднее между убийствами: " + HUD::num(r.avgKillInterval, 2) + " с",
        "Патронов потрачено: " + std::to_string(r.ammoUsed),
        "Подобрано предметов: " + std::to_string(r.pickups),
        "Осталось HP: " + HUD::num(r.hpFraction * 100.0, 0) + " %"};
    for (size_t i = 0; i < left.size(); i++) {
        hud.drawText(window, left[i], x1, y + step * i, 20, COLOR_TEXT);
    }

    const SkillMetrics& m = dda.lastMetrics();
    hud.drawText(window, "Оценка DDA (окно " + std::to_string(stats.windowCount()) + " р.)", x2, y - 36.f, 24, COLOR_TITLE);
    std::vector<std::string> right = {
        "Точность: " + HUD::num(m.accuracy, 1),
        "Эффективность убийств: " + HUD::num(m.killEfficiency, 1),
        "Выживаемость: " + HUD::num(m.survival, 1),
        "Доля побед: " + HUD::num(m.winRate, 1),
        "Скорость: " + HUD::num(m.speed, 1),
        "SkillScore (сырой): " + HUD::num(m.raw, 1),
        "Запас (comfort): " + HUD::num(m.comfort * 100.0, 0) + " %, надбавка: +" + HUD::num(m.overdrive, 1)};
    for (size_t i = 0; i < right.size(); i++) {
        hud.drawText(window, right[i], x2, y + step * i, 20, COLOR_TEXT);
    }
    hud.drawText(window, "Skill:  " + HUD::num(r.skillBefore, 1) + "  ->  " + HUD::num(r.skillAfter, 1),
                 x2, y + step * 8.f, 26, COLOR_SKILL);
    hud.drawText(window, "Difficulty:  " + HUD::num(r.difficultyBefore, 1) + "  ->  " + HUD::num(r.difficultyAfter, 1),
                 x2, y + step * 9.f + 4.f, 26, COLOR_DIFF);

    if (!r.won) {
        hud.drawText(window, "Игра окончена: прокачка сброшена, начнёте с 1-го раунда (сложность подстроена под вас)",
                     ARENA_WIDTH / 2.f, 650.f, 20, sf::Color(240, 120, 120), true);
        hud.drawText(window, "Enter - новая игра    S - статистика", ARENA_WIDTH / 2.f, 700.f, 20, COLOR_HINT, true);
        return;
    }
    bool abilityNext = r.roundNumber % ABILITY_EVERY == 0;
    hud.drawText(window, abilityNext ? "Раунд пройден: выберите особую способность!"
                                     : "Дальше: выберите улучшение (каждый 5-й раунд - способность)",
                 ARENA_WIDTH / 2.f, 650.f, 20, abilityNext ? COLOR_GOLD : COLOR_TEXT, true);
    hud.drawText(window, "Enter - выбрать улучшение    S - статистика",
                 ARENA_WIDTH / 2.f, 700.f, 20, COLOR_HINT, true);
}

void Game::drawUpgradeSelect() {
    bool ability = !pendingChoices.empty() && UpgradeManager::info(pendingChoices[0]).isAbility;
    hud.drawText(window, ability ? "Особая способность!" : "Выберите улучшение", ARENA_WIDTH / 2.f, 60.f, 44,
                 ability ? COLOR_GOLD : COLOR_TITLE, true);
    hud.drawText(window, "Раунд " + std::to_string(lastResult.roundNumber) + " завершён. Прокачка сохраняется между запусками.",
                 ARENA_WIDTH / 2.f, 125.f, 18, COLOR_HINT, true);

    sf::Vector2f mouse = mousePos();
    for (size_t i = 0; i < pendingChoices.size() && i < cardRects.size(); i++) {
        const UpgradeInfo& info = UpgradeManager::info(pendingChoices[i]);
        std::string levelText;
        if (info.isAbility) {
            levelText = "Новая способность";
        } else {
            int l = upgrades.level(info.id);
            levelText = "Уровень " + std::to_string(l) + " -> " + std::to_string(l + 1) +
                        " (макс. " + std::to_string(info.maxLevel) + ")";
        }
        hud.drawUpgradeCard(window, cardRects[i], info.name, info.description, levelText,
                            info.isAbility, cardRects[i].contains(mouse));
        hud.drawText(window, std::to_string(i + 1), cardRects[i].position.x + cardRects[i].size.x / 2.f,
                     cardRects[i].position.y + cardRects[i].size.y - 40.f, 24, COLOR_HINT, true);
    }
    hud.drawText(window, "Клик по карточке или клавиши 1-3", ARENA_WIDTH / 2.f, 580.f, 20, COLOR_TEXT, true);
    hud.drawText(window, "Esc - в меню (выбор дождётся в пункте \"Играть\")", ARENA_WIDTH / 2.f, 640.f, 16, COLOR_HINT, true);
}

void Game::drawStats() {
    hud.drawText(window, "Статистика", ARENA_WIDTH / 2.f, 12.f, 34, COLOR_TITLE, true);
    const std::vector<RoundStats>& h = stats.history();

    hud.drawText(window, "Раундов: " + std::to_string(stats.roundsPlayed()) + "   Побед: " + std::to_string(stats.wins()) +
                 "   Поражений: " + std::to_string(stats.losses()) + "   Серия побед: " + std::to_string(stats.winStreak()) +
                 "   Серия поражений: " + std::to_string(stats.lossStreak()),
                 ARENA_WIDTH / 2.f, 56.f, 17, COLOR_TEXT, true);

    std::vector<float> xs = {40.f, 95.f, 190.f, 300.f, 400.f, 540.f, 650.f, 760.f, 880.f};
    drawRow({"№", "Итог", "Точность", "Убийств", "Урон получ.", "Время, с", "Skill", "Difficulty", "HP, %"},
            xs, 88.f, 16, COLOR_HINT);
    int first = std::max(0, static_cast<int>(h.size()) - 10);
    for (int i = first; i < static_cast<int>(h.size()); i++) {
        const RoundStats& r = h[i];
        float y = 112.f + 22.f * (i - first);
        drawRow({std::to_string(r.roundNumber), r.won ? "победа" : "пораж.", HUD::num(r.accuracy * 100.0, 0) + " %",
                 std::to_string(r.kills), HUD::num(r.damageTaken, 0), HUD::num(r.roundTime, 1),
                 HUD::num(r.skillAfter, 1), HUD::num(r.difficultyAfter, 1), HUD::num(r.hpFraction * 100.0, 0)},
                xs, y, 16, r.won ? sf::Color(150, 230, 160) : sf::Color(235, 140, 140));
    }
    if (h.empty()) hud.drawText(window, "Пока нет сыгранных раундов", ARENA_WIDTH / 2.f, 140.f, 20, COLOR_HINT, true);

    ChartSeries skill{"Skill Score", {}, COLOR_SKILL};
    ChartSeries diff{"Difficulty Score", {}, COLOR_DIFF};
    int from = std::max(0, static_cast<int>(h.size()) - 60);
    for (int i = from; i < static_cast<int>(h.size()); i++) {
        skill.values.push_back(h[i].skillAfter);
        diff.values.push_back(h[i].difficultyAfter);
    }
    hud.drawLineChart(window, sf::FloatRect(sf::Vector2f(30.f, 350.f), sf::Vector2f(470.f, 340.f)),
                      "Skill Score по раундам", {skill}, 0.0, 100.0);
    hud.drawLineChart(window, sf::FloatRect(sf::Vector2f(524.f, 350.f), sf::Vector2f(470.f, 340.f)),
                      "Difficulty Score по раундам", {diff}, 0.0, dda.maxDifficultyScore());

    hud.drawText(window, "Esc - меню    Delete - стереть историю и улучшения", ARENA_WIDTH / 2.f, 712.f, 18, COLOR_HINT, true);
}

void Game::drawAbout() {
    hud.drawText(window, "О нас", ARENA_WIDTH / 2.f, 40.f, 44, COLOR_TITLE, true);
    hud.drawText(window, "Adaptive Arena", ARENA_WIDTH / 2.f, 105.f, 28, COLOR_GOLD, true);

    const std::vector<std::string> lines = {
        "Adaptive Arena - аркадный шутер, в котором игра сама подбирает сложность под игрока.",
        "",
        "В чём смысл",
        "После каждого раунда система оценивает, как вы играете: точность, скорость убийств,",
        "потери здоровья, победы. Из этого считается уровень навыка, а по нему - сложность:",
        "число, здоровье и скорость врагов, их типы и поведение. Слабому игроку становится",
        "легче, сильному - труднее, поэтому не бывает ни слишком просто, ни невозможно.",
        "",
        "Чем это актуально",
        "Адаптивная сложность (DDA) используется в Resident Evil 4, Left 4 Dead, Mario Kart,",
        "в обучающих платформах и тренажёрах, фитнес-приложениях и реабилитации.",
        "Она удерживает игрока в состоянии потока, помогает новичкам не бросить игру,",
        "а опытным - не заскучать, и избавляет от ручной настройки уровней сложности.",
        "",
        "Всё, что можно настроить, лежит в config/config.txt."};
    for (size_t i = 0; i < lines.size(); i++) {
        bool title = lines[i] == "В чём смысл" || lines[i] == "Чем это актуально";
        hud.drawText(window, lines[i], 70.f, 170.f + 30.f * static_cast<float>(i), title ? 22 : 19,
                     title ? COLOR_DIFF : COLOR_TEXT);
    }
    hud.drawText(window, "Esc - назад", ARENA_WIDTH / 2.f, 700.f, 18, COLOR_HINT, true);
}
