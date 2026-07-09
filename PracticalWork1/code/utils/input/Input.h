#pragma once
#ifdef _WIN32
#include <windows.h>
#else
// Інша платформа
#endif

enum class InputAction {
    None,
    Up,
    Down,
    Select,
    Back,
    Pause,
    Close,
    Cast,
    MenuDigit,  // клавіші 1–9: швидкий вибір пункту меню
    Bubble,     // клавіша 'b': створити бульбашку (фон меню)
};

class Input {
public:
    Input();
    void update();
    InputAction getAction() const;

    // Якщо getAction() == MenuDigit, 0-based
    // В інших випадках повертає -1.
    int getDigitIndex() const;

private:
    InputAction currentAction_;
    int         digitIndex_ = -1;   // зберігає індекс при MenuDigit

#ifdef _WIN32
    // Windows: опитуємо глобальний стан клавіш (GetAsyncKeyState)
    bool prevUp_ = false;
    bool prevDown_ = false;
    bool prevLeft_ = false;
    bool prevRight_ = false;
    bool prevP_ = false;
    bool prevEsc_ = false;
    bool prevEnter_ = false;   // edge-detection для Enter (Select)
    bool prevB_ = false;       // edge-detection для 'b' (Bubble)
    bool prevSpace_ = false;
    bool prevDigit_[9] = {};   // 1..9
    bool prevOtherKey_ = false; // edge-detection для "будь-яка інша клавіша" (QTE-удар)

    [[nodiscard]] bool isKeyDown(int vKey) const;

    // Чи натиснута прямо зараз хоч одна клавіша, яка не є навігаційною/
    // системною (не WASD/стрілки, не P/Esc, не B, не цифри 1-9) - використовується
    // для QTE-удару: "будь-яка клавіша, крім WASD і стрілок" (включно з пробілом).
    bool isAnyOtherKeyDown() const;
#else
    // Інша платформа
#endif
};
