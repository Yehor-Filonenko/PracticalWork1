#include "FileIO.h"
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

namespace FileIO {

    std::vector<std::string> readLines(const std::string& path) {
        std::vector<std::string> lines;
        std::ifstream file(path);
        if (!file.is_open()) return lines;

        std::string line;
        while (std::getline(file, line))
            lines.push_back(line);

        // Видаляє UTF-8 BOM (EF BB BF) з першого рядка
        // Зайві символи при читанні у CP1251
        if (!lines.empty() && lines[0].size() >= 3 &&
            static_cast<unsigned char>(lines[0][0]) == 0xEF &&
            static_cast<unsigned char>(lines[0][1]) == 0xBB &&
            static_cast<unsigned char>(lines[0][2]) == 0xBF) {
            lines[0].erase(0, 3);
        }
        return lines;
    }

    std::vector<std::string> jsonBaseNamesIn(const std::string& directory,
        const std::string& label) {
        std::vector<std::string> names;

        if (!fs::exists(directory) || !fs::is_directory(directory)) {
            std::cerr << label << "::loadAllFromDirectory: директорія не знайдена: "
                << directory << std::endl;
            return names;
        }

        for (const auto& entry : fs::directory_iterator(directory)) {
            if (!entry.is_regular_file()) continue;
            if (entry.path().extension() != ".json") continue;
            names.push_back(entry.path().stem().string());
        }
        return names;
    }

}
