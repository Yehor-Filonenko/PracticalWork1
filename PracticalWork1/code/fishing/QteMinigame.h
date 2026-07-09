#pragma once
#include <string>

// Результат одного удару гравця під час раунду.
enum class QteHitResult {
    None,    // update() просто рухає стрілку
    Hit,     // влучив у зону - раунд зарахований
    Miss,    // не влучив у зону або вийшов час - провал раунду,
};

class QteMinigame {
public:
    QteMinigame();

    void setup(float zoneSizePercent,  // ширина зони влучання у % доріжки
        float arrowSpeedPercentPerSec, // швидкість руху стрілки, % доріжки за секунду
        int   roundsRequired,          // скільки раундів підряд потрібно пройти для вилову
        int   maxConsecutiveMisses,    // після скількох провалів риба зривається
        float roundTimeLimitSec = 3.0f);

    // Починає (перезапускає), раунд 0 і стрілка на початку.
    void start();

    // Оновлення стану
    void update(float dt_s);

    // Гравець натиснув кнопку вилову
    // Перевіряє, чи стрілка в зоні;
    // повертає Hit/Miss і одразу оновлює внутрішній стан
    QteHitResult tryHit();

    // Стан
    bool  isActive()                 const { return active_; }
    float getArrowPercent()          const { return arrowPos_; }  // позиція стрілки,   0..100
    float getZoneStartPercent()      const { return zoneStart_; } // початок зони,      0..100
    float getZoneSizePercent()       const { return zoneSize_; }  // ширина зони,       0..100
    int   getConsecutiveMisses()     const { return consecutiveMisses_; }
    float getRoundTimeRemaining()    const { return roundTimeNow_ - roundElapsed_; }

    // При провалі якщо є спроби гра продовжується, якщо немає завершується, деактивує гру (isActive() стає false)
    // ліміт провалів підряд, .
    void continueAfterSurvivedMiss();

    // Час раунду вийшов, Повертає QteHitResult::Miss
    QteHitResult registerTimeout();

    bool isComplete() const { return currentRound_ >= roundsRequired_; }

    void reset();

private:
    // Усі позиції/розміри/швидкості - у % довжини доріжки (0..100).
    float zoneSize_ = 8.33f;
    float arrowSpeedPercentPerSec_ = 25.f;
    int   roundsRequired_ = 1;
    int   maxConsecutiveMisses_ = 2;
    float roundTimeLimit_ = 3.0f; // базовий ліміт раунду
    float roundTimeNow_ = 3.0f;   // фактичний ліміт цього раунду (може подвоюватись, якщо зона недосяжна)

    bool  active_ = false;
    float arrowPos_ = 0.f;      // позиція стрілки на доріжці (%, 0..100)
    float zoneStart_ = 0.f;     // початок зони (%, 0..100), щоразу випадковий
    int   currentRound_ = 0;    // кількість уже пройдених раундів підряд
    int   consecutiveMisses_ = 0;
    float roundElapsed_ = 0.f;

    void startRound();          // нова зона і стрілка на 0%, для поточного currentRound_
    static float normalizePos(float percent); // позиція в межах доріжки 0..100
};
