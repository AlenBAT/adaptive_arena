#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "AppPaths.h"
#include "ConfigManager.h"
#include "ExperimentRunner.h"
#include "Game.h"
#include "SaveManager.h"

static int runExperimentFromCommandLine(int argc, char* argv[]) {
    ConfigManager config;
    config.load(AppPaths::configFile().string());

    int rounds = config.getInt("experiment_rounds", 20);
    int runs = config.getInt("experiment_runs", 30);
    if (argc > 2) rounds = std::atoi(argv[2]);
    if (argc > 3) runs = std::atoi(argv[3]);
    if (rounds < 1 || runs < 1) {
        std::printf("Использование: adaptive_arena.exe --experiment [раунды] [запуски]\n");
        return 1;
    }

    ExperimentRunner runner(config);
    std::vector<ExperimentRow> rows = runner.runAll(rounds, runs);
    ExperimentRunner::printTable(rows, rounds, runs);

    SaveManager saver;
    saver.saveExperiment(rows);
    std::printf("Результаты сохранены в папку data/ рядом с exe.\n");
    return 0;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        if (argc > 1 && std::strcmp(argv[1], "--experiment") == 0) {
            return runExperimentFromCommandLine(argc, argv);
        }
        Game game;
        game.run();
    } catch (const std::exception& e) {
        std::printf("Ошибка: %s\n", e.what());
        return 1;
    }
    return 0;
}
