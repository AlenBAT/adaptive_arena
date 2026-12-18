#include "DifficultyManager.h"
#include <algorithm>
#include <cmath>

DifficultyManager::DifficultyManager() {
    hpMul      = {0.7, 2.2};
    speedMul   = {0.8, 1.6};
    damageMul  = {0.6, 2.0};
    count      = {4.0, 14.0};
    spawnInt   = {2.5, 0.6};
    spread     = {12.0, 2.0};
    dropChance = {0.30, 0.10};
    timeLim    = {120.0, 60.0};
    strong     = {0.10, 0.60};
    reset();
}

void DifficultyManager::loadConfig(const ConfigManager& cfg) {
    wAccuracy = cfg.getDouble("weight_accuracy", wAccuracy);
    wKill     = cfg.getDouble("weight_kill", wKill);
    wSurvival = cfg.getDouble("weight_survival", wSurvival);
    wWinRate  = cfg.getDouble("weight_winrate", wWinRate);
    wSpeed    = cfg.getDouble("weight_speed", wSpeed);

    alpha            = cfg.getDouble("ema_alpha", alpha);
    windowN          = cfg.getInt("window_size", windowN);
    maxDeltaPerRound = cfg.getDouble("max_delta", maxDeltaPerRound);
    maxDeltaDown     = cfg.getDouble("max_delta_down", maxDeltaDown);
    killBaseline     = cfg.getDouble("kill_baseline", killBaseline);
    startSkill       = cfg.getDouble("start_skill", startSkill);
    streakLength     = cfg.getInt("streak_length", streakLength);
    streakBonus      = cfg.getDouble("streak_bonus", streakBonus);
    survivalFull     = cfg.getDouble("survival_full_hp", survivalFull);

    maxDifficulty    = cfg.getDouble("max_difficulty", maxDifficulty);
    overdriveMax     = cfg.getDouble("overdrive_max", overdriveMax);
    overSlope        = cfg.getDouble("over_slope", overSlope);
    comfortThreshold = cfg.getDouble("comfort_threshold", comfortThreshold);

    unlockElite    = cfg.getDouble("elite_min_difficulty", unlockElite);
    unlockBomber   = cfg.getDouble("unlock_bomber", unlockBomber);
    unlockSplitter = cfg.getDouble("unlock_splitter", unlockSplitter);
    unlockShielder = cfg.getDouble("unlock_shielder", unlockShielder);
    unlockSniper   = cfg.getDouble("unlock_sniper", unlockSniper);
    burst2At       = cfg.getDouble("ranged_burst2", burst2At);
    burst3At       = cfg.getDouble("ranged_burst3", burst3At);
    dodgeStart     = cfg.getDouble("elite_dodge_start", dodgeStart);
    dodgeFull      = cfg.getDouble("elite_dodge_full", dodgeFull);

    spawnIntervalMin = cfg.getDouble("spawn_interval_min", spawnIntervalMin);
    timeLimitMin     = cfg.getDouble("time_limit_min", timeLimitMin);
    spreadMin        = cfg.getDouble("ranged_spread_min", spreadMin);
    dropChanceMin    = cfg.getDouble("pickup_drop_chance_min", dropChanceMin);
    strongShareMax   = cfg.getDouble("strong_share_max", strongShareMax);
    enemyCountMax    = cfg.getInt("enemy_count_max", enemyCountMax);

    ParamRange* ranges[] = {&hpMul, &speedMul, &damageMul, &count, &spawnInt,
                            &spread, &dropChance, &timeLim, &strong};
    const char* names[] = {"enemy_hp_mul", "enemy_speed_mul", "enemy_damage_mul",
                           "enemy_count", "spawn_interval", "ranged_spread",
                           "pickup_drop_chance", "time_limit", "strong_share"};
    for (int i = 0; i < 9; i++) {
        ranges[i]->atZero    = cfg.getDouble(std::string(names[i]) + "_0", ranges[i]->atZero);
        ranges[i]->atHundred = cfg.getDouble(std::string(names[i]) + "_100", ranges[i]->atHundred);
    }

    if (alpha < 0.0) alpha = 0.0;
    if (alpha > 1.0) alpha = 1.0;
    if (windowN < 1) windowN = 1;
    if (maxDifficulty < 100.0) maxDifficulty = 100.0;
    if (comfortThreshold >= 1.0) comfortThreshold = 0.99;
    reset();
}

void DifficultyManager::reset() {
    skillScore = clamp100(startSkill);
    difficulty = clampDifficulty(startSkill);
    metrics = SkillMetrics();
    roundsSeen = 0;
}

