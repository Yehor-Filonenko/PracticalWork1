#include "Input.h"

#ifdef _WIN32

Input::Input()
    : currentAction_(InputAction::None), digitIndex_(-1) {
}

bool Input::isKeyDown(int vKey) const {
    return (GetAsyncKeyState(vKey) & 0x8000) != 0;
}

bool Input::isAnyOtherKeyDown() const {
    // Друкований діапазон (літери, цифри 0-9, пробіл, Enter) мінус клавіші,
    // зарезервовані за навігацією/системними діями (WASD, стрілки, P, Esc) і за
    // MenuDigit (1-9). Будь-яка з решти, що зараз натиснута, рахується як удар QTE
    // (будь-яка клавіша, окрім WASD/стрілок, включно з пробілом).
    static const int reserved[] = {
        'W', 'A', 'S', 'D', VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT,
        'P', VK_ESCAPE, 'B', // 'B' окрема дія (Bubble), не QTE-удар
        '1','2','3','4','5','6','7','8','9'
    };

    for (char c = 'A'; c <= 'Z'; ++c) {
        bool isReserved = false;
        for (int r : reserved) if (r == c) { isReserved = true; break; }
        if (!isReserved && isKeyDown(c)) return true;
    }
    if (isKeyDown('0')) return true;
    if (isKeyDown(VK_SPACE)) return true;
    // Enter не входить сюди - він зарезервований під Select (вибір у меню).

    return false;
}

void Input::update() {
    currentAction_ = InputAction::None;
    digitIndex_ = -1;

    bool curUp    = isKeyDown('W') || isKeyDown(VK_UP);
    bool curDown  = isKeyDown('S') || isKeyDown(VK_DOWN);
    bool curLeft  = isKeyDown('A') || isKeyDown(VK_LEFT);
    bool curRight = isKeyDown('D') || isKeyDown(VK_RIGHT);
    bool curP     = isKeyDown('P');
    bool curEsc   = isKeyDown(VK_ESCAPE);
    bool curEnter = isKeyDown(VK_RETURN); // Enter = вибір (як Right)
    bool curB     = isKeyDown('B');       // 'b' = створити бульбашку
    bool curOther = isAnyOtherKeyDown(); // QTE-удар: будь-яка клавіша, крім WASD/стрілок (пробіл теж підходить)

    // Цифри 1 - 9
    bool curDigit[9] = {};
    for (int i = 0; i < 9; ++i)
        curDigit[i] = isKeyDown('1' + i);

    // Edge detection навігація і системні клавіші
    if      (curUp     && !prevUp_)       currentAction_ = InputAction::Up;
    else if (curDown   && !prevDown_)     currentAction_ = InputAction::Down;
    else if (curB      && !prevB_)        currentAction_ = InputAction::Bubble;
    else if (curLeft   && !prevLeft_)     currentAction_ = InputAction::Back;
    else if (curP      && !prevP_)        currentAction_ = InputAction::Pause;
    else if (curEsc    && !prevEsc_)      currentAction_ = InputAction::Close;
    else if (curOther  && !prevOtherKey_) currentAction_ = InputAction::Cast;
    else if ((curRight && !prevRight_) ||
             (curEnter && !prevEnter_))   currentAction_ = InputAction::Select;
    else {
        // Цифри перевіряються окремо, щоб не конфліктували з рештою
        for (int i = 0; i < 9; ++i) {
            if (curDigit[i] && !prevDigit_[i]) {
                currentAction_ = InputAction::MenuDigit;
                digitIndex_ = i;   // 0-based
                break;
            }
        }
    }

    // Зберігаємо стан для наступного кадру
    prevUp_      = curUp;
    prevDown_    = curDown;
    prevLeft_    = curLeft;
    prevRight_   = curRight;
    prevP_       = curP;
    prevEsc_     = curEsc;
    prevEnter_   = curEnter;
    prevB_       = curB;
    prevOtherKey_ = curOther;
    for (int i = 0; i < 9; ++i)
        prevDigit_[i] = curDigit[i];
}

#else // Інша платформа

// Інша платформа

#endif

InputAction Input::getAction() const { return currentAction_; }
int         Input::getDigitIndex() const { return digitIndex_; }
