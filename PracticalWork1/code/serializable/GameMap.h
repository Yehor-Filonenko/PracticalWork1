#pragma once
#include <string>
#include <vector>
#include "../animator/AnimationClip.h"

class GameMap {
public:
    GameMap();
    GameMap(const std::string& locationName,
        const std::vector<std::string>& sprite,
        const std::vector<std::string>& fishSpecies,
        float valueModifier = 1.f,
        int entryCost = 0);
    ~GameMap();

    const std::string& getLocationName() const;
    const std::vector<std::string>& getSprite()       const;
    const std::vector<std::string>& getFishSpecies()  const;

    // Множник цінності спійманої риби саме на цій локації (Economy використовує
    // його як другий множник поруч з Fish::getValueModifier()).
    float getValueModifier() const;
    // Ціна одноразового переходу/розблокування цієї локації (в монетах). 0 = безкоштовно (початкова).
    int   getEntryCost() const;

    // X-зміщення від лівого краю, до якого доходить гравець (місце лову). Мін. 30.
    int   getPlayerOffset() const;

    bool hasFishSpecies(const std::string& fishName) const;

    // nullptr якщо статичний об'єкт (немає секції "animation" в json)
    const AnimationClip* getClip() const;

    static GameMap              loadFromFiles(const std::string& baseName, const std::string& baseDir = "assets/maps");
    static std::vector<GameMap> loadAllFromDirectory(const std::string& directory = "assets/maps");

private:
    std::string              locationName_;
    std::vector<std::string> sprite_;
    std::vector<std::string> fishSpecies_;
    float                     valueModifier_ = 1.f;
    int                       entryCost_ = 0;
    int                       playerOffset_ = 30; // X місця лову (мін. 30)
    AnimationClip            clip_;
};
