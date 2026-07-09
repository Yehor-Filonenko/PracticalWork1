#pragma once
#include <string>
#include <vector>
#include <functional>
#include <iostream>

// Інструмент читання даних гри з диска.
namespace FileIO {

    // Читає текстовий файл у рядки, обрізаючи UTF-8 BOM.
    // Повертає порожній вектор при помилці.
    std::vector<std::string> readLines(const std::string& path);

    // Імена (stem) усіх *.json у директорії.
    // При помилці логує в cerr і повертає порожній вектор.
    // label використовується лише в повідомленні про помилку (напр. "Fish").
    std::vector<std::string> jsonBaseNamesIn(const std::string& directory,
        const std::string& label);

    // Обхід директорії: для кожного *.json кличе loadOne(baseName, directory) і збирає результати.
    // Помилка завантаження окремого файлу логується в cerr і не зупиняє решту.
    template<class T>
    std::vector<T> loadAllFromDirectory(
        const std::string& directory,
        const std::string& label,
        const std::function<T(const std::string&, const std::string&)>& loadOne) {
        std::vector<T> out;
        for (const std::string& baseName : jsonBaseNamesIn(directory, label)) {
            try {
                out.push_back(loadOne(baseName, directory));
            }
            catch (const std::exception& e) {
                std::cerr << label << "::loadAllFromDirectory: не вдалося завантажити \""
                    << baseName << "\": " << e.what() << std::endl;
            }
        }
        return out;
    }

}
