#pragma once
#include <string>
#include <map>
#include <vector>
#include "../settings/GameMode.h"

class Fish;
class GameMap;

// Типи характеристик, які можна прокачувати за монети прямо на місці лову.
enum class UpgradeType {
    HookGrip,     // зменшує hookEscapeChance (шанс зриву риби)
    QteZoneSize,  // збільшує базовий розмір зони QTE
    QteArrowSlow, // уповільнює стрілку QTE
    BiteSpeed     // скорочує середній час очікування улову
};

// Єдиний клас, що володіє всією економікою гри.
// Інші класи (FishGame, FishingManager, UI)
// тільки зчитують значення з Economy::instance() і викликають її методи для
// будь-яких покупок, самі монети ніде більше не зберігаються.
class Economy
{
public:
    static Economy& instance();

    // Поточна сесія

    // Скидає сесію до стартового стану нової партії
    void resetSession();

    int  getCoins() const;
    void addCoins(int amount);

    // Повертає false і нічого не змінює,
    // якщо монет не вистачає.
    bool trySpend(int amount);

    // Глобальна ціль тріумфу
    // доступна незалежно від того, який режим обрано.
    static int triumphGoal();
    bool hasReachedRetirementGoal() const;

    // Балансні значення, які читають інші системи:
    float biteWaitMin()          const; // мін. час очікування клювання (сек)
    float biteWaitMax()          const; // макс. час очікування клювання (сек)
    float baseHookEscapeChance() const; // базовий шанс зриву

    // Балли поточної сесії: базово = зароблені з улову монети, плюс
    // бонуси за дії (купівля апгрейдів, відкриття локації).
    int  getPoints() const;

    // Складність сесії (0 легко / 1 середнє / 2 складно) - діє лише для CoinsTime
    // і впливає лише на кількість отриманих монет (множник).
    void setSessionDifficulty(int level);
    int  getSessionDifficulty() const;

    // Цінність улову

    // Базова ціна риби з вагою weight (формула: вага * рідкість),
    // помножена на Fish::getValueModifier() та GameMap::getValueModifier().
    int calculateFishValue(const Fish& fish, float weight, const GameMap& map) const;

    // Нараховує монети та
    // оновлює персистентний рекорд бестіарію (макс. розмір/вагу цього виду).
    int registerCatch(const Fish& fish, float size, float weight, const GameMap& map);

    // Час ловлі (платні хвилини)

    // Скільки коштуватиме ще одна хвилина зараз.
    int  nextMinutePrice() const;
    // Намагається купити ще хвилину. false, якщо не вистачає монет.
    bool purchaseMinute();
    void resetMinutePricing(); // на нову сесію/нову локацію за потреби

    // Локації

    int  locationEntryPrice(const GameMap& map) const;
    bool isLocationUnlocked(const std::string& locationName) const;
    // Намагається сплатити вхід (якщо локація ще не розблокована в цій сесії).
    bool purchaseLocationEntry(const GameMap& map);

    // Прокачки

    int   upgradeLevel(UpgradeType type) const;
    int   nextUpgradePrice(UpgradeType type) const;
    bool  purchaseUpgrade(UpgradeType type);

    // Похідні модифікатори, якими користується FishingManager/QTE.
    float hookEscapeChanceMultiplier() const; // <1 зменшує шанс зриву
    float qteZoneSizeMultiplier()      const; // >1 збільшує зону
    float qteArrowSpeedMultiplier()    const; // <1 уповільнює стрілку
    float biteWaitMultiplier()         const; // <1 скорочує очікування

    // Параметри QTE для конкретної риби+наживки, з урахуванням усіх прокачок
    struct QteParams {
        float zoneSizePercent;         // ширина зони, % довжини доріжки (0..100)
        float arrowSpeedPercentPerSec; // швидкість стрілки, % доріжки за секунду
        int   roundsRequired;
        int   maxConsecutiveMisses;
    };
    QteParams calculateQteParams(const Fish& fish, const std::string& baitName) const;

    // Рекорди (save.json)

    // Рекорд одного забігу: підсумкові монети та балли.
    struct ScoreRecord { int coins = 0; int points = 0; };

    // Фіксує підсумок забігу (ключ = режим + ціль/складність + чи це завершення
    // "Перемогою"). Оновлює рекорд, якщо балів більше за попередній.
    // goal:
    // FishCount - кількість риби (10/50/100);
    // CoinsTime - індекс складності (0..2);
    // Infinite - ігнорується.
    void finishRun(GameMode mode, int goal, bool triumphEnding, int coins, int points);
    ScoreRecord getRecord(GameMode mode, int goal, bool triumphEnding) const;
    // Бестіарій: зберігаємо лише назву виду -> макс. розмір. "Впіймано" = є запис.
    float maxSizeCaught(const std::string& fishName) const; // 0 якщо не впіймано
    bool  isFishCaught(const std::string& fishName) const;

    void load();
    void save() const;

    // Скидає весь персистентний прогрес (рекорди + бестіарій) і перезаписує save.json.
    void resetProgress();

private:
    Economy();

    // стан сесії
    int coins_ = 0;
    int sessionPoints_ = 0;
    int difficultyLevel_ = 1; // 0/1/2;
    int minutesPurchased_ = 0;
    std::map<UpgradeType, int> upgradeLevels_;
    std::vector<std::string> unlockedLocationsThisSession_;

    // персистентний стан (зберігається в save.json)
    std::map<std::string, ScoreRecord> records_; // ключ recordKey() - рекорд
    std::map<std::string, float> maxSizeByFish_;   // ім'я риби - макс. розмір (бестіарій)

    // Множник складності - впливає лише на кількість отриманих монет.
    float difficultyValueMult() const;

    static std::string recordKey(GameMode mode, int goal, bool triumphEnding);
    static std::string saveFilePath();
};
