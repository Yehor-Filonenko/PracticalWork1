#include "PlayingScreen.h"
#include "CatchWindowRenderer.h"

#include "../menu/Menu.h"
#include "../window/Layout.h"
#include "../serializable/GameMap.h"
#include "../economy/Economy.h"
#include "../fishing/QteRenderer.h"
#include "../io/JsonValue.h"
#include "../utils/Format.h"

#include <sstream>
#include <iomanip>
#include <string>
#include <cmath>
#include <algorithm>

namespace {
    // Тривалості фаз гри (секунди)
    constexpr float CAST_TIMEOUT_SEC = 2.0f;  // запобіжник переходу Casting -> Waiting
    constexpr float WALK_SEC         = 2.0f;  // анімація приходу/відходу (walk_on/walk_out)
    constexpr float CATCH_WINDOW_SEC = 10.0f; // показ вікна впійманої риби
    constexpr float ESCAPE_MSG_SEC   = 2.5f;  // показ напису про зрив
    constexpr float MISS_SHAKE_SEC   = 0.1f;  // тряска бара QTE при промаху
}

PlayingScreen::PlayingScreen(Menu& menu, Layout& layout, Input& input)
    : menu_(menu), layout_(layout), input_(input) {
}

void PlayingScreen::init() {
    // Анімації персонажа (walk_on/walk_out/idle/cast_rod/waiting_rod)
    // Відсутні не малюються
    player_.loadClips();
    loadBaits();
}

void PlayingScreen::loadBaits() {
    // baitsList.json - мапа {назва: символ}
    baitNames_.clear();
    baitSymbols_.clear();
    try {
        JsonValue json = JsonValue::parseFile("assets/baitsList.json");
        if (json.has("baits") && json.at("baits").isObject()) {
            for (const auto& [name, sym] : json.at("baits").objectItems()) {
                baitNames_.push_back(name);
                std::string s = sym.asString();
                baitSymbols_.push_back(s.empty() ? std::string("x") : s.substr(0, 1));
            }
        }
    }
    catch (const std::exception&) {

    }
    if (baitNames_.empty()) {    // файлу немає/некоректний фал бек
        baitNames_ = { "Черв'як", "Хліб", "Блешня" };
        baitSymbols_ = { "^", "*", "&" };
    }
}

void PlayingScreen::applyBaitSymbol() {
    if (baitIndex_ >= 0 && baitIndex_ < static_cast<int>(baitSymbols_.size())
        && !baitSymbols_[baitIndex_].empty()) {
        player_.setBaitChar(baitSymbols_[baitIndex_][0]);
    }
}

void PlayingScreen::rebuildLocationFish() {
    locationFish_.clear();
    if (map_ == nullptr || allFish_ == nullptr) return;
    for (const Fish& f : *allFish_) {
        if (map_->hasFishSpecies(f.getName())) locationFish_.push_back(f);
    }
}

void PlayingScreen::start(const RunConfig& config,
    const std::vector<GameMap>& maps,
    const std::vector<Fish>& allFish,
    int startMapIndex) {
    config_ = config;
    maps_ = &maps;
    allFish_ = &allFish;
    mapIndex_ = (startMapIndex >= 0 && startMapIndex < static_cast<int>(maps.size())) ? startMapIndex : 0;
    map_ = maps.empty() ? nullptr : &maps[mapIndex_];
    playerSpotX_ = (map_ != nullptr) ? static_cast<float>(map_->getPlayerOffset()) : 45.f;
    rebuildLocationFish();

    outcome_ = PlayOutcome::Running;
    victory_ = false;
    retirementAvailable_ = false;
    pendingRelocate_ = -1;

    // Нова сесія економіки. Складність діє лише в CoinsTime; інші режими мають середню складність.
    Economy& e = Economy::instance();
    e.resetSession();
    e.resetMinutePricing();
    e.setSessionDifficulty(isCoinsTimeMode() ? config_.difficultyIndex : 1);
    if (map_ != nullptr) {
        e.purchaseLocationEntry(*map_); // стартова локація зазвичай безкоштовна
    }

    baitIndex_ = 0;
    if (!baitNames_.empty()) {
        fishingManager_.setCurrentBait(baitNames_[baitIndex_]);
    }
    applyBaitSymbol();
    fishingManager_.clearCatch();

    // Час обмежує лише CoinsTime (старт 3 хв); інші режими часом не обмежені.
    sessionTimeRemaining_ = isCoinsTimeMode() ? static_cast<float>(START_TIME_SEC) : 0.f;

    startArriving();
}

