#pragma once
#include <vector>
#include <string>

class Layout;

// Бульбашки на фоні карти меню (клітинний автомат).
// Підіймаються вгору й можуть зміщуватись угору / вгору-вліво / вгору-вправо;
// мають різну швидкість;
// не накладаються одна на одну й на символи фону.
// Якщо рухатись нікуди лопаються символом '*'.
// З'являються групами;
// Гравець може створити бульбашку клавішею 'b'. Оновлюється після анімацій.

class BubbleSystem {
public:
    // bg - рядки фону (спрайт карти меню; bg[рядок][стовпець]); w,h - розмір області.
    void update(float dt_s, const std::vector<std::string>& bg, int w, int h);
    // origin - лівий-верхній кут області на екрані.
    void render(Layout& layout, int originX, int originY) const;
    void spawnOne();   // гравець натиснув 'b'
    void clear();

private:
    struct Bubble {
        int   x = 0, y = 0;       // локальні координати в області (0,0 = лівий-верхній)
        char  ch = 'o';
        float moveTimer = 0.f;    // до наступного руху
        float moveInterval = 0.3f;
        bool  popping = false;    // лопається ('*')
        float popTimer = 0.f;
    };

    std::vector<Bubble> bubbles_;
    float spawnTimer_ = 0.f;
    int   pendingSpawn_ = 0;      // скільки бульбашок просив створити гравець
    int   w_ = 0, h_ = 0;
    const std::vector<std::string>* bg_ = nullptr;

    bool bgFree(int x, int y) const;                 // фон, пробіл і в межах
    bool bubbleAt(int x, int y, int skipIdx) const;  // чи є інша бульбашка
    bool cellFree(int x, int y, int skipIdx) const;  // фон вільний і без бульбашки
    int  randFreeBottomX() const;                    // вільний стовпець внизу області або -1
    void spawnGroup(int count);
};
