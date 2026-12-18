#pragma once
#include <vector>

struct RoundStats {
    int roundNumber = 0;
    int shotsFired = 0;
    int shotsHit = 0;
    double accuracy = 0.0;
    int kills = 0;
    double damageDealt = 0.0;
    double damageTaken = 0.0;
    double roundTime = 0.0;
    double timeLimit = 0.0;
    double avgKillInterval = 0.0;
    int ammoUsed = 0;
    int pickups = 0;
    bool won = false;
    double hpFraction = 0.0;

    double skillBefore = 50.0;
    double skillAfter = 50.0;
    double difficultyBefore = 50.0;
    double difficultyAfter = 50.0;
};

class StatisticsManager {
public:
    StatisticsManager();

    void setWindowSize(int n);
    void addRound(const RoundStats& round);

    void updateLastRound(double skillBefore, double skillAfter,
                         double difficultyBefore, double difficultyAfter);
    void clear();

    const std::vector<RoundStats>& history() const { return rounds; }
    int roundsPlayed() const { return static_cast<int>(rounds.size()); }
    int wins() const { return winCount; }
    int losses() const { return lossCount; }
    int winStreak() const { return currentWinStreak; }
    int lossStreak() const { return currentLossStreak; }

    int windowCount() const;

    double windowAccuracy() const;
    double windowKillInterval() const;
    double windowSurvival(double fullAtHp = 1.0) const;
    double windowWinRate() const;
    double windowSpeed() const;

private:
    int windowStart() const;

    std::vector<RoundStats> rounds;
    int windowSize = 5;
    int winCount = 0;
    int lossCount = 0;
    int currentWinStreak = 0;
    int currentLossStreak = 0;
};
