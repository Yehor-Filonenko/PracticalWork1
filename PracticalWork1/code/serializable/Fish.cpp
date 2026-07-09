#include "Fish.h"
#include "../io/JsonValue.h"
#include "../io/FileIO.h"
#include "../animator/AnimationLoader.h"
#include <stdexcept>
#include <cmath>
#include <utility>
#include <random>

static constexpr float BODY_SHAPE_FACTOR = 0.5f;

Fish::Fish()
    : minSize_(0.f), maxSize_(0.f), density_(0.f), rarity_(0.f) {
}

Fish::Fish(std::string  name,
    std::string  spritePath,
    const float minSize,
    const float maxSize,
    const float density,
    const float rarity,
    const float valueModifier,
    const float weightClass)
    : name_(std::move(name))
    , spritePath_(std::move(spritePath))
    , minSize_(minSize)
    , maxSize_(maxSize)
    , density_(density)
    , rarity_(rarity)
    , valueModifier_(valueModifier)
    , weightClass_(weightClass) {
}

Fish::~Fish() = default;

const std::string& Fish::getName()       const { return name_; }
float              Fish::getRarity()     const { return rarity_; }
float              Fish::getValueModifier() const { return valueModifier_; }

std::string Fish::rarityLabel() const {
    if (rarity_ < 0.2f) return "Звичайна";
    if (rarity_ < 0.4f) return "Незвичайна";
    if (rarity_ < 0.6f) return "Рідкісна";
    if (rarity_ < 0.8f) return "Епічна";
    return "ЛЕГЕНДАРНА";
}

float Fish::getWeightClass() const {
    // Явно задане значення в json має пріоритет.
    if (weightClass_ > 0.f) return weightClass_;

    // Інакше рахуємо як "типову" вагу виду
    float avgSize = (minSize_ + maxSize_) * 0.5f;
    return calculateWeight(avgSize);
}

void Fish::setBaitProbability(const std::string& baitName, float probability) {
    if (probability < 0.f) probability = 0.f;
    if (probability > 1.f) probability = 1.f;
    baitProbabilities_[baitName] = probability;
}

float Fish::getBaitProbability(const std::string& baitName) const {
    auto it = baitProbabilities_.find(baitName);
    return (it != baitProbabilities_.end()) ? it->second : 0.f;
}

const AnimationClip* Fish::getClip() const {
    return AnimationLoader::isAnimated(clip_) ? &clip_ : nullptr;
}

float Fish::rollRandomSize() const {
    if (minSize_ >= maxSize_) return minSize_;
    const float t = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    return minSize_ + t * (maxSize_ - minSize_);
}

float Fish::calculateWeight(float size) const {
    return density_ * std::pow(size, 3.f) * BODY_SHAPE_FACTOR;
}

std::vector<std::string> Fish::loadSprite() const {
    return FileIO::readLines(spritePath_);
}

Fish Fish::loadFromFiles(const std::string& baseName, const std::string& baseDir) {
    const std::string txtPath = baseDir + "/" + baseName + ".txt";
    const std::string jsonPath = baseDir + "/" + baseName + ".json";

    JsonValue json = JsonValue::parseFile(jsonPath);

    std::string name = json.getString("name");
    if (name.empty())
        throw std::runtime_error("Fish::loadFromFiles: відсутнє поле \"name\" в " + jsonPath);

    float minSize = json.getFloat("minSize");
    float maxSize = json.getFloat("maxSize");
    float density = json.getFloat("density");
    float rarity  = json.getFloat("rarity");
    float valueModifier = json.getFloat("valueModifier", 1.f);
    // Fish::getWeightClass() сама розрахує з density/розміру,
    // якщо в json явно не вказано "weightClass" (0.f)
    float weightClass = json.getFloat("weightClass", 0.f);

    Fish fish(name, txtPath, minSize, maxSize, density, rarity, valueModifier, weightClass);

    if (json.has("baitProbabilities")) {
        if (const JsonValue& bait = json.at("baitProbabilities"); bait.isObject())
            for (const auto& [baitName, probability] : bait.objectItems())
                fish.setBaitProbability(baitName, static_cast<float>(probability.asNumber()));
    }

    fish.clip_ = AnimationLoader::load(baseName, baseDir, json);

    return fish;
}

std::vector<Fish> Fish::loadAllFromDirectory(const std::string& directory) {
    return FileIO::loadAllFromDirectory<Fish>(directory, "Fish", &Fish::loadFromFiles);
}
