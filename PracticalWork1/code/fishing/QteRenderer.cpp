#include "QteRenderer.h"

#include "QteMinigame.h"
#include "../window/Layout.h"

#include <string>
#include <sstream>
#include <iomanip>
#include <random>

void QteRenderer::render(Layout& layout, const QteMinigame& qte, float shakeTimer) {
    // Пряма горизонтальна смуга у рамці, центр карти:
    // '-' мимо,
    // '#' зона влучання,
    // '@' курсор.
    constexpr int W = 70;     // ширина доріжки (символів)
    constexpr int x0 = 38;    // лівий край рамки
    constexpr int y0 = 12;    // верхній рядок рамки

    // QteMinigame задає позиції у відсотках доріжки (0..100),
    // лінійно розтягуємо діапазон 0..100 на ширину й обрізає на краях.
    auto percentToColumn = [](float percent) {
        int col = static_cast<int>(percent / 100.f * W);
        if (col < 0)  col = 0;
        if (col >= W) col = W - 1;
        return col;
        };

    std::string track(W, '-');
    int zoneStart = percentToColumn(qte.getZoneStartPercent());
    int zoneLen = static_cast<int>(qte.getZoneSizePercent() / 100.f * W);
    if (zoneLen < 1) zoneLen = 1;
    for (int i = 0; i < zoneLen && zoneStart + i < W; ++i) {
        track[zoneStart + i] = '#';
    }
    track[percentToColumn(qte.getArrowPercent())] = '@';

    // Доріжка малюється посимвольно,
    // щоб при промаху кожен стовпець міг мати свій стан ефекту (тряска ~100 мс).
    layout.addString(x0, y0, " " + std::string(W + 2, '_'));
    layout.addString(x0, y0 + 1, "//" + std::string(W, ' ') + "\\\\");
    layout.addString(x0, y0 + 3, "\\\\" + std::string(W, '_') + "//");
    layout.addString(x0, y0 + 2, "||");           // ліва межа
    layout.addString(x0 + W + 2, y0 + 2, "||"); // права межа

    const bool shaking = shakeTimer > 0.f;
    for (int i = 0; i < W; ++i) {
        // Ефект тряски при промаху:
        // кожному стовпцю свій випадковий зсув -1/0/+1,
        // що змінюється кожен кадр
        int off = shaking ? (rand() % 3 - 1) : 0;
        layout.addString(x0 + 2 + i, y0 + 2 + off, std::string(1, track[i]));
    }

    // Таймер
    float rt = qte.getRoundTimeRemaining(); if (rt < 0.f) rt = 0.f;
    std::ostringstream to; to << std::fixed << std::setprecision(1) << rt;
    std::string mid = "/ " + to.str() + " \\";
    int bw = static_cast<int>(mid.size());
    int bx = x0 + (W + 4) / 2 - bw / 2;  // по центру над баром
    int by = y0 - 2;                     // зливається з баром
    layout.addString(bx + 1, by, std::string(bw - 2, '_'));
    layout.addString(bx, by + 1, mid);
    layout.addString(bx, by + 2, std::string(bw, '_'));
}
