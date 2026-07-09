#pragma once
#include <string>

namespace Format {
    // Час MM:SS,
    // якщо tenths = true : MM:SS.m.
    std::string time(float totalSeconds, bool tenths);

    // Вага: < 100 г, у грамах інакше в кілограмах.
    std::string weight(float grams);
}
