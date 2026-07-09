#pragma once
#include "../serializable/Fish.h"
#include "CaughtFish.h"
#include "QteMinigame.h"
#include <vector>
#include <string>

// Стан вудки під час вилову
enum class RodState {
    Idle,       // Вудка не закинута
    Waiting,    // Чекаємо на клів
    Hooked,     // Риба на гачку, триває QTE (підсічка)
};

// Чим завершилась поточна підсічка (вертає resolveHit()/resolveTimeout()),
// щоб FishGame знав, що показати гравцю і чи продовжувати QTE.
enum class BiteResolution {
    StillFighting, // раунд провалено, але hookEscapeChance не спрацював, QTE триває далі
    Caught,        // усі раунди пройдено, риба впіймана, додана до улову
    Escaped,       // риба зірвалася (hookEscapeChance спрацював або ліміт провалів підряд)
};

// Клас "Менеджер риболовлі" керує усім процесом вилову:
class FishingManager {
public:
    // hookEscapeChance, глобальна ймовірність зходу риби з гачка (0.0 .. 1.0).
    // Від'ємне значення означає «взяти базове з Economy».
    explicit FishingManager(float hookEscapeChance = -1.f);
    ~FishingManager();

    // Поточна приманка гравця
    void               setCurrentBait(const std::string& baitName);

    // Стан вудки
    RodState getRodState() const;

    // Закинути вудку. Повертає false, якщо вудка вже закинута.
    bool castRod();

    // Витягнути вудку з води під час очікування, повертає в Idle.
    // Нічого не робить, якщо триває підсічка (Hooked) або вудка не закинута.
    void cancelCast();

    // Оновлення логіки вилову
    // availableFish риба доступна у поточній водоймі.
    // Повертає true, якщо відбувся клів
    bool update(const std::vector<Fish>& availableFish, float dt_s);

    // Викликається коли update() повернув true
    // стартує QteMinigame для пійманої риби
    // (розмір зони/швидкість стрілки/кількість раундів залежать від: ваги-класу риби, поточної наживки та рідкості).
    void startQte();

    // Оновлює рух стрілки QTE, поки getRodState() == Hooked.
    void updateQte(float dt_s);

    // Гравець натиснув кнопку підсічки під час QTE.
    // Кидає hookEscapeChance при провалі раунду і повертає підсумок
    // (StillFighting - QTE триває;
    // Caught/Escaped - гачок звільнено).
    BiteResolution resolveHit();

    // Час раунду вийшов, гравець не натиснув = провал
    BiteResolution resolveTimeout();

    const QteMinigame& getQte() const { return qte_; }

    // Улов
    const std::vector<CaughtFish>& getCatch() const;
    void clearCatch();

private:
    float       hookEscapeChance_;   // Глобальний шанс зходу з гачка (0.0 .. 1.0)
    std::string currentBait_;        // Поточна приманка
    RodState    rodState_;           // Поточний стан вудки

    // Риба на гачку (nullptr якщо немає)
    const Fish* hookedFish_;

    // Таймер очікування кльову (секунди)
    float       waitTimer_;
    float       waitDuration_;       // Скільки секунд чекати до наступного кльову

    QteMinigame qte_;                // Міні-гра підсічки поточного кльову

    std::vector<CaughtFish> caughtFish_; // Накопичений улов за сесію

    // Обирає випадкову рибу з урахуванням ймовірностей приманки.
    // Повертає nullptr якщо риба не клює.
    const Fish* selectFish(const std::vector<Fish>& availableFish) const;

    // Генерує випадковий час очікування між кльовами (секунди), з урахуванням
    // Economy::biteWaitMultiplier() (прокачка BiteSpeed).
    float rollWaitDuration() const;


    // Вирішує чи зривається риба, чи QTE продовжується тим же кльовом.
    BiteResolution handleRoundFailure();

    // Завершує вилов успіхом: генерує розмір, додає CaughtFish, очищає hookedFish.
    BiteResolution finishCatchSuccess();

    // Очищає hookedFish без додавання улову.
    BiteResolution finishEscape();
};
