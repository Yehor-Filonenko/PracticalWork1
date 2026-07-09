#include "FishGame.h"
#include <chrono>
#include <thread>
#include <sstream>
#include <algorithm>

namespace {
    // Розбиває текст на рядки не довші за width (по словах).
    // для CP1251.
    std::vector<std::string> wrapText(const std::string& text, size_t width) {
        std::vector<std::string> lines;
        std::istringstream iss(text);
        std::string word, line;
        while (iss >> word) {
            if (line.empty()) line = word;
            else if (line.size() + 1 + word.size() <= width) line += " " + word;
            else { lines.push_back(line); line = word; }
        }
        if (!line.empty()) lines.push_back(line);
        return lines;
    }
}

FishGame::FishGame()
    : playingScreen_ (menu_, layout_, input_)
    , bestiaryScreen_(menu_, layout_, input_)
    , settingsScreen_(menu_, layout_, input_) {}
FishGame::~FishGame() = default;

void FishGame::init() {

    // assets/maps
    availableMaps_ = GameMap::loadAllFromDirectory();
    if (availableMaps_.empty()) {
        throw std::runtime_error("FishGame::init: не знайдено жодної карти в assets/maps");
    }

    // Меню окремо в menuMap
    auto it = std::find_if(availableMaps_.begin(), availableMaps_.end(),
        [](const GameMap& map) {
            return map.getLocationName() == "Fisher Story";
        });

    if (it != availableMaps_.end()) {
        menuMap_ = std::move(*it);
        availableMaps_.erase(it);
    }

    // Сортування за ціною
    std::ranges::sort(availableMaps_,
    [](const GameMap& a, const GameMap& b) { return a.getEntryCost() < b.getEntryCost(); });

    // assets/fish
    allFish_ = Fish::loadAllFromDirectory();

    if (allFish_.empty()) {
        throw std::runtime_error("FishGame::init: не знайдено жодної риби в assets/fish");
    }

    // assets/player, assets/baits
    playingScreen_.init();
}

void FishGame::run() {
    using Clock = std::chrono::steady_clock;

    while (!shouldClose_) {
        loop();

        // час кадру
        float elapsed_ms = std::chrono::duration<float, std::milli>(
            Clock::now() - timer_.getLastTickTime()).count();

        float toSleep_ms = Settings::instance().frameDuration_ms() - elapsed_ms;

        // цільова кількість кадрів за секунду
        if (toSleep_ms > 0.f)
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(toSleep_ms)));
    }
}

void FishGame::updateMenuForState() {
    switch (state_) {

    case GameState::MainMenu:
        buildMainMenu();
        menu_.setMapPreview(menuMap_);
        break;

    case GameState::GameSetup:
        buildGameSetupMenu();
        // Праворуч: опис режиму + рекорди (renderGameSetupInfo).
        menu_.clearMapPreview();
        break;

    case GameState::GameEnd:
        menu_.setTitle(wasVictory_ ? "--== Перемога! ==--" : "--== Гру завершено ==--");
        menu_.setMenuItems({
            MenuItem::makeLabel("Монети", []() { return std::to_string(Economy::instance().getCoins()); }),
            MenuItem::makeLabel("Балли",  []() { return std::to_string(Economy::instance().getPoints()); }),
            MenuItem::makeAction("В головне меню", [this]() { goToMainMenu(); })
            });
        menu_.clearMapPreview();
        break;

    case GameState::Settings:
    case GameState::Bestiary:
    case GameState::Playing:
        break; // ці екрани рендеряться власними класами
    }
}

void FishGame::buildMainMenu() {
    menu_.setTitle("--== Меню ==--");
    menu_.setMenuItems({
        MenuItem::makeAction("Почати гру",   [this]() { goToGameSetup(); }),
        MenuItem::makeAction("Бестіарій",    [this]() { goToBestiary(); }),
        MenuItem::makeAction("Налаштування", [this]() { goToSettings(); }),
        MenuItem::makeAction("Вийти",        [this]() { shouldClose_ = true; })
        });
}

