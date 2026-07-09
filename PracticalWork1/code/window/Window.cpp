#include "Window.h"
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#else
// Інша платформа
#endif

Window::Window() = default;

Window::Window(int minColumns, int minRows)
    : minColumns_(minColumns), minRows_(minRows) {
}

bool Window::queryConsoleSize(int& outColumns, int& outRows) const {

#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    if (hConsole == INVALID_HANDLE_VALUE) {
        return false;
    }

    if (!GetConsoleScreenBufferInfo(hConsole, &csbi)) {
        return false;
    }

    // видима область вікна консолі (не розмір буфера)
    outColumns = csbi.srWindow.Right  - csbi.srWindow.Left + 1;
    outRows    = csbi.srWindow.Bottom - csbi.srWindow.Top  + 1;

    return true;
#else
    // Інша платформа
#endif
}

void Window::printSizeHint() const {

    std::cout << "Вікно консолі замале (" << lastColumns_ << "x" << lastRows_
        << "). Для гри потрібен розмір не менше "
        << minColumns_ << "x" << minRows_
        << ". Збільште розмір вікна та продовжуйте гру." << std::endl;
}

bool Window::isValidSize() {

    int columns = 0;
    int rows = 0;

    if (!queryConsoleSize(columns, rows)) {
        std::cout << "Не вдалося визначити розмір вікна консолі." << std::endl;
        lastColumns_ = 0;
        lastRows_ = 0;
        sizeWasValidLastCheck_ = false;
        return false;
    }

    lastColumns_ = columns;
    lastRows_ = rows;

    bool valid = (columns >= minColumns_) && (rows >= minRows_);

    if (!valid) {
        // друкуємо підказку в момент, коли розмір став невалідним
        if (sizeWasValidLastCheck_) {
            printSizeHint();
        }
    }

    sizeWasValidLastCheck_ = valid;
    return valid;
}
