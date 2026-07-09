#include "QteMinigame.h"
#include <cstdlib>
#include <cmath>

namespace {
    constexpr float TRACK_PERCENT = 100.f;       // довжина доріжки %
    constexpr float ZONE_MIN_START_FRAC = 0.15f; // зона не з'являється на перших X % доріжки
    constexpr float COYOTE_SEC = 0.05f;          // "койот", влучання зараховується ще X мс після промаху
}

QteMinigame::QteMinigame() = default;

void QteMinigame::setup(float zoneSizePercent,
    float arrowSpeedPercentPerSec,
    int   roundsRequired,
    int   maxConsecutiveMisses,
    float roundTimeLimitSec) {
    // Межі доріжки %: зона 1.4% до 50% доріжки, стрілка не повільніша
    if (zoneSizePercent < 1.4f) zoneSizePercent = 1.39f;
    if (zoneSizePercent > 50.f)  zoneSizePercent = 50.f;
    if (arrowSpeedPercentPerSec < 2.78f) arrowSpeedPercentPerSec = 2.78f;
    if (roundsRequired < 1) roundsRequired = 1;
    if (maxConsecutiveMisses < 1) maxConsecutiveMisses = 1;
    if (roundTimeLimitSec < 0.5f) roundTimeLimitSec = 0.5f;

    zoneSize_ = zoneSizePercent;
    arrowSpeedPercentPerSec_ = arrowSpeedPercentPerSec;
    roundsRequired_ = roundsRequired;
    maxConsecutiveMisses_ = maxConsecutiveMisses;
    roundTimeLimit_ = roundTimeLimitSec;
    roundTimeNow_ = roundTimeLimitSec;
}

float QteMinigame::normalizePos(float percent) {
    while (percent < 0.f)            percent += TRACK_PERCENT;
    while (percent >= TRACK_PERCENT) percent -= TRACK_PERCENT;
    return percent;
}

void QteMinigame::start() {
    active_ = true;
    currentRound_ = 0;
    consecutiveMisses_ = 0;
    startRound();
}

void QteMinigame::startRound() {
    arrowPos_ = 0.f;
    roundElapsed_ = 0.f;

    // Зона вміщається в доріжку (0..100-zoneSize_), не з'являється на лівих X %
    float minStart = TRACK_PERCENT * ZONE_MIN_START_FRAC;
    float maxStart = TRACK_PERCENT - zoneSize_;
    if (maxStart < minStart) maxStart = minStart;
    float t = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    zoneStart_ = minStart + t * (maxStart - minStart);

    // Якщо стрілка не встигає дійти до кінця час подвоюється
    float reachSec = (zoneStart_ + zoneSize_) / arrowSpeedPercentPerSec_;
    roundTimeNow_ = (reachSec > roundTimeLimit_) ? roundTimeLimit_ * 2.f : roundTimeLimit_;
}

void QteMinigame::reset() {
    active_ = false;
    arrowPos_ = 0.f;
    zoneStart_ = 0.f;
    currentRound_ = 0;
    consecutiveMisses_ = 0;
    roundElapsed_ = 0.f;
}

void QteMinigame::update(float dt_s) {
    if (!active_) return;

    arrowPos_ = normalizePos(arrowPos_ + arrowSpeedPercentPerSec_ * dt_s);
    roundElapsed_ += dt_s;
}

QteHitResult QteMinigame::tryHit() {
    if (!active_) return QteHitResult::None;

    // "Койот": зона для влучання продовжується ще на COYOTE_SEC × швидкість
    // Якщо стрілка щойно вийшла із зони, влучання зараховується.
    // Залежить від швидкості стрілки.
    float coyotePct = arrowSpeedPercentPerSec_ * COYOTE_SEC;
    bool hit = arrowPos_ >= zoneStart_ && arrowPos_ <= zoneStart_ + zoneSize_ + coyotePct;

    if (hit) {
        // Успішне влучення, просуваємо раунд і скидаємо лічильник провалів підряд
        ++currentRound_;
        consecutiveMisses_ = 0;

        if (isComplete()) {
            active_ = false;
            return QteHitResult::Hit;
        }

        startRound();
        return QteHitResult::Hit;
    }

    // Невлучення = провал раунду;
    ++consecutiveMisses_;
    return QteHitResult::Miss;
}

QteHitResult QteMinigame::registerTimeout() {
    if (!active_) return QteHitResult::None;
    ++consecutiveMisses_;
    return QteHitResult::Miss;
}

void QteMinigame::continueAfterSurvivedMiss() {
    if (consecutiveMisses_ >= maxConsecutiveMisses_) {
        // Ліміт провалів вичерпано: риба зривається, раунд не триває.
        active_ = false;
        return;
    }

    // Вилов продовжується: нова випадкова зона, стрілка з нуля.
    startRound();
}
