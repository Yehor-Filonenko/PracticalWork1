#include "Economy.h"
#include "../serializable/Fish.h"
#include "../serializable/GameMap.h"
#include "../io/JsonValue.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>

//  Баланс (усі числа, що впливають на перебіг гри зібрані тут).

namespace {
    // Старт сесії
    constexpr int   START_COINS = 30;
    // Ціна часу
    constexpr int   BASE_MINUTE_PRICE = 10;
    constexpr float MINUTE_PRICE_GROWTH = 1.3f; // кожна наступна хвилина дорожча в 1.3 рази
    // Ціна "тріумфу"
    constexpr int   TRIUMPH_GOAL = 1000;     // монет для пропозиції "тріумф" (≈10 хв партії на нормі)

    // Цінність улову
    constexpr float FISH_VALUE_WEIGHT_FACTOR = 8.f;  // монет за 1 кг "звичайної" риби
    constexpr float FISH_VALUE_RARITY_BONUS = 6.f;   // додатковий множник за rarity (0..1)

    // Складність впливає лише на кількість отриманих монет (індекс 0/1/2).
    constexpr float DIFFICULTY_COIN_MULT[3] = { 1.4f /*легко*/, 1.0f /*нормально*/, 0.6f /*складно*/ };

    // Очікування клювання (сек) і базовий шанс зриву
    constexpr float BITE_WAIT_MIN_SEC = 3.f;
    constexpr float BITE_WAIT_MAX_SEC = 12.f;
    constexpr float BASE_HOOK_ESCAPE_CHANCE = 0.2f;

    int upgradeBasePrice(UpgradeType type) {
        switch (type) {
        case UpgradeType::HookGrip:     return 15;
        case UpgradeType::QteZoneSize:  return 20;
        case UpgradeType::QteArrowSlow: return 18;
        case UpgradeType::BiteSpeed:    return 12;
        }
        return 15;
    }

    // Проста екранізація для рядків, що пишемо у JSON-файл збереження
    // (JsonValue вміє лише читати JSON, не писати - тому формуємо текст вручну).
    std::string jsonEscape(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (char c : s) {
            if (c == '"' || c == '\\') out.push_back('\\');
            out.push_back(c);
        }
        return out;
    }

}

Economy::Economy() {
    load();
}

Economy& Economy::instance() {
    static Economy e;
    return e;
}

// Сесія

void Economy::resetSession() {
    coins_ = START_COINS;
    sessionPoints_ = 0;
    minutesPurchased_ = 0;
    upgradeLevels_.clear();
    unlockedLocationsThisSession_.clear();
    // difficultyLevel_ ставиться окремо
}

int Economy::getCoins() const { return coins_; }
int Economy::getPoints() const { return sessionPoints_; }

void Economy::setSessionDifficulty(int level) {
    if (level < 0) level = 0;
    if (level > 2) level = 2;
    difficultyLevel_ = level;
}

int Economy::getSessionDifficulty() const { return difficultyLevel_; }

void Economy::addCoins(int amount) {
    if (amount <= 0) return;
    coins_ += amount;
}

bool Economy::trySpend(int amount) {
    if (amount <= 0) return true;
    if (coins_ < amount) return false;
    coins_ -= amount;
    return true;
}

int Economy::triumphGoal() {return TRIUMPH_GOAL;}

bool Economy::hasReachedRetirementGoal() const {
    return coins_ >= triumphGoal();
}

// Цінність улову
int Economy::calculateFishValue(const Fish& fish, float weight, const GameMap& map) const {
    if (weight < 0.f) weight = 0.f;

    float base = weight * FISH_VALUE_WEIGHT_FACTOR;
    float rarityBonus = 1.f + fish.getRarity() * FISH_VALUE_RARITY_BONUS;

    float value = base * rarityBonus * fish.getValueModifier() * map.getValueModifier();
    value *= difficultyValueMult(); // складніше - улов менш прибутковий

    int result = static_cast<int>(std::round(value));
    return result < 1 ? 1 : result;
}

// Бестіарій
int Economy::registerCatch(const Fish& fish, float size, float weight, const GameMap& map) {
    int value = calculateFishValue(fish, weight, map);
    addCoins(value);
    sessionPoints_ += value; // балли - базово зароблені з улову монети

    // Бестіарій зберігає лише назву виду та макс. розмір (ключі цієї мапи = впіймані види).
    const std::string& name = fish.getName();
    auto it = maxSizeByFish_.find(name);
    if (it == maxSizeByFish_.end() || size > it->second) {
        maxSizeByFish_[name] = size;
    }

    save();
    return value;
}

// Час
int Economy::nextMinutePrice() const {
    float price = BASE_MINUTE_PRICE * std::pow(MINUTE_PRICE_GROWTH, static_cast<float>(minutesPurchased_));
    return static_cast<int>(std::round(price));
}

