#pragma once

#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

// Накопичує рядки за кадр, а в кінці кадру малює їх одним викликом (render()).
// Буфер завжди width x height (120 на 30),
// Кодування однобайтове (CP1251)

class Layout {

public:
    Layout();

    // Додає рядок у чергу на малювання
    // x, y від лівого верхнього краю рядка (у символах)
    void addString(int x, int y, const std::string& text);

    // Кожен рядок вектора наступна строка екрану (y, y+1, ...).
    // skipChar (за замовчуванням '`') пропускається, рисується символ під ним.
    void addTransparentSpriteLines(int x, int y,
        const std::vector<std::string>& lines,
        char skipChar = '`',
        int clipMinX = 0);

    // Очищає елементи
    void clear();

    // Малює всі накопичені елементи, очищає елементи
    void render();

private:
    static const int width = 120;
    static const int height = 30;

    // Елемент це один рядок тексту з позицією, накопичений за кадр.
    // Після рендеру очищається
    struct Element {
        int x;
        int y;
        std::string text;
    };

    // елементи на відображення (фон)
    std::vector<Element> elements_;

    // Спрайт, відрізняється від Element тим, що символ skipChar
    // пропускається (прозорий піксель, не перекриває фон карти).
    // Обробляється в render() після звичайних elements (поверх).
    struct SpriteElement {
        int x;
        int y;
        std::vector<std::string> lines; // після CharSwapHelper::apply()
        char skipChar;
        int  clipMinX; // лівіше X не малюються
    };

    // елементи на відображення (завжди поверх фону)
    std::vector<SpriteElement> spriteElements_;

#ifdef _WIN32
    // Буфер символів
    // Пере збирається з elements кожен render()
    std::vector<CHAR_INFO> buffer_;

    // Хендл консолі
    HANDLE hConsole_ = nullptr;

    WORD defaultAttributes_ = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
#else
    // Інша платформа
#endif

    // Заповнює buffer пробілами (очистка перед малюванням елементів)
    void clearBuffer();

    // Переносить один елемент (рядок) у buffer, з обрізкою (clip) по межах
    void writeElementToBuffer(const Element& element);

    // Переносить один SpriteElement у буфер посимвольно, пропускаючи skipChar
    void writeSpriteToBuffer(const SpriteElement& sprite);
};
