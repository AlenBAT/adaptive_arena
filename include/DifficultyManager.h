#pragma once
#include "ConfigManager.h"
#include "StatisticsManager.h"

struct DifficultyParams {
    double enemyHpMul = 1.0;
    double enemySpeedMul = 1.0;
    double enemyDamageMul = 1.0;
    int enemyCount = 8;
    double spawnInterval = 1.5;
    double rangedSpreadDeg = 7.0;
    double pickupDropChance = 0.2;
    double timeLimit = 90.0;
    double strongShare = 0.3;

    int rangedBurst = 1;
    double eliteDodge = 0.0;
    bool eliteAllowed = false;
    bool allowBomber = false;
    bool allowSplitter = false;
    bool allowShielder = false;
    bool allowSniper = false;
};

struct SkillMetrics {
    double accuracy = 0.0;
    double killEfficiency = 0.0;
    double survival = 0.0;
    double winRate = 0.0;
    double speed = 0.0;
    double raw = 0.0;
    double comfort = 0.0;
    double overdrive = 0.0;
};

struct ParamRange {
    double atZero = 0.0;
    double atHundred = 0.0;
};

class DifficultyManager {
public:
    DifficultyManager();
    void loadConfig(const ConfigManager& cfg);
    void reset();
    void setState(double skill, double difficulty);

    void updateAfterRound(const StatisticsManager& stats);

    DifficultyParams paramsFor(double d) const;
    DifficultyParams currentParams() const { return paramsFor(difficulty); }

    double skill() const { return skillScore; }
    double difficultyScore() const { return difficulty; }
    double maxDifficultyScore() const { return maxDifficulty; }
    double maxDelta() const { return maxDeltaPerRound; }
    double maxDeltaDownward() const { return maxDeltaDown; }
    int windowSize() const { return windowN; }
    const SkillMetrics& lastMetrics() const { return metrics; }

    static double normalizeAccuracy(double accuracy01);
    double normalizeKillEfficiency(double avgKillInterval) const;
    double survivalFullHp() const { return survivalFull; }

private:
    static double clamp100(double v);
    double clampDifficulty(double v) const;
    static double lerp(const ParamRange& r, double t);

    double wAccuracy = 0.25;
    double wKill = 0.20;
    double wSurvival = 0.20;
    double wWinRate = 0.20;
    double wSpeed = 0.15;

    double alpha = 0.35;
    int windowN = 5;
    double maxDeltaPerRound = 8.0;
    double maxDeltaDown = 20.0;
    int roundsSeen = 0;
    double killBaseline = 5.0;
    double startSkill = 50.0;
    int streakLength = 3;
    double streakBonus = 5.0;
    double survivalFull = 0.7;

    double maxDifficulty = 300.0;
    double overdriveMax = 200.0;
    double overSlope = 2.5;
    double comfortThreshold = 0.75;

    double unlockElite = 70.0;
    double unlockBomber = 35.0;
    double unlockSplitter = 50.0;
    double unlockShielder = 60.0;
    double unlockSniper = 80.0;
    double burst2At = 60.0;
    double burst3At = 110.0;
    double dodgeStart = 70.0;
    double dodgeFull = 150.0;

    double spawnIntervalMin = 0.3;
    double timeLimitMin = 45.0;
    double spreadMin = 0.5;
    double dropChanceMin = 0.05;
    double strongShareMax = 0.85;
    int enemyCountMax = 40;

    ParamRange hpMul, speedMul, damageMul, count, spawnInt, spread, dropChance, timeLim, strong;

    double skillScore = 50.0;
    double difficulty = 50.0;
    SkillMetrics metrics;
};
