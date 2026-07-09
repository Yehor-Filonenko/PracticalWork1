#pragma once

#include <chrono>

// Рахує реальний (real time) та ігровий (game time) час.
// Ігровий час не йде, коли гра на паузі; реальний час іде завжди.
class Timer {

public:
    using TimePoint = std::chrono::steady_clock::time_point;

    Timer();

    // Скидає таймер: час старту, усі накопичені значення = 0
    void reset();

    // На початку кожного кадру, до вводу й ігрової логіки.
    // isPaused функція, яку Timer питає про паузу
    template <typename PauseCheck>
    void update(PauseCheck isPaused) {

        TimePoint now = Clock::now();

        realDeltaTime_ = std::chrono::duration<double>(now - lastTickTime_).count();

        if (isPaused()) {
            gameDeltaTime_ = 0.0; // ігровий час на паузі
        }
        else {
            gameDeltaTime_ = realDeltaTime_;
        }

        lastTickTime_ = now;
    }

    double getGameDeltaTime() const { return gameDeltaTime_; }

    TimePoint getLastTickTime() const { return lastTickTime_; }

private:
    using Clock = std::chrono::steady_clock;

    TimePoint startTime_;      // момент створення/старту таймера (реальний час)
    TimePoint lastTickTime_;   // момент останнього виклику update()

    double realDeltaTime_ = 0.0;   // реальний час, сек
    double gameDeltaTime_ = 0.0;   // ігровий час, сек (0 на паузі)
};
