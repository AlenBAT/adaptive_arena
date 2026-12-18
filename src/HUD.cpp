#include "HUD.h"
#include "AppPaths.h"
#include "Constants.h"
#include <algorithm>
#include <cstdio>
#include <stdexcept>

HUD::HUD() {
    if (!font.openFromFile(AppPaths::fontFile())) {
        throw std::runtime_error("Не найден шрифт: " + AppPaths::fontFile().string());
    }
}

std::string HUD::num(double value, int decimals) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", decimals, value);
    return buf;
}

static sf::String toSfString(const std::string& s) {
    return sf::String::fromUtf8(s.begin(), s.end());
}

void HUD::drawText(sf::RenderTarget& target, const std::string& text, float x, float y,
                   unsigned size, sf::Color color, bool centered) const {
    sf::Text t(font, toSfString(text), size);
    t.setFillColor(color);
    if (centered) {
        sf::FloatRect b = t.getLocalBounds();
        t.setPosition(sf::Vector2f(x - b.size.x / 2.f - b.position.x, y));
    } else {
        t.setPosition(sf::Vector2f(x, y));
    }
    target.draw(t);
}

void HUD::drawBar(sf::RenderTarget& target, float x, float y, float w, float h,
                  float fraction, sf::Color fill) const {
    if (fraction < 0.f) fraction = 0.f;
    if (fraction > 1.f) fraction = 1.f;
    sf::RectangleShape back(sf::Vector2f(w, h));
    back.setPosition(sf::Vector2f(x, y));
    back.setFillColor(sf::Color(50, 50, 55));
    back.setOutlineColor(sf::Color(120, 120, 130));
    back.setOutlineThickness(1.f);
    target.draw(back);
    sf::RectangleShape front(sf::Vector2f(w * fraction, h));
    front.setPosition(sf::Vector2f(x, y));
    front.setFillColor(fill);
    target.draw(front);
}

void HUD::drawButton(sf::RenderTarget& target, const sf::FloatRect& rect,
                     const std::string& label, bool hovered) const {
    sf::RectangleShape box(rect.size);
    box.setPosition(rect.position);
    box.setFillColor(hovered ? sf::Color(70, 110, 180) : sf::Color(45, 60, 95));
    box.setOutlineColor(sf::Color(150, 170, 220));
    box.setOutlineThickness(2.f);
    target.draw(box);
    drawText(target, label, rect.position.x + rect.size.x / 2.f,
             rect.position.y + rect.size.y / 2.f - 14.f, 26, sf::Color::White, true);
}

void HUD::drawLineChart(sf::RenderTarget& target, const sf::FloatRect& area, const std::string& title,
                        const std::vector<ChartSeries>& series, double yMin, double yMax) const {

    sf::RectangleShape bg(area.size);
    bg.setPosition(area.position);
    bg.setFillColor(sf::Color(22, 24, 30));
    bg.setOutlineColor(sf::Color(90, 90, 100));
    bg.setOutlineThickness(1.f);
    target.draw(bg);
    drawText(target, title, area.position.x + 8.f, area.position.y + 4.f, 16, sf::Color(220, 220, 230));

    float left = area.position.x + 40.f;
    float right = area.position.x + area.size.x - 15.f;
    float top = area.position.y + 50.f;
    float bottom = area.position.y + area.size.y - 20.f;
    if (right <= left || bottom <= top || yMax <= yMin) return;

    sf::VertexArray grid(sf::PrimitiveType::Lines);
    for (int i = 0; i < 3; i++) {
        double value = yMin + (yMax - yMin) * i / 2.0;
        float y = bottom - static_cast<float>((value - yMin) / (yMax - yMin)) * (bottom - top);
        sf::Vertex a, b;
        a.position = sf::Vector2f(left, y);
        b.position = sf::Vector2f(right, y);
        a.color = b.color = sf::Color(70, 70, 80);
        grid.append(a);
        grid.append(b);
        drawText(target, num(value, 0), area.position.x + 6.f, y - 9.f, 13, sf::Color(160, 160, 170));
    }
    target.draw(grid);

    float legendX = left;
    for (const ChartSeries& s : series) {
        sf::RectangleShape mark(sf::Vector2f(14.f, 4.f));
        mark.setPosition(sf::Vector2f(legendX, area.position.y + 33.f));
        mark.setFillColor(s.color);
        target.draw(mark);
        drawText(target, s.name, legendX + 18.f, area.position.y + 26.f, 13, sf::Color(200, 200, 210));

        sf::Text label(font, toSfString(s.name), 13);
        legendX += 18.f + label.getLocalBounds().size.x + 14.f;

        size_t n = s.values.size();
        if (n == 0) continue;

        for (int shift = 0; shift < 2; shift++) {
            sf::VertexArray line(sf::PrimitiveType::LineStrip);
            for (size_t i = 0; i < n; i++) {
                float x = n == 1 ? (left + right) / 2.f
                                 : left + (right - left) * static_cast<float>(i) / static_cast<float>(n - 1);
                double v = std::min(yMax, std::max(yMin, s.values[i]));
                float y = bottom - static_cast<float>((v - yMin) / (yMax - yMin)) * (bottom - top);
                sf::Vertex vert;
                vert.position = sf::Vector2f(x, y + static_cast<float>(shift));
                vert.color = s.color;
                line.append(vert);
            }
            target.draw(line);
        }
    }
}

