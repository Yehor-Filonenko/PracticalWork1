#pragma once
#include <string>
#include <vector>

#include "../settings/GameMode.h"
#include "../fishing/FishingManager.h"
#include "../player/Player.h"
#include "../serializable/Fish.h"
#include "../utils/input/Input.h"

class Menu;
class Layout;
class GameMap;

// Підстан усередині ігрового процесу. Кожна фаза має свою логіку оновлення/рендеру.
enum class PlayingPhase {
    Arriving,       // іде на місце лову
    Idle,           // стоїть на місці
    Casting,        // закидає вудку
    Waiting,        // вудка у воді
    Hooked,         // триває QTE
    CatchInfo,      // меню зі списком улову за сесію
    Upgrades,       // меню прокачки
    ChangeLocation, // вибір нової локації
    ConfirmQuit,    // підтвердження завершення забігу
    Result,         // показ результату вилову
    Leaving         // персонаж іде з місця лову
};

struct RunConfig {
    GameMode mode = GameMode::FishCount;
    int fishTarget = 10;       // ціль режиму FishCount (10/50/100)
    int difficultyIndex = 0;   // складність режиму CoinsTime (0..2)
};

// Чим завершився екран гри.
enum class PlayOutcome {
    Running,       // забіг триває
    FinishedToEnd  // забіг завершено, екран підсумку
};

// Увесь ігровий процес (GameState::Playing)
class PlayingScreen {
public:
    PlayingScreen(Menu& menu, Layout& layout, Input& input);

    // Завантаження анімацій персонажа і списку наживок.
    void init();

    // Починає новий забіг
    void start(const RunConfig& config,
        const std::vector<GameMap>& maps,
        const std::vector<Fish>& allFish,
        int startMapIndex); // стартова локація

    void update(float dt_s);
    void handleInput(InputAction action);
    void render();

    PlayOutcome outcome() const { return outcome_; }
    bool        victory() const { return victory_; }

private:
    Menu&   menu_;
    Layout& layout_;
    Input&  input_;

    FishingManager fishingManager_;
    Player         player_;

    RunConfig config_;

    // Дані гри
    const std::vector<GameMap>* maps_ = nullptr;
    const std::vector<Fish>*    allFish_ = nullptr;
    int                         mapIndex_ = 0;
    const GameMap*              map_ = nullptr;          // = &(*maps_)[mapIndex_]
    std::vector<Fish>           locationFish_;           // риби поточної локації

    PlayingPhase phase_ = PlayingPhase::Arriving;
    float        phaseTimer_ = 0.f;          // зворотний відлік для Casting/Result/Leaving
    float        sessionTimeRemaining_ = 0.f; // сплачений час (лише CoinsTime)

    // позиція й рух персонажа
    static constexpr float playerScreenY_ = 17.f;
    static constexpr float playerStartX_ = 20.f;
    float        playerSpotX_ = 45.f;     // наскільки вправо піде гравець
    static constexpr float playerWalkSpeed_ = 20.f;
    float        playerScreenX_ = playerStartX_;
    bool         rodCastAnimDone_ = false;

    std::vector<std::string> baitNames_;   // assets/baitsList.json
    std::vector<std::string> baitSymbols_; // символ наживки
    int          baitIndex_ = 0;
    int          catchInfoPage_ = 0;       // поточна сторінка списку улову
    float        blinkAccum_ = 0.f;        // акумулятор блимання таймера

    std::string  lastCatchSummary_;        // короткий текст (зрив риби)
    bool         retirementAvailable_ = false; // CoinsTime: поріг "Тріумфу" досягнуто

    float        missShakeTimer_ = 0.f;    // тремтіння таймера QTE при промаху (сек)

    // дані вікна вилову (фаза Result при успіху)
    bool         resultIsCatch_ = false;       // true = впіймано (велике вікно), false = зрив (короткий напис)
    bool         resultIsNew_ = false;         // вид уперше у списку виловлених (*New)
    bool         resultIsRecord_ = false;      // більша за збережений рекорд розміру (*Найбільша)
    std::vector<std::string> resultSprite_;    // спрайт впійманої риби
    std::string  resultName_;
    std::string  resultRarity_;
    float        resultSizeCm_ = 0.f;
    float        resultWeightKg_ = 0.f;
    int          resultEarned_ = 0;

    static constexpr int START_TIME_SEC = 180; // старт CoinsTime: 3 хв

    PlayOutcome  outcome_ = PlayOutcome::Running;
    bool         victory_ = false;
    // Відкладене завершення Leaving: або зміна локації (pendingRelocate_ >= 0),
    // або підсумок забігу (pendingTriumph_ / pendingVictory_).
    int          pendingRelocate_ = -1;
    bool         pendingTriumph_ = false;
    bool         pendingVictory_ = false;

    bool isCoinsTimeMode() const { return config_.mode == GameMode::CoinsTime; }

    void loadBaits();
    void applyBaitSymbol();     // у спрайті гравця замінює 'x' на символ наживки
    void rebuildLocationFish(); // риби, що водяться в водоймі

    // логіка фаз
    void startArriving();
    void startCasting();          // Idle -> Casting (анімація закидання)
    void enterWaiting();          // Casting -> Waiting (вудка у воді)
    void beginEnding(bool triumphEnding, bool victory); // walk_out -> підсумок
    void beginRelocate(int mapIndex);                 // walk_out -> нова локація
    void tickSessionTime(float dt_s);
    void tryPayForMoreTimeOrEnd();
    void resolveBite();
    void onQteHit();
    void onQteTimeout();
    void applyBiteResolution(BiteResolution resolution);
    void finishResult();          // закриття екрану Result
    void finalizeRun(bool triumphEnding);
    bool runGoalReached() const;  // чи досягнуто ціль режиму (victory)

    void handleMenuNav(InputAction action);

    // меню/рендер
    void buildIdleMenu();         // інтерактивне меню дій (Idle)
    void buildWaitingMenu();      // очікування кльову: статус та "Витягнути вудку"
    void buildInfoMenu();         // інфо-меню для фаз руху/лову (статус та деталі)
    void buildCatchInfoMenu();
    void buildUpgradesMenu();
    void buildChangeLocationMenu();
    void buildConfirmQuitMenu();

    void renderHeader();
    void renderPlayer();
};