// Оновлення

void PlayingScreen::update(float dt_s) {
    blinkAccum_ += dt_s; // для блимання таймера
    if (outcome_ != PlayOutcome::Running) return; // забіг уже завершено цього кадру

    // Поріг "Тріумфу" (CoinsTime) лишається доступним навіть якщо монети впадуть нижче порогу.
    if (isCoinsTimeMode() && Economy::instance().hasReachedRetirementGoal()) {
        retirementAvailable_ = true;
    }

    switch (phase_) {

    case PlayingPhase::Arriving:
        // Рух праворуч до місця лову; коли дійшов стає в Idle з анімацією idle.
        playerScreenX_ += playerWalkSpeed_ * dt_s;
        if (playerScreenX_ >= playerSpotX_) {
            playerScreenX_ = playerSpotX_;
            player_.setAnim(Player::Anim::Idle);
            phase_ = PlayingPhase::Idle;
            menu_.setSelectedIndex(0);
        }
        break;

    case PlayingPhase::Idle:
    case PlayingPhase::CatchInfo:
    case PlayingPhase::Upgrades:
    case PlayingPhase::ChangeLocation:
    case PlayingPhase::ConfirmQuit:
        tickSessionTime(dt_s);
        break;

    case PlayingPhase::Casting:
        // Закидання: вудку вже кинуто, але клювати почне лише у Waiting.
        // Перехід по кінцю анімації cast_rod (колбек) або за таймером.
        tickSessionTime(dt_s);
        if (phase_ != PlayingPhase::Casting) break; // час вийшов -> вже Leaving
        phaseTimer_ -= dt_s;
        if (phaseTimer_ <= 0.f) enterWaiting();
        break;

    case PlayingPhase::Waiting:
    {
        tickSessionTime(dt_s);
        if (phase_ != PlayingPhase::Waiting) break; // час вийшов -> вже Leaving

        if (fishingManager_.update(locationFish_, dt_s)) {
            resolveBite();
        }
        break;
    }

    case PlayingPhase::Hooked:
    {
        tickSessionTime(dt_s);
        if (phase_ != PlayingPhase::Hooked) break; // час вийшов -> вже Leaving

        if (missShakeTimer_ > 0.f) missShakeTimer_ -= dt_s;
        fishingManager_.updateQte(dt_s);
        if (fishingManager_.getQte().getRoundTimeRemaining() <= 0.f) {
            onQteTimeout();
        }
        break;
    }

    case PlayingPhase::Result:
        phaseTimer_ -= dt_s;
        if (phaseTimer_ <= 0.f) finishResult(); // авто-закриття по таймеру
        break;

    case PlayingPhase::Leaving:
        // Рух ліворуч; по кінцю анімації відходу підсумок забігу або зміна локації.
        playerScreenX_ -= playerWalkSpeed_ * dt_s;
        if (playerScreenX_ < playerStartX_) playerScreenX_ = playerStartX_;
        phaseTimer_ -= dt_s;
        if (phaseTimer_ <= 0.f) {
            if (pendingRelocate_ >= 0) { // Зміна локації
                mapIndex_ = pendingRelocate_;
                pendingRelocate_ = -1;
                map_ = (maps_ != nullptr && mapIndex_ < static_cast<int>(maps_->size()))
                    ? &(*maps_)[mapIndex_] : nullptr;
                playerSpotX_ = (map_ != nullptr) ? static_cast<float>(map_->getPlayerOffset()) : 45.f;
                rebuildLocationFish();
                startArriving();
            }
            else { // завершення гри
                finalizeRun(pendingTriumph_);
                victory_ = pendingVictory_;
                outcome_ = PlayOutcome::FinishedToEnd;
            }
        }
        break;
    }
}

