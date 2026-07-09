#pragma once

#include <vector>
#include <string>
#include "window/Window.h"
#include "window/Layout.h"
#include "utils/Timer.h"
#include "menu/Menu.h"
#include "menu/BubbleSystem.h"
#include "serializable/GameMap.h"
#include "utils/input/Input.h"
#include "animator/AnimatorRegistry.h"
#include "settings/Settings.h"
#include "settings/GameMode.h"
#include "serializable/Fish.h"
#include "economy/Economy.h"
#include "playing/PlayingScreen.h"
#include "bestiary/BestiaryScreen.h"
#include "settings/SettingsScreen.h"

enum class GameState {
    MainMenu,   // головне меню (Почати гру / Бестіарій / Налаштування / Вийти)
    GameSetup,  // вкладене меню "Почати гру": режим гри, ціль/складність, старт
    Settings,   // налаштування
    Bestiary,   // бестіарій (інформація про риб)
    Playing,    // процес риболовлі, PlayingScreen
    GameEnd     // екран завершення гри (підсумок)
};

// FishGame - стейт-машина: вікно, головний цикл, меню-екрани,
// (MainMenu/GameSetup/Settings/Bestiary/GameEnd) і переходи між ними. Увесь ігровий
// процес (GameState::Playing) знаходиться у PlayingScreen.
class FishGame {

public:
    FishGame();
    ~FishGame();

    void init();
    void run();
    void loop();

    bool isPaused()                         const { return paused_; }
    void togglePause() { paused_ = !paused_; }

private:
    bool shouldClose_ = false;
    bool paused_ = false;

    GameState state_ = GameState::MainMenu;

    Window  window_;
    Timer   timer_;
    Layout  layout_;
    Input   input_;                 // видає InputAction раз на натискання
    Menu    menu_;                  // універсальний елемент меню для всіх екранів
    BubbleSystem bubbles_;          // бульбашки на фоні карти (тільки MainMenu)
    PlayingScreen playingScreen_;   // увесь ігровий процес (Playing)
    BestiaryScreen bestiaryScreen_; // екран Бестіарію (Bestiary)
    SettingsScreen settingsScreen_; // екран Налаштувань (Settings)

    std::vector<GameMap> availableMaps_;
    GameMap menuMap_;

    // Налаштування нового запуску гри (екран GameSetup)
    int gameModeIndex_ = 0;   // індекс у GameMode (через MenuItem::makeEnum)
    int fishGoalIndex_ = 0;   // ціль FishCount: індекс у FISH_GOALS (10/50/100)
    int difficultyIndex_ = 1; // складність CoinsTime: 0 легко / 1 середнє(норма) / 2 складно

    static constexpr int FISH_GOALS[3] = { 10, 50, 100 }; // можливі цілі режиму FishCount

    int  fishTarget() const { return FISH_GOALS[(fishGoalIndex_ < 0 || fishGoalIndex_ > 2) ? 0 : fishGoalIndex_]; }
    bool isCoinsTimeMode() const { return static_cast<GameMode>(gameModeIndex_) == GameMode::CoinsTime; }

    std::vector<Fish> allFish_; // усі риби, завантажені при init()

    bool wasVictory_ = false;   // чи завершився останній забіг перемогою (для екрану GameEnd)

    // Оновлює title/items/preview в menu відповідно до поточного state.
    void updateMenuForState();
    void buildMainMenu();
    void buildGameSetupMenu();
    void renderGameSetupInfo(); // опис режиму + рекорди праворуч на екрані GameSetup

    // Обробляє InputAction відповідно до поточного state.
    void handleInput(InputAction action);
    void handleMenuNavigation(InputAction action); // спільна навігація для меню-екранів

    // Переходи між станами.
    void goToMainMenu();
    void goToGameSetup();
    void goToSettings();
    void goToBestiary();
    void goToPlaying();
    void goToGameEnd(bool victory);
};
