#pragma once
#include "../animator/AnimationClip.h"
#include "../io/JsonValue.h"
#include <string>

namespace AnimationLoader {
    // Якщо в json немає секції "animation", повертає порожній кліп (статичний об'єкт).
    // baseName: "pike", baseDir: "assets/fish"
    // Кадри шукає в: assets/fish/pike/pike_0.txt, pike_1.txt, ...
    AnimationClip load(const std::string& baseName,
        const std::string& baseDir,
        const JsonValue& json);

    // Кіп непорожній (об'єкт анімований)
    bool isAnimated(const AnimationClip& clip);
}