void PlayingScreen::startArriving() {
    phase_ = PlayingPhase::Arriving;
    playerScreenX_ = playerStartX_;     // персонаж входить з лівого краю
    rodCastAnimDone_ = false;
    player_.setOnAnimEnd(nullptr);      // очищення колбеку
    player_.setAnim(Player::Anim::WalkOn);
}

void PlayingScreen::startCasting() {
    // Закидання вудки: анімація cast_rod (не loop).
    // Перехід у Waiting по закінченню або за таймером
    phase_ = PlayingPhase::Casting;
    phaseTimer_ = CAST_TIMEOUT_SEC;
    rodCastAnimDone_ = false;
    player_.setAnim(Player::Anim::CastRod);
    player_.setOnAnimEnd([this]() { enterWaiting(); });
}

void PlayingScreen::enterWaiting() {
    if (phase_ != PlayingPhase::Casting) return; // викликається і колбеком, і таймером
    player_.setOnAnimEnd(nullptr);
    player_.setAnim(Player::Anim::WaitingRod);
    phase_ = PlayingPhase::Waiting;
    menu_.setSelectedIndex(0); // курсор на "Витягнути вудку"
}

void PlayingScreen::beginEnding(bool triumphEnding, bool victory) {
    // Анімація відходу; саме завершення (рекорд + підсумок) станеться в update()
    // коли Leaving добіжить кінця.
    pendingRelocate_ = -1;
    pendingTriumph_ = triumphEnding;
    pendingVictory_ = victory;
    phase_ = PlayingPhase::Leaving;
    phaseTimer_ = WALK_SEC;
    player_.setOnAnimEnd(nullptr);
    player_.setAnim(Player::Anim::WalkOut);
}

void PlayingScreen::beginRelocate(int mapIndex) {
    // Анімація відходу; по її кінцю прихід на нову локацію (забіг триває).
    pendingRelocate_ = mapIndex;
    phase_ = PlayingPhase::Leaving;
    phaseTimer_ = WALK_SEC;
    player_.setOnAnimEnd(nullptr);
    player_.setAnim(Player::Anim::WalkOut);
}

void PlayingScreen::tickSessionTime(float dt_s) {
    if (!isCoinsTimeMode()) return; // час обмежує лише CoinsTime
    sessionTimeRemaining_ -= dt_s;
    if (sessionTimeRemaining_ <= 0.f) {
        sessionTimeRemaining_ = 0.f;
        tryPayForMoreTimeOrEnd();
    }
}

void PlayingScreen::tryPayForMoreTimeOrEnd() {
    if (Economy::instance().purchaseMinute()) {
        sessionTimeRemaining_ += 60.f;
        return;
    }
    // Грошей не вистачає на ще одну хвилину забіг примусово завершується.
    beginEnding(false, runGoalReached());
}

bool PlayingScreen::runGoalReached() const {
    switch (config_.mode) {
    case GameMode::FishCount:
        return fishingManager_.getCatch().size() >= static_cast<size_t>(config_.fishTarget);
    case GameMode::CoinsTime:
        return Economy::instance().hasReachedRetirementGoal();
    case GameMode::Infinite:
    default:
        return false;
    }
}

void PlayingScreen::resolveBite() {
    fishingManager_.startQte();
    phase_ = PlayingPhase::Hooked;
}

void PlayingScreen::onQteHit() {
    if (phase_ != PlayingPhase::Hooked) return;
    // Влучив у зону -> наступний раунд або вилов.
    // Промах (лічильник провалів зріс) -> тряска бара.
    int missesBefore = fishingManager_.getQte().getConsecutiveMisses();
    BiteResolution r = fishingManager_.resolveHit();
    if (r == BiteResolution::StillFighting
        && fishingManager_.getQte().getConsecutiveMisses() > missesBefore) {
        missShakeTimer_ = MISS_SHAKE_SEC; // промах: тряска
    }
    applyBiteResolution(r);
}

void PlayingScreen::onQteTimeout() {
    if (phase_ != PlayingPhase::Hooked) return;
    missShakeTimer_ = MISS_SHAKE_SEC; // таймаут раунду, промах: тряска
    applyBiteResolution(fishingManager_.resolveTimeout());
}

