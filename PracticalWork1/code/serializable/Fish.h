#pragma once
#include <string>
#include <map>
#include <vector>
#include "../animator/AnimationClip.h"

class Fish {
public:
    Fish();
    Fish(std::string  name,
        std::string  spritePath,
        float minSize,
        float maxSize,
        float density,
        float rarity,
        float valueModifier = 1.f,
        float weightClass = 0.f);
    ~Fish();

    const std::string& getName()       const;
    float              getRarity()     const;
    // Текстова рідкість виду за rarity (0..1): від «Звичайна» до «ЛЕГЕНДАРНА».
    std::string        rarityLabel()   const;
    // Множник цінності виду риби: фінальна ціна = база (вага, рідкість) * valueModifier
    // риби * valueModifier карти, де 1.0 = звичайна цінність
    float              getValueModifier() const;

    // "Вага-клас" виду: глобальний параметр гри, що визначає, наскільки
    // важкою/складною вважається риба цього виду для розрахунку розміру зони QTE.
    // Властивість виду (не особи).
    // Якщо явно не задано в json ("weightClass") - рахується автоматично з
    // density і середнього (minSize+maxSize)/2 через calculateWeight().
    float              getWeightClass() const;

    void  setBaitProbability(const std::string& baitName, float probability);
    float getBaitProbability(const std::string& baitName) const;

    float rollRandomSize()          const;
    float calculateWeight(float size) const;

    std::vector<std::string> loadSprite() const;

    // nullptr якщо статичний об'єкт (немає секції "animation" в json)
    const AnimationClip* getClip() const;

    static Fish              loadFromFiles(const std::string& baseName, const std::string& baseDir = "assets/fish");
    static std::vector<Fish> loadAllFromDirectory(const std::string& directory = "assets/fish");

private:
    std::string name_;
    std::string spritePath_;
    float       minSize_;
    float       maxSize_;
    float       density_;
    float       rarity_;
    float       valueModifier_ = 1.f;
    float       weightClass_ = 0.f; // 0.f = не задано явно -> рахується з density/розміру

    std::map<std::string, float> baitProbabilities_;
    AnimationClip                clip_;
};
