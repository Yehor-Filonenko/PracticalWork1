#pragma once
#include <vector>

#include "../serializable/Fish.h"
#include "../serializable/GameMap.h"
#include "../utils/input/Input.h"

class Menu;
class Layout;

// BestiaryScreen - екран Бестіарію (GameState::Bestiary): гортання видів риби,
// картка виду (спрайт/назва/локації/найбільший спійманий розмір) і смуга прогресу колекції.
// Списки риб і карт не дублюються
// Дані про спіймане беруться з Economy::instance() (isFishCaught / maxSizeCaught).
class BestiaryScreen {
public:
    BestiaryScreen(Menu& menu, Layout& layout, Input& input);

    // Відкриває екран: запам'ятовує списки (власник - FishGame), скидає сторінку.
    void start(const std::vector<Fish>& allFish, const std::vector<GameMap>& maps);

    void render();                        // будує меню + малює картку й смугу прогресу
    void handleInput(InputAction action);

    // true, якщо користувач попросив вийти (Назад) - FishGame повертає в головне меню.
    bool exitRequested() const { return exitRequested_; }

private:
    Menu&   menu_;
    Layout& layout_;
    Input&  input_;

    const std::vector<Fish>*    allFish_ = nullptr;
    const std::vector<GameMap>* maps_    = nullptr;

    int  pageIndex_ = 0;          // поточна сторінка
    bool exitRequested_ = false;
};