void PlayingScreen::applyBiteResolution(BiteResolution resolution) {
    switch (resolution) {
    case BiteResolution::StillFighting:
        break; // QTE триває далі

    case BiteResolution::Caught:
        if (!fishingManager_.getCatch().empty()) {
            const CaughtFish& cf = fishingManager_.getCatch().back();
            float weightKg = cf.getWeight() / 1000.f;
            Economy& ec = Economy::instance();
            // Новизну виду й рекорд розміру фіксуємо у registerCatch
            const std::string& fn = cf.getFish().getName();
            resultIsNew_ = !ec.isFishCaught(fn);
            resultIsRecord_ = !resultIsNew_ && cf.getSize() > ec.maxSizeCaught(fn);
            resultEarned_ = (map_ != nullptr)
                ? ec.registerCatch(cf.getFish(), cf.getSize(), weightKg, *map_)
                : 0;
            // Дані для вікна вилову.
            resultSprite_ = cf.getFish().loadSprite();
            resultName_ = cf.getFish().getName();
            resultRarity_ = cf.getFish().rarityLabel();
            resultSizeCm_ = cf.getSize();
            resultWeightKg_ = weightKg;
        }
        resultIsCatch_ = true;
        player_.setOnAnimEnd(nullptr);
        player_.setAnim(Player::Anim::Idle);
        phase_ = PlayingPhase::Result;
        phaseTimer_ = CATCH_WINDOW_SEC; // вікно показується протягом 10 секунд або поки гравець не закриє
        break;

    case BiteResolution::Escaped:
        resultIsCatch_ = false;
        lastCatchSummary_ = "Риба зірвалася з гачка!";
        player_.setOnAnimEnd(nullptr);
        player_.setAnim(Player::Anim::Idle);
        phase_ = PlayingPhase::Result;
        phaseTimer_ = ESCAPE_MSG_SEC;
        break;
    }
}

void PlayingScreen::finishResult() {
    // FishCount: вилов потрібної кількості риби, завершує забіг перемогою.
    if (config_.mode == GameMode::FishCount
        && fishingManager_.getCatch().size() >= static_cast<size_t>(config_.fishTarget)) {
        beginEnding(false, true);
    }
    else {
        phase_ = PlayingPhase::Idle;
        menu_.setSelectedIndex(0);
    }
}

void PlayingScreen::finalizeRun(bool triumphEnding) {
    int goal = (config_.mode == GameMode::FishCount) ? config_.fishTarget
        : (config_.mode == GameMode::CoinsTime) ? config_.difficultyIndex : 0;
    Economy& e = Economy::instance();
    e.finishRun(config_.mode, goal, triumphEnding, e.getCoins(), e.getPoints());
}

// Ввід

void PlayingScreen::handleInput(InputAction action) {
    switch (phase_) {
    case PlayingPhase::Idle:
    case PlayingPhase::Waiting:
    case PlayingPhase::CatchInfo:
    case PlayingPhase::Upgrades:
    case PlayingPhase::ChangeLocation:
    case PlayingPhase::ConfirmQuit:
        handleMenuNav(action);
        break;

    case PlayingPhase::Hooked:
        // Удар підсічки: будь-яка "інша" клавіша або стрілка вправо/Enter (Select).
        if (action == InputAction::Cast || action == InputAction::Select) onQteHit();
        break;

    case PlayingPhase::Result:
        // Будь-яка дія закриває вікно вилову достроково.
        finishResult();
        break;

        // В Arriving/Casting/Leaving гравець нічого не обирає.
    default:
        break;
    }
}

