#include "Timer.h"

Timer::Timer() {
    reset();
}

void Timer::reset() {

    startTime_ = Clock::now();
    lastTickTime_ = startTime_;

    realDeltaTime_ = 0.0;
    gameDeltaTime_ = 0.0;
}