bool Economy::purchaseMinute() {
    int price = nextMinutePrice();
    if (!trySpend(price)) return false;
    ++minutesPurchased_;
    return true;
}

void Economy::resetMinutePricing() {
    minutesPurchased_ = 0;
}

// Локації

int Economy::locationEntryPrice(const GameMap& map) const {
    return map.getEntryCost();
}

bool Economy::isLocationUnlocked(const std::string& locationName) const {
    return std::find(unlockedLocationsThisSession_.begin(), unlockedLocationsThisSession_.end(), locationName)
        != unlockedLocationsThisSession_.end();
}

bool Economy::purchaseLocationEntry(const GameMap& map) {
    const std::string& name = map.getLocationName();
    if (isLocationUnlocked(name)) return true;

    int cost = locationEntryPrice(map);
    if (cost > 0 && !trySpend(cost)) return false;

    if (cost > 0) sessionPoints_ += cost; // балли за відкриття нової локації
    unlockedLocationsThisSession_.push_back(name);
    return true;
}

// Прокачки

int Economy::upgradeLevel(UpgradeType type) const {
    auto it = upgradeLevels_.find(type);
    return it != upgradeLevels_.end() ? it->second : 0;
}

int Economy::nextUpgradePrice(UpgradeType type) const {
    int level = upgradeLevel(type);
    return upgradeBasePrice(type) * (level + 1);
}

bool Economy::purchaseUpgrade(UpgradeType type) {
    int price = nextUpgradePrice(type);
    if (!trySpend(price)) return false;
    upgradeLevels_[type] = upgradeLevel(type) + 1;
    sessionPoints_ += price; // балли за дію прогресу (купівля апгрейда)
    return true;
}

float Economy::hookEscapeChanceMultiplier() const {
    float m = std::pow(0.9f, static_cast<float>(upgradeLevel(UpgradeType::HookGrip)));
    return m < 0.2f ? 0.2f : m;
}

float Economy::qteZoneSizeMultiplier() const {
    return 1.f + 0.15f * static_cast<float>(upgradeLevel(UpgradeType::QteZoneSize));
}

float Economy::qteArrowSpeedMultiplier() const {
    float m = std::pow(0.92f, static_cast<float>(upgradeLevel(UpgradeType::QteArrowSlow)));
    return m < 0.4f ? 0.4f : m;
}

float Economy::biteWaitMultiplier() const {
    float m = std::pow(0.9f, static_cast<float>(upgradeLevel(UpgradeType::BiteSpeed)));
    return m < 0.3f ? 0.3f : m;
}

Economy::QteParams Economy::calculateQteParams(const Fish& fish, const std::string& baitName) const {
    // Важча риба - менша зона. weightClass у грамах, тож ділимо логарифмічно,
    // Усе у % довжини доріжки QTE (0..100)
    constexpr float BASE_ZONE_PERCENT = 19.44f;
    constexpr float MIN_ZONE_PERCENT = 3.33f;
    float weightClass = fish.getWeightClass();
    if (weightClass < 1.f) weightClass = 1.f;
    float weightPenalty = std::log10(weightClass + 1.f) * 2.5f; // грубо: 100г ~ -5%, 5000г ~ -9%
    float zoneSize = BASE_ZONE_PERCENT - weightPenalty;
    if (zoneSize < MIN_ZONE_PERCENT) zoneSize = MIN_ZONE_PERCENT;
    zoneSize *= qteZoneSizeMultiplier(); // прокачка QteZoneSize збільшує підсумкову зону

    // Швидкість стрілки: залежить від наживки
    // Чим рідкісніша/специфічніша наживка для цього виду (нижчий шанс зловити
    // саме цю рибу на саме цю наживку) - швидша стрілка. baitProbability 1.0
    // (ідеальна наживка) - найповільніша стрілка; 0.0 (риба майже не клює на
    // це) - найшвидша - хоча тоді цей вид рідко й трапляється на гачку взагалі.
    // Швидкість теж у %/с доріжки.
    constexpr float MIN_ARROW_SPEED = 16.67f;
    constexpr float MAX_ARROW_SPEED = 61.11f;
    float baitProbability = fish.getBaitProbability(baitName);
    if (baitProbability < 0.f) baitProbability = 0.f;
    if (baitProbability > 1.f) baitProbability = 1.f;
    float arrowSpeed = MAX_ARROW_SPEED - baitProbability * (MAX_ARROW_SPEED - MIN_ARROW_SPEED);
    arrowSpeed *= qteArrowSpeedMultiplier(); // прокачка QteArrowSlow уповільнює підсумкову швидкість

    // Кількість раундів: залежить від rarity
    // rarity у Fish зберігається як 0..1 (як і використовується в calculateFishValue);
    // лінійно розтягуємо на 1..5 раундів підряд для впіймання.
    float rarity = fish.getRarity();
    if (rarity < 0.f) rarity = 0.f;
    if (rarity > 1.f) rarity = 1.f;
    int roundsRequired = 1 + static_cast<int>(std::round(rarity * 4.f));

    // Ліміт провалів підряд: 2-3, число залежить від рідкості
    int maxConsecutiveMisses = (rarity >= 0.6f) ? 2 : 3;

    QteParams params;
    params.zoneSizePercent = zoneSize;
    params.arrowSpeedPercentPerSec = arrowSpeed;
    params.roundsRequired = roundsRequired;
    params.maxConsecutiveMisses = maxConsecutiveMisses;
    return params;
}