void PlayingScreen::handleMenuNav(InputAction action) {
    if (action == InputAction::Up) { menu_.selectPrev(); return; }
    if (action == InputAction::Down) { menu_.selectNext(); return; }
    if (action == InputAction::Select) { menu_.activateSelected(); return; }

    if (action == InputAction::Back) {
        // Для значень крок назад.
        // Інакше "назад" у межах ігрового меню:
        // з під-меню повертаємось в Idle;
        // з Idle - до підтвердження виходу.
        if (menu_.currentItemIsAdjustable()) { menu_.adjustSelected(-1); return; }
        switch (phase_) {
        case PlayingPhase::Idle:
            phase_ = PlayingPhase::ConfirmQuit;
            menu_.setSelectedIndex(0);
            break;
        case PlayingPhase::CatchInfo:
        case PlayingPhase::Upgrades:
        case PlayingPhase::ChangeLocation:
        case PlayingPhase::ConfirmQuit:
            phase_ = PlayingPhase::Idle;
            menu_.setSelectedIndex(0);
            break;
        default:
            break;
        }
        return;
    }

    if (action == InputAction::MenuDigit) {
        menu_.handleNavigation(action, input_.getDigitIndex());
        return;
    }
}

// Меню

void PlayingScreen::buildIdleMenu() {
    menu_.setTitle(map_ != nullptr ? map_->getLocationName() : std::string("?"));

    std::vector<MenuItem> items;

    items.push_back(MenuItem::makeAction("Закинути вудку", [this]() {
        if (fishingManager_.castRod()) startCasting();
        }));

    // Кнопка зміни приманки, а під нею поточний тип приманки.
    items.push_back(MenuItem::makeAction("Змінити приманку", [this]() {
        if (baitNames_.empty()) return;
        baitIndex_ = (baitIndex_ + 1) % static_cast<int>(baitNames_.size());
        fishingManager_.setCurrentBait(baitNames_[baitIndex_]);
        applyBaitSymbol();
        }));
    items.push_back(MenuItem::makeLabel("Приманка", [this]() {
        return baitNames_.empty() ? std::string("-") : baitNames_[baitIndex_];
        }));

    items.push_back(MenuItem::makeAction("Прокачки", [this]() {
        phase_ = PlayingPhase::Upgrades;
        menu_.setSelectedIndex(0);
        }));

    items.push_back(MenuItem::makeAction("Улов", [this]() {
        phase_ = PlayingPhase::CatchInfo;
        catchInfoPage_ = 0;
        menu_.setSelectedIndex(0);
        }));

    items.push_back(MenuItem::makeAction("Змінити локацію", [this]() {
        phase_ = PlayingPhase::ChangeLocation;
        menu_.setSelectedIndex(0);
        }));

    // CoinsTime: після досягнення порогу монет відкривається окреме завершення тріумфом.
    if (isCoinsTimeMode() && retirementAvailable_) {
        items.push_back(MenuItem::makeAction("Завершити гру (тріумф)", [this]() {
            beginEnding(true, true);
            }));
    }

    items.push_back(MenuItem::makeAction("Завершити забіг", [this]() {
        phase_ = PlayingPhase::ConfirmQuit;
        menu_.setSelectedIndex(0);
        }));

    menu_.setMenuItems(items);
}

void PlayingScreen::buildWaitingMenu() {
    // Поки чекаємо клів меню з дією "витягнути вудку".
    menu_.setTitle(map_ != nullptr ? map_->getLocationName() : std::string("?"));
    menu_.setMenuItems({
        MenuItem::makeLabel("Чекаємо..."),
        MenuItem::makeAction("Витягнути вудку", [this]() {
            fishingManager_.cancelCast();
            player_.setOnAnimEnd(nullptr);
            player_.setAnim(Player::Anim::Idle);
            phase_ = PlayingPhase::Idle;
            menu_.setSelectedIndex(0);
            })
        });
}

void PlayingScreen::buildInfoMenu() {
    menu_.setTitle(map_ != nullptr ? map_->getLocationName() : std::string("?"));

    // Під час підсічки (Hooked)
    // смуга з таймером (renderHookedQte). Зрив (Result, не вилов) короткий напис.
    std::string status;
    switch (phase_) {
    case PlayingPhase::Arriving: status = "Гравець підходить..."; break;
    case PlayingPhase::Casting:  status = "Гравець закидає вудку..."; break;
    case PlayingPhase::Result:   status = resultIsCatch_ ? std::string() : lastCatchSummary_; break;
    case PlayingPhase::Leaving:  status = "Гравець покидає локацію..."; break;
    default: break; // Hooked без статусу
    }

    std::vector<MenuItem> items;
    if (!status.empty()) items.push_back(MenuItem::makeLabel(status));
    menu_.setMenuItems(items);
}

