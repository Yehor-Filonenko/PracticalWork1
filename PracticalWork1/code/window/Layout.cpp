#include "Layout.h"
#include <algorithm>

#ifndef _WIN32
// Інша платформа
#endif

Layout::Layout() {

#ifdef _WIN32
    hConsole_ = GetStdHandle(STD_OUTPUT_HANDLE);
#endif

    // буфер 120 х 30
    buffer_.resize(static_cast<size_t>(width) * static_cast<size_t>(height));
}

void Layout::clearBuffer() {

#ifdef _WIN32
    CHAR_INFO empty;
    empty.Char.AsciiChar = ' ';
    empty.Attributes = defaultAttributes_;
    std::fill(buffer_.begin(), buffer_.end(), empty);
#else
    // Інша платформа
#endif
}

void Layout::writeElementToBuffer(const Element& element) {

    // рядок за межами буфера ігнорується
    if (element.y < 0 || element.y >= height) {
        return;
    }
    if (element.x >= width) {
        return;
    }

    // звідки починаємо читати символи рядка
    int startInText = 0;
    int startX = element.x;

    // від'ємний x обрізаємо зліва
    if (startX < 0) {
        startInText = -startX;
        startX = 0;
    }

    // скільки символів поміщається до буфера по горизонталі починаючи з startX
    int availableWidth = width - startX;

    if (startInText >= static_cast<int>(element.text.size()) || availableWidth <= 0) {
        return;
    }

    int remainingInText = static_cast<int>(element.text.size()) - startInText;
    int charsToWrite = (((remainingInText) < (availableWidth)) ? (remainingInText) : (availableWidth));

    int rowOffset = element.y * width;

    for (int i = 0; i < charsToWrite; ++i) {
        const char ch = element.text[startInText + i];
#ifdef _WIN32
        CHAR_INFO& cell = buffer_[rowOffset + startX + i];
        cell.Char.AsciiChar = ch;
        cell.Attributes = defaultAttributes_;
#else
        // Інша платформа
#endif
    }
}

void Layout::addString(int x, int y, const std::string& text) {

    // просто кладемо в чергу,
    // обрізка станеться в writeElementToBuffer() на render()
    elements_.push_back(Element{ x, y, text });
}

void Layout::addTransparentSpriteLines(int x, int y,
    const std::vector<std::string>& lines,
    char skipChar,
    int clipMinX) {
    //  spriteElement завжди відображається поверх element
    spriteElements_.push_back(SpriteElement{ x, y, lines, skipChar, clipMinX });
}

void Layout::writeSpriteToBuffer(const SpriteElement& sprite) {
    for (int row = 0; row < static_cast<int>(sprite.lines.size()); ++row) {
        const int curY = sprite.y + row;
        if (curY < 0 || curY >= height) continue;

        const std::string& line = sprite.lines[row];
        const int rowOffset = curY * width;

        for (int col = 0; col < static_cast<int>(line.size()); ++col) {
            const int curX = sprite.x + col;
            if (curX < sprite.clipMinX || curX < 0 || curX >= width) continue;

            const char c = line[col];
            if (c == sprite.skipChar) continue; // прозорий

#ifdef _WIN32
            CHAR_INFO& cell = buffer_[rowOffset + curX];
            cell.Char.AsciiChar = c;
            cell.Attributes = defaultAttributes_;
#else
            // Інша платформа
#endif
        }
    }
}

void Layout::clear() {
    elements_.clear();
    spriteElements_.clear();
}

void Layout::render() {

    clearBuffer();

    // 1. Звичайні елементи (карта, UI, текст) йдуть першими
    for (const Element& element : elements_) {
        writeElementToBuffer(element);
    }

    // 2. Спрайти поверх (гравець, риба тощо) після карти, щоб '`' міг
    //    «просвічувати» вже записані символи карти, а не щойно очищений буфер.
    for (const SpriteElement& sprite : spriteElements_) {
        writeSpriteToBuffer(sprite);
    }

#ifdef _WIN32
    COORD bufferSize = { static_cast<SHORT>(width), static_cast<SHORT>(height) };
    COORD bufferCoord = { 0, 0 };
    SMALL_RECT writeRegion = { 0, 0, static_cast<SHORT>(width - 1), static_cast<SHORT>(height - 1) };

    WriteConsoleOutputA(hConsole_, buffer_.data(), bufferSize, bufferCoord, &writeRegion);
#else
    // Інша платформа
#endif

    elements_.clear();
    spriteElements_.clear();
}
