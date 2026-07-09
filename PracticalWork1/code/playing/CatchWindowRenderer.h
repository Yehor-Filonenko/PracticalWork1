#pragma once
#include <string>
#include <vector>

class Layout;

// Дані для вікна впійманої риби (фаза Result при успіху).
struct CatchWindowData {
    std::vector<std::string> sprite;   // спрайт виду (очищений від '\r' і '`')
    std::string name;
    std::string rarity;
    float sizeCm = 0.f;
    float weightKg = 0.f;
    int   earned = 0;
    bool  isNew = false;     // вид уперше у списку виловлених
    bool  isRecord = false;  // більший за збережений рекорд розміру
};

// Лише читає дані вилову й малює вікно одним спрайтом поверх усього.
class CatchWindowRenderer {
public:
    static void render(Layout& layout, const CatchWindowData& data);
};