void PlayingScreen::buildCatchInfoMenu() {
    menu_.setTitle("Улов за цю сесію");

    const std::vector<CaughtFish>& catchList = fishingManager_.getCatch();
    const int n = static_cast<int>(catchList.size());
    constexpr int perPage = 6;
    int pages = (n + perPage - 1) / perPage; if (pages < 1) pages = 1;
    if (catchInfoPage_ < 0) catchInfoPage_ = 0;
    if (catchInfoPage_ >= pages) catchInfoPage_ = pages - 1;

    std::vector<MenuItem> items;
    items.push_back(MenuItem::makeAction("Назад", [this]() {
        phase_ = PlayingPhase::Idle;
        catchInfoPage_ = 0;
        menu_.setSelectedIndex(0);
        }));
    if (pages > 1) {
        items.push_back(MenuItem::makeAction("Наступна сторінка", [this, pages]() {
            catchInfoPage_ = (catchInfoPage_ + 1) % pages;
            }));
        items.push_back(MenuItem::makeAction("Попередня сторінка", [this, pages]() {
            catchInfoPage_ = (catchInfoPage_ - 1 + pages) % pages;
            }));
    }

    // Список риб у самому меню (двома рядками: назва / розмір | кг).
    if (n == 0) {
        items.push_back(MenuItem::makeLabel("Пусто"));
    }
    else {
        items.push_back(MenuItem::makeLabel("Сторінка " + std::to_string(catchInfoPage_ + 1)
            + "/" + std::to_string(pages) + " (" + std::to_string(n) + ")"));
        int start = catchInfoPage_ * perPage;
        for (int i = start; i < start + perPage && i < n; ++i) {
            const CaughtFish& cf = catchList[i];
            std::ostringstream sz;
            sz << std::fixed << std::setprecision(1) << cf.getSize();
            std::string second = sz.str() + " см | " + Format::weight(cf.getWeight());
            MenuItem it = MenuItem::makeLabel(cf.getFish().getName(), [second]() { return second; });
            it.valueOnNextLine = true;
            items.push_back(it);
        }
    }

    menu_.setMenuItems(items);
}

void PlayingScreen::buildUpgradesMenu() {
    menu_.setTitle("Прокачки");

    std::vector<MenuItem> items;
    items.push_back(MenuItem::makeAction("Назад", [this]() {
        phase_ = PlayingPhase::Idle;
        menu_.setSelectedIndex(0);
        }));

    auto addUpgrade = [&](const std::string& name, UpgradeType type) {
        MenuItem item = MenuItem::makeAction(name, [type]() {
            Economy::instance().purchaseUpgrade(type);
            });
        item.valueOnNextLine = true;
        item.getValueText = [type]() {
            Economy& e = Economy::instance();
            return "рів. " + std::to_string(e.upgradeLevel(type))
                + ", " + std::to_string(e.nextUpgradePrice(type)) + " монет";
            };
        items.push_back(item);
        };

    addUpgrade("Хват гачка", UpgradeType::HookGrip);
    addUpgrade("Зона підсічки", UpgradeType::QteZoneSize);
    addUpgrade("Сповільнення стрілки", UpgradeType::QteArrowSlow);
    addUpgrade("Швидкість кльову", UpgradeType::BiteSpeed);

    menu_.setMenuItems(items);
}

void PlayingScreen::buildChangeLocationMenu() {
    menu_.setTitle("Змінити локацію");

    std::vector<MenuItem> items;
    items.push_back(MenuItem::makeAction("Назад", [this]() {
        phase_ = PlayingPhase::Idle;
        menu_.setSelectedIndex(0);
        }));

    if (maps_ != nullptr) {
        Economy& e = Economy::instance();
        for (int i = 0; i < static_cast<int>(maps_->size()); ++i) {
            const GameMap& m = (*maps_)[i];
            std::string label = m.getLocationName();
            if (i == mapIndex_) {
                label += " (Поточна)";
                items.push_back(MenuItem::makeLabel(label));
                continue;
            }
            bool unlocked = e.isLocationUnlocked(m.getLocationName());
            int cost = e.locationEntryPrice(m);
            std::string suffix = unlocked ? " (відвідано)" : (" (" + std::to_string(cost) + " монет)");
            items.push_back(MenuItem::makeAction(label + suffix, [this, i]() {
                // Плата за вхід.
                if (Economy::instance().purchaseLocationEntry((*maps_)[i])) {
                    beginRelocate(i);
                }
                }));
        }
    }

    menu_.setMenuItems(items);
}

