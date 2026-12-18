#include "StatisticsManager.h"
#include <algorithm>

StatisticsManager::StatisticsManager() {}

void StatisticsManager::setWindowSize(int n) {
    windowSize = std::max(1, n);
}

void StatisticsManager::addRound(const RoundStats& round) {
    rounds.push_back(round);

    if (round.won) {
        winCount++;
        currentWinStreak++;
        currentLossStreak = 0;
    } else {
        lossCount++;
        currentLossStreak++;
        currentWinStreak = 0;
    }
}

void StatisticsManager::updateLastRound(double skillBefore, double skillAfter,
                                        double difficultyBefore, double difficultyAfter) {
    if (rounds.empty()) return;
    RoundStats& last = rounds.back();
    last.skillBefore = skillBefore;
    last.skillAfter = skillAfter;
    last.difficultyBefore = difficultyBefore;
    last.difficultyAfter = difficultyAfter;
}

void StatisticsManager::clear() {
    rounds.clear();
    winCount = lossCount = currentWinStreak = currentLossStreak = 0;
}

int StatisticsManager::windowStart() const {
    int n = static_cast<int>(rounds.size());
    return std::max(0, n - windowSize);
}

int StatisticsManager::windowCount() const {
    return static_cast<int>(rounds.size()) - windowStart();
}

double StatisticsManager::windowAccuracy() const {
    int count = windowCount();
    if (count == 0) return 0.0;
    double sum = 0.0;
    for (size_t i = windowStart(); i < rounds.size(); i++) sum += rounds[i].accuracy;
    return sum / count;
}

double StatisticsManager::windowKillInterval() const {
    int count = windowCount();
    if (count == 0) return 0.0;
    double sum = 0.0;
    for (size_t i = windowStart(); i < rounds.size(); i++) sum += rounds[i].avgKillInterval;
    return sum / count;
}

double StatisticsManager::windowSurvival(double fullAtHp) const {
    int count = windowCount();
    if (count == 0) return 0.0;
    if (fullAtHp <= 0.0) fullAtHp = 1.0;
    double sum = 0.0;
    for (size_t i = windowStart(); i < rounds.size(); i++) {
        if (rounds[i].won) sum += std::min(1.0, rounds[i].hpFraction / fullAtHp);
    }
    return sum / count;
}

double StatisticsManager::windowWinRate() const {
    int count = windowCount();
    if (count == 0) return 0.0;
    int w = 0;
    for (size_t i = windowStart(); i < rounds.size(); i++) {
        if (rounds[i].won) w++;
    }
    return static_cast<double>(w) / count;
}

double StatisticsManager::windowSpeed() const {
    int count = windowCount();
    if (count == 0) return 0.0;
    double sum = 0.0;
    for (size_t i = windowStart(); i < rounds.size(); i++) {
        const RoundStats& r = rounds[i];
        if (!r.won || r.timeLimit <= 0.0) continue;
        double s = 1.0 - r.roundTime / r.timeLimit;
        sum += std::min(1.0, std::max(0.0, s));
    }
    return sum / count;
}
