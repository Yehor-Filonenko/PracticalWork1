#include "BestiaryScreen.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>

#include "../menu/Menu.h"
#include "../window/Layout.h"
#include "../economy/Economy.h"

BestiaryScreen::BestiaryScreen(Menu& menu, Layout& layout, Input& input)
    : menu_(menu), layout_(layout), input_(input) {}

void BestiaryScreen::start(const std::vector<Fish>& allFish, const std::vector<GameMap>& maps) {
    allFish_ = &allFish;
    maps_ = &maps;
    pageIndex_ = 0;
    exitRequested_ = false;
    menu_.setSelectedIndex(0);
}

void BestiaryScreen::render() {
    const int n = allFish_ ? static_cast<int>(allFish_->size()) : 0;

    // Меню зліва: Назад + гортання сторінок (якщо потрібно)
    std::vector<MenuItem> items;
    items.push_back(MenuItem::makeAction("Назад", [this]() { exitRequested_ = true; }));
    if (n > 1) {
        items.push_back(MenuItem::makeAction("Наступна сторінка", [this, n]() {
            pageIndex_ = (pageIndex_ + 1) % n;
            }));
        items.push_back(MenuItem::makeAction("Попередня сторінка", [this, n]() {
            pageIndex_ = (pageIndex_ - 1 + n) % n;
            }));
    }
    menu_.setTitle("--== Бестіарій ==--");
    menu_.setMenuItems(items);
    menu_.clearMapPreview();
    menu_.render(layout_);

    // Картка поточної риби (праворуч, з 32-го стовпця)
    Economy& e = Economy::instance();
    if (n > 0) {
        constexpr int cardX = 32;
        int lineY = 2;

        if (pageIndex_ < 0) pageIndex_ = 0;
        if (pageIndex_ >= n) pageIndex_ = n - 1;
        const Fish& fish = (*allFish_)[pageIndex_];
        const std::string& name = fish.getName();
        const bool caught = e.isFishCaught(name);

        // Локації, де водиться вид (може бути декілька)
        std::string locs;
        if (maps_) {
            for (const GameMap& m : *maps_) {
                if (m.hasFishSpecies(name)) {
                    if (!locs.empty()) locs += ", ";
                    locs += m.getLocationName();
                }
            }
        }
        if (locs.empty()) locs = "-";

        layout_.addString(cardX, lineY++, "Сторінка " + std::to_string(pageIndex_ + 1)
            + "/" + std::to_string(n));
        lineY++;

        if (caught) {
            for (std::string ln : fish.loadSprite()) { // спрайт виду
                ln.erase(std::remove(ln.begin(), ln.end(), '\r'), ln.end());
                std::replace(ln.begin(), ln.end(), '`', ' ');
                layout_.addString(cardX, lineY++, ln);
            }
            lineY++;
            layout_.addString(cardX, lineY++, "Назва: " + name);
            layout_.addString(cardX, lineY++, "Місце вилову: " + locs);
            std::ostringstream oss;
            oss << "Найбільша: " << std::fixed << std::setprecision(1)
                << e.maxSizeCaught(name) << " см";
            layout_.addString(cardX, lineY++, oss.str());
        }
        else {
            layout_.addString(cardX, lineY++, "Назва: ???");
            layout_.addString(cardX, lineY++, "Локація: " + locs);
        }
    }

    // Смуга прогресу знизу. "Усього видів"
    int caughtCount = 0;
    if (allFish_) {
        for (const Fish& f : *allFish_)
            if (e.isFishCaught(f.getName())) ++caughtCount;
    }
    const int percent = (n > 0) ? (caughtCount * 100 / n) : 0;

    constexpr int barW = 76;
    const int x = 37, y = 27;
    int filled = (n > 0) ? (caughtCount * barW / n) : 0;

    if (filled > barW) filled = barW;
    std::string bar(barW, '-');
    for (int i = 0; i < filled; ++i) bar[i] = '#';
    std::string percentText = " " + std::to_string(percent) + "% ";
    int p = (barW - static_cast<int>(percentText.size())) / 2;
    for (int i = 0; i < static_cast<int>(percentText.size()) && p + i >= 0 && p + i < barW; ++i)
        bar[p + i] = percentText[i];

    layout_.addString(x, y, " " + std::string(barW, '_'));
    layout_.addString(x, y + 1, "|" + bar + "|");
    layout_.addString(x, y + 2, "|" + std::string(barW, '_') + "|");
}

void BestiaryScreen::handleInput(InputAction action) {
    if (menu_.handleNavigation(action, input_.getDigitIndex()))
        exitRequested_ = true;
}
