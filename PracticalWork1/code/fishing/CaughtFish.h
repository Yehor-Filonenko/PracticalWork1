#pragma once
#include "../serializable/Fish.h"

// Конкретний екземпляр вилову.
// Зберігає посилання на вид (Fish) та індивідуальні параметри: розмір і вагу.
class CaughtFish {
public:
    // fish = вид риби (шаблон)
    // size = фактичний розмір цього екземпляру (см)
    CaughtFish(const Fish& fish, float size);
    ~CaughtFish();

    // Вид риби
    const Fish& getFish()   const;

    // Індивідуальні параметри вилову
    float       getSize()   const;   // розмір (см)
    float       getWeight() const;   // вага (г), розрахована з розміру та щільності

private:
    const Fish& fish_;   // Посилання на вид
    float       size_;   // Фактичний розмір (см)
    float       weight_; // Вага (г)
};
