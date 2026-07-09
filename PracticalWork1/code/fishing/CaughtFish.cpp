#include "CaughtFish.h"

CaughtFish::CaughtFish(const Fish& fish, float size)
    : fish_(fish)
    , size_(size)
    , weight_(fish.calculateWeight(size)) {
}

CaughtFish::~CaughtFish() = default;

const Fish& CaughtFish::getFish()   const { return fish_; }
float       CaughtFish::getSize()   const { return size_; }
float       CaughtFish::getWeight() const { return weight_; }
