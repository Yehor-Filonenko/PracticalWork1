#include "Menu.h"
#include <string>

Menu::Menu() = default;

void Menu::setTitle(const std::string& newTitle) { title_ = newTitle; }

void Menu::setMenuItems(const std::vector<MenuItem>& items) {
    menuItems_ = items;
    clampSelection();
}

bool Menu::handleNavigation(InputAction action, int digitIndex) {
    // Up/Down - пересування курсору по обираємих пунктах (Label пропускаються).
    if (action == InputAction::Up)   { selectPrev(); return false; }
    if (action == InputAction::Down) { selectNext(); return false; }

    // Select, для значень крок вперед/збільшення, для Action активація.
    if (action == InputAction::Select) { activateSelected(); return false; }

    // Back для значень крок назад; інакше "вийти з екрана".
    if (action == InputAction::Back) {
        if (currentItemIsAdjustable()) { adjustSelected(-1); return false; }
        return true;
    }

    // Цифра обирає N-й пункт і одразу активує (якщо він обираємий/значення).
    // Label пропускаються.
    if (action == InputAction::MenuDigit) {
        int rawIndex = selectableIndexToRaw(digitIndex); // 0-based серед обираємих
        if (rawIndex >= 0) {
            setSelectedIndex(rawIndex);
            if (currentItemIsAction() || currentItemIsAdjustable()) activateSelected();
        }
        return false;
    }

    return false;
}

bool Menu::isSelectable(int index) const {
    if (index < 0 || index >= static_cast<int>(menuItems_.size())) return false;
    return menuItems_[index].type != MenuItemType::Label;
}

int Menu::selectableIndexToRaw(int selectableIndex) const {
    if (selectableIndex < 0) return -1;
    int seen = 0;
    for (int i = 0; i < static_cast<int>(menuItems_.size()); ++i) {
        if (!isSelectable(i)) continue;
        if (seen == selectableIndex) return i;
        ++seen;
    }
    return -1;
}

void Menu::clampSelection() {
    if (menuItems_.empty()) { selectedIndex_ = 0; return; }

    if (selectedIndex_ < 0) selectedIndex_ = 0;
    if (selectedIndex_ >= static_cast<int>(menuItems_.size()))
        selectedIndex_  = static_cast<int>(menuItems_.size()) - 1;
    
    if (!isSelectable(selectedIndex_)) {
        for (int i = selectedIndex_; i < static_cast<int>(menuItems_.size()); ++i) {
            if (isSelectable(i)) { selectedIndex_ = i; return; }
        }
        for (int i = selectedIndex_; i >= 0; --i) {
            if (isSelectable(i)) { selectedIndex_ = i; return; }
        }
        selectedIndex_ = 0;
    }
}

void Menu::setSelectedIndex(int index) {
    if (menuItems_.empty()) { selectedIndex_ = 0; return; }
    selectedIndex_ = index;
    clampSelection();
}

void Menu::selectNext() {
    if (menuItems_.empty()) return;
    int n = static_cast<int>(menuItems_.size());
    int idx = selectedIndex_;
    for (int step = 0; step < n; ++step) {
        idx = (idx + 1) % n;
        if (isSelectable(idx)) { selectedIndex_ = idx; return; }
    }
}

void Menu::selectPrev() {
    if (menuItems_.empty()) return;
    int n = static_cast<int>(menuItems_.size());
    int idx = selectedIndex_;
    for (int step = 0; step < n; ++step) {
        idx = (idx - 1 + n) % n;
        if (isSelectable(idx)) { selectedIndex_ = idx; return; }
    }
}

bool Menu::currentItemIsAdjustable() const {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(menuItems_.size())) return false;
    MenuItemType t = menuItems_[selectedIndex_].type;
    return  t == MenuItemType::EnumValue ||
            t == MenuItemType::IntValue  ||
            t == MenuItemType::FloatValue;
}

bool Menu::currentItemIsAction() const {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(menuItems_.size())) return false;
    return menuItems_[selectedIndex_].type == MenuItemType::Action;
}

void Menu::activateSelected() {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(menuItems_.size())) return;
    const MenuItem& item = menuItems_[selectedIndex_];

    if (item.type == MenuItemType::Action) {
        if (item.onSelect) item.onSelect();
    }
    else if (currentItemIsAdjustable()) {
        if (item.onAdjust) item.onAdjust(+1);
    }
}

void Menu::adjustSelected(int dir) {
    if (!currentItemIsAdjustable()) return;
    const MenuItem& item = menuItems_[selectedIndex_];
    if (item.onAdjust) item.onAdjust(dir);
}