void FishGame::buildGameSetupMenu() {
    menu_.setTitle("Почати гру");

    std::vector<MenuItem> items;
    items.push_back(MenuItem::makeAction("Назад", [this]() { goToMainMenu(); }));

    // Локацію більше не обирають тут - гра стартує на найдешевшій, а інші
    // відкриваються за монети вже під час забігу (меню "Змінити локацію").
    // Режим гри - циклічний enum (порядок збігається з enum GameMode).
    items.push_back(MenuItem::makeEnum("Режим гри", &gameModeIndex_,
        { "Монети - час", "Кількість риби", "Нескінченний" }, true));

    GameMode mode = static_cast<GameMode>(gameModeIndex_);
    switch (mode) {
    case GameMode::FishCount:
        items.push_back(MenuItem::makeEnum("Ціль", &fishGoalIndex_,
            { "10 риб", "50 риб", "100 риб" }, true));
        break;

    case GameMode::CoinsTime:
        items.push_back(MenuItem::makeEnum("Складність", &difficultyIndex_,
            { "Легко", "Середнє", "Складно" }, true));
        break;

    case GameMode::Infinite:
        break; // без параметрів; опис (renderGameSetupInfo)
    }

    items.push_back(MenuItem::makeAction("Почати гру", [this]() { goToPlaying(); }));

    menu_.setMenuItems(items);
}

void FishGame::renderGameSetupInfo() {
    const int x = 32;       // права колонка (за розділювачем меню)
    int y = 2;
    GameMode mode = static_cast<GameMode>(gameModeIndex_);
    Economy& e = Economy::instance();

    auto putParagraph = [&](const std::string& text) {
        for (const std::string& ln : wrapText(text, 74)) layout_.addString(x, y++, ln);
        ++y; // порожній рядок-розділювач після абзацу
        };

    auto putRecord = [&](const std::string& title, Economy::ScoreRecord rec) {
        layout_.addString(x, y++, title + ": " + std::to_string(rec.coins)
            + " монет, " + std::to_string(rec.points) + " балів");
        };

    switch (mode) {
    case GameMode::FishCount: {
        putParagraph("Ціль гравця набрати якомога більше баллів зловивши відведену кількість риб.");
        int target = fishTarget();
        putRecord("Рекорд (" + std::to_string(target) + " риб)",
            e.getRecord(GameMode::FishCount, target, false));
        break;
    }
    case GameMode::CoinsTime: {
        putParagraph("Основний режим гри, гравець має обмеження в часі. Час додається автоматично за монети, проте кожна наступна хвилина коштує дорожче. Після досягнення певної кількості монет можна завершити забіг тріумфом.");
        const char* diffNames[3] = { "Легко", "Середнє", "Складно" };
        int d = (difficultyIndex_ < 0 || difficultyIndex_ > 2) ? 0 : difficultyIndex_;
        std::string diff = diffNames[d];
        putRecord("Рекорд (" + diff + ")", e.getRecord(GameMode::CoinsTime, d, false));
        putRecord("Рекорд-тріумф (" + diff + ")", e.getRecord(GameMode::CoinsTime, d, true));
        break;
    }
    case GameMode::Infinite: {
        putParagraph("Лови у своє задоволення: ні часу, ні цілей, програти неможливо. Тільки ти, вудка й полювання за рекордом.");
        putRecord("Рекорд", e.getRecord(GameMode::Infinite, 0, false));
        break;
    }
    }
}

