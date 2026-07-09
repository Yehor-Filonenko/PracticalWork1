#pragma once

enum class TargetFPS {
    FPS_30 = 30,
    FPS_60 = 60,
    FPS_120 = 120,
    FPS_240 = 240,
};

class Settings {
public:
    static Settings& instance();

    TargetFPS targetFPS = TargetFPS::FPS_60;

    // Повертає тривалість одного кадру в мілісекундах
    float frameDuration_ms() const {
        return 1000.f / static_cast<float>(targetFPS);
    }

private:
    Settings() = default;
};
