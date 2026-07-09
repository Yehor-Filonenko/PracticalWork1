#pragma once

// Відповідає за консольне вікно: перевіряє, що розмір консолі
// достатній для рендеру (мінімум minColumns x minRows),
// Якщо ні виводить підказку в консоль.

class Window {

public:
    Window();
    Window(int minColumns, int minRows);

    // Повертає true, якщо розмір консолі достатній.
    // Якщо розмір недостатній друкує підказку в консоль
    bool isValidSize();

private:
    int minColumns_ = 120;
    int minRows_ = 30;

    int lastColumns_ = 0;
    int lastRows_ = 0;

    bool sizeWasValidLastCheck_ = true;

    // Отримує поточний розмір консолі (у символах).
    // Повертає false, якщо розмір отримати не вдалося.
    bool queryConsoleSize(int& outColumns, int& outRows) const;

    void printSizeHint() const;
};
