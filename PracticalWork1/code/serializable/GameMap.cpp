#include "GameMap.h"
#include "../io/JsonValue.h"
#include "../io/FileIO.h"
#include "../animator/AnimationLoader.h"
#include <stdexcept>

GameMap::GameMap() = default;

GameMap::GameMap(const std::string& locationName,
    const std::vector<std::string>& sprite,
    const std::vector<std::string>& fishSpecies,
    float valueModifier,
    int entryCost)
    : locationName_(locationName)
    , sprite_(sprite)
    , fishSpecies_(fishSpecies)
    , valueModifier_(valueModifier)
    , entryCost_(entryCost) {
}

GameMap::~GameMap() = default;

const std::string& GameMap::getLocationName() const { return locationName_; }
const std::vector<std::string>& GameMap::getSprite()       const { return sprite_; }
const std::vector<std::string>& GameMap::getFishSpecies()  const { return fishSpecies_; }
float GameMap::getValueModifier() const { return valueModifier_; }
int   GameMap::getEntryCost()     const { return entryCost_; }
int   GameMap::getPlayerOffset()  const { return playerOffset_; }

bool GameMap::hasFishSpecies(const std::string& fishName) const {
    for (const std::string& name : fishSpecies_)
        if (name == fishName) return true;
    return false;
}

const AnimationClip* GameMap::getClip() const {
    return AnimationLoader::isAnimated(clip_) ? &clip_ : nullptr;
}

GameMap GameMap::loadFromFiles(const std::string& baseName, const std::string& baseDir) {
    const std::string txtPath = baseDir + "/" + baseName + ".txt";
    const std::string jsonPath = baseDir + "/" + baseName + ".json";

    std::vector<std::string> sprite = FileIO::readLines(txtPath);

    JsonValue json = JsonValue::parseFile(jsonPath);

    std::string locationName = json.getString("location");
    if (locationName.empty())
        throw std::runtime_error("GameMap::loadFromFiles: відсутнє поле \"location\" в " + jsonPath);

    std::vector<std::string> fishSpecies = json.getStringArray("fishSpecies");
    float valueModifier = json.getFloat("valueModifier", 1.f);
    int entryCost = json.getInt("entryCost", 0);

    GameMap map(locationName, sprite, fishSpecies, valueModifier, entryCost);
    map.playerOffset_ = json.getInt("playerOffset", 30); // місце лову (мін. 30)
    if (map.playerOffset_ < 30) map.playerOffset_ = 30;
    map.clip_ = AnimationLoader::load(baseName, baseDir, json);

    return map;
}

std::vector<GameMap> GameMap::loadAllFromDirectory(const std::string& directory) {
    return FileIO::loadAllFromDirectory<GameMap>(directory, "GameMap", &GameMap::loadFromFiles);
}