void HUD::drawPlaying(sf::RenderTarget& target, const GameSession& session,
                      double skill, double difficulty) const {
    const Player& p = session.getPlayer();

    drawText(target, "HP", 12.f, 8.f, 16, sf::Color(230, 230, 230));
    drawBar(target, 44.f, 10.f, 200.f, 16.f, p.hp / p.maxHp, sf::Color(210, 60, 60));
    drawText(target, num(p.hp) + " / " + num(p.maxHp), 252.f, 8.f, 16);

    std::string ammo = "Патроны: " + std::to_string(p.weapon.magazine()) + " / " +
                       std::to_string(p.weapon.reserve());
    if (p.weapon.isReloading()) ammo += "  (перезарядка)";
    drawText(target, ammo, 12.f, 32.f, 16, p.weapon.outOfAmmo() ? sf::Color(255, 100, 100) : sf::Color::White);

    EnemyType specialType;
    std::string specialName;
    bool special = EnemyManager::specialRound(session.roundNumber(), specialType, specialName);
    drawText(target, "Раунд " + std::to_string(session.roundNumber()) + " - " + session.getArena().name(),
             ARENA_WIDTH / 2.f, 8.f, 20, sf::Color::White, true);
    if (special) {
        drawText(target, "ОСОБЫЙ РАУНД: " + specialName, ARENA_WIDTH / 2.f, 54.f, 18,
                 sf::Color(255, 190, 80), true);
    }
    float t = session.timeLeft() < 0.f ? 0.f : session.timeLeft();
    drawText(target, "Время: " + num(t, 1) + " с", ARENA_WIDTH / 2.f, 32.f, 16,
             t < 15.f ? sf::Color(255, 120, 120) : sf::Color::White, true);
    drawText(target, "Врагов осталось: " + std::to_string(session.enemiesRemaining()),
             ARENA_WIDTH - 12.f - 190.f, 8.f, 16);

    drawText(target, "Skill Score: " + num(skill, 1), ARENA_WIDTH - 12.f - 190.f, 32.f, 16,
             sf::Color(120, 220, 140));
    drawText(target, "Difficulty Score: " + num(difficulty, 1), ARENA_WIDTH - 12.f - 190.f, 54.f, 16,
             sf::Color(240, 190, 100));

    float y = ARENA_HEIGHT - 28.f;
    const PlayerModifiers& m = session.modifiers();
    if (m.dash) {
        float ready = 1.f - p.dashCooldownLeft() / DASH_COOLDOWN;
        drawText(target, "Рывок [Пробел]", 12.f, y - 4.f, 14, ready >= 1.f ? sf::Color::White : sf::Color(150, 150, 160));
        drawBar(target, 140.f, y, 80.f, 10.f, ready, sf::Color(130, 180, 255));
        y -= 24.f;
    }
    if (m.shockwave) {
        float ready = 1.f - session.shockwaveCooldownLeft() / SHOCKWAVE_COOLDOWN;
        drawText(target, "Волна [E]", 12.f, y - 4.f, 14, ready >= 1.f ? sf::Color::White : sf::Color(150, 150, 160));
        drawBar(target, 140.f, y, 80.f, 10.f, ready, sf::Color(120, 220, 255));
        y -= 24.f;
    }
    if (m.timeSlow) {
        float ready = 1.f - session.timeSlowCooldownLeft() / 18.f;
        drawText(target, "Время [Q]", 12.f, y - 4.f, 14, ready >= 1.f ? sf::Color::White : sf::Color(150, 150, 160));
        drawBar(target, 140.f, y, 80.f, 10.f, ready, sf::Color(150, 130, 255));
    }
}

void HUD::drawUpgradeCard(sf::RenderTarget& target, const sf::FloatRect& rect, const std::string& title,
                          const std::string& description, const std::string& levelText,
                          bool isAbility, bool hovered) const {
    sf::Color accent = isAbility ? sf::Color(240, 200, 80) : sf::Color(120, 170, 240);
    sf::RectangleShape box(rect.size);
    box.setPosition(rect.position);
    box.setFillColor(hovered ? sf::Color(50, 58, 85) : sf::Color(34, 38, 56));
    box.setOutlineColor(accent);
    box.setOutlineThickness(hovered ? 4.f : 2.f);
    target.draw(box);

    float cx = rect.position.x + rect.size.x / 2.f;
    drawText(target, isAbility ? "СПОСОБНОСТЬ" : "УЛУЧШЕНИЕ", cx, rect.position.y + 16.f, 14, accent, true);
    drawText(target, title, cx, rect.position.y + 60.f, 26, sf::Color::White, true);
    drawText(target, levelText, cx, rect.position.y + 100.f, 16, accent, true);

    std::string line, word;
    float lineY = rect.position.y + 150.f;
    size_t maxChars = static_cast<size_t>(rect.size.x / 10.f);
    std::string text = description + " ";
    size_t start = 0;
    while (start < text.size()) {
        size_t space = text.find(' ', start);
        word = text.substr(start, space - start);
        start = space + 1;
        if (!line.empty() && line.size() + word.size() + 1 > maxChars * 2) {
            drawText(target, line, cx, lineY, 17, sf::Color(210, 210, 220), true);
            lineY += 24.f;
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
    }
    if (!line.empty()) drawText(target, line, cx, lineY, 17, sf::Color(210, 210, 220), true);
}
