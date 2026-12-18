#pragma once
#include <random>
#include <string>
#include <vector>
#include "ConfigManager.h"
#include "DifficultyManager.h"
#include "StatisticsManager.h"

enum class Scenario { Growing, Constant, Declining };

struct MeanSd {
    double mean = 0.0;
    double sd = 0.0;
};

struct ExperimentRow {
    Scenario scenario = Scenario::Constant;
    bool adaptive = false;
    MeanSd winRate;
    MeanSd survival;
    MeanSd damageTaken;
    MeanSd accuracy;
    MeanSd skillGap;
    std::vector<double> trueSkillByRound;
    std::vector<double> difficultyByRound;
};

class ExperimentRunner {
public:
    explicit ExperimentRunner(const ConfigManager& config);

    std::vector<ExperimentRow> runAll(int rounds, int runs) const;
    ExperimentRow runSeries(Scenario scenario, bool adaptive, int rounds, int runs) const;

    static std::string scenarioName(Scenario s);
    static std::string modeName(bool adaptive);
    static void printTable(const std::vector<ExperimentRow>& rows, int rounds, int runs);

private:
    static double trueSkill(Scenario s, int round, int rounds);
    RoundStats simulateRound(double skill01, double difficulty, const DifficultyParams& params,
                             int roundNumber, std::mt19937& rng) const;

    const ConfigManager& config;
    double fixedDifficulty = 50.0;
    unsigned baseSeed = 1000;
};