void FishGame::loop() {
    timer_.update([this]() { return isPaused(); });

    AnimatorRegistry::instance().update(
        static_cast<float>(timer_.getGameDeltaTime() * 1000.0));

    if (!window_.isValidSize()) {
        return;
    }

    // Ввід
    input_.update();
    InputAction action = input_.getAction();
    if (action != InputAction::None) {
        handleInput(action);
    }

    if (shouldClose_) return;

    // Логіка + рендер
    layout_.clear();

    switch (state_) {
    case GameState::MainMenu:

    case GameState::GameSetup:

    case GameState::GameEnd:
        updateMenuForState();
        menu_.render(layout_);
        if (state_ == GameState::GameSetup) renderGameSetupInfo();
        // Бульбашки на фоні карти меню (після анімацій і рендеру карти).
        if (state_ == GameState::MainMenu) {
            float dt_s = static_cast<float>(timer_.getGameDeltaTime());
            bubbles_.update(dt_s, menu_.currentMapLines(), 120 - 31, 30);
            bubbles_.render(layout_, 31, 0);
        }
        break;

    case GameState::Settings:
        settingsScreen_.render();
        break;

    case GameState::Bestiary:
        bestiaryScreen_.render();
        break;

    case GameState::Playing:
        playingScreen_.update(static_cast<float>(timer_.getGameDeltaTime()));
        playingScreen_.render();
        // Забіг завершився, екран підсумку.
        if (playingScreen_.outcome() == PlayOutcome::FinishedToEnd) {
            goToGameEnd(playingScreen_.victory());
        }
        break;
    }

    layout_.render();
}

void FishGame::handleInput(InputAction action) {
    if (action == InputAction::Close) { shouldClose_ = true; return; }
    if (action == InputAction::Pause) { togglePause(); return; }
    if (action == InputAction::Bubble) { if (state_ == GameState::MainMenu) bubbles_.spawnOne(); return; }

    switch (state_) {

    case GameState::MainMenu:
    case GameState::GameSetup:
    case GameState::GameEnd:
        handleMenuNavigation(action);
        break;

    case GameState::Settings:
        settingsScreen_.handleInput(action);
        if (settingsScreen_.exitRequested()) goToMainMenu();
        break;

    case GameState::Bestiary:
        bestiaryScreen_.handleInput(action);
        if (bestiaryScreen_.exitRequested()) goToMainMenu();
        break;

    case GameState::Playing:
        playingScreen_.handleInput(action);
        break;
    }
}

void FishGame::handleMenuNavigation(InputAction action) {
    // Уся логіка навігації живе в Menu; тут лишається тільки рішення "куди вийти"
    // при Back на необираному пункті - у головне меню (окрім самого головного меню).
    if (menu_.handleNavigation(action, input_.getDigitIndex())) {
        if (state_ != GameState::MainMenu) goToMainMenu();
    }
}

void FishGame::goToMainMenu() {
    state_ = GameState::MainMenu;
    menu_.setSelectedIndex(0);
}

void FishGame::goToGameSetup() {
    state_ = GameState::GameSetup;
    menu_.setSelectedIndex(0);
}

void FishGame::goToSettings() {
    settingsScreen_.start();
    state_ = GameState::Settings;
}

void FishGame::goToBestiary() {
    bestiaryScreen_.start(allFish_, availableMaps_);
    state_ = GameState::Bestiary;
}

void FishGame::goToPlaying() {
    RunConfig cfg;
    cfg.mode = static_cast<GameMode>(gameModeIndex_);
    cfg.fishTarget = fishTarget();
    cfg.difficultyIndex = difficultyIndex_;

    // Старт завжди на найдешевшій локації (індекс 0 після сортування за ціною).
    // Списки карт і риб лишаються у власності FishGame; PlayingScreen сам збирає
    // рибу локації та вміє змінювати локацію під час забігу.
    playingScreen_.start(cfg, availableMaps_, allFish_, /*startMapIndex=*/0);
    state_ = GameState::Playing;
}

void FishGame::goToGameEnd(bool victory) {
    wasVictory_ = victory;
    state_ = GameState::GameEnd;
    menu_.setSelectedIndex(0);
}
