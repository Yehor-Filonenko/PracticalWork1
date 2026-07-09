#include "Format.h"
#include <sstream>
#include <iomanip>

namespace Format {

    std::string time(float totalSeconds, bool tenths) {
        if (totalSeconds < 0.f) totalSeconds = 0.f;
        int s = static_cast<int>(totalSeconds);
        std::ostringstream oss;
        oss << std::setw(2) << std::setfill('0') << s / 60 << ":"
            << std::setw(2) << std::setfill('0') << s % 60;
        if (tenths) oss << "." << static_cast<int>((totalSeconds - s) * 10.f);
        return oss.str();
    }

    std::string weight(float grams) {
        std::ostringstream o;
        o << std::fixed;
        if (grams < 100.f) o << std::setprecision(1) << grams << " г";
        else               o << std::setprecision(2) << (grams / 1000.f) << " кг";
        return o.str();
    }

}