void DifficultyManager::setState(double skill, double diff) {
    skillScore = clamp100(skill);
    difficulty = clampDifficulty(diff);
    roundsSeen = 5;
}

double DifficultyManager::clamp100(double v) {
    return std::min(100.0, std::max(0.0, v));
}

double DifficultyManager::clampDifficulty(double v) const {
    return std::min(maxDifficulty, std::max(0.0, v));
}

double DifficultyManager::lerp(const ParamRange& r, double t) {
    return r.atZero + (r.atHundred - r.atZero) * t;
}

double DifficultyManager::normalizeAccuracy(double accuracy01) {
    double a = std::min(1.0, std::max(0.0, accuracy01)) * 100.0;
    if (a <= 40.0) return a / 40.0 * 50.0;
    return clamp100(50.0 + (a - 40.0) / 50.0 * 50.0);
}

double DifficultyManager::normalizeKillEfficiency(double avgKillInterval) const {
    if (avgKillInterval <= 0.0) return 0.0;
    double t = std::max(avgKillInterval, 0.1);
    return clamp100(50.0 * killBaseline / t);
}

void DifficultyManager::updateAfterRound(const StatisticsManager& stats) {

    metrics.accuracy       = normalizeAccuracy(stats.windowAccuracy());
    metrics.killEfficiency = normalizeKillEfficiency(stats.windowKillInterval());

    metrics.survival       = clamp100(stats.windowSurvival(survivalFull) * 100.0);
    metrics.winRate        = clamp100(stats.windowWinRate() * 100.0);
    metrics.speed          = clamp100(stats.windowSpeed() * 100.0);

    double weightSum = wAccuracy + wKill + wSurvival + wWinRate + wSpeed;
    if (weightSum <= 0.0) weightSum = 1.0;
    metrics.raw = clamp100((wAccuracy * metrics.accuracy + wKill * metrics.killEfficiency +
                            wSurvival * metrics.survival + wWinRate * metrics.winRate +
                            wSpeed * metrics.speed) / weightSum);

    double a = std::max(alpha, 1.0 / (roundsSeen + 1.5));
    roundsSeen++;
    skillScore = clamp100(a * metrics.raw + (1.0 - a) * skillScore);

    metrics.comfort = std::min(metrics.winRate, std::min(metrics.survival,
                                                         std::min(100.0, metrics.speed * 1.6))) / 100.0;
    double over = (metrics.comfort - comfortThreshold) / (1.0 - comfortThreshold);
    metrics.overdrive = overdriveMax * std::min(1.0, std::max(0.0, over));

    double target = skillScore + metrics.overdrive;
    if (stats.lossStreak() >= streakLength) target -= streakBonus;
    if (stats.winStreak() >= streakLength)  target += streakBonus;
    target = clampDifficulty(target);

    double delta = target - difficulty;

    delta = std::min(maxDeltaPerRound, std::max(-maxDeltaDown, delta));
    difficulty = clampDifficulty(difficulty + delta);
}

DifficultyParams DifficultyManager::paramsFor(double d) const {
    d = clampDifficulty(d);
    double t = d / 100.0;
    if (t > 1.0) t = 1.0 + (t - 1.0) * overSlope;
    DifficultyParams p;
    p.enemyHpMul       = lerp(hpMul, t);
    p.enemySpeedMul    = lerp(speedMul, t);
    p.enemyDamageMul   = lerp(damageMul, t);
    p.enemyCount       = std::min(enemyCountMax, static_cast<int>(std::lround(lerp(count, t))));
    p.spawnInterval    = std::max(spawnIntervalMin, lerp(spawnInt, t));
    p.rangedSpreadDeg  = std::max(spreadMin, lerp(spread, t));
    p.pickupDropChance = std::max(dropChanceMin, lerp(dropChance, t));
    p.timeLimit        = std::max(timeLimitMin, lerp(timeLim, t));
    p.strongShare      = std::min(strongShareMax, lerp(strong, t));

    p.rangedBurst = d >= burst3At ? 3 : (d >= burst2At ? 2 : 1);
    double dodgeRange = std::max(1.0, dodgeFull - dodgeStart);
    p.eliteDodge = std::min(1.0, std::max(0.0, (d - dodgeStart) / dodgeRange));
    p.eliteAllowed   = d >= unlockElite;
    p.allowBomber    = d >= unlockBomber;
    p.allowSplitter  = d >= unlockSplitter;
    p.allowShielder  = d >= unlockShielder;
    p.allowSniper    = d >= unlockSniper;
    return p;
}
