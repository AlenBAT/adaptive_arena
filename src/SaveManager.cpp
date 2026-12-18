#include "SaveManager.h"
#include "AppPaths.h"
#include <cstdio>
#include <fstream>
#include <sstream>

static const char* HISTORY_HEADER =
    "round,won,shots,hits,accuracy,kills,damage_dealt,damage_taken,round_time,time_limit,"
    "avg_kill_interval,ammo_used,pickups,hp_fraction,skill_before,skill_after,"
    "difficulty_before,difficulty_after";

SaveManager::SaveManager() {
    dataDir = AppPaths::dataDir().string();
}

std::string SaveManager::historyPath() const {
    return dataDir + "/match_history.csv";
}

void SaveManager::appendRound(const RoundStats& r) const {
    bool isNew = false;
    {
        std::ifstream probe(historyPath());
        isNew = !probe.good();
    }
    std::ofstream out(historyPath(), std::ios::app);
    if (!out.is_open()) return;
    if (isNew) out << HISTORY_HEADER << "\n";

    char buf[512];
    std::snprintf(buf, sizeof(buf),
                  "%d,%d,%d,%d,%.4f,%d,%.1f,%.1f,%.2f,%.1f,%.3f,%d,%d,%.4f,%.3f,%.3f,%.3f,%.3f",
                  r.roundNumber, r.won ? 1 : 0, r.shotsFired, r.shotsHit, r.accuracy, r.kills,
                  r.damageDealt, r.damageTaken, r.roundTime, r.timeLimit, r.avgKillInterval,
                  r.ammoUsed, r.pickups, r.hpFraction, r.skillBefore, r.skillAfter,
                  r.difficultyBefore, r.difficultyAfter);
    out << buf << "\n";
}

std::vector<RoundStats> SaveManager::loadHistory() const {
    std::vector<RoundStats> result;
    std::ifstream in(historyPath());
    if (!in.is_open()) return result;

    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        if (line.empty()) continue;

        std::vector<double> v;
        std::stringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) {
            try {
                v.push_back(std::stod(cell));
            } catch (...) {
                v.push_back(0.0);
            }
        }
        if (v.size() < 18) continue;

        RoundStats r;
        r.roundNumber = static_cast<int>(v[0]);
        r.won = v[1] > 0.5;
        r.shotsFired = static_cast<int>(v[2]);
        r.shotsHit = static_cast<int>(v[3]);
        r.accuracy = v[4];
        r.kills = static_cast<int>(v[5]);
        r.damageDealt = v[6];
        r.damageTaken = v[7];
        r.roundTime = v[8];
        r.timeLimit = v[9];
        r.avgKillInterval = v[10];
        r.ammoUsed = static_cast<int>(v[11]);
        r.pickups = static_cast<int>(v[12]);
        r.hpFraction = v[13];
        r.skillBefore = v[14];
        r.skillAfter = v[15];
        r.difficultyBefore = v[16];
        r.difficultyAfter = v[17];
        result.push_back(r);
    }
    return result;
}

void SaveManager::clearHistory() const {
    std::remove(historyPath().c_str());
}

void SaveManager::saveExperiment(const std::vector<ExperimentRow>& rows) const {
    std::ofstream out(dataDir + "/experiment_results.csv");
    if (out.is_open()) {
        out << "scenario,mode,winrate_mean,winrate_sd,survival_mean,survival_sd,"
               "damage_mean,damage_sd,accuracy_mean,accuracy_sd,gap_mean,gap_sd\n";
        for (const ExperimentRow& r : rows) {
            char buf[512];
            std::snprintf(buf, sizeof(buf), "%s,%s,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f",
                          ExperimentRunner::scenarioName(r.scenario).c_str(),
                          r.adaptive ? "adaptive" : "fixed",
                          r.winRate.mean, r.winRate.sd, r.survival.mean, r.survival.sd,
                          r.damageTaken.mean, r.damageTaken.sd, r.accuracy.mean, r.accuracy.sd,
                          r.skillGap.mean, r.skillGap.sd);
            out << buf << "\n";
        }
    }

    std::ofstream curves(dataDir + "/experiment_curves.csv");
    if (curves.is_open()) {
        curves << "scenario,mode,round,true_skill,difficulty\n";
        for (const ExperimentRow& r : rows) {
            for (size_t i = 0; i < r.difficultyByRound.size(); i++) {
                char buf[256];
                std::snprintf(buf, sizeof(buf), "%s,%s,%d,%.3f,%.3f",
                              ExperimentRunner::scenarioName(r.scenario).c_str(),
                              r.adaptive ? "adaptive" : "fixed", static_cast<int>(i + 1),
                              r.trueSkillByRound[i], r.difficultyByRound[i]);
                curves << buf << "\n";
            }
        }
    }
}
