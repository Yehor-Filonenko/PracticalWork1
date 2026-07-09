#include "FishingManager.h"
#include "../economy/Economy.h"
#include <cstdlib>
#include <numeric>

// Час очікування кльову та базовий шанс зриву, беруться з Economy.
// Від'ємний аргумент конструктора бере значення з Economy.
FishingManager::FishingManager(float hookEscapeChance)
    : hookEscapeChance_(hookEscapeChance >= 0.f ? hookEscapeChance
                                                : Economy::instance().baseHookEscapeChance())
    , currentBait_("Черв'як")
    , rodState_(RodState::Idle)
    , hookedFish_(nullptr)
    , waitTimer_(0.f)
    , waitDuration_(0.f) {
}

FishingManager::~FishingManager() = default;

void FishingManager::setCurrentBait(const std::string& baitName) {
    currentBait_ = baitName;
}

RodState FishingManager::getRodState() const { return rodState_; }

// Логіка вудки

bool FishingManager::castRod() {
    if (rodState_ != RodState::Idle)
        return false; // Вудка вже закинута

    rodState_ = RodState::Waiting;
    hookedFish_ = nullptr;
    waitTimer_ = 0.f;
    waitDuration_ = rollWaitDuration();
    return true;
}

void FishingManager::cancelCast() {
    if (rodState_ != RodState::Waiting) return; // лише поки чекаємо улов
    rodState_ = RodState::Idle;
    hookedFish_ = nullptr;
    waitTimer_ = 0.f;
}

bool FishingManager::update(const std::vector<Fish>& availableFish, float dt_s) {
    if (rodState_ != RodState::Waiting)
        return false; // Кльов можливий лише під час очікування

    waitTimer_ += dt_s;

    if (waitTimer_ < waitDuration_)
        return false; // Ще не час для кльову

    // Час кльову настав, обираємо рибу
    hookedFish_ = selectFish(availableFish);

    if (hookedFish_ == nullptr) {
        // Риба не клює, перезапускаємо очікування
        waitTimer_ = 0.f;
        waitDuration_ = rollWaitDuration();
        return false;
    }

    // Риба на гачку,гра має startQte()
    rodState_ = RodState::Hooked;
    return true;
}

void FishingManager::startQte() {
    if (rodState_ != RodState::Hooked || hookedFish_ == nullptr) return;

    Economy::QteParams params = Economy::instance().calculateQteParams(*hookedFish_, currentBait_);
    qte_.setup(params.zoneSizePercent,
        params.arrowSpeedPercentPerSec,
        params.roundsRequired,
        params.maxConsecutiveMisses);
    qte_.start();
}

void FishingManager::updateQte(float dt_s) {
    if (rodState_ != RodState::Hooked) return;
    qte_.update(dt_s);
}

BiteResolution FishingManager::handleRoundFailure() {
    // Другий шанс: після провалу раунду кидаємо hookEscapeChance.
    // Глобальний hookEscapeChance модифікується прокачкою HookGrip через Economy.
    float effectiveChance = hookEscapeChance_ * Economy::instance().hookEscapeChanceMultiplier();
    if (effectiveChance < 0.f) effectiveChance = 0.f;
    if (effectiveChance > 1.f) effectiveChance = 1.f;

    float escapeRoll = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    if (escapeRoll < effectiveChance) {
        // Не пощастило риба втекла негайно, незалежно від лічильника провалів.
        return finishEscape();
    }

    // Пощастило вилов триває
    qte_.continueAfterSurvivedMiss();
    if (!qte_.isActive()) { // ліміт провалів вичерпано, риба зірвалася
        return finishEscape();
    }

    return BiteResolution::StillFighting;
}

BiteResolution FishingManager::resolveHit() {
    if (rodState_ != RodState::Hooked || hookedFish_ == nullptr)
        return BiteResolution::Escaped;

    QteHitResult result = qte_.tryHit();

    if (result == QteHitResult::Hit) {
        if (qte_.isComplete()) {
            return finishCatchSuccess();
        }
        return BiteResolution::StillFighting;
    }

    // Miss (або None [не звичайна поведінка]) трактується як провал раунду.
    return handleRoundFailure();
}

BiteResolution FishingManager::resolveTimeout() {
    if (rodState_ != RodState::Hooked || hookedFish_ == nullptr)
        return BiteResolution::Escaped;

    qte_.registerTimeout();
    return handleRoundFailure();
}

BiteResolution FishingManager::finishCatchSuccess() {
    float size = hookedFish_->rollRandomSize();
    caughtFish_.emplace_back(*hookedFish_, size);

    rodState_ = RodState::Idle;
    hookedFish_ = nullptr;
    waitTimer_ = 0.f;
    qte_.reset();

    return BiteResolution::Caught;
}

BiteResolution FishingManager::finishEscape() {
    rodState_ = RodState::Idle;
    hookedFish_ = nullptr;
    waitTimer_ = 0.f;
    qte_.reset();

    return BiteResolution::Escaped;
}

// Улов

const std::vector<CaughtFish>& FishingManager::getCatch() const { return caughtFish_; }

void FishingManager::clearCatch() { caughtFish_.clear(); }

// Приватні допоміжні методи

const Fish* FishingManager::selectFish(const std::vector<Fish>& availableFish) const {
    if (availableFish.empty()) return nullptr;

    // Зважена вибірка: сумуємо ймовірності всіх риб для поточної приманки
    std::vector<float> weights;
    weights.reserve(availableFish.size());

    float totalWeight = 0.f;
    for (const Fish& f : availableFish) {
        float w = f.getBaitProbability(currentBait_);
        weights.push_back(w);
        totalWeight += w;
    }

    // Жодна риба не реагує на поточну приманку
    if (totalWeight <= 0.f) return nullptr;

    // Обираємо рибу пропорційно до її ймовірності
    float roll = (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)) * totalWeight;
    float cumulative = 0.f;

    for (size_t i = 0; i < availableFish.size(); ++i) {
        cumulative += weights[i];
        if (roll <= cumulative)
            return &availableFish[i];
    }

    // Захист від помилок округлення, повертаємо останній елемент
    return &availableFish.back();
}

float FishingManager::rollWaitDuration() const {
    Economy& e = Economy::instance();
    float t = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    float duration = e.biteWaitMin() + t * (e.biteWaitMax() - e.biteWaitMin());
    // Прокачка BiteSpeed
    duration *= e.biteWaitMultiplier();
    return duration;
}