// Рекорди / персистентність

std::string Economy::recordKey(GameMode mode, int goal, bool triumphEnding) {
    switch (mode) {
    case GameMode::FishCount: return "FishCount_" + std::to_string(goal);
    case GameMode::CoinsTime:
        return std::string("CoinsTime_") + (triumphEnding ? "triumph_" : "") + std::to_string(goal);
    case GameMode::Infinite:
    default:                  return "Infinite";
    }
}

void Economy::finishRun(GameMode mode, int goal, bool triumphEnding, int coins, int points) {
    ScoreRecord& rec = records_[recordKey(mode, goal, triumphEnding)];
    if (points > rec.points) { // рекорд ранжуємо за баллами
        rec.coins = coins;
        rec.points = points;
    }
    save();
}

Economy::ScoreRecord Economy::getRecord(GameMode mode, int goal, bool triumphEnding) const {
    auto it = records_.find(recordKey(mode, goal, triumphEnding));
    return it != records_.end() ? it->second : ScoreRecord{};
}

float Economy::difficultyValueMult() const {
    int i = (difficultyLevel_ < 0 || difficultyLevel_ > 2) ? 1 : difficultyLevel_;
    return DIFFICULTY_COIN_MULT[i]; // складність впливає лише на монети
}

// Балансні значення для FishingManager (Єдина точка)
float Economy::biteWaitMin()          const { return BITE_WAIT_MIN_SEC; }
float Economy::biteWaitMax()          const { return BITE_WAIT_MAX_SEC; }
float Economy::baseHookEscapeChance() const { return BASE_HOOK_ESCAPE_CHANCE; }

float Economy::maxSizeCaught(const std::string& fishName) const {
    auto it = maxSizeByFish_.find(fishName);
    return it != maxSizeByFish_.end() ? it->second : 0.f;
}

void Economy::resetProgress() {
    records_.clear();
    maxSizeByFish_.clear();
    save();
}

bool Economy::isFishCaught(const std::string& fishName) const {
    return maxSizeByFish_.find(fishName) != maxSizeByFish_.end();
}

std::string Economy::saveFilePath() {
    return "save.json";
}

void Economy::load() {
    records_.clear();
    maxSizeByFish_.clear();

    JsonValue json;
    try {
        json = JsonValue::parseFile(saveFilePath());
    }
    catch (const std::exception&) {
        // Файлу збереження ще немає
        return;
    }

    if (json.has("records") && json.at("records").isObject()) {
        for (const auto& [key, value] : json.at("records").objectItems()) {
            ScoreRecord rec;
            rec.coins = value.has("coins") ? static_cast<int>(value.at("coins").asNumber()) : 0;
            rec.points = value.has("points") ? static_cast<int>(value.at("points").asNumber()) : 0;
            records_[key] = rec;
        }
    }

    if (json.has("maxSizeByFish") && json.at("maxSizeByFish").isObject()) {
        for (const auto& [key, value] : json.at("maxSizeByFish").objectItems()) {
            maxSizeByFish_[key] = static_cast<float>(value.asNumber());
        }
    }
}

void Economy::save() const {
    std::ostringstream oss;
    oss << "{\n";

    oss << "  \"records\": {\n";
    {
        size_t i = 0, n = records_.size();
        for (const auto& [key, rec] : records_) {
            oss << "    \"" << jsonEscape(key) << "\": {\"coins\": " << rec.coins
                << ", \"points\": " << rec.points << "}";
            if (++i < n) oss << ",";
            oss << "\n";
        }
    }
    oss << "  },\n";

    // Бестіарій: зберігаємо лише назву виду - макс. розмір.
    oss << "  \"maxSizeByFish\": {\n";
    {
        size_t i = 0, n = maxSizeByFish_.size();
        for (const auto& [name, size] : maxSizeByFish_) {
            oss << "    \"" << jsonEscape(name) << "\": " << size;
            if (++i < n) oss << ",";
            oss << "\n";
        }
    }
    oss << "  }\n";

    oss << "}\n";

    std::ofstream file(saveFilePath(), std::ios::trunc | std::ios::binary);
    if (file.is_open()) {
        // save.json в UTF-8 (з BOM)
        // JsonValue нормалізує кодування
        file << "\xEF\xBB\xBF" << JsonValue::cp1251ToUtf8(oss.str()); // UTF-8 BOM + зміст
    }
}
