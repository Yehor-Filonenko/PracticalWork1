#pragma once
#include <string>
#include <vector>
#include <functional>
#include "../window/Layout.h"
#include "../serializable/GameMap.h"
#include "../animator/Animator.h"
#include "../utils/input/Input.h"

// Тип пункту меню.
enum class MenuItemType {
    Action,     // звичайний пункт викликає onSelect по Select
    Label,      // інформаційний рядок, НЕ обирається і не має номера
    EnumValue,  // циклічне значення, що міняється по Left/Right (або Select)
    IntValue,   // ціле    число з кроком і лімітами
    FloatValue  // дробове число з кроком і лімітами
};

// Універсальний пункт меню. Створюється через статичні фабрики нижче.
struct MenuItem {
    MenuItemType type = MenuItemType::Action;
    std::string  label;

    // Текст поточного значення (для Label/Enum/Int/Float).
    // Викликається кожен рендер.
    std::function<std::string()> getValueText;

    // Для Action: викликається при Select.
    std::function<void()> onSelect;

    // Для Enum/Int/Float: викликається при зміні значення,
    // dir = +1 (вправо/далі) або -1 (вліво/назад).
    // callback відповідає за застосування кроку і лімітів.
    std::function<void(int dir)> onAdjust;

    // Якщо true для Enum/Int/Float значення малюється на наступному рядку.
    // Виставляється явно при створенні пункту.
    bool valueOnNextLine = false;

    static MenuItem makeAction(const std::string& label, std::function<void()> onSelect) {
        MenuItem i; i.type = MenuItemType::Action; i.label = label; i.onSelect = std::move(onSelect); return i;
    }

    static MenuItem makeLabel(const std::string& label, std::function<std::string()> valueText = nullptr) {
        MenuItem i; i.type = MenuItemType::Label; i.label = label; i.getValueText = std::move(valueText); return i;
    }

    // Готова "плоска" фабрика для int-значення з кроком/лімітами; зберігає стан у *value.
    static MenuItem makeInt(const std::string& label, int* value, int step, int minV, int maxV,
        std::function<std::string()> formatter = nullptr, bool valueOnNextLine = false) {
        MenuItem i; i.type = MenuItemType::IntValue; i.label = label; i.valueOnNextLine = valueOnNextLine;
        i.getValueText = formatter ? formatter : std::function<std::string()>([value]() { return std::to_string(*value); });
        i.onAdjust = [value, step, minV, maxV](int dir) {
            int v = *value + dir * step;
            if (v < minV) v = minV;
            if (v > maxV) v = maxV;
            *value = v;
            };
        return i;
    }

    static MenuItem makeFloat(const std::string& label, float* value, float step, float minV, float maxV,
        std::function<std::string()> formatter = nullptr, bool valueOnNextLine = false) {
        MenuItem i; i.type = MenuItemType::FloatValue; i.label = label; i.valueOnNextLine = valueOnNextLine;
        i.getValueText = formatter ? formatter : std::function<std::string()>([value]() { return std::to_string(*value); });
        i.onAdjust = [value, step, minV, maxV](int dir) {
            float v = *value + dir * step;
            if (v < minV) v = minV;
            if (v > maxV) v = maxV;
            *value = v;
            };
        return i;
    }

    // Циклічний enum:
    // indexPtr індекс поточного значення,
    // names підписи по колу.
    static MenuItem makeEnum(const std::string& label, int* indexPtr, std::vector<std::string> names,
        bool valueOnNextLine = false) {
        MenuItem i; i.type = MenuItemType::EnumValue; i.label = label; i.valueOnNextLine = valueOnNextLine;
        auto namesCopy = names;
        i.getValueText = [indexPtr, namesCopy]() {
            if (namesCopy.empty()) return std::string();
            int idx = *indexPtr;
            if (idx < 0) idx = 0;
            if (idx >= static_cast<int>(namesCopy.size())) idx = static_cast<int>(namesCopy.size()) - 1;
            return namesCopy[idx];
            };
        i.onAdjust = [indexPtr, namesCopy](int dir) {
            int n = static_cast<int>(namesCopy.size());
            if (n == 0) return;
            int idx = (*indexPtr + dir + n) % n;
            *indexPtr = idx;
            };
        return i;
    }
};

class Menu {
public:
    Menu();

    void setTitle(const std::string& title);

    void setMenuItems(const std::vector<MenuItem>& items);

    void setSelectedIndex(int index);
    int  getSelectedIndex() const { return selectedIndex_; }

    // Навігація
    void selectNext();
    void selectPrev();

    // Activate:
    // для Action виконує onSelect;
    // для Enum/Int/Float крок вперед (dir=+1).
    void activateSelected();

    // Явна зміна значення поточного пункту (Enum/Int/Float). dir = +1 або -1.
    void adjustSelected(int dir);

    bool currentItemIsAdjustable() const;
    bool currentItemIsAction()     const;

    // Обробляє один InputAction як навігацію по меню (Up/Down/Select/Back/MenuDigit).
    // digitIndex 0-based індекс для MenuDigit (інакше ігнорується).
    // Повертає true, якщо натиснули Back на необраному пункті = "вийти з екрана";
    // рішення "куди саме виходити" лишається за викладачем.
    bool handleNavigation(InputAction action, int digitIndex);

    void setMapPreview(const GameMap& map);
    void clearMapPreview();

    // Рядки, які зараз малюються як прев'ю карти (кадр анімації або статичний спрайт).
    // Порожньо, якщо прев'ю немає. Використовується для фону бульбашок.
    std::vector<std::string> currentMapLines() const;

    void render(Layout& layout) const;

private:
    static constexpr int layoutWidth = 120;
    static constexpr int layoutHeight = 30;
    static constexpr int dividerX     = 30;

    std::string           title_;
    std::vector<MenuItem> menuItems_;
    int                   selectedIndex_ = 0;

    bool           hasMapPreview_ = false;
    const GameMap* previewMap_ = nullptr;

    Animator animator_;

    bool isSelectable(int index) const;
    int  selectableIndexToRaw(int selectableIndex) const;
    void clampSelection();

    void renderLeftColumn(Layout& layout)  const;
    void renderDivider(Layout& layout)     const;
    void renderRightColumn(Layout& layout) const;
};
