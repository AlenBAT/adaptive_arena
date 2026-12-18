#pragma once
#include <string>
#include <vector>
#include "ExperimentRunner.h"
#include "StatisticsManager.h"

class SaveManager {
public:
    SaveManager();

    void appendRound(const RoundStats& round) const;
    std::vector<RoundStats> loadHistory() const;
    void clearHistory() const;

    void saveExperiment(const std::vector<ExperimentRow>& rows) const;

private:
    std::string historyPath() const;
    std::string dataDir;
};
