#include "SettingsScreen.h"

#include "../menu/Menu.h"
#include "../settings/Settings.h"
#include "../economy/Economy.h"

SettingsScreen::SettingsScreen(Menu& menu, Layout& layout, Input& input)
    : menu_(menu), layout_(layout), input_(input) {}

void SettingsScreen::start() {
    confirmReset_ = false;
    exitRequested_ = false;
    // Синхронізуємо індекс FPS із поточним налаштуванням.
    int cur = static_cast<int>(Settings::instance().targetFPS);
    fpsIndex_ = (cur == 30) ? 0 : (cur == 120) ? 2 : (cur == 240) ? 3 : 1;
    menu_.setSelectedIndex(0);
}

void SettingsScreen::render() {
    menu_.setTitle("Налаштування");
    menu_.clearMapPreview();

    // Підтвердження скидання прогресу
    if (confirmReset_) {
        menu_.setMenuItems({
            MenuItem::makeLabel("Скинути ВЕСЬ прогрес?"),
            MenuItem::makeAction(
                "Ні, назад", [this]() { confirmReset_ = false; menu_.setSelectedIndex(0); }),
            MenuItem::makeAction(
                "Так, скинути", [this]() {
                Economy::instance().resetProgress();
                confirmReset_ = false;
                menu_.setSelectedIndex(0);
                })
            });
        menu_.render(layout_);
        return;
    }

    // Застосовуємо обраний FPS
    static constexpr int FPS_VALUES[4] = { 30, 60, 120, 240 };
    int fi = (fpsIndex_ < 0 || fpsIndex_ > 3) ? 1 : fpsIndex_;
    Settings::instance().targetFPS = static_cast<TargetFPS>(FPS_VALUES[fi]);

    menu_.setMenuItems({
        MenuItem::makeAction(
            "Назад", [this]() { exitRequested_ = true; }),
        MenuItem::makeEnum(
            "FPS", &fpsIndex_, { "30", "60", "120", "240" }, false),
        MenuItem::makeAction(
            "Скинути прогрес", [this]() { confirmReset_ = true; menu_.setSelectedIndex(0); })
        });
    menu_.render(layout_);
}

void SettingsScreen::handleInput(const InputAction action) {
    if (menu_.handleNavigation(action, input_.getDigitIndex()))
        exitRequested_ = true;
}
