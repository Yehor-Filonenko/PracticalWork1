#pragma once
#include "Animator.h"
#include <vector>

class AnimatorRegistry {
public:
    static AnimatorRegistry& instance();

    void registerAnimator(Animator* anim);
    void unregisterAnimator(Animator* anim);

    void update(float dt_ms);   // викликається 1 раз у FishGame::loop

private:
    AnimatorRegistry() = default;
    std::vector<Animator*> animators_;
};
