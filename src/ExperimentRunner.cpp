#include "ExperimentRunner.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

static double clampD(double v, double lo, double hi) {
    return std::min(hi, std::max(lo, v));
}

static MeanSd meanSd(const std::vector<double>& v) {
    MeanSd r;
    if (v.empty()) return r;
    double sum = 0.0;
    for (double x : v) sum += x;
    r.mean = sum / v.size();
    if (v.size() > 1) {
        double sq = 0.0;
        for (double x : v) sq += (x - r.mean) * (x - r.mean);
        r.sd = std::sqrt(sq / (v.size() - 1));
    }
    return r;
}

ExperimentRunner::ExperimentRunner(const ConfigManager& cfg) : config(cfg) {
    baseSeed = static_cast<unsigned>(config.getInt("experiment_seed", 1000));
}

std::string ExperimentRunner::scenarioName(Scenario s) {
    if (s == Scenario::Growing) return "Растущий навык";
    if (s == Scenario::Declining) return "Падающий навык";
    return "Постоянный навык";
}

std::string ExperimentRunner::modeName(bool adaptive) {
    return adaptive ? "B: адаптивная" : "A: фиксир. (50)";
}

double ExperimentRunner::trueSkill(Scenario s, int round, int rounds) {
    double t = rounds > 1 ? static_cast<double>(round) / (rounds - 1) : 0.0;
    if (s == Scenario::Growing) return 0.2 + 0.7 * t;
    if (s == Scenario::Declining) return 0.9 - 0.7 * t;
    return 0.5;
}

RoundStats ExperimentRunner::simulateRound(double skill, double difficulty,
                                           const DifficultyParams& params,
                                           int roundNumber, std::mt19937& rng) const {
    std::normal_distribution<double> noise(0.0, 1.0);
    std::uniform_real_distribution<double> uni(0.0, 1.0);

    double challenge = difficulty / 100.0;

    RoundStats r;
    r.roundNumber = roundNumber;
    r.timeLimit = params.timeLimit;

    double pWin = 1.0 / (1.0 + std::exp(-8.0 * (skill - challenge)));
    r.won = uni(rng) < pWin;

    r.accuracy = clampD(0.30 + 0.60 * skill + 0.05 * noise(rng), 0.05, 0.95);

    int enemies = std::max(1, params.enemyCount);
    if (r.won) {
        r.kills = enemies;
        double frac = clampD(0.85 - 0.60 * skill + 0.05 * noise(rng), 0.15, 0.95);
        r.roundTime = params.timeLimit * frac;
        r.hpFraction = clampD(0.35 + 0.60 * (skill - 0.5 * challenge) + 0.08 * noise(rng), 0.05, 1.0);
    } else {
        r.kills = static_cast<int>(enemies * (0.2 + 0.6 * uni(rng)));
        bool timeout = uni(rng) < 0.5;
        if (timeout) {
            r.roundTime = params.timeLimit;
            r.hpFraction = 0.1 + 0.5 * uni(rng);
        } else {
            r.roundTime = params.timeLimit * (0.3 + 0.6 * uni(rng));
            r.hpFraction = 0.0;
        }
    }
    r.damageTaken = (1.0 - r.hpFraction) * 100.0;
    r.avgKillInterval = r.kills > 0 ? r.roundTime / r.kills : r.timeLimit;
    r.shotsFired = static_cast<int>(std::lround(r.kills * 4.0 / r.accuracy));
    r.shotsHit = static_cast<int>(std::lround(r.shotsFired * r.accuracy));
    r.ammoUsed = r.shotsFired;
    r.damageDealt = r.shotsHit * 20.0;
    return r;
}

ExperimentRow ExperimentRunner::runSeries(Scenario scenario, bool adaptive, int rounds, int runs) const {
    ExperimentRow row;
    row.scenario = scenario;
    row.adaptive = adaptive;
    row.trueSkillByRound.assign(rounds, 0.0);
    row.difficultyByRound.assign(rounds, 0.0);

    std::vector<double> winRates, survivals, damages, accuracies, gaps;

    for (int run = 0; run < runs; run++) {

        std::mt19937 rng(baseSeed + static_cast<unsigned>(run));
        std::normal_distribution<double> skillNoise(0.0, 0.03);

        DifficultyManager dda;
        dda.loadConfig(config);
        StatisticsManager stats;
        stats.setWindowSize(dda.windowSize());

        double wins = 0, survival = 0, damage = 0, accuracy = 0, gap = 0;
        for (int round = 0; round < rounds; round++) {
            double skill = clampD(trueSkill(scenario, round, rounds) + skillNoise(rng), 0.0, 1.0);
            double d = adaptive ? dda.difficultyScore() : fixedDifficulty;

            RoundStats r = simulateRound(skill, d, dda.paramsFor(d), round + 1, rng);
            if (adaptive) {
                stats.addRound(r);
                dda.updateAfterRound(stats);
            }

            if (r.won) {
                wins += 1;
                survival += r.hpFraction;
            }
            damage += r.damageTaken;
            accuracy += r.accuracy;
            gap += std::fabs(skill * 100.0 - d);
            row.trueSkillByRound[round] += skill * 100.0 / runs;
            row.difficultyByRound[round] += d / runs;
        }
        winRates.push_back(100.0 * wins / rounds);
        survivals.push_back(100.0 * survival / rounds);
        damages.push_back(damage / rounds);
        accuracies.push_back(100.0 * accuracy / rounds);
        gaps.push_back(gap / rounds);
    }

    row.winRate = meanSd(winRates);
    row.survival = meanSd(survivals);
    row.damageTaken = meanSd(damages);
    row.accuracy = meanSd(accuracies);
    row.skillGap = meanSd(gaps);
    return row;
}

std::vector<ExperimentRow> ExperimentRunner::runAll(int rounds, int runs) const {
    std::vector<ExperimentRow> rows;
    Scenario scenarios[] = {Scenario::Growing, Scenario::Constant, Scenario::Declining};
    for (Scenario s : scenarios) {
        rows.push_back(runSeries(s, false, rounds, runs));
        rows.push_back(runSeries(s, true, rounds, runs));
    }
    return rows;
}

static std::string pad(const std::string& s, int width) {
    int chars = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) chars++;
    }
    return s + std::string(chars < width ? width - chars : 0, ' ');
}

static std::string cell(const MeanSd& v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.1f +- %.1f", v.mean, v.sd);
    return buf;
}

void ExperimentRunner::printTable(const std::vector<ExperimentRow>& rows, int rounds, int runs) {
    std::printf("Эксперимент: %d раундов x %d запусков (среднее +- откл.)\n", rounds, runs);
    std::printf("%s%s%s%s%s%s%s\n", pad("Сценарий", 18).c_str(), pad("Режим", 17).c_str(),
                pad("WinRate,%", 15).c_str(), pad("Выжив.,%", 15).c_str(), pad("Урон", 15).c_str(),
                pad("Точность,%", 15).c_str(), "|навык-сложн.|");
    for (const ExperimentRow& r : rows) {
        std::printf("%s%s%s%s%s%s%s\n", pad(scenarioName(r.scenario), 18).c_str(),
                    pad(modeName(r.adaptive), 17).c_str(), pad(cell(r.winRate), 15).c_str(),
                    pad(cell(r.survival), 15).c_str(), pad(cell(r.damageTaken), 15).c_str(),
                    pad(cell(r.accuracy), 15).c_str(), cell(r.skillGap).c_str());
    }
}
