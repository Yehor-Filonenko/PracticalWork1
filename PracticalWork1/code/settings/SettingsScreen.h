#pragma once

#include "../utils/input/Input.h"

class Menu;
class Layout;

// Екран Налаштувань вибір FPS і скидання прогресу.
class SettingsScreen {
public:
    SettingsScreen(Menu& menu, Layout& layout, Input& input);

    // Відкриває екран: скидає підтвердження, синхронізує індекс FPS із Settings.
    void start();

    void render();                        // будує меню налаштувань і малює його
    void handleInput(InputAction action);

    // FishGame повертає в головне меню.
    [[nodiscard]] bool exitRequested() const { return exitRequested_; }

private:
    Menu&   menu_;
    Layout& layout_;
    Input&  input_;

    int  fpsIndex_ = 1;            // {30,60,120,240} (60 за замовч.)
    bool confirmReset_ = false;    // показ підтвердження
    bool exitRequested_ = false;
};
