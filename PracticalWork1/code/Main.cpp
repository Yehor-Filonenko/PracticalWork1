#include "Main.h"
#include "FishGame.h"
#include <chrono>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#else
// Інша платформа
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
#else
    // Інша платформа
#endif
    try {
        FishGame game;

        game.init();
        game.run();
    }
    catch (const std::exception& e) {
        std::cout << e.what();
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
}
