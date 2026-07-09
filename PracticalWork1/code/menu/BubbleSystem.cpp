#include "BubbleSystem.h"
#include "../window/Layout.h"
#include <random>
#include <algorithm>

namespace {

    // Швидкість руху бульбашки (діапазон)
    constexpr float MOVE_INTERVAL_MIN    = 0.15f;
    constexpr float MOVE_INTERVAL_SPREAD = 0.35f;

    // Ймовірність символу 'O' замість 'o'
    constexpr float BIG_BUBBLE_CHANCE = 0.5f;

    // Розмір групи
    constexpr int   AUTO_GROUP_MIN          = 2;
    constexpr int   AUTO_GROUP_MAX          = 7;

    // Частота появи
    constexpr float AUTO_SPAWN_DELAY_MIN    = 1.5f;
    constexpr float AUTO_SPAWN_DELAY_SPREAD = 2.0f;

    // Лопання: символ-спалах і час до видалення.
    constexpr char  POP_CHAR     = '*';
    constexpr float POP_DURATION = 0.2f;

    float floatRand() { return static_cast<float>(rand()) / static_cast<float>(RAND_MAX); }

    int   randRange(int a, int b) { return a + rand() % (b - a + 1); }
}

void BubbleSystem::clear() { bubbles_.clear(); pendingSpawn_ = 0; }
void BubbleSystem::spawnOne() { ++pendingSpawn_; }

// Чи вільна клітинка (x, y), враховуючи фон
bool BubbleSystem::bgFree(int x, int y) const {
    if (x < 0 || y < 0 || x >= w_ || y >= h_) return false; // за межами області
    if (bg_ == nullptr)                       return true;  // фону немає взагалі
    if (y >= static_cast<int>(bg_->size()))   return true;  // нижче останнього рядка фону
    const std::string& row = (*bg_)[y];
    if (x >= static_cast<int>(row.size())) return true;     // правіше кінця цього рядка фону
    return row[x] == ' ';                                   // вільно, якщо на фоні пробіл
}

// Чи зайнята клітинка (x, y) іншою бульбашкою.
// виключаючи саму бульбашку (skipIdx).
bool BubbleSystem::bubbleAt(int x, int y, int skipIdx) const {
    for (int i = 0; i < static_cast<int>(bubbles_.size()); ++i) {
        if (i == skipIdx) continue;
        const Bubble& b = bubbles_[i];
        if (!b.popping && b.x == x && b.y == y) return true;
    }
    return false;
}

// Клітинка придатна для руху/появи, якщо вона вільна і від фону, і від бульбашок.
bool BubbleSystem::cellFree(int x, int y, int skipIdx) const {
    return bgFree(x, y) && !bubbleAt(x, y, skipIdx);
}

// Випадковий вільний стовпець у нижньому рядку області (звідки спливають нові бульбашки).
// Повертає -1 якщо місця не знайдено
int BubbleSystem::randFreeBottomX() const {
    for (int tries = 0; tries < w_; ++tries) {
        int x = rand() % w_;
        if (cellFree(x, h_ - 1, -1)) return x;
    }
    return -1;
}

// Створює до count нових бульбашок у нижньому рядку.
// Якщо вільного стовпця не знайдено бульбашка пропускається.
void BubbleSystem::spawnGroup(int count) {
    for (int i = 0; i < count; ++i) {
        int x = randFreeBottomX();
        if (x < 0) continue; // немає місця внизу
        Bubble b;
        b.x = x; b.y = h_ - 1;
        b.ch = (floatRand() < BIG_BUBBLE_CHANCE) ? 'O' : 'o';
        // Власна швидкість руху + випадковий зсув фази, щоб бульбашки в одній
        // групі не рухались синхронно.
        b.moveInterval = MOVE_INTERVAL_MIN + floatRand() * MOVE_INTERVAL_SPREAD;
        b.moveTimer = floatRand() * b.moveInterval;
        bubbles_.push_back(b);
    }
}

void BubbleSystem::update(float dt_s, const std::vector<std::string>& bg, int w, int h) {
    bg_ = &bg; w_ = w; h_ = h;
    if (w_ <= 0 || h_ <= 0) return; // область ще не має розміру

    // Перевести бульбашку в стан лопання
    auto startPop = [](Bubble& b) {
        b.popping  = true;
        b.ch       = POP_CHAR;
        b.popTimer = POP_DURATION;
    };

    // Створення нових бульбашок
    // якщо гравець нажав на кнопку
    while (pendingSpawn_ > 0) { spawnGroup(1); --pendingSpawn_; }

    // автоматична група
    spawnTimer_ -= dt_s;
    if (spawnTimer_ <= 0.f) {
        spawnGroup(randRange(AUTO_GROUP_MIN, AUTO_GROUP_MAX));
        spawnTimer_ = AUTO_SPAWN_DELAY_MIN + floatRand() * AUTO_SPAWN_DELAY_SPREAD;
    }

    // Рух
    // Обробляємо бульбашки (зверху вниз)
    std::vector<int> order(bubbles_.size());
    for (int i = 0; i < static_cast<int>(order.size()); ++i) order[i] = i;
    std::sort(order.begin(), order.end(),
        [&](int a, int b) { return bubbles_[a].y < bubbles_[b].y; });

    for (int idx : order) {
        Bubble& b = bubbles_[idx];
        if (b.popping) { b.popTimer -= dt_s; continue; } // вже лопається лише догоряє

        // Фон "наїхав" (анімація карти зрушила) на клітинку бульбашки, лопається.
        if (!bgFree(b.x, b.y)) { startPop(b); continue; }

        // Бульбашка рухається за власним інтервалом
        b.moveTimer -= dt_s;
        if (b.moveTimer > 0.f) continue;
        b.moveTimer = b.moveInterval;

        if (b.y == 0) { startPop(b); continue; } // досягла верху області

        // Кандидати на крок: прямо вгору / вгору-вліво / вгору-вправо.
        //   yyy      ряд кандидатів (b.y - 1)
        //   xbx      b = поточна бульбашка
        const int cand[3][2] = {
            { b.x,     b.y - 1 },
            { b.x - 1, b.y - 1 },
            { b.x + 1, b.y - 1 }
        };
        // Зібрати індекси вільних кандидатів та обрати випадково
        int freeK[3], fn = 0;
        for (int k = 0; k < 3; ++k)
            if (cellFree(cand[k][0], cand[k][1], idx)) freeK[fn++] = k;

        if (fn == 0) { startPop(b); continue; } // Лопається якщо нікуди пересуватися

        int pick = freeK[rand() % fn];
        b.x = cand[pick][0];
        b.y = cand[pick][1];
    }

    // Видаляємо бульбашки у яких вийшов час
    bubbles_.erase(std::remove_if(bubbles_.begin(), bubbles_.end(),
        [](const Bubble& b) { return b.popping && b.popTimer <= 0.f; }), bubbles_.end());
}

// Малює кожну бульбашку одним символом, переводячи локальні координати області
// у глобальні екранні через зсув (originX, originY).
void BubbleSystem::render(Layout& layout, int originX, int originY) const {
    for (const Bubble& b : bubbles_) {
        layout.addString(originX + b.x, originY + b.y, std::string(1, b.ch));
    }
}
