#include "CatchWindowRenderer.h"

#include "../window/Layout.h"
#include "../utils/Format.h"

#include <sstream>
#include <iomanip>
#include <string>
#include <algorithm>

void CatchWindowRenderer::render(Layout& layout, const CatchWindowData& data) {
    constexpr int topY = 3;                  // верхній рядок вікна на екрані
    constexpr int spriteH = 11;              // висота верхньої рамки (спрайт)
    constexpr int capH = 6;                  // висота нижньої рамки (підпис)
    constexpr int totalH = spriteH + capH;   // 17 рядків

    // Спершу очищаємо спрайт ('\r', '`') і рахуємо макс. ширину рядка.
    std::vector<std::string> sp;
    int maxW = 0;
    for (std::string ln : data.sprite) {
        ln.erase(std::remove(ln.begin(), ln.end(), '\r'), ln.end());
        std::replace(ln.begin(), ln.end(), '`', ' ');
        maxW = (std::max)(maxW, static_cast<int>(ln.size()));
        sp.push_back(std::move(ln));
    }

    // Ширина вікна: типово 44 (вміщає спрайт до 41: 2 межі + 2 відступ + 41).
    // Якщо спрайт ширший за 41 розширюємо до потрібного, але не більше 75.
    int boxW = (maxW > 41) ? (std::min)(75, maxW + 4) : 44;
    const int boxX = 75 - boxW / 2;

    // Вікно збирається в один спрайт і лягає поверх гравця.
    std::vector<std::string> rows(totalH, std::string(boxW, ' '));
    auto place = [&](int r, int c, const std::string& s) {
        if (r < 0 || r >= totalH) return;
        for (int i = 0; i < static_cast<int>(s.size()); ++i)
            if (c + i >= 0 && c + i < boxW) rows[r][c + i] = s[i];
        };
    // Один рядок по центру вікна.
    auto centerLine = [&](int r, const std::string& s) {
        place(r, (boxW - static_cast<int>(s.size())) / 2, s);
        };
    // Два тексти з роздільником '|' по центру; кожен текст центрований у своїй половині.
    auto pairLine = [&](int r, const std::string& l, const std::string& rr) {
        int center = boxW / 2;
        place(r, center, "|");
        int leftW = center - 1;                 // стовпці 1..center-1
        int rightW = (boxW - 2) - center;       // стовпці center+1..boxW-2
        place(r, 1 + (leftW - static_cast<int>(l.size())) / 2, l);
        place(r, center + 1 + (rightW - static_cast<int>(rr.size())) / 2, rr);
        };

    const std::string hbar = "+" + std::string(boxW - 2, '-') + "+";
    for (int r = 0; r < totalH; ++r) { rows[r][0] = '|'; rows[r][boxW - 1] = '|'; }
    rows[0] = hbar; rows[spriteH - 1] = hbar; rows[spriteH] = hbar; rows[totalH - 1] = hbar;

    centerLine(0, " ВИЛОВЛЕНО! "); // заголовок поверх верхньої межі

    // Мітка зверху-зліва (відступ 1 по вертикалі, 3 по горизонталі).
    std::string mark;
    if (data.isNew)         mark = "*New";
    else if (data.isRecord) mark = "*Найбільша";
    if (!mark.empty()) place(2, 3, mark);

    // Спрайт по центру блоку (по max-ширині й вертикалі).
    const int availTop = 1, availH = spriteH - 2;
    int sTop = availTop + (availH - static_cast<int>(sp.size())) / 2;
    if (sTop < availTop) sTop = availTop;
    int xOff = (boxW - maxW) / 2;
    for (int i = 0; i < static_cast<int>(sp.size()) && sTop + i <= spriteH - 2; ++i)
        place(sTop + i, xOff, sp[i]);

    // Підпис (центрований).
    std::ostringstream szS, wS;
    szS << "Розмір: " << std::fixed << std::setprecision(1) << data.sizeCm << " см";
    wS << "Вага: " << Format::weight(data.weightKg * 1000.f);
    pairLine(spriteH + 1, data.name, data.rarity);
    pairLine(spriteH + 2, szS.str(), wS.str());
    centerLine(spriteH + 3, "Отримано " + std::to_string(data.earned) + " монет");
    centerLine(spriteH + 4, "(будь-яка клавіша - закрити)");

    layout.addTransparentSpriteLines(boxX, topY, rows, '\1'); // '\1' відсутній, непрозорий
}
