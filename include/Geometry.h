#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <SFML/Graphics.hpp>

inline bool pushCircleOutOfRect(sf::Vector2f& pos, float r, const sf::FloatRect& rect) {
    float left = rect.position.x, top = rect.position.y;
    float right = left + rect.size.x, bottom = top + rect.size.y;

    float cx = std::min(right, std::max(left, pos.x));
    float cy = std::min(bottom, std::max(top, pos.y));
    sf::Vector2f delta(pos.x - cx, pos.y - cy);
    float dist = delta.length();
    if (dist >= r) return false;

    if (dist > 0.0001f) {
        pos += delta / dist * (r - dist);
    } else {

        float toLeft = pos.x - left, toRight = right - pos.x;
        float toTop = pos.y - top, toBottom = bottom - pos.y;
        float m = std::min(std::min(toLeft, toRight), std::min(toTop, toBottom));
        if (m == toLeft) pos.x = left - r;
        else if (m == toRight) pos.x = right + r;
        else if (m == toTop) pos.y = top - r;
        else pos.y = bottom + r;
    }
    return true;
}

inline bool segmentHitsRect(sf::Vector2f a, sf::Vector2f b, const sf::FloatRect& rect) {
    float tMin = 0.f, tMax = 1.f;
    float d[2] = {b.x - a.x, b.y - a.y};
    float o[2] = {a.x, a.y};
    float lo[2] = {rect.position.x, rect.position.y};
    float hi[2] = {rect.position.x + rect.size.x, rect.position.y + rect.size.y};
    for (int i = 0; i < 2; i++) {
        if (std::fabs(d[i]) < 1e-6f) {
            if (o[i] < lo[i] || o[i] > hi[i]) return false;
        } else {
            float t1 = (lo[i] - o[i]) / d[i];
            float t2 = (hi[i] - o[i]) / d[i];
            if (t1 > t2) std::swap(t1, t2);
            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);
            if (tMin > tMax) return false;
        }
    }
    return true;
}

inline sf::FloatRect inflateRect(const sf::FloatRect& r, float margin) {
    return sf::FloatRect(sf::Vector2f(r.position.x - margin, r.position.y - margin),
                         sf::Vector2f(r.size.x + 2.f * margin, r.size.y + 2.f * margin));
}

class PathGrid {
public:
    static const int CELL = 24;
    static const int COLS = 43;
    static const int ROWS = 32;

    void build(sf::Vector2f target, const std::vector<sf::FloatRect>& wallList) {
        walls = wallList;
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                dist[r][c] = -1;
                sf::Vector2f center = cellCenter(c, r);
                blocked[r][c] = false;
                for (const sf::FloatRect& w : walls) {
                    if (inflateRect(w, 12.f).contains(center)) { blocked[r][c] = true; break; }
                }
            }
        }
        if (walls.empty()) return;

        std::vector<int> queue;
        int tc = clampInt(static_cast<int>(target.x) / CELL, 0, COLS - 1);
        int tr = clampInt(static_cast<int>(target.y) / CELL, 0, ROWS - 1);
        dist[tr][tc] = 0;
        queue.push_back(tr * COLS + tc);
        for (size_t head = 0; head < queue.size(); head++) {
            int r = queue[head] / COLS, c = queue[head] % COLS;
            for (int dr = -1; dr <= 1; dr++) {
                for (int dc = -1; dc <= 1; dc++) {
                    int nr = r + dr, nc = c + dc;
                    if ((dr == 0 && dc == 0) || nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;
                    if (blocked[nr][nc] || dist[nr][nc] >= 0) continue;

                    if (dr != 0 && dc != 0 && (blocked[r][nc] || blocked[nr][c])) continue;
                    dist[nr][nc] = dist[r][c] + 1;
                    queue.push_back(nr * COLS + nc);
                }
            }
        }
    }

    sf::Vector2f steer(sf::Vector2f from, sf::Vector2f goal, float radius) const {
        if (walls.empty()) return goal;
        bool clear = true;
        for (const sf::FloatRect& w : walls) {
            if (segmentHitsRect(from, goal, inflateRect(w, radius))) { clear = false; break; }
        }
        if (clear) return goal;

        int c = clampInt(static_cast<int>(from.x) / CELL, 0, COLS - 1);
        int r = clampInt(static_cast<int>(from.y) / CELL, 0, ROWS - 1);
        int best = dist[r][c] >= 0 ? dist[r][c] : 1000000;
        sf::Vector2f result = goal;
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                int nr = r + dr, nc = c + dc;
                if ((dr == 0 && dc == 0) || nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;
                if (dist[nr][nc] >= 0 && dist[nr][nc] < best) {
                    best = dist[nr][nc];
                    result = cellCenter(nc, nr);
                }
            }
        }
        return result;
    }

private:
    static int clampInt(int v, int lo, int hi) { return std::min(hi, std::max(lo, v)); }
    static sf::Vector2f cellCenter(int c, int r) {
        return sf::Vector2f((c + 0.5f) * CELL, (r + 0.5f) * CELL);
    }

    std::vector<sf::FloatRect> walls;
    int dist[ROWS][COLS];
    bool blocked[ROWS][COLS];
};