void Menu::setMapPreview(const GameMap& map) {
    if (previewMap_ == &map) return;

    previewMap_ = &map;
    hasMapPreview_ = true;

    const AnimationClip* clip = map.getClip();
    if (clip) {
        animator_.setClip(clip);   // autoPlay = true за замовчуванням
    }
    else {
        animator_.stop();
        animator_.setClip(nullptr);
    }
}

void Menu::clearMapPreview() {
    previewMap_ = nullptr;
    hasMapPreview_ = false;
    animator_.stop();
    animator_.setClip(nullptr);
}

std::vector<std::string> Menu::currentMapLines() const {
    if (!hasMapPreview_ || previewMap_ == nullptr) return {};
    if (animator_.hasClip()) return animator_.getCurrentLines();
    return previewMap_->getSprite();
}

void Menu::render(Layout& layout) const {
    renderLeftColumn (layout);
    renderDivider    (layout);
    renderRightColumn(layout);
}

void Menu::renderLeftColumn(Layout& layout) const {
    if (!title_.empty()) {
        int titleX = (dividerX - static_cast<int>(title_.size())) / 2;
        if (titleX < 0) titleX = 0;
        layout.addString(titleX, 1, title_);
    }

    const int listStartY = 3;
    int cursorY = listStartY; // позиція по Y для поточного пункту;

    for (size_t i = 0; i < menuItems_.size(); ++i) {
        if (cursorY >= layoutHeight) break;

        const MenuItem& item = menuItems_[i];
        std::string line;
        bool        twoLine = false;
        std::string valueLine;

        if (item.type == MenuItemType::Label) {
            // інформаційний рядок, не має номера, без курсора, не обирається.
            std::string valueText = item.getValueText ? item.getValueText() : std::string();
            line = "  ?. " + item.label;
            if (!valueText.empty()) {
                if (item.valueOnNextLine) { twoLine = true; valueLine = valueText; }
                else line += ": " + valueText;
            }
        }
        else {
            bool isSelected = (static_cast<int>(i) == selectedIndex_);
            std::string prefix = (isSelected ? "> " : "  ");

            // Порядковий номер серед лише обираємих пунктів
            int number = 1;
            for (size_t j = 0; j < i; ++j) {
                if (menuItems_[j].type != MenuItemType::Label) ++number;
            }

            line = prefix + std::to_string(number) + ". " + item.label;

            // Змінювані пункти (Enum/Int/Float) показують значення зі стрілками < >.
            // Action може мати інформаційний value але без стрілок
            bool adjustable = (item.type == MenuItemType::EnumValue ||
                               item.type == MenuItemType::IntValue  ||
                               item.type == MenuItemType::FloatValue);

            if ((adjustable || item.type == MenuItemType::Action) && item.getValueText) {
                std::string valueText = item.getValueText();
                if (!valueText.empty()) {
                    // Пункт сам вирішує (через valueOnNextLine),
                    // переносити значення на наступний рядок
                    if (item.valueOnNextLine) {
                        twoLine = true;
                        if (!isSelected || !adjustable) line += ":";
                        valueLine = (adjustable && isSelected) ? ("< " + valueText + " >") : valueText;
                    }
                    else {
                        line += (adjustable && isSelected) ? (" < " + valueText + " >") : (": " + valueText);
                    }
                }
            }
        }

        if (static_cast<int>(line.size()) > dividerX - 2)
            line = line.substr(0, dividerX - 2);
        layout.addString(2, cursorY, line);

        if (twoLine) {
            if (static_cast<int>(valueLine.size()) > dividerX - 4)
                valueLine = valueLine.substr(0, dividerX - 4);
            layout.addString(4, cursorY + 1, valueLine);
            cursorY += 3; // рядок назви + рядок значення + рядок-розділювач
        }
        else {
            cursorY += 2; // рядок + рядок-розділювач
        }
    }
}

void Menu::renderDivider(Layout& layout) const {
    for (int y = 0; y < layoutHeight; ++y)
        layout.addString(dividerX, y, "|");
}

void Menu::renderRightColumn(Layout& layout) const {
    if (!hasMapPreview_ || previewMap_ == nullptr) return;
    const int rightStart = dividerX + 1;

    // Анімований або статичний спрайт з самого верху колонки
    const std::vector<std::string>& lines = animator_.hasClip()
        ? animator_.getCurrentLines()
        : previewMap_->getSprite();

    const int spriteStartY = 0;
    for (size_t i = 0; i < lines.size(); ++i) {
        int y = spriteStartY + static_cast<int>(i);
        if (y >= layoutHeight) break;
        layout.addString(rightStart, y, lines[i]);
    }

    // Назва локації справ знизу
    const std::string& name = previewMap_->getLocationName();
    if (!name.empty()) {
        layout.addString(100, 29, name);
    }
}