void PlayingScreen::buildConfirmQuitMenu() {
    menu_.setTitle("Завершити забіг?");
    menu_.setMenuItems({
        MenuItem::makeAction("Продовжити", [this]() {
            phase_ = PlayingPhase::Idle;
            menu_.setSelectedIndex(0);
            }),
        MenuItem::makeAction("Завершити", [this]() {
            beginEnding(false, runGoalReached());
            })
        });
}

// Рендер

void PlayingScreen::render() {
    // Меню з прев'ю карти показується в усіх фазах гри
    switch (phase_) {
    case PlayingPhase::Idle:           buildIdleMenu(); break;
    case PlayingPhase::Waiting:        buildWaitingMenu(); break;
    case PlayingPhase::CatchInfo:      buildCatchInfoMenu(); break;
    case PlayingPhase::Upgrades:       buildUpgradesMenu(); break;
    case PlayingPhase::ChangeLocation: buildChangeLocationMenu(); break;
    case PlayingPhase::ConfirmQuit:    buildConfirmQuitMenu(); break;
    default:                           buildInfoMenu(); break; // Arriving/Casting/Hooked/Result/Leaving
    }

    if (map_ != nullptr) menu_.setMapPreview(*map_);
    else                 menu_.clearMapPreview();
    menu_.render(layout_);

    if (phase_ == PlayingPhase::Hooked)
        QteRenderer::render(layout_, fishingManager_.getQte(), missShakeTimer_);

    renderPlayer(); // персонаж завжди поверх правої колонки

    // Велике вікно з впійманою рибою поверх усього (фаза Result, успіх).
    if (phase_ == PlayingPhase::Result && resultIsCatch_) {
        CatchWindowData cw;
        cw.sprite   = resultSprite_;
        cw.name     = resultName_;
        cw.rarity   = resultRarity_;
        cw.sizeCm   = resultSizeCm_;
        cw.weightKg = resultWeightKg_;
        cw.earned   = resultEarned_;
        cw.isNew    = resultIsNew_;
        cw.isRecord = resultIsRecord_;
        CatchWindowRenderer::render(layout_, cw);
    }

    // Хедер малюється поверх меню.
    renderHeader();
}

void PlayingScreen::renderHeader() {
    Economy& e = Economy::instance();

    std::ostringstream oss;
    oss << "Монети: " << e.getCoins() << "   |   Балли: " << e.getPoints();
    if (config_.mode == GameMode::CoinsTime) {
        bool low = sessionTimeRemaining_ < 60.f;            // менше хвилини показуємо десяті
        std::string t = Format::time(sessionTimeRemaining_, low);
        // Блимання, якщо часу мало і не вистачає монет на наступну хвилину.
        bool cantPay = e.getCoins() < e.nextMinutePrice();
        bool blinkOff = std::fmod(blinkAccum_, 0.6f) >= 0.3f;
        if (low && cantPay && blinkOff) t = std::string(t.size(), ' ');
        oss << "   |   Час: " << t;
    }
    if (config_.mode == GameMode::FishCount)
        oss << "   |   Риба: " << fishingManager_.getCatch().size() << "/" << config_.fishTarget;

    layout_.addString(31, 29, oss.str());
}

void PlayingScreen::renderPlayer() {
    // Обрізаємо все, що лівіше 30, персонаж виходить из за меню.
    constexpr int MENU_RIGHT_EDGE = 31;
    player_.render(layout_, static_cast<int>(playerScreenX_),
        static_cast<int>(playerScreenY_), MENU_RIGHT_EDGE);
}
